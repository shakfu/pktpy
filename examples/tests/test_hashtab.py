"""
Test api.Hashtab
"""

import api


def test_hashtab_empty():
    h = api.Hashtab()
    assert len(h) == 0 and h.getsize() == 0
    assert h.keys() == []
    assert not h.is_null()


def test_hashtab_values():
    h = api.Hashtab()
    h["int"] = 42
    h["zero"] = 0
    h["float"] = 2.5
    h["str"] = "text"
    h["bool"] = True
    assert h["int"] == 42
    assert h["zero"] == 0
    assert h["float"] == 2.5
    assert h["str"] == "text"
    assert h["bool"] == 1


def test_hashtab_replace():
    h = api.Hashtab()
    for value in (1, "a", 2.5, 3):
        h["k"] = value
        assert h["k"] == value
    assert len(h) == 1


def test_hashtab_missing_key():
    h = api.Hashtab()
    assert raises(KeyError, h.__getitem__, "missing")
    assert h.lookup("missing") is None
    assert h.lookup("missing", 7) == 7


def test_hashtab_contains():
    h = api.Hashtab()
    h.store("k", 1)
    assert "k" in h and h.has_key("k")
    assert "x" not in h and not h.has_key("x")


def test_hashtab_keys():
    h = api.Hashtab()
    for k in ("a", "b", "c"):
        h[k] = 1
    assert sorted(h.keys()) == ["a", "b", "c"]


def test_hashtab_delete():
    h = api.Hashtab()
    h["a"] = 1
    h["b"] = "text"
    h.delete("a")
    h.delete("b")
    assert len(h) == 0
    assert raises(RuntimeError, h.delete, "a")


def test_hashtab_clear():
    h = api.Hashtab()
    h["a"] = 1
    h["b"] = 2.5
    h.clear()
    assert len(h) == 0 and "a" not in h


def test_hashtab_wrap():
    h = api.Hashtab()
    h["n"] = 5
    w = api.Hashtab()
    w.wrap(h.pointer())
    assert w["n"] == 5
    assert raises(ValueError, w.wrap, 0)


def test_hashtab_rejects_list():
    h = api.Hashtab()
    assert raises(TypeError, h.__setitem__, "k", [1])


def test_hashtab_convert():
    values = {"i": 1, "z": 0, "f": 0.5, "s": "text"}
    h = api.Hashtab()
    h.update(values)
    assert h.to_dict() == values
    assert raises(TypeError, h.update, {"i": 9, "bad": None})
    assert h["i"] == 1
    box = make_box("int 5")
    h.clear()
    h.update({"obj": box.get_object()})
    assert h.to_dict() == {"obj": box.get_object().pointer()}
    assert h.to_dict(api.Object)["obj"].classname() == "int"


def test_hashtab_wrapped_symbol():
    """Max does not mark symbols, so they come back as pointers"""
    h = api.Hashtab()
    w = api.Hashtab()
    w.wrap(h.pointer())
    w.update({"s": "text"})
    assert w.to_dict() == {"s": api.Symbol("text").pointer()}
    assert w.to_dict(api.Symbol)["s"].name == "text"


def test_hashtab_wrap_own_pointer():
    h = api.Hashtab()
    h.update({"f": 0.5})
    h.wrap(h.pointer())
    assert h.to_dict() == {"f": 0.5}
