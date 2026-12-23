"""
Test api.Table on [table] objects
"""

import api


def new_table(name, size=8):
    make_box(f"table {name} @size {size}")
    t = api.Table()
    assert t.bind(name)
    return t


def test_table_unbound():
    t = api.Table()
    assert not t.is_bound() and t.size() == 0 and t.name() is None
    assert not t.bind("apitest_no_such_table")
    assert raises(RuntimeError, t.get, 0)


def test_table_bind():
    t = new_table("apitest_t1")
    assert t.is_bound() and t.name() == "apitest_t1"
    assert len(t) == t.size() == 8
    assert t.pointer() != 0


def test_table_get_set():
    t = new_table("apitest_t2")
    t[0] = 5
    t.set(7, 9)
    assert t[0] == 5 and t.get(7) == 9


def test_table_range():
    t = new_table("apitest_t3")
    assert raises(IndexError, t.get, 8)
    assert raises(IndexError, t.set, -1, 0)


def test_table_lists():
    t = new_table("apitest_t4")
    assert t.from_list([1, 2, 3]) == 3
    assert t.to_list()[:3] == [1, 2, 3]
    assert t.from_list(list(range(20))) == 8    # extra values are dropped
    assert t.to_list() == list(range(8))


def test_table_fill():
    t = new_table("apitest_t5")
    t.fill(3)
    assert t.to_list() == [3] * 8


def test_table_copy_from():
    a = new_table("apitest_t6")
    b = new_table("apitest_t7")
    a.from_list(list(range(8)))
    b.fill(0)
    assert b.copy_from(a, 2, 0, 3) == 3
    assert b.to_list() == [2, 3, 4, 0, 0, 0, 0, 0]


def test_table_resized():
    """The storage moves when the table is resized"""
    box = make_box("table apitest_t8 @size 8")
    t = api.Table()
    assert t.bind("apitest_t8")
    box.get_object().method("size", 2000)
    assert len(t) == 2000
    t[1999] = 7
    assert t[1999] == 7


def test_table_deleted():
    box = make_box("table apitest_t9 @size 8")
    t = api.Table()
    assert t.bind("apitest_t9")
    PATCHER.deleteobj(box)
    yield 50
    assert raises(RuntimeError, t.get, 0)
    assert not t.is_bound()
