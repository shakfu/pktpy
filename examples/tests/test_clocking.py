"""
Test the built-in modules clocking and sequencer, and the C variants _clocking and
_sequencer, in Max: imports, real time, and a transport of their own. make test covers
the rest, with a fake clock.
"""

import _clocking
import _sequencer
import clocking
import sequencer

import api

CLOCKING_OUT = api.Outlet()
CLOCKED = []


def clocked(n):
    CLOCKED.append(n)


def clocking_outlet():
    """An outlet whose ints and lists go to clocked(), as their first number"""
    box = make_box("pktpy @namespace apitest")
    text, recorder = make_box("sprintf symout clocked(%ld)"), make_box("pktpy @namespace apitest")
    PATCHER.connect(box, 0, text, 0)
    PATCHER.connect(text, 0, recorder, 0)
    api.send_anything(box.get_object().pointer(), "exec",
                      "CLOCKING_OUT.wrap(api.this().get_outlet_left())")
    CLOCKED.clear()
    return CLOCKING_OUT


def clocking_metro(module, out, **options):
    """A Metro that sends its step numbers, and the (n, time) of its steps"""
    steps = []
    metros = []

    def step(n, time):
        steps.append((n, time))
        metros[0].send(time, out, "int", n)
    metros.append(module.Metro(step, **options))
    return metros[0], steps


def check_metro(module):
    metro, steps = clocking_metro(module, clocking_outlet(), bpm=300)       # 50 ms steps
    start = api.clock_getftime()
    metro.start()
    yield lambda: len(CLOCKED) >= 10
    elapsed = api.clock_getftime() - start
    metro.stop()
    assert CLOCKED == list(range(len(CLOCKED))), str(CLOCKED)
    assert elapsed >= 449, str(elapsed)         # step 9 is at 450
    for n, time in steps:
        assert abs(time - steps[0][1] - n * 50) < 0.01, str(steps)
    yield 50
    count = len(CLOCKED)
    yield 200
    assert len(CLOCKED) == count                # stop() dropped the rest


def test_clocking_metro():
    return check_metro(clocking)


def test_clocking_metro_c():
    return check_metro(_clocking)


def check_pattern(module, patterns):
    out = clocking_outlet()
    pattern = patterns.Pattern([60, None, [63, 67]])
    metros = []
    metros.append(module.Metro(lambda n, time: pattern.play(n, time, metros[0], out), bpm=600))
    metros[0].start()
    yield lambda: len(CLOCKED) >= 6
    metros[0].stop()
    assert CLOCKED[:6] == [60, 63, 67, 60, 63, 67], str(CLOCKED)


def test_clocking_pattern():
    return check_pattern(clocking, sequencer)


def test_clocking_pattern_c():
    return check_pattern(_clocking, _sequencer)


def check_transport(module, name):
    """Start, stop and tempo of a transport that has not played yet"""
    itm = api.ITM(name)
    itm.pause()
    itm.tempo = 300
    yield 50
    metro, steps = clocking_metro(module, clocking_outlet(), transport=itm)
    metro.start()
    yield 100
    assert steps == [] and CLOCKED == []
    itm.resume()
    yield lambda: len(CLOCKED) >= 8
    assert metro.bpm == 300.0
    # The steps are on the transport's grid, 120 ticks each
    now, ticks = api.clock_getftime(), itm.getticks()
    n, time = steps[-1]
    assert abs(ticks + (time - now) * 2.4 - n * 120) < 24, str((ticks, now, steps[-1]))
    itm.tempo = 150
    yield lambda: metro.bpm == 150.0
    count = len(CLOCKED)
    yield lambda: len(CLOCKED) >= count + 4
    itm.pause()
    yield 60
    count = len(CLOCKED)
    yield 300
    assert len(CLOCKED) == count and metro.running
    metro.stop()
    assert CLOCKED == list(range(len(CLOCKED))), str(CLOCKED)


def test_clocking_transport():
    return check_transport(clocking, "apitest_clocking")


def test_clocking_transport_c():
    return check_transport(_clocking, "apitest_clocking_c")


def test_clocking_worker():
    """A Worker has no api, so no Metro; the rest of both modules works"""
    got = []
    worker = api.Worker("""
import clocking
import sequencer

def f(n):
    return [sequencer.Pattern([60, 62]).at(n)[0][1], clocking.ms('8n', 120)]

def g(n):
    return clocking.Metro(print)

def h(n):
    import _clocking, _sequencer
    return [_sequencer.Pattern([60, 62]).at(n)[0][1], _clocking.ms('8n', 120)]
""")
    worker.call("f", 1, done=got.append, error=got.append)
    yield lambda: got
    assert got == [[62, 250.0]], str(got)
    errors = []
    worker.call("g", 1, done=got.append, error=errors.append)
    yield lambda: errors or len(got) > 1
    assert len(got) == 1 and "Metro needs api" in str(errors[0]), str((got, errors))
    worker.call("h", 1, done=got.append, error=got.append)
    yield lambda: len(got) > 1
    assert got[1] == [62, 250.0], str(got)


def test_clocking_ext_example():
    """sequencer.py on both threads. It is named as the module it imports. [makenote]
    takes its lists and ends the notes"""
    for thread in ("main", "scheduler"):
        box = make_box(f"pktpy_ext sequencer.py @thread {thread}")
        makenote, pack = make_box("makenote 100 100"), make_box("pack 0 0")
        text, recorder = make_box("sprintf symout clocked(%ld*1000+%ld)"), make_box("pktpy @namespace apitest")
        PATCHER.connect(box, 0, makenote, 0)
        PATCHER.connect(makenote, 1, pack, 1)
        PATCHER.connect(makenote, 0, pack, 0)
        PATCHER.connect(pack, 0, text, 0)
        PATCHER.connect(text, 0, recorder, 0)
        ptr = box.get_object().pointer()
        CLOCKED.clear()
        api.send_anything(ptr, "tempo", 300)
        api.send_int(ptr, 1)
        yield lambda: len(CLOCKED) >= 8
        api.send_int(ptr, 0)
        assert CLOCKED[:5] == [60110, 60000, 63080, 63000, 67080], thread + str(CLOCKED)
        yield 100
        assert len(CLOCKED) % 2 == 0, thread + str(CLOCKED)     # each note ended
