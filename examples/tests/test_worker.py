"""
Test api.Worker: Python on a background thread
"""

import api
import time


WORKER_SOURCE = """
def spin(seconds):
    import time
    t = time.time()
    while time.time() - t < seconds:
        pass
    return seconds

def rms(xs):
    total = 0
    for x in xs:
        total += x * x
    return (total / len(xs)) ** 0.5

def deep(n):
    return sorted([n, n], key=lambda i: deep(i + 1))

def chatter(n):
    for i in range(n):
        print("worker line", i)
"""


def test_worker_leaves_main_thread_free():
    got = []
    ticks = []
    w = api.Worker(WORKER_SOURCE)
    w.call("spin", 0.4, done=got.append)
    clock = []      # before tick(): closures copy variables when defined

    def tick():
        ticks.append(len(got))
        if not got:
            clock[0].delay(10)
    clock.append(api.Clock(0, tick))
    clock[0].delay(0)
    yield lambda: got
    assert got == [0.4] and ticks.count(0) > 10, str(ticks)


def test_worker_parallel():
    """Four workers finish well before 4 x 0.3 s"""
    got = []
    workers = [api.Worker(WORKER_SOURCE) for i in range(4)]
    t = time.time()
    for w in workers:
        w.call("spin", 0.3, done=got.append)
    assert time.time() - t < 0.1
    yield lambda: len(got) == 4
    assert time.time() - t < 0.9


def test_worker_order():
    got = []
    w = api.Worker(WORKER_SOURCE)
    for i in range(50):
        w.call("int", i, done=got.append)
    assert w.pending() == 50
    yield lambda: not w.pending()
    assert got == list(range(50))


def test_worker_large_data():
    got = []
    w = api.Worker(WORKER_SOURCE)
    w.call("rms", [0.5] * 200000, done=got.append)
    w.call("list", list(range(200000)), done=got.append)
    yield lambda: len(got) == 2
    assert got[0] == 0.5 and len(got[1]) == 200000 and got[1][-1] == 199999


def test_worker_errors():
    got = []
    w = api.Worker(WORKER_SOURCE)
    w.call("rms", [], error=got.append)
    w.call("deep", 0, error=got.append)
    w.call("exit", error=got.append)
    w.call("len", "abc", done=got.append)
    yield lambda: len(got) == 4
    for i, name in enumerate(["ZeroDivisionError", "RecursionError", "SystemExit"]):
        assert name in got[i], got[i]
    assert got[3] == 3


def test_worker_print():
    got = []
    w = api.Worker(WORKER_SOURCE)
    w.call("chatter", 20, done=got.append)
    yield lambda: got
    assert got == [None]


def test_worker_without_reference():
    got = []
    api.Worker(WORKER_SOURCE).call("spin", 0.05, done=got.append)
    yield lambda: got
    assert got == [0.05]
