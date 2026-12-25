"""
Test @timeout of [pktpy] and [pktpy_ext], and callbacks that inherit it.
"""

import time

import api

FOREVER = "while True: pass"
LOG = []


def wrap(ptr):
    obj = api.Object()
    obj.wrap(ptr)
    return obj


def timed(fn, *args):
    """Milliseconds that fn(*args) takes"""
    start = time.time()
    fn(*args)
    return (time.time() - start) * 1000


def test_timeout_message():
    """The endless loop ends, the error outlet bangs, and the object still works"""
    box = make_box("pktpy @timeout 100")
    recorder = make_box("pktpy @namespace apitest")
    for outlet, name in ((1, "error"), (2, "ok")):
        note = make_box(f"loadmess LOG.append('{name}')")
        PATCHER.connect(box, outlet, note, 0)
        PATCHER.connect(note, 0, recorder, 0)
    ptr = box.get_object().pointer()
    LOG.clear()
    ms = timed(api.send_anything, ptr, "exec", FOREVER)
    assert 90 < ms < 1000, str(ms)
    assert LOG == ["error"], str(LOG)
    api.send_anything(ptr, "exec", "x = 1")
    assert LOG == ["error", "ok"], str(LOG)


def test_timeout_call():
    ptr = make_box("pktpy @timeout 100 @call spin").get_object().pointer()
    api.send_anything(ptr, "exec", "def spin(n):\n    while True: pass")
    ms = timed(api.send_int, ptr, 1)
    assert 90 < ms < 1000, str(ms)


def test_timeout_c_module():
    """Long loops in the C modules stop too"""
    ptr = make_box("pktpy @timeout 100").get_object().pointer()
    api.send_anything(ptr, "exec", "import _sequencer")
    ms = timed(api.send_anything, ptr, "exec", "_sequencer.euclid(1, 10**10)")
    assert 90 < ms < 1000, str(ms)


def test_timeout_attribute():
    ptr = make_box("pktpy").get_object().pointer()
    obj = wrap(ptr)
    assert obj.getattr("timeout") == 0
    api.send_anything(ptr, "timeout", 80)
    assert obj.getattr("timeout") == 80
    ms = timed(api.send_anything, ptr, "exec", FOREVER)
    assert 70 < ms < 1000, str(ms)
    api.send_anything(ptr, "timeout", -5)
    assert obj.getattr("timeout") == 0
    # an assignment is code
    api.send_anything(ptr, "timeout", "=", 7)
    assert obj.getattr("timeout") == 0


def test_timeout_clock():
    """A Clock has the limit of the code that made it, and the next tick runs"""
    ptr = make_box("pktpy @timeout 100 @namespace timeout_clock").get_object().pointer()
    api.send_anything(ptr, "exec", "import api\nn = 0\ndef tick():\n    global n\n    n += 1\n    while True: pass")
    api.send_anything(ptr, "exec", "c = api.Clock(0, tick)\nc.delay(0)")
    recorder = make_box("pktpy @namespace apitest")
    value = make_box("sprintf symout LOG.append(%ld)")
    reader = make_box("pktpy @namespace timeout_clock")
    PATCHER.connect(reader, 0, value, 0)
    PATCHER.connect(value, 0, recorder, 0)
    yield 400
    LOG.clear()
    api.send_anything(reader.get_object().pointer(), "eval", "n")
    assert LOG == [1], str(LOG)


def test_timeout_defer():
    ptr = make_box("pktpy @timeout 100").get_object().pointer()
    api.send_anything(ptr, "exec", "import api\ndef spin():\n    while True: pass")
    api.send_anything(ptr, "exec", "api.defer_low(api.this().get_pointer(), spin)")
    yield 300       # Max hangs here if it is not stopped


def test_timeout_ext():
    folder = temp_file("apitest_spin.py")
    fh = api.path_createsysfile("apitest_spin.py", folder, "TEXT")
    api.sysfile_write(fh, "import api\n@api.external\nclass Spin:\n    def bang(self):\n        while True: pass\n")
    api.path_closesysfile(fh)
    yield lambda: api.locatefile_extended("apitest_spin.py") is not None
    for thread in ("main", "scheduler"):
        ptr = make_box(f"pktpy_ext apitest_spin.py @thread {thread} @timeout 100").get_object().pointer()
        ms = timed(api.send_bang, ptr)
        assert 90 < ms < 1000, thread + str(ms)
        assert wrap(ptr).getattr("timeout") == 100
