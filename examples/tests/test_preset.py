"""
Test saving a [pktpy]'s state in a [preset]. test_ext.py does so for a script.
"""

import api


STATE = {}


def preset_for(box):
    """A [preset] connected to box, and its pointer"""
    preset = make_box("preset")
    PATCHER.connect(preset, 0, box, 0)
    return preset.get_object().pointer()


def client(onpreset):
    box = make_box("pktpy @namespace apitest")
    api.send_anything(box.get_object().pointer(), "onpreset", onpreset)
    return preset_for(box)


def save_state():
    api.preset_store(api.this().get_pointer(), "exec", f"STATE.update({STATE})")


def test_preset_pktpy():
    """Each slot brings back the state it stored"""
    preset = client("save_state()")
    STATE.update({"x": 1, "name": "a b, c; $1"})
    api.send_anything(preset, "store", 1)
    STATE.update({"x": 2.5, "name": "other"})
    api.send_anything(preset, "store", 2)
    STATE.clear()
    api.send_int(preset, 1)
    assert STATE == {"x": 1, "name": "a b, c; $1"}, str(STATE)
    api.send_int(preset, 2)
    assert STATE == {"x": 2.5, "name": "other"}, str(STATE)


def test_preset_only_while_storing():
    """The handler can store; afterwards the calls raise again"""
    preset = client("save_state()")
    api.send_anything(preset, "store", 1)
    assert raises(RuntimeError, api.preset_int, ME.get_pointer(), 1)
    preset = client("raise ValueError('expected by test_preset')")
    api.send_anything(preset, "store", 1)
    assert raises(RuntimeError, api.preset_int, ME.get_pointer(), 1)


def test_preset_after_error():
    """Max must not drop the state of an object that has posted an error"""
    box = make_box("pktpy @namespace apitest")
    ptr = box.get_object().pointer()
    api.send_anything(ptr, "exec", "x =")        # posts an error
    api.send_anything(ptr, "onpreset", "save_state()")
    preset = preset_for(box)
    STATE.clear()
    STATE["x"] = 1
    api.send_anything(preset, "store", 1)
    STATE.clear()
    api.send_int(preset, 1)
    assert STATE == {"x": 1}


def test_preset_without_handler():
    preset = preset_for(make_box("pktpy @namespace apitest"))
    STATE.clear()
    api.send_anything(preset, "store", 1)
    api.send_int(preset, 1)
    assert STATE == {}
