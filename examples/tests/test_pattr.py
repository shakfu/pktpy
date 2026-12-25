"""
Test [pattr], [pattrstorage] and [autopattr] with [pktpy_ext], from a [pktpy]
"""

import api


PATTR_GOT = []
PATTR_ID = [0]


def listen(box, outlet=0):
    """Append what the outlet sends to PATTR_GOT, as text"""
    to_text = make_box("tosymbol")
    fmt = make_box("sprintf symout PATTR_GOT.append('%s')")
    sink = make_box("prepend exec")
    PATCHER.connect(box, outlet, to_text, 0)
    PATCHER.connect(to_text, 0, fmt, 0)
    PATCHER.connect(fmt, 0, sink, 0)
    PATCHER.connect(sink, 0, make_box("pktpy @namespace apitest"), 0)


def values(text):
    """The words of a message, with numbers as float: "0.5000" and "0.5" are equal"""
    words = []
    for w in text.split(" "):
        try:
            w = float(w)
        except ValueError:
            pass
        words.append(w)
    return words


def pointer(box):
    return box.get_object().pointer()


def client(attrs="", script="pattr_client.py"):
    """A script box with a scripting name; its replies go to PATTR_GOT"""
    box = make_box("pktpy_ext " + script + " " + attrs)
    PATTR_ID[0] += 1
    box.varname = "pattr_client_" + str(PATTR_ID[0])
    listen(box)
    return box


def bind(box):
    """A [pattr] bound to box. Max binds later: wait for bound(pattr)"""
    pattr = make_box("pattr " + box.varname + "_p @bindto " + box.varname)
    listen(pattr)
    return pattr


def reply(box, *message):
    """What box sends when it gets the message"""
    PATTR_GOT.clear()
    api.send_anything(pointer(box), *message)
    return list(PATTR_GOT)


def bound(pattr):
    """For yield: until pattr reports the client's first value"""
    return lambda: reply(pattr, "bang") == ["1 0.5000 start"]


def state(box):
    return values(reply(box, "show")[0])[1:]        # without "got"


def test_pattr_reads():
    box = client()
    pattr = bind(box)
    yield bound(pattr)
    api.send_anything(pointer(box), "quiet", 2)     # read live, not when reported
    assert reply(pattr, "bang") == ["2"], str(PATTR_GOT)


def test_pattr_sets():
    box = client()
    pattr = bind(box)
    yield bound(pattr)
    api.send_list(pointer(pattr), [7, 1.5, "a b"])
    assert state(box) == [7, 1.5, "a", "b"], str(state(box))
    api.send_int(pointer(pattr), 2 ** 40)
    assert state(box) == [2 ** 40], str(state(box))


def test_pattr_notified():
    box = client()
    pattr = bind(box)
    yield bound(pattr)
    PATTR_GOT.clear()
    api.send_anything(pointer(box), "change", 3, 4)
    yield lambda: PATTR_GOT
    assert PATTR_GOT == ["3 4"], str(PATTR_GOT)


def storage_steps(attrs):
    """Store, recall and interpolate. One [pattrstorage] at a time: Max gives a
    second one in the same patch no clients."""
    box = client(attrs)
    pattr = bind(box)
    yield bound(pattr)
    storage = make_box("pattrstorage " + box.varname + "_s @savemode 0")
    listen(storage)
    yield lambda: "clientlist " + box.varname + "_p" in reply(storage, "getclientlist")
    for slot, change in ((1, (0, 10.0)), (2, (100, 20.0))):
        api.send_anything(pointer(box), "change", *change)
        yield 50
        api.send_anything(pointer(storage), "store", slot)
    for recall, expected in (((1,), [0, 10]), ((2,), [100, 20]), ((1, 2, 0.5), [50, 15])):
        api.send_anything(pointer(storage), "recall", *recall)
        yield 50
        assert state(box) == expected, str(recall) + str(state(box))


def test_pattr_storage():
    return storage_steps("")


def test_pattr_storage_scheduler():
    return storage_steps("@thread scheduler")


def test_pattr_autopattr():
    box = client()
    auto = make_box("autopattr")
    listen(auto, 3)
    yield lambda: box.varname in " ".join(reply(auto, "getattributes"))
    assert box.varname + " 1 0.5000 start" in reply(auto, "getstate"), str(PATTR_GOT)


def test_pattr_reload_and_delete():
    box = client()
    pattr = bind(box)
    yield bound(pattr)
    api.send_anything(pointer(box), "change", 5)
    api.send_anything(pointer(box), "reload")
    yield bound(pattr)
    PATCHER.deleteobj(box)
    yield 50
    api.send_bang(pointer(pattr))
    api.send_int(pointer(pattr), 4)


def test_pattr_without_methods():
    """A script that has no getvalue or setvalue"""
    box = client("", "simple.py")
    pattr = bind(box)
    yield 100
    api.send_bang(pointer(pattr))
    api.send_int(pointer(pattr), 4)
