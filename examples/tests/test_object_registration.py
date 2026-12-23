"""
Test object_register, object_attach, object_notify and their inverses
"""

import api

NS = "apitest_ns"


def new_pointer():
    return make_box("int 5").get_object().pointer()


def test_find_unknown():
    assert api.object_findregistered(NS, "nobody") is None


def test_register_and_find():
    ptr = new_pointer()
    assert api.object_register(NS, "one", ptr) == ptr
    assert api.object_findregistered(NS, "one") == ptr
    assert api.object_findregisteredbyptr(ptr) == [NS, "one"]
    api.object_unregister(ptr)
    assert api.object_findregistered(NS, "one") is None


def test_attach_and_detach():
    ptr = new_pointer()
    client = new_pointer()
    api.object_register(NS, "two", ptr)
    assert api.object_attach(NS, "two", client) == ptr
    api.object_notify(ptr, "apitest_message", 0)
    api.object_detach(NS, "two", client)
    api.object_unregister(ptr)


def test_attach_byptr():
    ptr = new_pointer()
    client = new_pointer()
    api.object_register(NS, "three", ptr)
    api.object_attach_byptr(client, ptr)
    api.object_detach_byptr(client, ptr)
    api.object_unregister(ptr)


def test_argument_types():
    assert raises(TypeError, api.object_register, NS, "x", "not a pointer")
    assert raises(TypeError, api.object_findregistered, NS, 1)
