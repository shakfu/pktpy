"""
Test api.External. ME is api.this(), saved when run_tests.py was loaded.
"""

import api


def test_external_null():
    ext = api.External()
    assert not ext.is_valid()
    assert ext.get_pointer() == 0
    assert "None" in str(ext)
    assert raises(ValueError, ext.get_name)
    assert raises(ValueError, ext.get_patcher)


def test_external_this():
    assert ME.is_valid() and ME.get_pointer() != 0
    assert ME.get_owner() == ME.get_pointer()


def test_external_from_pointer():
    ext = api.External(ME.get_pointer())
    assert ext.get_name() == ME.get_name()


def test_external_patcher():
    """The patcher holds the object"""
    pointers = []
    boxes = PATCHER.get_boxes()
    for i in range(len(boxes)):
        b = api.Box()
        b.wrap(boxes[i])
        pointers.append(b.get_object().pointer())
    assert ME.get_pointer() in pointers


def test_external_post():
    ME.post("api.External.post %s")


def test_external_outlets():
    """get_outlet_middle and get_outlet_right are for pktpy only"""
    left, middle, right = ME.get_outlet_left(), ME.get_outlet_middle(), ME.get_outlet_right()
    assert 0 not in (left, middle, right)
    assert left != middle and middle != right and left != right


def test_external_out_rejects_list():
    assert raises(TypeError, ME.out, [1])
