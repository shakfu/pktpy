"""
Test api.Outlet without output. test_ext.py checks what arrives.
"""

import api


def left_outlet():
    out = api.Outlet()
    out.wrap(ME.get_outlet_left())
    return out


def test_outlet_null():
    out = api.Outlet()
    assert out.pointer() == 0
    for fn, args in ((out.bang, ()), (out.int, (1,)), (out.float, (1.0,)),
                     (out.list, ([1],)), (out.anything, ("x",))):
        assert raises(RuntimeError, fn, *args)


def test_outlet_wrap():
    out = left_outlet()
    assert out.pointer() == ME.get_outlet_left()
    assert raises(ValueError, out.wrap, 0)


def test_outlet_argument_types():
    out = left_outlet()
    assert raises(TypeError, out.int, 1.5)
    assert raises(TypeError, out.float, "x")
    assert raises(TypeError, out.list, 1)
    assert raises(TypeError, out.list, [1, None])
    assert raises(TypeError, out.anything)
    assert raises(TypeError, out.anything, 1)


def test_outlet_list_limit():
    assert raises(ValueError, left_outlet().list, [0] * 32768)


def test_outlet_owner_required():
    assert raises(ValueError, api.Outlet, 0, "")
    assert raises(TypeError, api.Outlet, 1)
