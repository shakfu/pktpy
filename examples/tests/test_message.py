"""
Test the message functions. The receivers are a table and a second pktpy, which
runs what it receives in the namespace of these tests. test_ext.py checks int, float, list
and anything, with a receiver that records them.
"""

import api

received = []


def new_pktpy():
    return make_box("pktpy @name apitest_receiver @namespace apitest").get_object().pointer()


def in_pktpy():
    obj = api.Object()
    obj.wrap(ME.get_pointer())
    return obj.classname() == "pktpy"


def test_message_send_list():
    ptr = make_box("table apitest_message @size 4").get_object().pointer()
    api.send_list(ptr, [1, 42])
    t = api.Table()
    assert t.bind("apitest_message")
    assert t[1] == 42


def test_message_selector_and_args():
    """Four ways to send exec "..." """
    if not in_pktpy():
        return
    ptr = new_pktpy()
    received.clear()
    api.typedmess(ptr, "exec", "received.append(1)")
    api.send_anything(ptr, "exec", "received.append(2)")
    api.send_message(ptr, "exec", api.AtomArray(["received.append(3)"]))
    assert received == [1, 2, 3]


def test_message_this_is_the_receiver():
    """api.this() is the object whose message is running"""
    if not in_pktpy():
        return
    ptr = new_pktpy()
    received.clear()
    api.typedmess(ptr, "exec", "received.append(api.this().get_pointer())")
    assert received == [ptr]
    assert raises(RuntimeError, api.this)


def test_message_error_in_receiver():
    """An exception in the receiver stays there"""
    if not in_pktpy():
        return
    api.typedmess(new_pktpy(), "exec", "raise ValueError('expected: test_message.py')")


def test_message_argument_types():
    ptr = make_box("int 5").get_object().pointer()
    assert raises(TypeError, api.send_int, ptr, "x")
    assert raises(TypeError, api.send_float, ptr, "x")
    assert raises(TypeError, api.send_symbol, ptr, 1)
    assert raises(TypeError, api.send_list, ptr, [None])
    assert raises(TypeError, api.send_list, ptr, (1, 2))
    assert raises(TypeError, api.send_message, ptr, "set", [1])
    assert raises(TypeError, api.typedmess, ptr, "set", None)
    assert raises(TypeError, api.send_anything, ptr)


def test_send_to_receive():
    """send() reaches every [receive] of that name"""
    assert api.send("apitest_r", 1) is False
    tables = []
    for name in ("apitest_send1", "apitest_send2"):
        rcv = make_box("receive apitest_r")
        table_box = make_box("table " + name)
        PATCHER.connect(rcv, 0, table_box, 0)
        t = api.Table()
        t.bind(name)
        tables.append(t)
    assert api.send("apitest_r", 3, 9) is True          # a list: index, value
    assert [t.get(3) for t in tables] == [9, 9]
    assert api.send(api.Symbol("apitest_r"), "set", 4, 7) is True
    assert [t.get(4) for t in tables] == [7, 7]
    assert api.send("apitest_r", [5, 6]) is True
    assert [t.get(5) for t in tables] == [6, 6]
    assert raises(TypeError, api.send, "apitest_r", None)


def test_send_single_values():
    rcv = make_box("receive apitest_r2")
    add = make_box("+ 1.")
    result = make_box("table apitest_send3")
    trunc = make_box("pack 0 0")
    PATCHER.connect(rcv, 0, add, 0)
    PATCHER.connect(add, 0, trunc, 1)
    PATCHER.connect(trunc, 0, result, 0)
    t = api.Table()
    t.bind("apitest_send3")
    trunc_ptr = trunc.get_object().pointer()
    api.send("apitest_r2", 4)
    api.send_int(trunc_ptr, 1)
    api.send("apitest_r2", 7.5)
    api.send_int(trunc_ptr, 2)
    api.send("apitest_r2")               # bang: repeats the last result
    assert (t.get(1), t.get(2)) == (5, 8)


def test_send_stops_after_delete():
    box = make_box("receive apitest_r3")
    assert api.send("apitest_r3", "x") is True
    PATCHER.deleteobj(box)
    assert api.send("apitest_r3", "x") is False
