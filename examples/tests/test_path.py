"""
Test api.Path, the path functions and sysfile
"""

import api

TMP = "apitest_tmp.txt"


def folder():
    """The path id of this folder"""
    return api.locatefile_extended("run_tests.py")[1]


def write_tmp(text):
    fh = api.path_createsysfile(TMP, temp_file(TMP), "TEXT")
    api.sysfile_write(fh, text)
    api.path_closesysfile(fh)


def test_path_locatefile():
    name, path_id, filetype = api.locatefile_extended("run_tests.py")
    assert name == "run_tests.py" and isinstance(path_id, int)
    assert api.locatefile_extended("apitest_no_such_file.py") is None


def test_path_absolute():
    path = api.path_toabsolutesystempath(folder(), "run_tests.py")
    assert path.endswith("examples/tests/run_tests.py")


def test_path_nameconform():
    path = api.path_toabsolutesystempath(folder(), "run_tests.py")
    same = api.path_nameconform(path, api.PATH_STYLE_MAX, api.PATH_TYPE_ABSOLUTE)
    assert same.endswith("run_tests.py")


def test_path_ids():
    assert api.path_getapppath() != 0
    default = api.path_getdefault()
    api.path_setdefault(folder())
    assert api.path_getdefault() == folder()
    api.path_setdefault(default)


def test_path_object():
    p = api.Path()
    assert not p.is_set()
    p.set_from_id(folder())
    assert p.is_set() and p.get_id() == folder()


def test_sysfile_write_and_read():
    write_tmp("line one\nline two\n")
    fh = api.path_opensysfile(TMP, folder(), api.PATH_READ_PERM)
    assert api.sysfile_geteof(fh) == 18
    assert api.sysfile_read(fh, 4) == "line"
    assert api.sysfile_getpos(fh) == 4
    api.sysfile_setpos(fh, 5, api.SYSFILE_FROMSTART)
    assert api.sysfile_read(fh, 3) == "one"
    api.path_closesysfile(fh)


def test_sysfile_readtextfile():
    write_tmp("one\ntwo")
    fh = api.path_opensysfile(TMP, folder(), api.PATH_READ_PERM)
    assert api.sysfile_readtextfile(fh) == "one\ntwo"
    api.path_closesysfile(fh)


def test_sysfile_truncate():
    write_tmp("0123456789")
    fh = api.path_opensysfile(TMP, folder(), api.PATH_RW_PERM)
    api.sysfile_seteof(fh, 4)
    assert api.sysfile_geteof(fh) == 4
    api.path_closesysfile(fh)


def test_path_missing_file():
    assert raises(RuntimeError, api.path_opensysfile, "apitest_no_such_file.txt",
                  folder(), api.PATH_READ_PERM)
    assert raises(RuntimeError, api.path_deletefile, "apitest_no_such_file.txt", folder())


def test_path_deletefile():
    write_tmp("x")
    api.path_deletefile(TMP, folder())
    assert raises(RuntimeError, api.path_opensysfile, TMP, folder(), api.PATH_READ_PERM)


def test_path_create_empties_file():
    write_tmp("a longer text")
    write_tmp("short")
    fh = api.path_opensysfile(TMP, folder(), api.PATH_READ_PERM)
    assert api.sysfile_geteof(fh) == 5
    api.path_closesysfile(fh)


def test_sysfile_read_in_parts():
    write_tmp("0123456789")
    fh = api.path_opensysfile(TMP, folder(), api.PATH_READ_PERM)
    parts = []
    while True:
        part = api.sysfile_read(fh, 4)
        if not part:
            break
        parts.append(part)
    assert parts == ["0123", "4567", "89"]
    assert api.sysfile_readbytes(fh, 4) == b""
    assert raises(ValueError, api.sysfile_read, fh, -1)
    api.path_closesysfile(fh)


def test_sysfile_binary():
    data = bytes(list(range(256)))
    write_tmp(data)
    fh = api.path_opensysfile(TMP, folder(), api.PATH_READ_PERM)
    assert api.sysfile_readbytes(fh, 1000) == data
    api.sysfile_setpos(fh, 0, api.SYSFILE_FROMSTART)
    assert raises(ValueError, api.sysfile_read, fh, 256)
    assert api.sysfile_getpos(fh) == 0
    assert api.sysfile_read(fh, 3) == chr(0) + chr(1) + chr(2)
    api.path_closesysfile(fh)
