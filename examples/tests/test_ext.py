"""
Test pktpy_ext: outlets, inlets, api.this() and loading. Run by ext_tests.py, whose
left outlet is connected to its right inlet. EXT is its instance; EXT.received
holds what came in there, as (method, *args).
"""

import __main__
import api
import gc


def instance(cls):
    """The newest instance of a script's class named cls"""
    # pktpy_ext keeps the instances in __main__, not in the scripts' namespaces
    found = [kv[1] for kv in __main__.__dict__.items() if kv[0].startswith("_pktpy_ext_inst_")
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


def counts(box):
    """The inlets and outlets that patch cords can reach"""
    other = make_box("t 1 1 1 1 1 1 1 1")
    n = [0, 0]
    for side in (0, 1):
        while True:
            try:
                if side == 0:
                    PATCHER.disconnect(other, 0, box, n[0])
                else:
                    PATCHER.disconnect(box, n[1], other, 0)
            except IndexError:
                break
            n[side] += 1
    return tuple(n)


def test_ext_load_changes_counts():
    """Loading a script with other counts changes the box and keeps its cords"""
    box = make_box("pktpy_ext simple.py")
    ptr = box.get_object().pointer()
    first = counts(box)
    dst = make_box("int")
    PATCHER.connect(box, 0, dst, 0)
    api.send_anything(ptr, "load", "scale.py")
    scale = instance("ScaleValue")
    assert counts(box) == (scale.inlets, scale.outlets) and counts(box) != first
    api.send_anything(ptr, "load", "simple.py")
    assert counts(box) == first
    assert PATCHER.disconnect(box, 0, dst, 0) is True


def test_ext_added_inlets():
    """A proxy sets self.inlet; intin and floatin call the methods in<n> and ft<n>"""
    me = ME.get_box()
    src = make_box("float")
    before = counts(me)[0]
    added = [api.proxy_new(EXT.this), api.intin(EXT.this, 1), api.floatin(EXT.this, 2)]
    EXT.inlets_seen.clear()
    EXT.received.clear()
    for i in range(3):
        PATCHER.connect(src, 0, me, before + i)
        api.send_float(src.get_object().pointer(), 2.0)
        PATCHER.disconnect(src, 0, me, before + i)
    received = list(EXT.received)
    for inlet in added:
        inlet.delete()
    assert counts(me)[0] == before
    assert EXT.inlets_seen[0] == before
    assert received == [("float", 2.0), ("in1", 2), ("ft2", 2.0)], str(received)


def test_ext_preset():
    """[preset] sends back the messages that preset() stored, in order"""
    preset = make_box("preset")
    PATCHER.connect(preset, 0, ME.get_box(), 0)
    ptr = preset.get_object().pointer()
    EXT.to_store = [("note", 7, 1.5, "a b, c; $1", -2 ** 31), ("int", 5),
                    ("list", list(range(29))), ("float", 0.25)]
    api.send_anything(ptr, "store", 1)
    expected = [("note", 7, 1.5, "a b, c; $1", -2 ** 31), ("int", 5),
                tuple(["list"] + list(range(29))), ("float", 0.25)]
    got = sent(api.send_int, ptr, 1)
    assert got == expected, str(got)
    EXT.to_store = [("int", 9)]
    api.send_anything(ptr, "store", 2)
    assert sent(api.send_int, ptr, 2) == [("int", 9)]
    assert sent(api.send_int, ptr, 1) == expected


def test_ext_preset_int_and_set():
    preset = make_box("preset")
    PATCHER.connect(preset, 0, ME.get_box(), 0)
    ptr = preset.get_object().pointer()
    EXT.preset_calls = [api.preset_int, api.preset_set]
    EXT.to_store = []
    api.send_anything(ptr, "store", 1)
    EXT.preset_calls = []
    got = sent(api.send_int, ptr, 1)
    assert got == [("int", 3), ("set", 3)], str(got)


def test_ext_schedule():
    """Events arrive in time order, and not before their time"""
    out = EXT._outlets[0]
    EXT.received.clear()
    now = api.clock_getftime()
    api.schedule(now + 120, out, "note", 60, 0.5, "a")
    api.schedule(now + 60, out, "int", 1)
    api.schedule(now + 60, out, "float", 2)
    api.schedule(now + 60, out, "list", [3, 4])
    api.schedule(now - 1000, out, "bang")
    api.schedule(now + 5000, out, "int", 99)
    assert EXT.received == []
    yield lambda: len(EXT.received) >= 5
    assert api.clock_getftime() - now >= 119
    assert EXT.received == [("bang",), ("int", 1), ("float", 2.0), ("list", 3, 4),
                            ("note", 60, 0.5, "a")], str(EXT.received)
    assert api.unschedule(out) == 1


def test_ext_schedule_outlet_deleted():
    """Loading a script with fewer outlets, or deleting the object, drops events"""
    box = make_box("pktpy_ext simple.py")
    outlets = instance("Simple")._outlets
    now = api.clock_getftime()
    for i in range(20):
        api.schedule(now + 40 + i, outlets[0], "int", i)
        api.schedule(now + 40 + i, outlets[1], "int", i)
    api.send_anything(box.get_object().pointer(), "load", "counter.py")
    PATCHER.deleteobj(box)
    yield 150


def test_ext_sequencer_example():
    box = make_box("pktpy_ext sequencer.py")
    ptr = box.get_object().pointer()
    PATCHER.connect(box, 0, ME.get_box(), 1)
    EXT.received.clear()
    api.send_anything(ptr, "tempo", 600)        # 25 ms steps
    api.send_int(ptr, 1)
    yield lambda: len(EXT.received) >= 9
    api.send_int(ptr, 0)
    assert EXT.received[:9] == [("list", 60, 110, 20.0), ("list", 63, 80, 20.0), ("list", 67, 80, 20.0),
                                ("list", 70, 80, 20.0), ("list", 72, 110, 20.0), ("list", 70, 80, 20.0),
                                ("list", 67, 80, 20.0), ("list", 63, 80, 20.0), ("list", 60, 110, 20.0)]
    yield 50
    count = len(EXT.received)
    yield 200
    assert len(EXT.received) == count           # stopped


def test_ext_added_outlet():
    box = make_box("pktpy_ext simple.py")
    n = counts(box)[1]
    out = api.Outlet(box.get_object().pointer(), "")
    assert counts(box)[1] == n + 1
    PATCHER.connect(box, n, ME.get_box(), 1)
    assert sent(out.int, 5) == [("int", 5)]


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


WATCH_LOG = []      # the version of each watched script that was loaded


def write_script(name, version):
    """Write a script that logs its version when it loads"""
    fh = api.path_createsysfile(name, temp_file(name), "TEXT")
    api.sysfile_write(fh, "import api\n@api.external\nclass Watched:\n    def __init__(self):\n"
                      + f"        WATCH_LOG.append({version})\n")
    api.path_closesysfile(fh)


def in_search_path(name):
    """Max takes a moment to notice a new file"""
    return lambda: api.locatefile_extended(name) is not None


def test_ext_autowatch():
    """A change to the script's file reloads it once; a broken script is not loaded"""
    write_script("apitest_watch.py", "'a'")
    yield in_search_path("apitest_watch.py")
    WATCH_LOG.clear()
    ptr = make_box("pktpy_ext apitest_watch.py @namespace apitest @autowatch 1").get_object().pointer()
    make_box("pktpy_ext apitest_watch.py @ns apitest")     # does not watch
    assert WATCH_LOG == ["a", "a"], str(WATCH_LOG)
    yield 1100                                  # file times can have 1 s resolution
    write_script("apitest_watch.py", "'b'")
    yield lambda: len(WATCH_LOG) > 2
    yield 1100
    assert WATCH_LOG == ["a", "a", "b"], str(WATCH_LOG)
    write_script("apitest_watch.py", "")        # append() raises
    yield 1100
    write_script("apitest_watch.py", "'c'")
    yield lambda: len(WATCH_LOG) > 3
    api.send_anything(ptr, "autowatch", 0)
    yield 1100
    write_script("apitest_watch.py", "'d'")
    yield 1500
    assert WATCH_LOG == ["a", "a", "b", "c"], str(WATCH_LOG)


def test_ext_autowatch_load():
    """load watches the new file; a failed load keeps watching the old one"""
    write_script("apitest_watch.py", "'a'")
    write_script("apitest_watch2.py", "")
    yield in_search_path("apitest_watch.py")
    yield in_search_path("apitest_watch2.py")
    WATCH_LOG.clear()
    ptr = make_box("pktpy_ext apitest_watch.py @namespace apitest @autowatch 1").get_object().pointer()
    api.send_anything(ptr, "load", "apitest_watch2.py")
    api.send_anything(ptr, "load", "apitest_no_such_file.py")
    yield 1100
    write_script("apitest_watch.py", "'b'")
    yield lambda: len(WATCH_LOG) > 1
    write_script("apitest_watch2.py", "'c'")
    api.send_anything(ptr, "load", "apitest_watch2.py")
    yield 1100
    write_script("apitest_watch.py", "'d'")
    write_script("apitest_watch2.py", "'e'")
    yield lambda: len(WATCH_LOG) > 3
    yield 1100
    assert WATCH_LOG == ["a", "b", "c", "e"], str(WATCH_LOG)
