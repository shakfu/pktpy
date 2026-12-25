"""
Test api.schedule and unschedule in [pktpy]. test_ext.py checks what arrives.
"""

import api


def outlet_of(box):
    """The left outlet of a [pktpy] box"""
    ptr = box.get_object().pointer()
    api.send_anything(ptr, "exec", "SCHEDULE_OUT.wrap(api.this().get_outlet_left())")
    return SCHEDULE_OUT


SCHEDULE_OUT = api.Outlet()


def test_schedule_to_object():
    """Values reach another object at their times"""
    box = make_box("pktpy @namespace apitest")
    dst = make_box("table schedule_test")
    pack = make_box("pack 0 0")
    PATCHER.connect(box, 0, pack, 0)
    PATCHER.connect(pack, 0, dst, 0)
    out = outlet_of(box)
    now = api.clock_getftime()
    for i in range(10):
        api.schedule(now + 20 + i * 5, out, "list", i, i + 100)
    table = api.Table()
    assert table.bind("schedule_test")
    assert table[0] == 0
    yield lambda: table[9] == 109
    assert [table[i] for i in range(10)] == list(range(100, 110))


def test_schedule_unschedule():
    box = make_box("pktpy @namespace apitest")
    out = outlet_of(box)
    now = api.clock_getftime()
    for i in range(3):
        api.schedule(now + 5000, out, "int", i)
    assert api.unschedule(out) == 3 and api.unschedule(out) == 0


def test_schedule_owner_deleted():
    """Deleting the object drops its events: sending them would crash"""
    for n in range(20):
        box = make_box("pktpy @namespace apitest")
        out = outlet_of(box)
        now = api.clock_getftime()
        for i in range(20):
            api.schedule(now + i, out, "int", i)
        PATCHER.deleteobj(box)
    yield 100
    assert api.unschedule(out) == 0
