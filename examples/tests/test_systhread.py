"""
Test api.SysThread and api.SysMutex. Threads cannot start: pocketpy runs only
on Max's main thread.
"""

import api


def test_systhread_start_raises():
    t = api.SysThread(lambda: 0)
    assert raises(RuntimeError, t.start)
    assert not t.is_running()


def test_sysmutex():
    m = api.SysMutex()
    assert m.pointer() != 0 and not m.is_locked()
    m.lock()
    assert m.is_locked()
    m.unlock()
    assert not m.is_locked()


def test_sysmutex_trylock():
    m = api.SysMutex()
    assert m.trylock()
    m.unlock()
