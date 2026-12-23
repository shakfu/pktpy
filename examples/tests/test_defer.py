"""
Test api.defer and api.defer_low
"""

import api
import gc


def test_defer_low():
    got = []
    api.defer_low(ME.get_pointer(), got.append, 1)
    assert got == []        # not before returning to Max
    gc.collect()
    yield lambda: got
    assert got == [1]


def test_defer():
    """On the main thread, Max may run defer at once"""
    got = []
    api.defer(ME.get_pointer(), got.append, 1)
    yield lambda: got
    assert got == [1]


def test_defer_arguments():
    got = []
    api.defer_low(ME.get_pointer(), lambda *args: got.append(args), 1, "a", [2])
    api.defer_low(ME.get_pointer(), lambda *args: got.append(args))
    yield lambda: len(got) == 2
    assert got == [(1, "a", [2]), ()]


def test_defer_errors():
    assert raises(ValueError, api.defer, 0, print)
    assert raises(TypeError, api.defer, ME.get_pointer(), 1)
    assert raises(TypeError, api.defer, ME.get_pointer())
