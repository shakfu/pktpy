"""
Test api.Linklist. Items are pointers; these tests use the integers themselves.
"""

import api


def make(items):
    ll = api.Linklist()
    for i in items:
        ll.append(i)
    return ll


def contents(ll):
    return [ll[i] for i in range(len(ll))]


def test_linklist_append():
    ll = api.Linklist()
    assert ll.append(16) == 1       # the new size
    assert ll.append(32) == 2
    assert contents(ll) == [16, 32]
    assert ll.getsize() == 2


def test_linklist_index():
    ll = make([16, 32, 48])
    assert ll[-1] == 48 and ll.getindex(0) == 16
    assert ll.getindex(9) is None
    assert raises(IndexError, ll.__getitem__, 3)


def test_linklist_insertindex():
    ll = make([16, 48])
    ll.insertindex(32, 1)
    assert contents(ll) == [16, 32, 48]


def test_linklist_remove():
    """The list does not free its items"""
    ll = make([16, 32, 48])
    ll.chuckindex(1)
    assert contents(ll) == [16, 48]
    ll.deleteindex(0)
    assert contents(ll) == [48]


def test_linklist_clear():
    ll = make([16, 32])
    ll.clear()
    assert len(ll) == 0


def test_linklist_order():
    ll = make([16, 32, 48])
    ll.reverse()
    assert contents(ll) == [48, 32, 16]
    ll.swap(0, 2)
    assert contents(ll) == [16, 32, 48]


def test_linklist_rotate_and_shuffle_keep_items():
    ll = make([16, 32, 48, 64])
    ll.rotate(1)
    assert contents(ll) != [16, 32, 48, 64]
    ll.shuffle()
    assert sorted(contents(ll)) == [16, 32, 48, 64]


def test_linklist_wrap():
    ll = make([16])
    w = api.Linklist()
    w.wrap(ll.pointer())
    w.append(32)
    assert contents(ll) == [16, 32]
    assert raises(ValueError, w.wrap, 0)


def test_linklist_rejects_str():
    assert raises(TypeError, api.Linklist().append, "x")
