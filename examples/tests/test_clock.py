"""
Test api.Clock
"""

import api
import gc


def test_clock_fires_once():
    hits = []
    c = api.Clock(0, lambda: hits.append(1))
    c.delay(20)
    assert hits == []       # not before returning to Max
    yield lambda: hits
    yield 100
    assert hits == [1]


def test_clock_fdelay():
    hits = []
    c = api.Clock(0, lambda: hits.append(1))
    c.fdelay(10.5)
    yield lambda: hits
    yield 100
    assert hits == [1]


def test_clock_order():
    order = []
    a = api.Clock(0, lambda: order.append("a"))
    b = api.Clock(0, lambda: order.append("b"))
    a.delay(100)
    b.delay(20)
    yield lambda: len(order) == 2
    assert order == ["b", "a"]


def test_clock_unset():
    hits = []
    c = api.Clock(0, lambda: hits.append(1))
    c.delay(20)
    c.unset()
    yield 150
    assert hits == []


def test_clock_delay_again_replaces():
    hits = []
    c = api.Clock(0, lambda: hits.append(1))
    c.delay(20)
    c.delay(60)
    yield lambda: hits
    yield 150
    assert hits == [1]


def test_clock_rearms_itself():
    hits = []
    clocks = []     # a pocketpy closure does not see a name bound after the def

    def tick():
        hits.append(1)
        if len(hits) < 5:
            clocks[0].delay(10)

    clocks.append(api.Clock(0, tick))
    clocks[0].delay(10)
    yield lambda: len(hits) == 5


def test_clock_collected_does_not_fire():
    hits = []
    c = api.Clock(0, lambda: hits.append(1))
    c.delay(20)
    c = None
    gc.collect()
    yield 150
    assert hits == []


def test_clock_callback_exception():
    """The exception is posted; the clock still works"""
    hits = []

    def tick():
        hits.append(1)
        raise ValueError("expected: test_clock.py")

    c = api.Clock(0, tick)
    c.delay(10)
    yield lambda: len(hits) == 1
    c.delay(10)
    yield lambda: len(hits) == 2


def test_clock_arguments():
    c = api.Clock(0, lambda: None)
    assert c.pointer() != 0
    assert raises(TypeError, api.Clock, 0, "not callable")
    assert raises(TypeError, c.delay, "x")
