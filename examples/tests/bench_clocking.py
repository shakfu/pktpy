"""
Timing of clocking.Metro and _clocking.Metro on both threads, with and without lookahead,
next to [metro].
Not a test: it posts a table to the Max console and passes unless it breaks.

    exec "run_tests('bench_clocking')"

Uses the current Overdrive and audio settings. Results: docs/dev/modules_in_c.md.
"""

exec(read_source("bench_timing.py"), globals())     # recorder(), block(), report()...
del test_timing

CLOCKING_CASES = [("main", 100), ("main", 0), ("scheduler", 0)]     # thread, lookahead


def step_errors(times):
    """How far each interval is from 25 ms"""
    return [abs(times[i + 1] - times[i] - STEP) for i in range(len(times) - 1)]


def test_clocking_timing():
    ask_status("overdrive")
    ask_status("switch")
    BLOCKER["clock"] = api.Clock(0, block)
    players = []                        # (name, box, its recorder)
    metro = make_box(f"metro {STEP}")
    players.append(("[metro]", metro, recorder()))
    for thread, lookahead in CLOCKING_CASES:
        for module in ("clocking", "_clocking"):
            box = make_box(f"pktpy_ext clocking_client.py @thread {thread}")
            api.send_anything(pointer(box), "use", module, lookahead)
            players.append((f"{thread} thread, lookahead {lookahead}, {module}", box, recorder()))
    for name, box, rec in players:
        chain(box, make_box("t b"), rec[0])
    yield 500

    report(f"Overdrive {BENCH_STATUS.get('overdrive')}, audio {BENCH_STATUS.get('switch')}")
    report("interval error in ms, as median / 99th percentile / maximum")
    for blocked in (False, True):
        for name, box, rec in players:
            api.send_anything(pointer(rec[1]), "set", 0)
            api.send_anything(pointer(rec[2]), "clear")
        for name, box, rec in players:
            api.send_int(pointer(box), 1)
            yield 3                             # so that their steps do not coincide
        if blocked:
            BLOCKER["until"] = time.time() + BENCH_SECONDS
            BLOCKER["clock"].delay(0)
        yield BENCH_SECONDS * 1000
        BLOCKER["until"] = 0.0
        for name, box, rec in players:
            api.send_int(pointer(box), 0)
        yield 300
        paths = [save_times(players[i][2], f"bench_clocking_{i}.txt") for i in range(len(players))]
        yield 500
        report("main thread " + ("blocked" if blocked else "idle"))
        for i in range(len(players)):
            got = read_times(paths[i])
            report(f"  {players[i][0]}: {len(got)} steps, {spread(step_errors(got))}")
