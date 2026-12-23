"""
Test api.Inlet and the inlet functions
"""

import api


def test_inlet_null():
    inlet = api.Inlet()
    assert inlet.is_null() and not inlet.is_proxy()
    assert inlet.pointer() == 0 and inlet.get_num() == 0
    assert raises(RuntimeError, inlet.delete)


def test_inlet_number_range():
    ptr = ME.get_pointer()
    for n in (0, 10):
        assert raises(ValueError, api.intin, ptr, n)
        assert raises(ValueError, api.floatin, ptr, n)


def test_inlet_argument_types():
    assert raises(TypeError, api.inlet_count, "x")
    assert raises(TypeError, api.proxy_new, ME.get_pointer(), 1)


def test_inlet_query():
    ptr = make_box("int 5").get_object().pointer()
    count = api.inlet_count(ptr)
    assert count >= 1
    assert not api.inlet_nth(ptr, 0).is_null()
    assert api.inlet_nth(ptr, 99) is None
    assert api.proxy_getinlet(ME.get_pointer()) == 0
