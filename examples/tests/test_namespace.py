"""
Test [pktpy] globals: separate for each object, shared with @namespace.
"""

import api


NS_GOT = []


def client(attrs=""):
    """The pointer of a [pktpy] whose values, or "error", are recorded in NS_GOT"""
    box = make_box("pktpy " + attrs)
    recorder = make_box("pktpy @namespace apitest")
    text, value = make_box("tosymbol"), make_box("sprintf symout NS_GOT.append('%s')")
    error = make_box("loadmess NS_GOT.append('error')")
    PATCHER.connect(box, 0, text, 0)
    PATCHER.connect(text, 0, value, 0)
    PATCHER.connect(value, 0, recorder, 0)
    PATCHER.connect(box, 1, error, 0)
    PATCHER.connect(error, 0, recorder, 0)
    return box.get_object().pointer()


def ask(ptr, code):
    NS_GOT.clear()
    api.send_anything(ptr, code)
    return list(NS_GOT)


def test_namespace_separate():
    a, b = client(), client()
    ask(a, "ns_x = 1")
    ask(b, "ns_x = 2")
    assert ask(a, "ns_x") == ["1"] and ask(b, "ns_x") == ["2"]
    assert "ns_x" not in globals()
    assert ask(client(), "ns_x") == ["error"], str(NS_GOT)


def test_namespace_shared():
    a, b, c = client("@namespace ns_a"), client("@namespace ns_a"), client("@namespace ns_b")
    ask(a, "ns_x = 1")
    assert ask(b, "ns_x") == ["1"], str(NS_GOT)
    assert ask(c, "ns_x") == ["error"], str(NS_GOT)


def test_namespace_alias():
    """@ns is @namespace"""
    a, b = client("@ns ns_a"), client("@namespace ns_a")
    ask(a, "ns_x = 1")
    assert ask(b, "ns_x") == ["1"], str(NS_GOT)
    obj = api.Object()
    obj.wrap(a)
    assert obj.getattr("ns") == obj.getattr("namespace") == "ns_a"
    api.send_anything(a, "ns", "ns_b")              # posts an error
    assert obj.getattr("ns") == obj.getattr("namespace") == "ns_a"


def test_namespace_is_fixed():
    a, b = client("@namespace ns_a"), client("@namespace ns_b")
    ask(a, "ns_x = 1")
    api.send_anything(b, "namespace", "ns_a")       # posts an error
    assert ask(b, "ns_x") == ["error"], str(NS_GOT)


def test_namespace_call():
    """@call finds the function in the object's own globals"""
    a, b = client("@call ns_f"), client("@call ns_f")
    ask(a, "ns_f = lambda n: n + 1")
    ask(b, "ns_f = lambda n: n + 2")
    NS_GOT.clear()
    api.send_int(a, 1)
    api.send_int(b, 1)
    assert NS_GOT == ["2", "3"], str(NS_GOT)


def test_namespace_cleared():
    """A new object starts empty, and a deleted object's Clock stops"""
    box = make_box("pktpy")
    ptr = box.get_object().pointer()
    api.send_anything(ptr, "exec", "import api")
    api.send_anything(ptr, "exec", "ns_c = api.Clock(0, lambda: api.send('ns_tick', 1) and ns_c.delay(10))")
    recorder = make_box("pktpy @namespace apitest")
    tick = make_box("loadmess NS_GOT.append('tick')")
    PATCHER.connect(make_box("receive ns_tick"), 0, make_box("t b"), 0)
    PATCHER.connect(_run.boxes[-1], 0, tick, 0)
    PATCHER.connect(tick, 0, recorder, 0)
    NS_GOT.clear()
    api.send_anything(ptr, "exec", "ns_c.delay(0)")
    yield lambda: NS_GOT
    PATCHER.deleteobj(box)
    yield 100
    n = len(NS_GOT)
    yield 100
    assert len(NS_GOT) == n
    assert ask(client(), "ns_c") == ["error"], str(NS_GOT)
