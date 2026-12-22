# CHANGELOG

## [Unreleased]

### Changed

- Updated vendored pocketpy from 2.2.0 to [2.2.1](https://github.com/pocketpy/pocketpy/releases/tag/v2.2.1). Local edits to `.github/workflows` are kept.

- Renamed the `pyext` external to `pktpy_ext`, matching `pktpy_code` and `pktpy_repl`. Patches using `[pyext ...]` must be retyped. The help file is now `help/pktpy_ext.maxhelp` and the examples are in `examples/pktpy_ext/`.

- `pktpy` now has one inlet. The two proxy inlets only posted debug text.

- `pktpy_ext`: a script that sets neither `inlets` nor `outlets` now gets 1 of each. Previously it kept the counts of the last script loaded.

- `make test` also runs the pytest suite in `source/scripts/tests`, through `uv`.

- `api.SysThread.start()` raises `RuntimeError`. pocketpy runs only on Max's main thread; schedule work with `api.Clock` or `api.Qelem`.

- `exit()` raises `SystemExit` instead of quitting Max. pocketpy's builtin called C `exit()`.

- `pktpy` posts its trace messages (conversion, import, exec, eval) only with `@debug 1`. The parameter and name posts at object creation are removed.

- macOS externals export only `ext_main`. Before, `pktpy` and `pktpy_ext` exported pocketpy's symbols (821 and 908).

- README: documents all four externals, `self.inlet`, `make test` and the CI package. It had the outlets reversed (the middle outlet is error, the right success), and its `eval 2 + 2` example ran only `2`; code is now quoted.

### Added

- `pktpy_code`: code editor for `[pktpy]`, on the mx-code library (submodule at `source/thirdparty/mx-code`). Copied from mx-code-adapters' `py_code`, renamed because Max class names are global. Built without language-server support (`PYC_LSP` OFF): Python language servers complete against CPython, not pocketpy.

- `pktpy_repl`: interactive console for `[pktpy]`, copied from py's `py_repl`. It runs code through pktpy's `repl_*` methods (`py_repl_abi.h`). The first `pktpy` without `@name` registers as `__main__`; others are reached by `@name`. There is no interrupt: pocketpy has none that works asynchronously.

- `source/scripts/sync_upstream.py` (`make sync-check`, `make sync`): merges upstream commits into `pktpy_code`, `pktpy_repl`, `py_repl_abi.h` and their grammars, from `../mx-code-adapters` and `../py`. The merge is three-way against the commits recorded in `sync_upstream.json`, so renames and local edits survive; a conflict aborts before any file is written. mx-code-adapters' `sync.py` was not reused because it copies and cannot rename.

- CI: `.github/workflows/build.yml` builds and tests on macOS (universal) and Windows.

- CI: a `package` job merges both platforms' externals with `help/`, `examples/pktpy/`, `examples/pktpy_ext/`, `docs/refpages/` and a generated `package-info.json` into one Max package, uploaded as the `pktpy-package` artifact (`.tar.gz`, which keeps `.mxo` file modes). Its version is the tag on tag builds, otherwise the latest CHANGELOG release plus the commit.

- Assist strings for the inlets and outlets of `pktpy` and `pktpy_ext`.

- Reference pages for all four externals in `docs/refpages/pktpy/`.

- Help: `pktpy_ext.maxhelp` rewritten to show every message, both outlets, `load` and the script structure. `pktpy.maxhelp` rewritten as tabs: basic (`eval`, `exec`, `import`, outlets), values (what `eval` outputs per Python type), files (`execfile`, `read`, `run`, `load`, a `pktpy_code` box), api (`api.post`, `api.Clock`) and sharing (`@name`, `@debug`, the shared `__main__`). The old test messages for the demo `api.Person` type are gone. `examples/pktpy/hello.py` serves the files tab and ships in the package.

- Regression patches in `patchers/tests/`: two instances, Overdrive, `api.Clock`, and a Clock free-versus-tick stress test.

- `source/scripts/update_pocketpy.py`: updates the vendored pocketpy to a release tag. Locally edited files are merged with `git merge-file`; any conflict aborts before a file is written. Replaces `source/scripts/update.sh`, which overwrote local edits.

### Fixed

- Deleting a `pktpy` and creating another crashed Max. `pktpy_free` called `py_finalize`, but pocketpy's VM is process-wide and `py_initialize` aborts after a finalize. The VM now starts with the first instance and is finalized when Max quits.

- `pktpy` and `pktpy_ext` crashed when called from the scheduler thread, e.g. from a `metro` with Overdrive on. pocketpy's VM pointer is thread-local and set only on the main thread. Such calls are now deferred to the main thread with `defer_low`, so their output comes later than the triggering event.

- `api.Clock` was unusable: `__init__` checked the wrong argument count, the callback was held as a pointer into the argument stack, and the destructor treated its userdata argument as a Python object. Callbacks now run on the main thread; with Overdrive, a tick sets a qelem and the callback runs at the next main-thread pass.

- `api.Outlet`'s destructor also treated its userdata argument as a Python object and wrote through it.

- `eval` of a list or tuple output an empty list. `py_iter` was called on `py_retval()`, which held the result, and overwrote it with the iterator. Items are now read by index. Floats would also have come out as 1.0 (`py_isfloat` was used for `py_tofloat`), and bools were dropped; they now output 0 or 1.

- Getting `@name` could return an unset atom: the name was written only when Max passed no buffer.

- The first `pktpy` of a session posted `class_attr_addattr: error, class pktpy does not have attr name`: the label was set before the attribute was declared.

- Windows: ints from `eval` were truncated to 32 bits through `long`, and the `__repr__` of `Atom`, `Dictionary`, `Hashtab` and `Linklist` printed 64-bit values with `%ld`.

- `pktpy_ext`: `reload` and `load` removed the second outlet. Outlets were deleted with `outlet_delete` and recreated with `outlet_new`, which is for object creation only, so the box lost outlets it still held. Only the difference in count is now added or removed, with `outlet_append` / `outlet_delete`, so unchanged outlets keep their patch cords. A script that fails to load now leaves the object as it was.

- `pktpy_ext`: a script could not tell its inlets apart. The handlers read the inlet number but never passed it on. During a call, `self.inlet` is now the inlet the message came in on (0 is the left), as `inlet` is in `js`. It is restored after the call, since a method's output can re-enter the object through another inlet. A message deferred from the scheduler thread carries the inlet it arrived on. An extra argument was rejected because it would break every existing script. `scale.py` now sets its factor from the right inlet.

- `pktpy_ext`: a message with more than 3 arguments corrupted pocketpy's VM. Arguments went into registers 11 and up, but pocketpy has 14 registers and `py_getreg` does not check the index, so the writes overran into the VM's own fields. Arguments now go on pocketpy's stack, up to 255. A method that raised also left its exception set and its arguments on the stack; both are now cleared.

- `pktpy`: `exec` or `eval` with no argument read `argv` without checking `argc`, and a non-symbol argument such as `exec 42` ran an empty string and reported success. Both now post an error and bang the error outlet. With more than one atom, a warning says only the first is run.

- `pktpy`: `exec`, `eval`, `execfile`, `run`, `import` and the editor's run-on-save left a failed call's exception set and its stack entries in place. `py_raise` asserts that no exception is pending, so in a debug build the next error aborted; in release the stale state was overwritten silently. The exception is now printed and cleared, and the stack unwound. `run` and `import` also printed no traceback before. The `bang` demo now clears its exception too.

- `api.defer` and `api.defer_low` could not work. They kept pointers into pocketpy's argument stack, which are reused by the time the call runs; wrote slots into `owner_ptr`, an int; and their bridge treated the Max owner object, which `defer` passes first, as its own data. The call is now kept in `api._deferred` until it runs, so the GC sees it, and `defer` carries only its id. The signature is `api.defer(owner_ptr, callback, *args)`, calling `callback(*args)`: this covers both the documented `(owner_ptr, callback)` form and the old `(owner_ptr, callback, symbol, atomarray)` one.

- `pktpy`: `execfile` leaked its file buffer on every call, and ran a NULL buffer when the file could not be opened. It now frees the buffer and reports the file as unopenable.

- `pktpy`: `eval` of `None` posted an error and banged the success outlet. Side-effect calls such as `eval "api.post('hi')"` return `None`, so each one posted an error. Success now means the code ran without raising. `None` outputs nothing; a `dict`, an empty list or another value with no Max form posts a warning naming the type and outputs nothing. A value whose conversion failed also banged both outlets; it now bangs only the error outlet.

## [0.0.1]

- Added `pktpy2_import`

- Added basic methods

- Added `pktpy2.maxhelp`

- Created new external from backwards incompatible pocketpy version 2.0.5
