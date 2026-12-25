"""
Test examples/pktpy/api_demo.py, which patchers/pktpy/api.maxpat uses.
"""

import api


SENT = []


def demo():
    """A [pktpy] that has run the script"""
    ptr = make_box("pktpy @namespace apitest").get_object().pointer()
    api.send_anything(ptr, "execfile", "api_demo.py")
    return ptr


def receiver(name):
    """Record in SENT what [receive name] gets"""
    recorder, text = make_box("pktpy @namespace apitest"), make_box("sprintf symout SENT.append(%ld)")
    PATCHER.connect(make_box("receive " + name), 0, text, 0)
    PATCHER.connect(text, 0, recorder, 0)
    SENT.clear()


def test_demo_dict():
    ptr = demo()
    make_box("dict api_demo")
    api.send_anything(ptr, "write_dict()")
    assert api.Dictionary("api_demo").to_dict()["notes"] == [60, 64, 67]
    assert read_dict() == "hello"


def test_demo_buffer():
    ptr = demo()
    make_box("buffer~ api_demo_buffer 10")
    api.send_anything(ptr, "wave(3)")
    api.send_anything(ptr, "exec", "DEMO_PEAK = peak()")
    assert 0.8 < DEMO_PEAK < 1, str(DEMO_PEAK)


def test_demo_clock():
    demo()
    receiver("api_demo_count")
    counter.start()
    yield lambda: len(SENT) >= 2
    counter.stop()
    assert SENT[:2] == [1, 2], str(SENT)
    n = len(SENT)
    yield 400
    assert len(SENT) == n


def test_demo_schedule():
    box = make_box("pktpy @namespace apitest")
    ptr = box.get_object().pointer()
    api.send_anything(ptr, "execfile", "api_demo.py")
    recorder, text = make_box("pktpy @namespace apitest"), make_box("sprintf symout SENT.append(%ld)")
    PATCHER.connect(box, 0, text, 0)
    PATCHER.connect(text, 0, recorder, 0)
    SENT.clear()
    api.send_anything(ptr, "melody(5)")
    yield lambda: len(SENT) == 8
    assert SENT == [60, 63, 67, 70, 72, 70, 67, 63], str(SENT)
    api.send_anything(ptr, "melody(1000)")
    api.send_anything(ptr, "stop_melody()")
    api.send_anything(ptr, "exec", "DEMO_LEFT = api.unschedule(left_outlet())")
    assert DEMO_LEFT == 0


def test_demo_worker():
    demo()
    receiver("api_demo_primes")
    primes(1000)
    yield lambda: SENT
    assert SENT == [168], str(SENT)


def test_demo_patcher():
    ptr = demo()
    before = PATCHER.count()
    api.send_anything(ptr, "build(3, 540, 580)")
    assert PATCHER.count() == before + 5
    first, last = PATCHER.find("api_demo_0"), PATCHER.find("api_demo_4")
    assert first.classname() == last.classname() == "number"
    assert last.get_rect()[:2] == [540, 580 + 4 * 28], str(last.get_rect())
    api.send_int(first.get_object().pointer(), 5)
    api.send_anything(ptr, "build(1, 540, 580)")        # replaces the first five
    assert PATCHER.count() == before + 3
    api.send_anything(ptr, "clean_up()")
    assert PATCHER.count() == before


def test_demo_transport():
    demo()
    assert transport() == api.ITM().tempo
