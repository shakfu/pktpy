"""
Test api.Buffer on buffer~ objects
"""

import api
import gc


def new_ref(name):
    b = api.Buffer()
    b.ref_new(ME.get_pointer(), name)
    return b


def new_buffer(name, channels=2):
    """A 10 ms buffer~, and a reference to it"""
    box = make_box(f"buffer~ {name} 10 {channels}")
    return box, new_ref(name)


def close(a, b):
    return len(a) == len(b) and all([abs(x - y) < 1e-6 for x, y in zip(a, b)])


def test_buffer_no_ref():
    b = api.Buffer()
    assert b.is_null() and not b.exists()
    assert raises(RuntimeError, b.read)
    assert raises(RuntimeError, b.write, [1])
    assert raises(RuntimeError, b.peek, 0, 0)


def test_buffer_missing():
    b = new_ref("apitest_no_such_buffer")
    assert not b.exists() and b.getobject() is None
    assert raises(RuntimeError, b.read)


def test_buffer_info():
    box, b = new_buffer("apitest_b1")
    assert b.exists() and b.getobject() != 0
    name, samples, frames, channels, size, sr, modtime = b.getinfo()
    assert name == "apitest_b1"
    assert channels == b.getchannelcount() == 2
    assert frames == b.getframecount() > 0
    assert size == frames * channels
    assert sr == b.getsamplerate() > 0
    assert abs(frames - sr / 100) <= 1      # 10 ms


def test_buffer_starts_silent():
    box, b = new_buffer("apitest_b2")
    assert b.read() == [0.0] * b.getframecount()


def test_buffer_write_and_read():
    box, b = new_buffer("apitest_b3")
    n = b.getframecount()
    left = [i / n for i in range(n)]
    b.write(left)
    b.write([1] * n, channel=1)
    assert close(b.read(), left)
    assert b.read(channel=1) == [1.0] * n


def test_buffer_ranges():
    box, b = new_buffer("apitest_b4")
    n = b.getframecount()
    b.write([0.5, 0.25], start=10)
    assert b.read(9, 4) == [0.0, 0.5, 0.25, 0.0]
    assert b.read(n) == [] and b.read(count=0) == []
    b.write((1, 1), start=n - 2)
    assert b.read(n - 3) == [0.0, 1.0, 1.0]


def test_buffer_out_of_range():
    """A write that raises changes nothing"""
    box, b = new_buffer("apitest_b5")
    n = b.getframecount()
    assert raises(IndexError, b.read, n + 1)
    assert raises(IndexError, b.read, 0, n + 1)
    assert raises(IndexError, b.read, 0, 1, 2)
    assert raises(IndexError, b.write, [1] * (n + 1))
    assert raises(IndexError, b.write, [1], -1)
    assert raises(TypeError, b.write, [1, "x"])
    assert b.read() == [0.0] * n


def test_buffer_peek_poke():
    box, b = new_buffer("apitest_b6")
    b.poke(3, 1, 0.5)
    b.poke(4, 1, 1)
    assert b.peek(3, 1) == 0.5 and b.peek(4, 1) == 1.0
    assert b.read(3, 2, 1) == [0.5, 1.0]
    assert raises(IndexError, b.peek, b.getframecount(), 0)
    assert raises(IndexError, b.poke, 0, 2, 0.0)


def test_buffer_two_refs():
    box, a = new_buffer("apitest_b7")
    b = new_ref("apitest_b7")
    a.write([0.5])
    assert b.read(0, 1) == [0.5]


def test_buffer_ref_set():
    box1, b = new_buffer("apitest_b8")
    box2, c = new_buffer("apitest_b9")
    c.write([0.5])
    b.ref_set("apitest_b9")
    assert b.read(0, 1) == [0.5]


def test_buffer_resized():
    box, b = new_buffer("apitest_b10")
    box.get_object().method("sizeinsamps", 5000)
    yield 100
    assert b.getframecount() == 5000
    b.write([0.5], start=4999)
    assert b.read()[-1] == 0.5


def test_buffer_deleted_and_replaced():
    """A deleted buffer~ raises; one with the same name reconnects"""
    box, b = new_buffer("apitest_b11")
    b.write([0.5])
    PATCHER.deleteobj(box)
    yield 100
    assert not b.exists()
    assert raises(RuntimeError, b.read)
    make_box("buffer~ apitest_b11 20 1")
    yield 100
    assert b.exists() and b.getchannelcount() == 1
    assert b.read(0, 1) == [0.0]


def test_buffer_ref_before_buffer():
    b = new_ref("apitest_b12")
    assert not b.exists()
    make_box("buffer~ apitest_b12 10 1")
    yield 100
    assert b.exists() and len(b.read()) == b.getframecount()


def test_buffer_owner_deleted():
    """Deleting the owner releases its references"""
    make_box("buffer~ apitest_b13 10 1")
    me = api.Object()
    me.wrap(ME.get_pointer())
    owner = make_box(me.classname())
    b = api.Buffer()
    b.ref_new(owner.get_object().pointer(), "apitest_b13")
    assert b.exists()
    PATCHER.deleteobj(owner)
    yield 100
    assert b.is_null()
    assert raises(RuntimeError, b.read)


def test_buffer_owner_class():
    b = api.Buffer()
    assert raises(ValueError, b.ref_new, 0, "x")
    assert raises(ValueError, b.ref_new, make_box("int 5").get_object().pointer(), "x")


def test_buffer_collected():
    """A collected Buffer is no longer notified"""
    box, b = new_buffer("apitest_b14")
    b = None
    gc.collect()
    PATCHER.deleteobj(box)
    yield 50


def test_buffer_locks():
    box, b = new_buffer("apitest_b15")
    assert b.locksamples() == b.getinfo()[1]
    b.unlocksamples()
    b.lock()
    b.unlock()
    assert b.read(0, 1) == [0.0]


def test_buffer_filename():
    box, b = new_buffer("apitest_b16")
    assert b.getfilename() is None
    b.setdirty()
