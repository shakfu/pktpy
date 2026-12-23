"""
Test api.Dictionary
"""

import api
import gc


def test_dictionary_creation():
    """Test Dictionary creation"""
    d = api.Dictionary()
    assert len(d) == 0


def test_dictionary_basic_set_get():
    """Test storing and retrieving basic types"""
    d = api.Dictionary()

    d["int_val"] = 42
    d["float_val"] = 3.14
    d["string_val"] = "hello world"

    assert len(d) == 3
    assert d["int_val"] == 42
    assert abs(d["float_val"] - 3.14) < 0.01
    assert d["string_val"] == "hello world"


def test_dictionary_getlong():
    """Test getlong method"""
    d = api.Dictionary()
    d["num"] = 100

    assert d.getlong("num") == 100
    assert d.getlong("missing", 999) == 999


def test_dictionary_getfloat():
    """Test getfloat method"""
    d = api.Dictionary()
    d["pi"] = 3.14159

    assert abs(d.getfloat("pi") - 3.14159) < 0.0001
    assert abs(d.getfloat("missing", 1.23) - 1.23) < 0.01


def test_dictionary_getstring():
    """Test getstring method"""
    d = api.Dictionary()
    d["name"] = "test"

    assert d.getstring("name") == "test"
    assert d.getstring("missing", "default") == "default"


def test_dictionary_lists():
    """Test storing lists"""
    d = api.Dictionary()
    d["numbers"] = [1, 2, 3, 4, 5]
    d["mixed"] = [10, 3.14, "text"]

    assert len(d) == 2


def test_dictionary_keys():
    """Test key operations"""
    d = api.Dictionary()
    d["a"] = 1
    d["b"] = 2
    d["c"] = 3

    keys = d.keys()
    assert len(keys) == 3
    assert "a" in keys
    assert "b" in keys
    assert "c" in keys


def test_dictionary_has_key():
    """Test has_key method"""
    d = api.Dictionary()
    d["a"] = 1

    assert d.has_key("a")
    assert not d.has_key("z")


def test_dictionary_in_operator():
    """Test 'in' operator"""
    d = api.Dictionary()
    d["b"] = 2

    assert "b" in d
    assert "x" not in d


def test_dictionary_get():
    """Test get method with defaults"""
    d = api.Dictionary()
    d["exists"] = 100

    assert d.get("exists") == 100
    assert d.get("missing") is None
    assert d.get("missing", 42) == 42
    assert d.get("missing", "default") == "default"


def test_dictionary_update():
    """Test updating existing values"""
    d = api.Dictionary()
    d["value"] = 10

    assert d["value"] == 10

    d["value"] = 20
    assert d["value"] == 20

    d["value"] = "now a string"
    assert d["value"] == "now a string"


def test_dictionary_delete():
    """Test deleting entries"""
    d = api.Dictionary()
    d["a"] = 1
    d["b"] = 2
    d["c"] = 3

    assert len(d) == 3

    d.delete("b")
    assert len(d) == 2
    assert "a" in d
    assert "b" not in d
    assert "c" in d


def test_dictionary_clear():
    """Test clearing dictionary"""
    d = api.Dictionary()
    d["a"] = 1
    d["b"] = 2
    d["c"] = 3

    assert len(d) == 3

    d.clear()
    assert len(d) == 0


def test_dictionary_nested():
    """Test nested dictionaries"""
    d = api.Dictionary()
    sub = api.Dictionary()

    sub["x"] = 10
    sub["y"] = 20

    d["point"] = sub
    d["name"] = "test"

    assert len(d) == 2

    point = d["point"]
    assert isinstance(point, api.Dictionary)
    assert point["x"] == 10
    assert point["y"] == 20


def test_dictionary_with_atoms():
    """Test using Atom objects"""
    d = api.Dictionary()

    a1 = api.Atom(42)
    a2 = api.Atom(3.14)
    a3 = api.Atom("symbol")

    d["atom_int"] = a1
    d["atom_float"] = a2
    d["atom_sym"] = a3

    assert d["atom_int"] == 42
    assert abs(d["atom_float"] - 3.14) < 0.01
    assert d["atom_sym"] == "symbol"


def test_dictionary_with_atomarray():
    """Test using AtomArray objects"""
    d = api.Dictionary()

    arr = api.AtomArray([1, 2, 3, 4, 5])
    arr_copy = arr.duplicate()
    d["array"] = arr_copy

    assert len(d) == 1


def test_dictionary_atomarray_edits_entry():
    """A list comes back as an AtomArray that is the entry itself"""
    d = api.Dictionary()
    d["list"] = [1, 2]
    d["list"].append(3)
    assert d["list"].to_list() == [1, 2, 3]


def test_dictionary_nested():
    d = api.Dictionary()
    d["sub"] = api.Dictionary()
    d["sub"]["x"] = 1
    d["sub"]["deep"] = api.Dictionary()
    d["sub"]["deep"]["y"] = 2.5
    assert d["sub"]["x"] == 1
    assert d["sub"]["deep"]["y"] == 2.5


def test_dictionary_child_outlives_parent_name():
    """A child keeps its parent alive"""
    d = api.Dictionary()
    d["sub"] = api.Dictionary()
    d["sub"]["x"] = 1
    sub = d["sub"]
    d = None
    gc.collect()
    assert sub["x"] == 1


