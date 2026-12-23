"""
Test api.AtomArray
"""

import api


def test_atomarray_empty():
    """Test empty AtomArray creation"""
    arr = api.AtomArray()
    assert len(arr) == 0


def test_atomarray_from_list():
    """Test AtomArray from list"""
    arr = api.AtomArray([1, 2, 3])
    assert len(arr) == 3


def test_atomarray_mixed_types():
    """Test AtomArray with mixed types"""
    arr = api.AtomArray([42, 3.14, "hello"])
    assert len(arr) == 3
    assert arr[0].getlong() == 42
    assert abs(arr[1].getfloat() - 3.14) < 0.01
    assert str(arr[2]) == "hello"


def test_atomarray_index_access():
    """Test accessing AtomArray elements by index"""
    arr = api.AtomArray([10, 20, 30, 40, 50])

    assert arr[0].getlong() == 10
    assert arr[2].getlong() == 30
    assert arr[-1].getlong() == 50
    assert arr[-2].getlong() == 40


def test_atomarray_append():
    """Test appending to AtomArray"""
    arr = api.AtomArray([1, 2, 3])
    assert len(arr) == 3

    arr.append(4)
    arr.append(5)
    assert len(arr) == 5


def test_atomarray_setitem():
    """Test setting AtomArray items"""
    arr = api.AtomArray([1, 2, 3])

    arr[0] = 100
    assert arr[0].getlong() == 100

    arr[1] = 3.14
    assert abs(arr[1].getfloat() - 3.14) < 0.01

    arr[2] = "test"
    assert str(arr[2]) == "test"


def test_atomarray_clear():
    """Test clearing AtomArray"""
    arr = api.AtomArray([1, 2, 3, 4, 5])
    assert len(arr) == 5

    arr.clear()
    assert len(arr) == 0


def test_atomarray_to_list():
    """Test converting AtomArray to Python list"""
    arr = api.AtomArray([1, 2.5, "hello", 42])
    py_list = arr.to_list()

    assert len(py_list) == 4
    assert isinstance(py_list, list)


def test_atomarray_duplicate():
    """Test duplicating AtomArray"""
    arr1 = api.AtomArray([1, 2, 3])
    arr2 = arr1.duplicate()

    assert len(arr1) == 3
    assert len(arr2) == 3

    # Modify duplicate
    arr2.append(4)
    arr2[0] = 100

    # Original should be unchanged
    assert len(arr1) == 3
    assert arr1[0].getlong() == 1

    # Duplicate should be modified
    assert len(arr2) == 4
    assert arr2[0].getlong() == 100


def test_atomarray_iteration():
    """Test iterating over AtomArray"""
    arr = api.AtomArray([10, 20, 30])
    values = []

    for i in range(len(arr)):
        values.append(arr[i].getlong())

    assert values == [10, 20, 30]


def test_atomarray_with_atoms():
    """Test AtomArray with Atom objects"""
    a1 = api.Atom(42)
    a2 = api.Atom(3.14)
    a3 = api.Atom("test")

    arr = api.AtomArray()
    arr.append(a1)
    arr.append(a2)
    arr.append(a3)

    assert len(arr) == 3
    assert arr[0].getlong() == 42
    assert abs(arr[1].getfloat() - 3.14) < 0.01
    assert str(arr[2]) == "test"


def test_atomarray_processing():
    """Test processing AtomArray data"""
    input_data = [1, 2, 3, 4, 5]
    arr = api.AtomArray(input_data)

    # Multiply by 2
    for i in range(len(arr)):
        val = arr[i].getlong()
        arr[i] = val * 2

    # Verify results
    result = arr.to_list()
    total = sum(result)
    assert total == 30  # (1+2+3+4+5) * 2 = 30


def test_atomarray_empty_list():
    assert api.AtomArray([]).to_list() == []


def test_atomarray_to_list_values():
    values = [1, 2.5, "a", -3]
    assert api.AtomArray(values).to_list() == values


def test_atomarray_conversions():
    arr = api.AtomArray([1, 2.5])
    assert arr.to_ints() == [1, 2]
    assert arr.to_floats() == [1.0, 2.5]
    assert api.AtomArray(["x", "y"]).to_symbols() == ["x", "y"]


def test_atomarray_rejects_none():
    arr = api.AtomArray()
    assert raises(TypeError, arr.append, None)
    assert len(arr) == 0


def test_atomarray_index_error():
    arr = api.AtomArray([1])
    assert raises(IndexError, arr.__getitem__, 1)
    assert raises(IndexError, arr.__setitem__, 5, 0)
