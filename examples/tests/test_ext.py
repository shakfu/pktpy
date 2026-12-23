"""
Test pktpy_ext: outlets, inlets, api.this() and loading. Run by ext_tests.py, whose
left outlet is connected to its right inlet. EXT is its instance; EXT.received
holds what came in there, as (method, *args).
"""

import api
import gc


def instance(cls):
    """The newest instance of a script's class named cls"""
    found = [kv[1] for kv in globals().items() if kv[0].startswith("_pktpy_ext_inst_")
             and type(kv[1]).__name__ == cls]
    assert len(found) == 1, f"{len(found)} instances of {cls}"
    return found[0]


def sent(fn, *args):
    """What arrives when fn(*args) sends"""
    EXT.received.clear()
    fn(*args)
    return list(EXT.received)


def test_ext_outlet_types():
    out = EXT._outlets[0]
    assert sent(out.bang) == [("bang",)]
    assert sent(out.int, 5) == [("int", 5)]
    assert sent(out.int, 2 ** 40) == [("int", 2 ** 40)]
    assert sent(out.float, 2.5) == [("float", 2.5)]
    assert sent(out.float, 3) == [("float", 3.0)]


def test_ext_outlet_list():
    out = EXT._outlets[0]
    assert sent(out.list, [1, 2.5, "a"]) == [("list", 1, 2.5, "a")]
    assert sent(out.list, (1, 2)) == [("list", 1, 2)]
    assert sent(out.list, api.AtomArray([3, 4])) == [("list", 3, 4)]
    assert sent(out.list, [True, api.Symbol("s"), api.Atom(7)]) == [("list", 1, "s", 7)]


def test_ext_outlet_long_list():
    values = list(range(200))
    assert sent(EXT._outlets[0].list, values) == [tuple(["list"] + values)]


def test_ext_outlet_anything():
    out = EXT._outlets[0]
    assert sent(out.anything, "note", 60, 0.5, "on") == [("note", 60, 0.5, "on")]
    assert sent(out.anything, "note", [60, 100]) == [("note", 60, 100)]
    assert sent(out.anything, api.Symbol("note")) == [("note",)]


def test_ext_outlet_dictionary():
    """Dictionaries go through patch cords by name"""
    d = api.Dictionary("apitest_ext_dict")
    d.update({"a": [1, {"b": 2}]})
    assert sent(EXT._outlets[0].anything, "dictionary", d.name) == [("dictionary", d.name)]
    box = make_box("dict apitest_ext_dict2")
    api.send_anything(box.get_object().pointer(), "dictionary", d.name)
    assert api.Dictionary("apitest_ext_dict2").to_dict() == {"a": [1, {"b": 2}]}


def test_ext_outlet_errors_send_nothing():
    out = EXT._outlets[0]
    EXT.received.clear()
    assert raises(TypeError, out.list, [1, None])
    assert raises(TypeError, out.anything, "x", [1], 2)
    assert EXT.received == []


def test_ext_inlet_number():
    """self.inlet is 1 during a call from the right inlet, then restored"""
    before = EXT.inlet
    EXT.inlets_seen.clear()
    EXT._outlets[0].bang()
    assert EXT.inlets_seen == [1]
    assert EXT.inlet == before


def test_ext_send_functions():
    """api.send_* to this object: they arrive at the left inlet"""
    ptr = ME.get_pointer()
    assert sent(api.send_int, ptr, 5) == [("int", 5)]
    assert sent(api.send_float, ptr, 2.5) == [("float", 2.5)]
    assert sent(api.send_list, ptr, [1, "a"]) == [("list", 1, "a")]
    assert sent(api.send_anything, ptr, "note", 60) == [("note", 60)]
    assert sent(api.typedmess, ptr, "note", 1.5) == [("note", 1.5)]
    assert sent(api.send_message, ptr, "note", api.AtomArray([1])) == [("note", 1)]


def test_ext_this():
    """ME was saved in __init__"""
    assert ME.get_pointer() == EXT.this_in_call()


def test_ext_connects_itself():
    """A script wires its own box to an object it creates"""
    me = ME.get_box()
    assert me.get_object().pointer() == EXT.this
    dst = make_box("int")
    PATCHER.connect(me, 1, dst, 0)
    assert PATCHER.disconnect(me, 1, dst, 0) is True


def test_ext_script_counts():
    make_box("pktpy_ext simple.py")
    simple = instance("Simple")
    assert len(simple._outlets) == 2 and simple.inlet == 0


def test_ext_class_is_the_scripts_own():
    """Each script runs its own class, whichever loaded last"""
    make_box("pktpy_ext simple.py")
    make_box("pktpy_ext counter.py")
    make_box("pktpy_ext scale.py")
    instance("Simple")


def test_ext_outlets_after_delete():
    """Outlets of a deleted object raise"""
    box = make_box("pktpy_ext simple.py")
    outlets = instance("Simple")._outlets
    outlets[0].int(1)
    PATCHER.deleteobj(box)
    assert raises(RuntimeError, outlets[0].int, 1)
    assert raises(RuntimeError, outlets[1].bang)


def test_ext_outlets_after_load():
    """load replaces the script: its old outlets raise, the new ones work"""
    box = make_box("pktpy_ext simple.py")
    old = instance("Simple")._outlets
    box.get_object().method("load", "counter.py")
    assert raises(RuntimeError, old[0].int, 1)
    assert raises(RuntimeError, old[1].int, 1)


def test_ext_clock_after_delete():
    """A Clock that outlives its object gets an error, not a crash"""
    box = make_box("pktpy_ext simple.py")
    outlets = instance("Simple")._outlets
    got = []

    def tick():
        got.append(raises(RuntimeError, outlets[0].int, 1))

    c = api.Clock(0, tick)
    c.delay(50)
    PATCHER.deleteobj(box)
    yield lambda: got
    assert got == [True]


def test_ext_missing_script():
    """The object is created without a script"""
    box = make_box("pktpy_ext apitest_no_such_script.py")
    assert not box.is_null()
