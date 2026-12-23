"""
Test api.ITM, scheduler time and audio state. Changes go to a transport of its own.
"""

import api


def near(a, b, tolerance=0.01):
    return abs(a - b) <= tolerance


def test_itm_global():
    itm = api.ITM()
    assert itm.is_valid()
    assert itm.pointer() == api.itm_getglobal() != 0


def test_itm_named():
    a = api.ITM("apitest_transport")
    b = api.ITM("apitest_transport")
    assert a.is_valid() and a.pointer() == b.pointer()
    assert a.pointer() != api.itm_getglobal()


def test_itm_from_pointer():
    assert api.ITM(api.itm_getglobal()).pointer() == api.itm_getglobal()


def test_itm_queries():
    itm = api.ITM()
    assert isinstance(itm.getticks(), float)
    assert isinstance(itm.gettime(), float)
    assert isinstance(itm.getstate(), int)


def test_itm_ms_and_ticks():
    itm = api.ITM()
    ticks = itm.mstoticks(1000)
    assert ticks > 0
    assert near(itm.tickstoms(ticks), 1000)
    assert near(itm.tickstoms(2 * ticks), 2000)


def test_itm_ms_and_samples():
    itm = api.ITM()
    samps = itm.mstosamps(1000)
    assert samps > 0
    assert near(itm.sampstoms(samps), 1000)


def test_itm_bbu():
    itm = api.ITM()
    ticks = itm.bbutoticks(2, 3, 120)
    assert itm.bbutoticsk(2, 3, 120) == ticks
    bars, beats, units = itm.tickstobbu(ticks)
    assert (bars, beats) == (2, 3) and near(units, 120)


def test_itm_resolution():
    assert api.itm_getresolution() == 480.0


def test_itm_timesignature():
    itm = api.ITM("apitest_transport")
    itm.settimesignature(3, 4)
    yield 50
    assert itm.gettimesignature() == (3, 4)
    itm.settimesignature(4, 4)
    yield 50
    assert itm.gettimesignature() == (4, 4)


def test_itm_pause_and_resume():
    itm = api.ITM("apitest_transport")
    itm.resume()
    yield 100
    running = itm.getticks()
    yield 200
    assert itm.getticks() > running
    itm.pause()
    yield 100
    paused = itm.getticks()
    yield 100
    assert itm.getticks() == paused


def test_itm_argument_types():
    itm = api.ITM()
    assert raises(TypeError, itm.tickstoms, "x")
    assert raises(TypeError, itm.settimesignature, 3)
    assert raises(TypeError, api.ITM, 1.5)


def test_itm_seek():
    itm = api.ITM("apitest_transport")
    itm.seek(itm.getticks(), 960)
    yield 50
    assert near(itm.getticks(), 960)
    itm.seek(960, 0)


def test_itm_tempo():
    itm = api.ITM("apitest_transport")
    assert itm.tempo > 0
    itm.tempo = 90
    yield 50
    assert near(itm.tempo, 90)
    slow = itm.tickstoms(480)
    itm.tempo = 180.0
    yield 50
    assert near(itm.tickstoms(480), slow / 2)
    itm.tempo = 120


def test_scheduler_time():
    start = api.clock_getftime()
    yield 100
    assert 90 < api.clock_getftime() - start < 2000


def test_audio_state():
    """Reads only: turning audio on is left to the user"""
    assert api.sys_getsr() > 0
    size = api.sys_getblksize()
    assert size > 0 and size & (size - 1) == 0
    assert isinstance(api.sys_getdspstate(), bool)
