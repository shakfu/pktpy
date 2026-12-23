"""
Test api.Patcher, api.Box and api.Patchline on this patch
"""

import api


def lines():
    """All patch cords, as Patchline objects"""
    result = []
    ptr = PATCHER.get_firstline()
    line = None
    if ptr is not None:
        line = api.Patchline()
        line.wrap(ptr)
    while line is not None:
        result.append(line)
        line = line.get_nextline()
    return result


def test_patcher_null():
    p = api.Patcher()
    assert p.is_null()
    assert raises(RuntimeError, p.count)
    assert raises(ValueError, p.wrap, 0)


def test_patcher_new_and_delete_object():
    before = PATCHER.count()
    box = make_box("int 5")
    assert PATCHER.count() == before + 1
    PATCHER.deleteobj(box)
    assert PATCHER.count() == before
    assert box.is_null()


def test_patcher_get_boxes():
    boxes = PATCHER.get_boxes()
    assert len(boxes) == PATCHER.count() > 0
    assert boxes[0] == PATCHER.get_firstobject().pointer()
    assert boxes[-1] == PATCHER.get_lastobject().pointer()


def test_patcher_get_boxes_does_not_own():
    """Collecting the list leaves the patch alone"""
    before = PATCHER.count()
    PATCHER.get_boxes()
    PATCHER.get_lines()
    import gc
    gc.collect()
    assert PATCHER.count() == before
    assert PATCHER.get_firstobject().classname() != ""


def test_patcher_title():
    title = PATCHER.get_title()
    PATCHER.set_title("apitest title")
    assert PATCHER.get_title() == "apitest title"
    PATCHER.set_title(title)


def test_patcher_rect():
    x, y, w, h = PATCHER.get_rect()
    assert w > 0 and h > 0
    PATCHER.set_rect(x, y, w + 10, h)
    yield 100
    assert PATCHER.get_rect()[2] == w + 10
    PATCHER.set_rect(x, y, w, h)


def test_patcher_hierarchy():
    assert PATCHER.get_parentpatcher() is None
    assert PATCHER.get_toppatcher().pointer() == PATCHER.pointer()


def test_patcher_names():
    assert PATCHER.get_filename().endswith(".maxpat")
    assert isinstance(PATCHER.get_name(), str)
    assert isinstance(PATCHER.get_filepath(), str)


def test_patcher_set_dirty():
    PATCHER.set_dirty(1)
    PATCHER.set_dirty(0)


def test_box_null():
    box = api.Box()
    assert box.is_null()
    assert raises(RuntimeError, box.classname)
    assert raises(ValueError, box.wrap, 0)
    assert raises(TypeError, PATCHER.deleteobj, 1)


def test_box_object():
    box = make_box("int 5")
    assert box.classname() == "int"
    assert box.get_object().classname() == "int"


def test_box_rect():
    box = make_box("int 5")
    box.set_rect(300, 40, 80.0, 22)
    rect = box.get_rect()
    assert rect[:3] == [300.0, 40.0, 80.0]


def test_patchline_walk():
    found = lines()
    assert len(found) == len(PATCHER.get_lines()) > 0
    for line in found:
        assert not line.get_box1().is_null()
        assert not line.get_box2().is_null()
        assert line.get_outletnum() >= 0 and line.get_inletnum() >= 0


def test_patchline_points():
    line = lines()[0]
    assert len(line.get_startpoint()) == 2
    assert len(line.get_endpoint()) == 2


def test_patchline_hidden():
    line = lines()[0]
    line.set_hidden(True)
    assert line.get_hidden() is True
    line.set_hidden(False)
    assert line.get_hidden() is False


def test_box_varname():
    a = make_box("int 5")
    b = make_box("int 6")
    assert a.varname == ""
    a.varname = "apitest_a"
    assert a.varname == "apitest_a"
    b.varname = "apitest_a"        # Max makes it unique
    assert b.varname not in ("", "apitest_a")
    assert PATCHER.find("apitest_a").pointer() == a.pointer()
    assert PATCHER.find(b.varname).pointer() == b.pointer()
    a.varname = ""
    assert PATCHER.find("apitest_a") is None
    assert raises(ValueError, PATCHER.find, "")


def test_patcher_connect_carries_messages():
    src = make_box("int")
    dst = make_box("pack 0 0")
    result = make_box("int")
    before = len(lines())
    PATCHER.connect(src, 0, dst, 1)
    PATCHER.connect(src, 0, result, 0)
    PATCHER.connect(src, 0, result, 0)        # no second cord
    assert len(lines()) == before + 2
    cord = [l for l in lines() if l.get_box2().pointer() == dst.pointer()]
    assert len(cord) == 1
    assert cord[0].get_box1().pointer() == src.pointer()
    assert (cord[0].get_outletnum(), cord[0].get_inletnum()) == (0, 1)
    assert PATCHER.disconnect(src, 0, dst, 1) is True
    assert PATCHER.disconnect(src, 0, dst, 1) is False
    assert len(lines()) == before + 1
    PATCHER.deleteobj(result)
    assert len(lines()) == before


def test_patcher_connect_sends():
    """A value goes through a new cord, and stops after disconnect"""
    src = make_box("int")
    dst = make_box("table apitest_cord")
    api.send_anything(dst.get_object().pointer(), "size", 8)
    PATCHER.connect(src, 0, dst, 1)
    ptr = src.get_object().pointer()
    table = api.Table()
    table.bind("apitest_cord")
    api.send_int(ptr, 7)          # right inlet: value to store
    api.send_int(dst.get_object().pointer(), 2)
    assert table.get(2) == 7
    PATCHER.disconnect(src, 0, dst, 1)
    api.send_int(ptr, 9)
    api.send_int(dst.get_object().pointer(), 3)
    assert table.get(3) == 0


def test_patcher_connect_errors():
    a = make_box("int")
    b = make_box("int")
    before = len(lines())
    for outlet, inlet in ((1, 0), (-1, 0), (0, 2), (0, -1)):
        assert raises(IndexError, PATCHER.connect, a, outlet, b, inlet)
        assert raises(IndexError, PATCHER.disconnect, a, outlet, b, inlet)
    assert raises(TypeError, PATCHER.connect, 1, 0, b, 0)
    assert raises(TypeError, PATCHER.connect, a, "0", b, 0)
    assert raises(ValueError, PATCHER.connect, api.Box(), 0, b, 0)
    stale = api.Box()
    stale.wrap(b.pointer())
    PATCHER.deleteobj(b)
    assert raises(ValueError, PATCHER.connect, a, 0, stale, 0)
    assert len(lines()) == before


def test_patcher_connect_other_patcher():
    sub = make_box("p apitest_sub")
    inner = api.Patcher()
    inner.wrap(sub.get_object().pointer())
    a = make_box("int")
    b = inner.newobject("int")
    c = inner.newobject("int")
    before = len(lines())
    assert raises(ValueError, PATCHER.connect, a, 0, b, 0)
    assert len(lines()) == before
    inner.connect(b, 0, c, 0)
    assert len(inner.get_lines()) == 1


def test_this_box():
    """ME is the object running the tests: connect it and take the cord away"""
    box = ME.get_box()
    assert box.get_object().pointer() == ME.get_pointer()
    dst = make_box("int")
    PATCHER.connect(box, 0, dst, 0)
    assert PATCHER.disconnect(box, 0, dst, 0) is True
