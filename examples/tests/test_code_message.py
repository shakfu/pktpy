"""
Test code sent to [pktpy] with and without eval and exec.
"""

import api


GOT = []        # values, as text, and "ok" or "error"
CALLS = []


def client():
    """A [pktpy] whose outlets are recorded in GOT"""
    box = make_box("pktpy @namespace apitest")
    recorder = make_box("pktpy @namespace apitest")
    text = make_box("tosymbol")
    value = make_box("sprintf symout GOT.append('%s')")
    PATCHER.connect(box, 0, text, 0)
    PATCHER.connect(text, 0, value, 0)
    PATCHER.connect(value, 0, recorder, 0)
    for outlet, name in ((1, "error"), (2, "ok")):
        note = make_box(f"loadmess GOT.append('{name}')")
        PATCHER.connect(box, outlet, note, 0)
        PATCHER.connect(note, 0, recorder, 0)
    return box.get_object().pointer()


def send(ptr, *atoms):
    """What the outlets send for a message"""
    GOT.clear()
    if type(atoms[0]) is str:
        api.send_anything(ptr, *atoms)
    else:
        api.send_list(ptr, list(atoms))
    return list(GOT)


def test_expression_without_eval():
    ptr = client()
    assert send(ptr, "2 + 3") == ["5", "ok"], str(GOT)
    assert send(ptr, 2, "+", 3) == ["5", "ok"], str(GOT)
    assert send(ptr, "abs(-4)", "+", 1) == ["5", "ok"], str(GOT)
    assert send(ptr, "list(range(3))") == ["0 1 2", "ok"], str(GOT)
    assert send(ptr, "None") == ["ok"], str(GOT)


def test_statement_without_exec():
    ptr = client()
    assert send(ptr, "cm_x", "=", 5) == ["ok"], str(GOT)
    assert cm_x == 5
    assert send(ptr, "cm_x", "+=", 1) == ["ok"], str(GOT)
    assert send(ptr, "cm_x") == ["6", "ok"], str(GOT)
    assert send(ptr, "def cm_f(a):\n    return a * 2") == ["ok"], str(GOT)
    assert send(ptr, "cm_f(4)") == ["8", "ok"], str(GOT)


def test_eval_exec_join_atoms():
    ptr = client()
    assert send(ptr, "eval", 42) == ["42", "ok"], str(GOT)
    assert send(ptr, "eval", 2, "+", 3) == ["5", "ok"], str(GOT)
    assert send(ptr, "exec", "cm_x", "=", 7) == ["ok"], str(GOT)
    assert cm_x == 7
    assert send(ptr, "exec", "cm_x") == ["ok"], str(GOT)          # no value
    assert send(ptr, "eval", "cm_x", "=", 8) == ["error"], str(GOT)
    assert send(ptr, "eval") == ["error"], str(GOT)
    assert send(ptr, "exec") == ["error"], str(GOT)


def test_atom_with_spaces_is_a_string():
    ptr = client()
    assert send(ptr, "cm_x", "=", "a  b") == ["ok"], str(GOT)
    assert cm_x == "a  b"
    assert send(ptr, "eval", "cm_x", "==", "a  b") == ["1", "ok"], str(GOT)


def test_float_precision():
    ptr = client()
    for value in (0.1, 3.14159265358979, 1e-7, 1.23456789012345e-12,
                  1700000000.123456, -2.5, 3.0, 1e20, 1.5e300):
        assert send(ptr, "cm_x", "=", value) == ["ok"], str(GOT)
        assert type(cm_x) is float, f"{value}: {cm_x}"
        assert abs(cm_x - value) <= abs(value) * 1e-14, f"{value}: {cm_x}"


def test_runs_once():
    """Choosing eval or exec must not run the code, and a failure must not rerun it"""
    ptr = client()
    CALLS.clear()
    assert send(ptr, "CALLS.append(1)") == ["ok"], str(GOT)
    assert len(CALLS) == 1
    assert send(ptr, "[CALLS.append(1), 1 / 0]") == ["error"], str(GOT)
    assert len(CALLS) == 2


def test_errors():
    ptr = client()
    for atoms in (("cm_missing",), ("cm_x", "="), ("1 / 0",), (60, 64, 67)):
        assert send(ptr, *atoms) == ["error"], str(GOT)
    assert send(ptr, "1") == ["1", "ok"], str(GOT)


def test_many_atoms():
    ptr = client()
    assert send(ptr, *([1] + ["+", 1] * 2000)) == ["2001", "ok"], str(GOT)


def test_messages_and_attributes_first():
    """A first word that names a message or an attribute keeps its meaning"""
    ptr = client()
    obj = api.Object()
    obj.wrap(ptr)
    assert send(ptr, "import", "math") == ["ok"], str(GOT)
    assert send(ptr, "debug", 1) == [] and obj.getattr("debug") == 1
    assert send(ptr, "debug", 0) == [] and obj.getattr("debug") == 0
    for attr in ("call", "onpreset", "name"):
        assert send(ptr, attr, "cm_value") == [], str(GOT)
        assert obj.getattr(attr) == "cm_value", attr
        assert send(ptr, attr) == [] and obj.getattr(attr) == "cm_value", attr
        assert send(ptr, attr, "") == [] and obj.getattr(attr) == "", attr


def test_assign_to_attribute_name():
    """An assignment is code, and leaves the attribute of that name alone"""
    box = make_box("pktpy @name cm_name")       # its own globals
    ptr = box.get_object().pointer()
    obj = api.Object()
    obj.wrap(ptr)
    recorder = make_box("pktpy @namespace apitest")
    value = make_box("sprintf symout GOT.append('%s')")
    PATCHER.connect(box, 0, value, 0)
    PATCHER.connect(value, 0, recorder, 0)
    for attr in ("name", "namespace", "ns", "call", "onpreset", "debug"):
        before = obj.getattr(attr)
        assert send(ptr, attr, "=", "'abc'") == [], str(GOT)
        assert send(ptr, attr, "+=", "'d'") == [], str(GOT)
        assert send(ptr, "eval", attr) == ["abcd"], attr + str(GOT)
        assert obj.getattr(attr) == before, attr
    assert linked("cm_name") == ptr


def linked(name):
    """The pointer of the [pktpy] that pktpy_repl finds by name, or None"""
    handle = api.object_findregistered("pktpy", name)
    if handle is None:
        return None
    items = api.Linklist()
    items.wrap(handle)
    return items.to_list()[0]


def test_rename_keeps_patch_cords():
    """Setting @name in a live patch cut the object off from its cords"""
    source, target = make_box("pktpy @namespace apitest"), make_box("pktpy @namespace apitest @name cm_old")
    PATCHER.connect(source, 0, target, 0)
    ptr = target.get_object().pointer()
    assert linked("cm_old") == ptr
    api.send_anything(ptr, "name", "cm_new")
    assert linked("cm_old") is None and linked("cm_new") == ptr
    CALLS.clear()
    api.send_anything(source.get_object().pointer(), "eval", "'CALLS.append(1)'")
    assert len(CALLS) == 1
    PATCHER.deleteobj(target)
    assert linked("cm_new") is None


def test_name_taken():
    """The first object keeps a name, and a freed object is never found"""
    first, second = make_box("pktpy @name cm_two"), make_box("pktpy @name cm_two")
    ptr = first.get_object().pointer()
    assert linked("cm_two") == ptr
    PATCHER.deleteobj(second)
    assert linked("cm_two") == ptr
    PATCHER.deleteobj(first)
    assert linked("cm_two") is None
