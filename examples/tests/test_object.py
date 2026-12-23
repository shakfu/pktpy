"""
Test api.Object
"""

import api


def wrap(pointer):
    obj = api.Object()
    obj.wrap(pointer)
    return obj


def test_object_null():
    obj = api.Object()
    assert obj.is_null() and obj.pointer() == 0
    assert raises(RuntimeError, obj.classname)
    assert raises(RuntimeError, obj.getattr, "x")
    assert raises(ValueError, obj.wrap, 0)


def test_object_create_and_free():
    obj = api.Object()
    obj.create("coll", "apitest_coll")
    assert obj.classname() == "coll"
    obj.free()
    assert obj.is_null()


def test_object_create_unknown_class():
    obj = api.Object()
    assert raises(RuntimeError, obj.create, "apitest_no_such_class")
    assert obj.is_null()


def test_object_wrap_does_not_own():
    box = make_box("int 5")
    obj = wrap(box.get_object().pointer())
    assert obj.classname() == "int"
    obj.free()      # not owned: does nothing
    assert obj.classname() == "int"


def test_object_attr_list():
    """An attribute with several values is a list"""
    box = make_box("int 5")
    obj = wrap(box.pointer())
    obj.setattr("patching_rect", [40.0, 50.0, 60.0, 22.0])
    assert obj.getattr("patching_rect")[:2] == [40.0, 50.0]


def test_object_attr_single():
    box = make_box("int 5")
    obj = wrap(box.pointer())
    obj.setattr("varname", "apitest_int")
    assert obj.getattr("varname") == "apitest_int"
    obj.setattr("hidden", True)
    assert obj.getattr("hidden") == 1


def test_object_attr_errors():
    obj = wrap(make_box("int 5").pointer())
    assert raises(RuntimeError, obj.getattr, "apitest_no_such_attr")
    assert raises(TypeError, obj.setattr, "varname", None)


def test_object_attrnames():
    names = wrap(make_box("int 5").pointer()).attrnames()
    assert "patching_rect" in names and "varname" in names


def test_object_method():
    """method() sends a message with arguments"""
    box = make_box("table apitest_method @size 4")
    obj = wrap(box.get_object().pointer())
    obj.method("list", 2, 9)
    t = api.Table()
    assert t.bind("apitest_method")
    assert t[2] == 9


def test_object_method_errors():
    obj = wrap(make_box("int 5").get_object().pointer())
    assert raises(RuntimeError, obj.method, "apitest_no_such_method")
    assert raises(TypeError, obj.method, "set", None)
