# api tests

These tests run inside Max, against real Max objects. `make test` does not run them; it runs `source/projects/pktpy/tests/api_test.c`, which uses fake Max functions.

## Running

Open a patch from `patchers/tests/`:

- `test_api.maxpat`: the tests in `pktpy`. Click "run all" or one of the groups.
- `test_api_ext.maxpat`: the tests in `pktpy_ext`. Click the button.
- `test_timing.maxpat`: compares the timing of Max objects and Python. A measurement, not a test; see `docs/dev/timing.md`.

The result box shows the totals. Failures are posted to the Max console.

Without the patches, send these messages to a `[pktpy @namespace apitest]`:

```
execfile run_tests.py
exec run_tests()
exec "run_tests('test_buffer', 'test_path')"
```

## Adding a test

Write a `test_` function with plain asserts in a `test_*.py` file. Add a new file to `TEST_FILES` in `run_tests.py`, or to `EXT_TEST_FILES` in `ext_tests.py`.

`run_tests.py` provides:

| Name | Use |
|-|-|
| `ME` | the object running the tests |
| `PATCHER` | its patcher |
| `raises(exc, fn, *args)` | True if the call raises `exc` |
| `make_box(text)` | creates an object, deleted when the test ends |
| `temp_file(name)` | path id for a file, deleted when the test ends |
| `yield ms` | returns to Max for `ms` milliseconds |
| `yield fn` | returns to Max until `fn()` is true |

A test must yield before it checks anything that Max does later, such as a `Clock`, `Qelem` or `defer` callback.

## pocketpy limits

- No `finally`, and no class definition inside a function.
- A closure does not see names bound after its `def`.
- `f(*items)` raises `RecursionError` above about 8000 items, and `f(**items)` above about 4000.
