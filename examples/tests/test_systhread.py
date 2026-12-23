"""
Test api.SysMutex
"""

import api


def test_sysmutex():
    m = api.SysMutex()
    assert m.pointer() != 0 and not m.is_locked()
    m.lock()
    assert m.is_locked()
    assert raises(RuntimeError, m.lock)     # would freeze Max
    m.unlock()
    assert not m.is_locked()


def test_sysmutex_trylock():
    m = api.SysMutex()
    assert m.trylock()
    m.unlock()
