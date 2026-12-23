# CHANGELOG

## [Unreleased]

### Changed

- Updated vendored pocketpy from 2.2.0 to [2.2.1](https://github.com/pocketpy/pocketpy/releases/tag/v2.2.1). Local edits to `.github/workflows` are kept.

- Renamed the `pyext` external to `pktpy_ext`, matching `pktpy_code` and `pktpy_repl`. Patches using `[pyext ...]` must be retyped. The help file is now `help/pktpy_ext.maxhelp` and the examples are in `examples/pktpy_ext/`.

- `pktpy` now has one inlet. The two proxy inlets only posted debug text.

- `pktpy_ext`: a script that sets neither `inlets` nor `outlets` now gets 1 of each. Previously it kept the counts of the last script loaded.

- `make test` also runs the pytest suite in `source/scripts/tests`, through `uv`.

- `exit()` raises `SystemExit` instead of quitting Max, in `pktpy` and `pktpy_ext`. pocketpy's builtin called C `exit()`.

- `pktpy` posts its trace messages (conversion, import, exec, eval) only with `@debug 1`. The parameter and name posts at object creation are removed.

- macOS externals export only `ext_main`. Before, `pktpy` and `pktpy_ext` exported pocketpy's symbols (821 and 908).

- README: documents all four externals, `self.inlet`, `make test`, the CI package, and timing and threads. It had the outlets reversed (the middle outlet is error, the right success), and its `eval 2 + 2` example ran only `2`; code is now quoted.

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

- `patchers/tests/test_api.maxpat` and `test_api_ext.maxpat` run `examples/tests/*.py` inside Max and show the totals. Most of the old test files only posted text; they now assert.

- `pktpy_api_test`: tests `api` against fake Max functions, with pocketpy's assertions and AddressSanitizer on. Runs in `make test` and in macOS CI.

- `pktpy_ext`: outlets send lists and messages: `self._outlets[0].list([1, 2])`, `.anything("note", 60, 100)`. `_outlets` is now a tuple of `api.Outlet`, replacing a separate class with only `int`, `float` and `bang`.

- `api.Dictionary("foo")` shares the dictionary of `[dict foo]`, creating it if needed. It holds a reference, so the data outlives the `[dict]`.

- `api.Dictionary.to_dict()` and `update(dict)` convert nested Python dicts and lists; `d[key]` also accepts dict, tuple and `None` (JSON null). `AtomArray.to_list()` converts nested items, which raised before.

- `api.Patcher.connect(src, outlet, dst, inlet)`, `disconnect` and `find(varname)`; `api.Box.varname`; `api.External.get_box()`. Max reports success for every connection, ignores a bad inlet or outlet, and connects boxes of different patchers. `connect` checks these and raises.

- `api.Hashtab.to_dict()` and `update(dict)`, `api.Linklist.to_list()` and `extend(items)`. Neither structure keeps types, so objects and Max's symbols come back as int pointers. `to_dict(cls)` and `to_list(cls)` wrap them, e.g. `patcher.get_boxes().to_list(api.Box)`. `api.Symbol` gains `wrap` and `pointer` for this. `wrap(pointer, owned=True)` frees a structure that Max returned for the caller to free.

- `api.send(name, *args)` sends to every `[receive name]`, and to bound names such as `dsp`.

- `api.ITM.tempo`, `api.clock_getftime()`, `sys_getsr()`, `sys_getblksize()` and `sys_getdspstate()` read the transport, scheduler and audio state. The tempo can be set.

- `api.this()`: the running `pktpy` or `pktpy_ext` object, as an `api.External`. It gives a script its own pointer and patcher, which `Buffer.ref_new`, `Outlet` and `Patcher.wrap` need. It raises `RuntimeError` in a `Clock`, `Qelem` or `defer` callback, where no object is running.

- `api.Buffer.read(start=0, count=None, channel=0)` and `write(values, start=0, channel=0)` transfer a range of one channel under a single lock. `peek` and `poke` lock for each sample.

- `api.Outlet`: `list` accepts a list or tuple, and `anything` accepts plain arguments. Both took only an `AtomArray`.

- `source/scripts/update_pocketpy.py`: updates the vendored pocketpy to a release tag. Locally edited files are merged with `git merge-file`; any conflict aborts before a file is written. Replaces `source/scripts/update.sh`, which overwrote local edits.

- `api.schedule(time, outlet, message, *args)` and `api.unschedule(outlet)` send messages at exact scheduler times. A C clock sends them, so with Overdrive on a busy main thread does not delay them; `api.Clock` callbacks wait for it. Times are absolute, because a delay would add the lateness of the code that computes it. `examples/pktpy_ext/sequencer.py` uses it.

- `[preset]` support. `api.preset_store(owner, message, *args)` saves a message that recall sends back; it always raised before. `pktpy_ext` calls the script's `preset` method when a slot is stored, and `pktpy` runs its new `@onpreset` code. Outside a store, `preset_store`, `preset_int` and `preset_set` raise, because Max ignores them. They also raise for ints over 32 bits, which Max cuts, and for more than 29 arguments, which overrun a buffer in Max.

- `pktpy_ext`: `[pattr]`, `[pattrstorage]` and `[autopattr]` store an object's value through the script's `getvalue` and `setvalue` methods. A script reports its own changes with `api.object_notify(ptr, "modified", 0)`. One value per object was chosen over named parameters, which would have to be added and removed as scripts reload.

- `pktpy_ext @thread scheduler` runs a script on the thread that delivers the message, so with Overdrive on a busy main thread does not delay it. `api.Clock` callbacks run there too. These objects share a second interpreter, guarded by a mutex; one interpreter for both threads would let a slow main-thread script block the scheduler. Calls that Max allows only on the main thread raise there.

- `api.Worker(source)` runs Python functions on a background thread and delivers results to a callback on the main thread: `worker.call("rms", samples, done=show)`. Arguments and results are copies, because each worker has its own interpreter. It adds what `pkpy.ComputeThread` lacks: queued calls, completion callbacks, console output, and safe release while a call runs.

### Removed

- `api.Person` and `api.print_args`: demo and debug code.

- `api.ITM.bbutoticsk`, a misspelling. Use `bbutoticks`.

- `api.SysThread`. Its thread could not run the callback: pocketpy cannot run one interpreter on two threads. Use `api.Worker`.

### Fixed

- `api.SysMutex.lock()` raises `RuntimeError` if the script already holds the mutex. Before, it waited for itself and froze Max.

- pocketpy: `pickle.loads` of a list of more than about 16,000 items, or a dict of more than 8,000, wrote past the end of the value stack and crashed. `dumps` now stores containers in parts of 256 items, and `loads` raises `ValueError` if the stack is full. Local edit to the vendored `pickle.c`.

- `pktpy_ext`: `reload` and `load` sent from the scheduler thread ran pocketpy there. They are now deferred to the main thread.

- `pktpy` and `pktpy_ext` objects are registered in the `box` namespace at creation. `object_post` and `object_error` register an unregistered object as `nobox`, and `[preset]` silently drops the state of such objects.

- `api.proxy_new`, `inlet_new`, `intin`, `floatin` and `api.Outlet(owner, type)` add inlets and outlets that the box shows and can connect. Before, the object gained them but the box did not: Max needs `dynlet_begin` and `dynlet_end` sent to the box around the change. New ones go on the right, where the SDK's `*_new` calls would renumber existing ones. `Inlet.delete()` frees proxies with `proxy_delete`, and proxies are freed with their object.

- `pktpy_ext`: `load` and `reload` of a script with other `inlets` or `outlets` counts change the box, for the same reason. `api.intin` and `floatin` inlets call the script's `in<n>` and `ft<n>` methods.

- Deleting a `pktpy` and creating another crashed Max. `pktpy_free` called `py_finalize`, but pocketpy's VM is process-wide and `py_initialize` aborts after a finalize. The VM now starts with the first instance and is finalized when Max quits.

- `pktpy` and `pktpy_ext` crashed when called from the scheduler thread, e.g. from a `metro` with Overdrive on. pocketpy's VM pointer is thread-local and set only on the main thread. Such calls are now deferred to the main thread with `defer_low`, except with `@thread scheduler`, so their output comes later than the triggering event.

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

- `print`, `api.post`, `api.error` and `External.post` passed their text to Max as a format string, so a `%` printed garbage or crashed.

- `api`: calls that crashed. `AtomArray.to_list()` and `Object.getattr()` of a multi-value attribute overwrote the list they were filling. 21 error paths returned failure without raising, which crashed even inside `try`. `Atom(True)` read an instance as a type. `Qelem` wrote to slots it had not allocated and kept a pointer into the argument stack, so its callback never ran.

- `api`: ownership. `Patcher.get_boxes()` and `get_lines()` returned a `Linklist` that frees its items, so collecting it would delete the patch's boxes and cords; `Linklist` no longer frees items. Collecting an `Inlet` deleted the inlet. A failed `Dictionary.read()` left a freed pointer. A nested `Dictionary` or `AtomArray` now keeps its parent alive, and storing one that another dictionary owns stores a copy. `Table` fetches its storage on each access, since a resize moves it.

- `api`: a nested `Dictionary` or `AtomArray` held in Python pointed at freed memory once its entry was replaced, deleted or cleared. It now raises `RuntimeError`. Storing a dictionary inside itself raises `ValueError`.

- `pktpy_ext`: `_outlets` kept pointers to freed outlets after a delete, or a reload with fewer outlets. A running `api.Clock` could then send to one. The old script's outlets now raise `RuntimeError`.

- `pktpy_ext`: after a script used `@api.external`, a later script that named its class `External` ran the first script's class. `@api.external` stores the class in a global that was never cleared. A script with no class now fails to load instead of running another script's.

- `pktpy_ext`: a script that raised while loading left its exception set, as described for `pktpy` above.

- `pktpy`: `eval` of a number, string, bool or list banged the success outlet twice.

- README, help and reference said `pktpy` and `pktpy_ext` share one interpreter. Each links its own pocketpy, so each has its own `__main__`.

- `api.Outlet` rejected every call: its argument counts left out `self`, as did `AtomArray.to_ints`, `to_floats`, `to_symbols` and `to_text`. `Outlet()` and `Outlet.wrap(ptr)` now work as `test_outlet.py` describes.

- `api`: type tests used `py_checktype`, which raises on a mismatch. `AtomArray.append(2)`, `Symbol == str` and some `Dictionary` assignments succeeded with a `TypeError` left pending, and equal Symbols compared unequal.

- `api`: an int passed for a float was read as raw bits, about 0. This affected `set_rect`, `send_float`, `Outlet.float` and the `ITM` conversions. `Buffer.poke` and `Dictionary.getfloat` defaults also accept ints now.

- `api.Buffer` kept using a `buffer~` after it was deleted or replaced. A reference learns of this through its owner's `notify` method, which neither external had. Deleting the owner now also releases its references. `ref_new` raises `ValueError` for an owner of another class, since that object cannot forward notifications.

- `api.Buffer.peek` and `poke` checked the frame index before locking, so a resize in between could put it out of bounds. They now check under the lock.

- `f(*items)` with more than 64 arguments could crash Max. pocketpy 2.2.1 unpacked them into a 64-slot buffer without a bounds check. The vendored copy now unpacks onto the value stack, and raises `RecursionError` when that is full (about 8000 arguments). Edited: `ceval.c`, `vm.c`. Reported upstream as [pocketpy#597](https://github.com/pocketpy/pocketpy/issues/597).

- `int(x)` and `float(x)` raised `TypeError` for an object with `__int__` or `__float__`, including `api.Atom`. The vendored pocketpy now calls them (`py_number.c`). `int(atom)` is `int(atom.value)`, so a symbol that is not a number raises; `atom.getlong()` still returns 0.

- `api.Hashtab.wrap` and `api.Linklist.wrap` with the object's own pointer freed it and kept using it.

- `str(api.Atom(42))` returned an empty string; every atom was read as a symbol.

- `api.Hashtab.clear()` always raised in Max 9.2, where `hashtab_clear` returns non-zero after clearing. It now checks the size.

- `api.Hashtab`: a stored 0 raised `KeyError` and floats were truncated. str and float values are now stored as atoms, because a hashtab keeps no type.

- `api`: `PATH_*` and `SYSFILE_*` were set in `__main__` instead of `api`. `sysfile_readtextfile` always returned `""`. `External.get_outlet_middle` and `get_outlet_right` returned the object itself. `Buffer.getinfo()` ended with three literal strings. `Patcher.count()`, `get_boxes()` and `get_lines()` walked the patch with messages the SDK does not document. `Box.get_rect` and `set_rect` passed no view to functions that need one; they now use the patching rect. `ITM(ptr)` needed a dummy second argument.

- `api.preset_store` raises `RuntimeError`. It read C varargs that Python cannot supply; use `preset_int` or `preset_set`.

## [0.0.1]

- Added `pktpy2_import`

- Added basic methods

- Added `pktpy2.maxhelp`

- Created new external from backwards incompatible pocketpy version 2.0.5
