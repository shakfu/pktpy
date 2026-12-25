"""
Test the module-level functions: console, exit, preset, constants, decorator
"""

import api


class Decorated:
    pass


def test_post_percent():
    """The text is not a format string"""
    api.post("100% %s %n %d")
    print("100% %s %n %d")


def test_post_needs_str():
    assert raises(TypeError, api.post, 1)
    assert raises(TypeError, api.error, 1)


def test_exit_raises():
    """exit() must not quit Max"""
    assert raises(SystemExit, exit)
    assert raises(SystemExit, exit, 2)


def test_api_read_only():
    """Every object shares api, so none can change it"""
    assert raises(AttributeError, setattr, api, "foo", 1)
    assert raises(AttributeError, delattr, api, "post")
    assert not hasattr(api, "foo")


def test_gensym():
    s = api.gensym("abc")
    assert s == api.Symbol("abc") and s == "abc"


def test_preset_outside_store():
    """Max would ignore these: only a preset handler can call them"""
    ptr = ME.get_pointer()
    assert raises(RuntimeError, api.preset_store, ptr, "x")
    assert raises(RuntimeError, api.preset_int, ptr, 1)
    assert raises(RuntimeError, api.preset_set, ptr, 1)
    assert api.preset_get_data_symbol() == "preset_data"


def test_constants():
    names = dir(api)
    for name in ("PATH_READ_PERM", "PATH_WRITE_PERM", "PATH_RW_PERM", "PATH_STYLE_MAX",
                 "PATH_TYPE_ABSOLUTE", "SYSFILE_FROMSTART", "SYSFILE_FROMLEOF"):
        assert name in names, name


def test_external_decorator():
    assert api.external(Decorated) is Decorated
    assert Decorated.__is_external__ is True


def test_this_raises_in_callback():
    """These tests run in a Clock callback, where no object is running"""
    assert raises(RuntimeError, api.this)


def _pack(*args, **kwargs):
    return args, kwargs


def test_unpack_many_args():
    """pocketpy 2.2.1 crashed Max above 64 arguments; fixed in the vendored copy"""
    for n in (63, 64, 200, 5000):
        items = tuple(range(n))
        assert _pack(*items) == (items, {})
    big = list(range(20000))
    assert raises(RecursionError, lambda: _pack(*big))
