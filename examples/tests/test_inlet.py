"""
Test api.Inlet and the inlet functions
"""

import api


INLET_LOG = []      # the inlet of each message to a target() box


def target():
    """A [pktpy], its pointer, and a function giving what reaches one of its inlets"""
    box = make_box("pktpy @namespace apitest")
    ptr = box.get_object().pointer()
    src = make_box("prepend exec")

    def sent(inlet):
        INLET_LOG.clear()
        PATCHER.connect(src, 0, box, inlet)
        api.send_anything(src.get_object().pointer(), f"INLET_LOG.append(api.proxy_getinlet({ptr}))")
        PATCHER.disconnect(src, 0, box, inlet)
        return list(INLET_LOG)
    return box, ptr, sent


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
    assert raises(TypeError, api.proxy_new, ME.get_pointer(), "x")
    assert raises(TypeError, api.inlet_new, ME.get_pointer(), 1)
    assert raises(ValueError, api.proxy_new, 0)


def test_inlet_query():
    ptr = make_box("int 5").get_object().pointer()
    assert api.inlet_count(ptr) >= 1
    assert not api.inlet_nth(ptr, 0).is_null()
    assert api.inlet_nth(ptr, 99) is None
    assert api.proxy_getinlet(ME.get_pointer()) == 0


def test_inlet_proxy():
    """New inlets connect, and a message knows which one it came through"""
    box, ptr, sent = target()
    assert raises(IndexError, sent, 1)
    a = api.proxy_new(ptr)
    b = api.proxy_new(ptr)
    assert (a.get_num(), b.get_num()) == (1, 2) and a.is_proxy()
    assert api.inlet_count(ptr) == 3
    assert [sent(i) for i in range(3)] == [[0], [1], [2]]
    b.delete()
    assert b.is_null() and api.inlet_count(ptr) == 2
    assert raises(IndexError, sent, 2)
    assert sent(1) == [1]


def test_inlet_keeps_cords():
    box, ptr, sent = target()
    a = api.proxy_new(ptr)
    b = api.proxy_new(ptr)
    src = make_box("int")
    PATCHER.connect(src, 0, box, 1)
    PATCHER.connect(src, 0, box, 2)
    api.proxy_new(ptr)
    assert PATCHER.disconnect(src, 0, box, 1) is True
    a.delete()                                  # inlet 2 is now inlet 1
    assert PATCHER.disconnect(src, 0, box, 1) is True


def test_inlet_new_filters():
    """An inlet for one message drops the others"""
    box, ptr, sent = target()
    api.inlet_new(ptr)
    api.inlet_new(ptr, "exec")
    api.inlet_new(ptr, "other")
    assert [len(sent(i)) for i in range(1, 4)] == [1, 1, 0]


def test_inlet_after_owner_deleted():
    box, ptr, sent = target()
    a = api.proxy_new(ptr)
    b = api.inlet_new(ptr)
    PATCHER.deleteobj(box)
    assert raises(RuntimeError, a.delete) and raises(RuntimeError, b.delete)
