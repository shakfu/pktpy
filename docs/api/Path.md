# Paths and Files

Max identifies a folder by a path ID, an `int`. These functions find files in Max's search path and read or write them. For a file whose full path you know, `open(path, mode)` is simpler; the mode is required.

Arguments are positional only. Everything here works on the main thread only and raises `RuntimeError` on others, except creating an `api.Path` and its `get_id()` and `is_set()`.

## Finding files

| Function | Result |
|-|-|
| `locatefile_extended(filename, typelist=None)` | the list `[filename, path_id, filetype]`, or `None` if not found. `typelist` is a list of up to 32 four-character type codes |
| `path_getdefault()` | ID of the default folder, which Max searches first |
| `path_setdefault(path_id, recursive=False)` | sets it. `True` includes subfolders, which can slow searches |
| `path_getapppath()` | ID of the folder that contains Max |
| `path_toabsolutesystempath(path_id, filename)` | the full path for the operating system. `""` gives the folder |
| `path_nameconform(src, style, type)` | `src` rewritten in another style; raises `RuntimeError` if it cannot |

Styles for `path_nameconform`: `PATH_STYLE_MAX`, `PATH_STYLE_NATIVE`, `PATH_STYLE_SLASH`. Types: `PATH_TYPE_ABSOLUTE`, `PATH_TYPE_RELATIVE`, `PATH_TYPE_BOOT`, `PATH_TYPE_PATH`. On macOS `PATH_TYPE_ABSOLUTE` starts with the volume name, `Disk:/folder/file`. To get a path for `open()`, use `path_toabsolutesystempath`, or `PATH_STYLE_NATIVE` with `PATH_TYPE_PATH`.

## Reading and writing

A file handle `fh` is an `int`. Close every handle.

| Function | Result |
|-|-|
| `path_opensysfile(filename, path_id, perm)` | a handle. `perm` is `PATH_READ_PERM`, `PATH_WRITE_PERM` or `PATH_RW_PERM` |
| `path_createsysfile(filename, path_id, filetype)` | a handle for writing. An existing file is emptied. `filetype` is a four-character code such as `"TEXT"` |
| `path_closesysfile(fh)` | closes the file |
| `path_deletefile(filename, path_id)` | deletes the file |
| `sysfile_readtextfile(fh, maxsize=65536)` | the text from the current position, with native line endings |
| `sysfile_read(fh, count)` | up to `count` bytes of UTF-8 text, as a `str`; `""` at the end |
| `sysfile_readbytes(fh, count)` | the same as `bytes`, for any data |
| `sysfile_write(fh, data)` | writes a `str` or `bytes`; returns the number of bytes written |
| `sysfile_geteof(fh)`, `sysfile_seteof(fh, size)` | gets or sets the file size in bytes |
| `sysfile_getpos(fh)`, `sysfile_setpos(fh, pos, mode)` | gets or sets the position. `mode` is `SYSFILE_FROMSTART`, `SYSFILE_ATMARK` or `SYSFILE_FROMLEOF` |

- A failed call raises `RuntimeError`.
- Text that is not UTF-8 raises `ValueError`. `sysfile_read` also does if `count` ends inside a character; the position then stays where it was.
- Do not rely on `maxsize`: Max 9 returned a whole 100,000-byte file for `maxsize=1000`.
- `sysfile_readtextfile` stops at a zero byte.

```python
found = api.locatefile_extended("run_tests.py")
if found:
    name, path_id, filetype = found
    fh = api.path_opensysfile(name, path_id, api.PATH_READ_PERM)
    text = api.sysfile_readtextfile(fh)
    api.path_closesysfile(fh)
    api.post(f"{name}: {len(text)} characters")
```

Write a file next to it:

```python
path_id = api.locatefile_extended("run_tests.py")[1]
fh = api.path_createsysfile("notes.txt", path_id, "TEXT")
api.sysfile_write(fh, "first line\nsecond line\n")
api.path_closesysfile(fh)
```

Read a large file in parts:

```python
found = api.locatefile_extended("run_tests.py")
fh = api.path_opensysfile(found[0], found[1], api.PATH_READ_PERM)
total = 0
while True:
    part = api.sysfile_readbytes(fh, 4096)
    if not part:
        break
    total += len(part)
api.path_closesysfile(fh)
```

## api.Path

Holds the path ID of a folder.

| Method | Result |
|-|-|
| `set_from_id(path_id)` | sets the folder |
| `get_id()` | the path ID, or `None` if not set |
| `get_path()` | the full path of the folder, or `None` |
| `is_set()` | whether a path ID was set |
