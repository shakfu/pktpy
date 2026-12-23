"""
Test the module functions on atoms: atom_get*, atom_gettext
"""

import api


def test_atom_getlong():
    assert api.atom_getlong(api.Atom(3)) == 3
    assert api.atom_getlong(api.Atom(3.7)) == 3


def test_atom_getfloat():
    assert api.atom_getfloat(api.Atom(2.5)) == 2.5
    assert api.atom_getfloat(api.Atom(2)) == 2.0


def test_atom_getsym():
    assert api.atom_getsym(api.Atom("a")).name == "a"


def test_atom_functions_need_an_atom():
    assert raises(TypeError, api.atom_getlong, 3)
    assert raises(TypeError, api.atom_gettext, "x")


def test_atom_gettext():
    assert api.atom_gettext(api.AtomArray([1, "two", 3])) == "1 two 3"


def test_atom_gettext_float():
    text = api.atom_gettext(api.AtomArray([2.5]))
    assert float(text) == 2.5


def test_atom_gettext_matches_to_text():
    arr = api.AtomArray(["note", 60, 100])
    assert api.atom_gettext(arr) == arr.to_text() == "note 60 100"


def test_atom_gettext_empty():
    assert api.atom_gettext(api.AtomArray()) == ""


def test_atom_gettext_parse_roundtrip():
    values = ["note", 60, 0.5]
    text = api.atom_gettext(api.AtomArray(values))
    assert api.parse(text).to_list() == values


def test_atom_gettext_long():
    """The text buffer grows"""
    arr = api.AtomArray(list(range(2000)))
    assert api.atom_gettext(arr).split(" ")[-1] == "1999"
