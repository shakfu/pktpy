"""
Test [pktpy @call]: numbers go to a Python function. Uses client() and send() as
test_code_message.py does.
"""

import api


GOT = []
CALLS = []


def record(*numbers):
    CALLS.append(list(numbers))


def total(*numbers):
    return sum(numbers)


def client(args):
    """A [pktpy] whose left outlet and bangs are recorded in GOT"""
    box = make_box("pktpy @namespace apitest " + args)
    recorder = make_box("pktpy @namespace apitest")
    text = make_box("tosymbol")
    value = make_box("sprintf symout GOT.append('%s')")
    PATCHER.connect(box, 0, text, 0)
    PATCHER.connect(text, 0, value, 0)
    PATCHER.connect(value, 0, recorder, 0)
    for outlet, name in ((1, "error"), (2, "ok")):
        note = make_box(f"loadmess GOT.append('{name}')")
        PATCHER.connect(box, outlet, note, 0)
        PATCHER.connect(note, 0, recorder, 0)
    return box.get_object().pointer()


def send(fn, ptr, *args):
    GOT.clear()
    CALLS.clear()
    fn(ptr, *args)
    return list(GOT)


def test_call_types():
    """One argument per number; ints stay ints"""
    ptr = client("@call record")
    assert send(api.send_int, ptr, 60) == ["ok"], str(GOT)
    assert CALLS == [[60]] and type(CALLS[0][0]) is int, str(CALLS)
    assert send(api.send_float, ptr, 0.5) == ["ok"], str(GOT)
    assert CALLS == [[0.5]], str(CALLS)
    assert send(api.send_list, ptr, [60, 0.5, -3]) == ["ok"], str(GOT)
    assert CALLS == [[60, 0.5, -3]], str(CALLS)
    assert type(CALLS[0][0]) is int and type(CALLS[0][1]) is float


def test_call_output():
    ptr = client("@call total")
    assert send(api.send_int, ptr, 5) == ["5", "ok"], str(GOT)
    assert send(api.send_list, ptr, [60, -3]) == ["57", "ok"], str(GOT)
    assert send(api.send_list, ptr, [1] * 1024) == ["1024", "ok"], str(GOT)


def test_call_leaves_code_alone():
    """A message with a symbol in it is still code"""
    ptr = client("@call record")
    assert send(api.send_list, ptr, [2, "+", 3]) == ["5", "ok"], str(GOT)
    assert send(api.send_anything, ptr, "eval", 42) == ["42", "ok"], str(GOT)
    assert CALLS == []


def test_call_errors():
    ptr = client("@call call_missing")
    assert send(api.send_int, ptr, 1) == ["error"], str(GOT)
    api.send_anything(ptr, "call", "test_call_errors")      # takes no arguments
    assert send(api.send_int, ptr, 1) == ["error"], str(GOT)
    api.send_anything(ptr, "call", "total")
    assert send(api.send_list, ptr, [1] * 1025) == ["error"], str(GOT)
    assert send(api.send_int, ptr, 1) == ["1", "ok"], str(GOT)


def test_call_redefined():
    """The name is looked up at each call, so it can be defined later"""
    ptr = client("@call call_later")
    globals()["call_later"] = lambda n: n + 1
    assert send(api.send_int, ptr, 1) == ["2", "ok"], str(GOT)
    globals()["call_later"] = lambda n: n + 2
    assert send(api.send_int, ptr, 1) == ["3", "ok"], str(GOT)


def test_call_off():
    """Without @call a number is ignored"""
    ptr = client("@call total")
    api.send_anything(ptr, "call", "")
    assert send(api.send_int, ptr, 5) == [], str(GOT)
    assert send(api.send_float, ptr, 5.5) == [], str(GOT)
    assert send(api.send_list, ptr, [60, 64]) == ["error"], str(GOT)


def test_call_through_cords():
    """Numbers from Max objects, and api.this() in the function"""
    globals()["call_this"] = lambda *n: CALLS.append((api.this().get_pointer(), n))
    box, pack = make_box("pktpy @namespace apitest @call call_this"), make_box("pack 0 0.")
    PATCHER.connect(pack, 0, box, 0)
    CALLS.clear()
    api.send_list(pack.get_object().pointer(), [60, 0.5])
    assert CALLS == [(box.get_object().pointer(), (60, 0.5))], str(CALLS)


def test_call_example():
    """examples/pktpy/note_functions.py"""
    exec(read_source("note_functions.py"), globals())
    ptr = client("@call snap")
    assert send(api.send_int, ptr, 61) == ["60", "ok"], str(GOT)
    assert send(api.send_int, ptr, 64) == ["64", "ok"], str(GOT)
    api.send_anything(ptr, "call", "soften")
    assert send(api.send_list, ptr, [60, 127]) == ["60 127", "ok"], str(GOT)
    assert send(api.send_list, ptr, [60, 64]) == ["60 32", "ok"], str(GOT)
    api.send_anything(ptr, "call", "average")
    assert send(api.send_list, ptr, [1, 2, 6])[1] == "ok" and float(GOT[0]) == 3, str(GOT)
