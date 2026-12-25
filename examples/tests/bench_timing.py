"""
Timing of a Euclidean rhythm (5 hits in 8 steps) from Max objects and from Python.
Not a test: it posts a table to the Max console and passes unless it breaks.

    exec "run_tests('bench_timing')"

Uses the current Overdrive and audio settings. The method and past results are in
docs/dev/timing.md.
"""

import api
import time

BENCH_SECONDS = 10      # for each of the two cases
STEP = 25               # ms
LOOKAHEAD = 100         # ms
BLOCK, RELEASE = 40, 20                 # ms, in the blocked case
HITS = [i * 5 % 8 < 5 for i in range(8)]

BENCH_STATUS = {}
BENCH_OUT = api.Outlet()
BLOCKER = {"until": 0.0}
AHEAD = {"on": False}


def pointer(box):
    return box.get_object().pointer()


def chain(*boxes):
    for i in range(len(boxes) - 1):
        PATCHER.connect(boxes[i], 0, boxes[i + 1], 0)


def recorder():
    """Boxes that store the time of each bang in a [coll]; no Python runs"""
    clock, split, count, pack, coll = [
        make_box(t) for t in ("cpuclock", "t b f", "counter 0 9999999", "pack 0 0.", "coll")]
    chain(clock, split, count, pack, coll)
    PATCHER.connect(split, 1, pack, 1)
    return clock, count, coll


def save_times(rec, name):
    """Write the stored times to a temporary file and return its path"""
    path = api.path_toabsolutesystempath(temp_file(name), name)
    api.send_anything(pointer(rec[2]), "write", path)
    return path


def read_times(path):
    """The times in a file of entries such as `0, 6300.965;`"""
    with open(path, "r") as f:
        text = f.read()
    return [float(entry.split(",")[1]) for entry in text.split(";") if "," in entry]


def ask_status(name):
    """Put the value of [adstatus name] in BENCH_STATUS"""
    box = make_box("adstatus " + name)
    text = make_box("sprintf symout BENCH_STATUS.update({'" + name + "':%ld})")
    to = make_box("prepend exec")
    PATCHER.connect(box, 1, text, 0)
    chain(text, to, make_box("pktpy @namespace apitest"))
    api.send_bang(pointer(box))


def block():
    """Hold the main thread, release it, repeat"""
    t = time.time()
    if t < BLOCKER["until"]:
        while time.time() - t < BLOCK / 1000:
            pass
        BLOCKER["clock"].delay(RELEASE)


def refill():
    """Schedule the hits due before the lookahead ends, as in sequencer.py"""
    if not AHEAD["on"]:
        return
    end = api.clock_getftime() + LOOKAHEAD
    while AHEAD["next"] < end:
        if HITS[AHEAD["step"] % 8]:
            api.schedule(AHEAD["next"], BENCH_OUT, "bang")
        AHEAD["step"] += 1
        AHEAD["next"] += STEP
    AHEAD["clock"].delay(STEP)


def spread(values):
    """median / 99th percentile / maximum"""
    v = sorted(values)
    if not v:
        return "-"
    return " / ".join([f"{x:.3f}" for x in (v[len(v) // 2], v[len(v) * 99 // 100], v[-1])])


def interval_errors(hits):
    steps = [i for i in range(len(hits) * 2 + 8) if HITS[i % 8]]
    return [abs(hits[i + 1] - hits[i] - STEP * (steps[i + 1] - steps[i]))
            for i in range(len(hits) - 1)]


def report(text):
    api.post(text)
    _run.write(text)


def test_timing():
    for name in ("overdrive", "takeover", "switch"):
        ask_status(name)
    BLOCKER["clock"] = api.Clock(0, block)
    AHEAD["clock"] = api.Clock(0, refill)

    pure = [make_box(t) for t in ("counter 0 7", "expr ($i1 * 5) % 8 < 5", "sel 1")]
    chain(*pure)
    sched = make_box("pktpy_ext euclidean.py @thread scheduler")
    main = make_box("pktpy_ext euclidean.py")
    for box in (sched, main):
        api.send_anything(pointer(box), "pattern", 5, 8)

    metros = {}
    ticks = {}
    hits = {}
    for name, first, last in (("Max objects", pure[0], pure[2]),
                              ("@thread scheduler", sched, sched),
                              ("@thread main", main, main)):
        metro, split = make_box(f"metro {STEP}"), make_box("t b b")
        metros[name], ticks[name], hits[name] = metro, recorder(), recorder()
        chain(metro, split, first)
        PATCHER.connect(split, 1, ticks[name][0], 0)
        chain(last, hits[name][0])
    ahead = make_box("pktpy @namespace apitest")
    hits["api.schedule"] = recorder()
    chain(ahead, hits["api.schedule"][0])
    api.send_anything(pointer(ahead), "exec", "BENCH_OUT.wrap(api.this().get_outlet_left())")
    yield 500

    s = BENCH_STATUS
    report(f"timing: Overdrive {s.get('overdrive')}, audio {s.get('switch')}, "
           + f"Scheduler in Audio Interrupt {s.get('takeover')}")
    report("ms, as median / 99th percentile / maximum")
    recorders = list(ticks.values()) + list(hits.values())
    for blocked in (False, True):
        for rec in recorders:
            api.send_anything(pointer(rec[1]), "set", 0)
            api.send_anything(pointer(rec[2]), "clear")
        api.send_anything(pointer(pure[0]), "set", 0)
        api.send_anything(pointer(sched), "reset")
        api.send_anything(pointer(main), "reset")

        for metro in metros.values():
            api.send_int(pointer(metro), 1)
            yield 6                             # so that their steps do not coincide
        AHEAD.update({"on": True, "step": 0, "next": api.clock_getftime() + STEP})
        refill()
        if blocked:
            BLOCKER["until"] = time.time() + BENCH_SECONDS
            BLOCKER["clock"].delay(0)
        yield BENCH_SECONDS * 1000
        BLOCKER["until"] = 0.0
        AHEAD["on"] = False
        for metro in metros.values():
            api.send_int(pointer(metro), 0)
        yield LOOKAHEAD + 300                   # let the last hits out

        paths = [save_times(rec, f"bench_timing_{i}.txt") for i, rec in enumerate(recorders)]
        yield 500
        times = [read_times(path) for path in paths]
        report("main thread " + ("blocked" if blocked else "idle"))
        for i, name in enumerate(hits.keys()):
            got = times[len(ticks) + i]
            line = f"  {name}: {len(got)} hits, interval error {spread(interval_errors(got))}"
            if name in ticks:
                played = [t for k, t in enumerate(times[i]) if HITS[k % 8]]
                if len(played) == len(got):
                    delays = [b - a for a, b in zip(played, got)]
                    line += f", delay {spread(delays)}"
                line += f", {len(times[i])} of about {BENCH_SECONDS * 1000 // STEP} steps"
            report(line)
