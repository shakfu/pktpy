"""
Test [pktpy_ext @thread scheduler], from a [pktpy] or a main-thread [pktpy_ext]
"""

import api
import time


SCHEDULER_VM = 15
THREAD_GOT = []


def client(attrs):
    """A [pktpy_ext thread_client.py], its pointer, and THREAD_GOT emptied"""
    box = make_box("pktpy_ext thread_client.py " + attrs)
    sink = make_box("prepend exec")
    to_text = make_box("tosymbol")
    fmt = make_box("sprintf symout THREAD_GOT.append('%s')")
    PATCHER.connect(box, 0, to_text, 0)
    PATCHER.connect(to_text, 0, fmt, 0)
    PATCHER.connect(fmt, 0, sink, 0)
    main = make_box("pktpy")
    PATCHER.connect(sink, 0, main, 0)
    THREAD_GOT.clear()
    return box, box.get_object().pointer()


def test_thread_vm():
    for attrs, vm in (("", 0), ("@thread main", 0), ("@thread scheduler", SCHEDULER_VM)):
        box, ptr = client(attrs)
        api.send_anything(ptr, "vm")
        yield lambda: THREAD_GOT
        assert THREAD_GOT == [f"got vm {vm}"], str(THREAD_GOT)


def test_thread_attribute():
    """@thread is fixed when the object is created; a bad value means main"""
    box, ptr = client("@thread scheduler")
    api.send_anything(ptr, "thread", "main")
    api.send_anything(ptr, "vm")
    yield lambda: THREAD_GOT
    assert THREAD_GOT == [f"got vm {SCHEDULER_VM}"]
    box, ptr = client("@thread nonsense")
    api.send_anything(ptr, "vm")
    yield lambda: THREAD_GOT
    assert THREAD_GOT == ["got vm 0"]


def test_thread_globals_are_separate():
    a, pa = client("@thread scheduler")
    b, pb = client("@thread scheduler")
    c, pc = client("")
    api.send_anything(pa, "setname", "sched")
    api.send_anything(pc, "setname", "main")
    api.send_anything(pb, "getname")
    yield lambda: THREAD_GOT
    assert THREAD_GOT == ["got name sched"], str(THREAD_GOT)


def test_thread_callbacks():
    """Clock, Qelem and defer run in the VM that made them"""
    for message, args in (("clock", (5,)), ("qelem", ())):
        box, ptr = client("@thread scheduler")
        api.send_anything(ptr, message, *args)
        yield lambda: THREAD_GOT
        assert THREAD_GOT == [f"got {message} {SCHEDULER_VM}"], str(THREAD_GOT)


def test_thread_worker():
    box, ptr = client("@thread scheduler")
    api.send_anything(ptr, "worker")
    yield lambda: THREAD_GOT
    assert THREAD_GOT == [f"got worker 3 {SCHEDULER_VM}"], str(THREAD_GOT)


def test_thread_patcher_through_defer():
    box, ptr = client("@thread scheduler")
    api.send_anything(ptr, "patcher")
    yield lambda: THREAD_GOT
    words = THREAD_GOT[0].split(" ")
    assert words[1] == "patcher" and int(words[3]) > 5, str(THREAD_GOT)


def test_thread_reload():
    box, ptr = client("@thread scheduler")
    api.send_anything(ptr, "reload")
    api.send_anything(ptr, "load", "thread_client.py")
    api.send_anything(ptr, "vm")
    yield lambda: THREAD_GOT
    assert THREAD_GOT == [f"got vm {SCHEDULER_VM}"], str(THREAD_GOT)


def test_thread_stress():
    """metros drive objects that are created, reloaded and deleted meanwhile"""
    for n in range(25):
        a = make_box("pktpy_ext thread_client.py @thread scheduler")
        b = make_box("pktpy_ext thread_client.py @thread scheduler")
        metro = make_box("metro 1")
        message = make_box("t 20")
        churn = make_box("prepend churn")
        PATCHER.connect(metro, 0, message, 0)
        PATCHER.connect(message, 0, churn, 0)
        PATCHER.connect(churn, 0, a, 0)
        PATCHER.connect(a, 0, b, 0)
        api.send_int(metro.get_object().pointer(), 1)
        yield 10
        api.send_anything(a.get_object().pointer(), "reload")
        t = time.time()
        while time.time() - t < 0.01:
            pass
        yield 5
        PATCHER.deleteobj(b if n % 2 else a)
        yield 5
        api.send_int(metro.get_object().pointer(), 0)