def test_dictionary_stale_children():
    """A child raises once its entry is replaced, deleted or cleared"""
    for remove in (lambda d: d.clear(),
                   lambda d: (d.delete("sub"), d.delete("arr")),
                   lambda d: (d.__setitem__("sub", 1), d.__setitem__("arr", 1))):
        d = api.Dictionary()
        d["sub"] = api.Dictionary()
        d["arr"] = [1, 2]
        sub, arr = d["sub"], d["arr"]
        remove(d)
        assert raises(RuntimeError, sub.keys)
        assert raises(RuntimeError, arr.to_list)


def test_dictionary_no_cycle():
    d = api.Dictionary()
    assert raises(ValueError, d.__setitem__, "self", d)
    d["sub"] = api.Dictionary()
    assert raises(ValueError, d["sub"].__setitem__, "up", d)


def test_dictionary_missing_key():
    d = api.Dictionary()
    assert raises(KeyError, d.__getitem__, "missing")
    assert raises(KeyError, d.getlong, "missing")


def test_dictionary_file_roundtrip():
    folder = temp_file("apitest_tmp.json")
    d = api.Dictionary()
    d["n"] = 42
    d["name"] = "test"
    d["list"] = [1, 2, 3]
    d["sub"] = api.Dictionary()
    d["sub"]["x"] = 1.5
    d.write("apitest_tmp.json", folder)
    back = api.Dictionary()
    back.read("apitest_tmp.json", folder)
    assert sorted(back.keys()) == ["list", "n", "name", "sub"]
    assert back["n"] == 42 and back["name"] == "test"
    assert back["list"].to_list() == [1, 2, 3]
    assert back["sub"]["x"] == 1.5


def test_dictionary_read_missing_file():
    """A failed read raises and keeps the contents"""
    d = api.Dictionary()
    d["n"] = 1
    assert raises(RuntimeError, d.read, "apitest_no_such_file.json", 0)
    assert d["n"] == 1


NESTED = {"i": 1, "f": 0.5, "s": "a b", "z": None, "one": [1], "none": [],
          "list": [1, "x", None, [2, []], {"k": [3]}], "d": {"d": {"d": {}}}}


def test_dictionary_convert():
    d = api.Dictionary()
    d["v"] = NESTED
    assert d.to_dict() == {"v": NESTED}
    assert d["v"]["list"].to_list() == NESTED["list"]
    assert d["v"]["z"] is None
    assert raises(TypeError, d.__setitem__, "v", {"bad": api})
    assert d["v"].to_dict() == NESTED


def test_dictionary_nested_copies_are_independent():
    """Each copy frees its own children"""
    d = api.Dictionary()
    d["v"] = NESTED
    copy = d["v"]["list"].duplicate()
    e = api.Dictionary()
    e["list"] = d["v"]["list"]
    e.update({"sub": d})
    d.clear()
    d = None
    gc.collect()
    assert copy.to_list() == NESTED["list"]
    assert e.to_dict() == {"list": NESTED["list"], "sub": {"v": NESTED}}
    copy = None
    gc.collect()
    assert e["list"].to_list() == NESTED["list"]


def test_dictionary_update_replaces():
    """As dict.update: a nested dictionary is replaced, not merged"""
    d = api.Dictionary()
    d.update({"a": 1, "b": {"x": 1}})
    d.update({"b": {"y": 2}, "c": [1]})
    assert d.to_dict() == {"a": 1, "b": {"y": 2}, "c": [1]}
    assert raises(TypeError, d.update, {"a": 2, "z": api})
    assert d["a"] == 1


def test_dictionary_cycle():
    loop = []
    loop.append(loop)
    assert raises(ValueError, api.Dictionary().update, {"loop": loop})
    loop.clear()


def test_dictionary_named_with_dict_object():
    """Reads and writes go to the same data as [dict]"""
    box = make_box("dict apitest_dict1")
    ptr = box.get_object().pointer()
    d = api.Dictionary("apitest_dict1")
    assert d.name == "apitest_dict1"
    api.send_anything(ptr, "set", "from_max", 1, 2)
    assert d["from_max"].to_list() == [1, 2]
    d.update({"from_py": {"x": [1, {"y": "z"}]}})
    api.send_anything(ptr, "replace", "from_py::w", 5)
    assert d.to_dict()["from_py"] == {"x": [1, {"y": "z"}], "w": 5}
    api.send_anything(ptr, "clear")
    assert len(d) == 0
    api.send_anything(ptr, "parse", '{"n": null, "a": [[1], {"b": 2}]}')
    assert d.to_dict() == {"n": None, "a": [[1], {"b": 2}]}


def test_dictionary_named_outlives_dict_object():
    PATCHER.deleteobj(PATCHER.newobject("dict apitest_dict2"))
    d = api.Dictionary("apitest_dict2")
    d["x"] = 1
    box = make_box("dict apitest_dict2")
    api.send_anything(box.get_object().pointer(), "set", "y", 2)
    assert d.to_dict() == {"x": 1, "y": 2}
    PATCHER.deleteobj(box)
    assert d.to_dict() == {"x": 1, "y": 2}


def test_dictionary_named_released():
    """The last holder frees it"""
    d = api.Dictionary("apitest_dict3")
    d["x"] = 1
    d = None
    gc.collect()
    assert len(api.Dictionary("apitest_dict3")) == 0


def test_dictionary_named_read():
    """read() changes the contents for every holder"""
    folder = temp_file("apitest_tmp.json")
    d = api.Dictionary()
    d.update(NESTED)
    d.write("apitest_tmp.json", folder)
    a = api.Dictionary("apitest_dict4")
    b = api.Dictionary("apitest_dict4")
    a["old"] = 1
    a.read("apitest_tmp.json", folder)
    assert b.to_dict() == NESTED
