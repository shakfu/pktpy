# CHANGELOG

## [Unreleased]

### Fixed

- Deleting a `pktpy` or `pktpy_ext` with an open editor left the editor open, attached to a deleted object. The editor now closes and its unsaved edits are discarded, with a warning in the Max console.

- `pktpy_ext`: after `load`, an open editor saved the old script's text over the new script. It now saves to the file it was opened from.

### Added

- `@file` for `pktpy`: a file to read into the editor when the patch opens. Load and Save As in the editor set it, so save the patch to keep it. It does not run the code, since opening a patch should not have side effects; use `[loadbang]` and `run`.

### Changed

- Double-clicking `pktpy` or `pktpy_ext` opens a `pktpy_code` editor, with Python highlighting, in place of Max's text editor, which cannot highlight Python. Max's editor still opens if `pktpy_code` is missing.

- The editor has buttons: Save (or Save As), Load, Revert and Run for `pktpy`; Save and Revert for `pktpy_ext`, which reloads on Save. Cmd-S saves; before, it did nothing. **In `pktpy`, Save writes to the file that `read` or Load read.** Without a file, the button is Save As.

- Closing the editor no longer runs `pktpy` code that Run has just run, or reloads a `pktpy_ext` script that was not edited: a reload resets the script's state.

## [0.3.0] - 2026-12-26

### Fixed

- `pktpy_ext.maxhelp` said that all `pktpy_ext` objects share one `__main__`.

- The release package lacked `docs/api/` and `docs/quick_reference.md`, which its documents link to.

- The reference pages of `pktpy_code` and `pktpy_repl` lacked 13 attributes, among them `@snippets`, `@autoload` and `@savehistory`.

### Changed

- `import clocking`, `import music` and `import sequencer` now find the built-in module before a file of that name. **Rename such a file if you import it.** A script that is loaded by name, such as `[pktpy_ext sequencer.py]`, is not affected.

- `examples/pktpy_ext/sequencer.py` uses `clocking` and `sequencer`. It adds `swing` and `follow` messages, and a duration to each pitch and velocity list.

### Added

- `clocking`, a built-in module: `Metro` calls a function on each step, 100 ms early, so that `api.schedule` can send on time. It has swing and can follow the transport.

- `sequencer`, a built-in module: `Pattern` holds pitches, chords and rests, with velocity, gate, chance and repeats; `euclid` makes Euclidean rhythms. It sends durations, so `[makenote]` ends the notes when the sequence stops.

- `music`, a built-in module: scales, chords, roman numerals, voice leading and note names. Note names follow Max, so `C3` is 60.

- `_clocking`, `_music` and `_sequencer`, C variants of the three modules, usually 3 to 20 times faster. They give the same results, work together with the Python ones, and stop at `@timeout`. The names follow CPython, but `clocking` does not use `_clocking` by itself: with the default lookahead, C does not play more evenly. `docs/dev/modules_in_c.md` has the measurements.

- `@timeout <ms>` for `pktpy` and `pktpy_ext` stops code that runs longer, so that an endless loop does not hang Max. A thread triggers pocketpy's watchdog at the deadline; the watchdog's own limit makes code 60 times slower, and on macOS it counts the CPU time of all of Max's threads.

- `run_tests('bench_clocking')` measures the timing of `clocking` and `_clocking` in Max (repository only).

- `docs/api_reference.md` lists the built-in modules. `examples/pktpy_ext/life.py` and `patchers/pktpy_ext/life.maxpat` use `array2d`, `easing` and `music`.

## [0.2.0] - 2026-12-25

### Fixed

- Every `pktpy` object ran in one `__main__`, and every `pktpy_ext` script in another, so two scripts with a helper of the same name overwrote each other's. Each object now has its own globals, cleared when it is deleted; `pktpy_repl` uses those of the `pktpy` it links to. **Patches that define a name in one object and use it in another need `@namespace`.**

- `name = 'abc'` sent to `pktpy` renamed the object to `=`, and other attributes had the same fault. An assignment to an attribute's name now runs as code; `name abc` still sets the attribute, as Max objects do.

- The release package lacked `patchers/pktpy` and `docs/api_reference.md`, which the README refers to.

### Changed

- `api` is read-only: assigning or deleting an attribute raises `AttributeError`. All objects in an interpreter share the module, so an assignment in one changed it for all.

### Added

- `@namespace <name>`, or `@ns`, for `pktpy` and `pktpy_ext`: objects with the same name share globals. A name rather than an on/off switch, so that unrelated patches can each share without colliding. It is fixed at creation, because functions keep the module they were defined in.

  ```text
  [pktpy @namespace synth]
  ```

## [0.1.0] - 2026-12-25

### Changed

- Updated vendored pocketpy from 2.2.0 to [2.2.1](https://github.com/pocketpy/pocketpy/releases/tag/v2.2.1). Local edits to `.github/workflows` are kept.

- Renamed the `pyext` external to `pktpy_ext`, matching `pktpy_code` and `pktpy_repl`. Patches using `[pyext ...]` must be retyped. The help file is now `help/pktpy_ext.maxhelp` and the examples are in `examples/pktpy_ext/`.

- `pktpy` now has one inlet. The two proxy inlets only posted debug text.

- `pktpy_ext`: a script that sets neither `inlets` nor `outlets` now gets 1 of each. Previously it kept the counts of the last script loaded.

- `make test` also runs the pytest suite in `source/scripts/tests`, through `uv`.

- `exit()` raises `SystemExit` instead of quitting Max, in `pktpy` and `pktpy_ext`. pocketpy's builtin called C `exit()`.

- `pktpy` posts its trace messages (conversion, import, exec, eval) only with `@debug 1`. The parameter and name posts at object creation are removed.

- macOS externals export only `ext_main`. Before, `pktpy` and `pktpy_ext` exported pocketpy's symbols (821 and 908).

- README: documents all four externals, `self.inlet`, `make test`, the CI package, and timing and threads. It had the error and success outlets reversed.

### Added

- `pktpy_code`: code editor for `[pktpy]`, copied from mx-code-adapters' `py_code` and renamed because Max class names are global. It is built without language-server support: Python language servers complete against CPython, not pocketpy.

- `pktpy_repl`: interactive console for `[pktpy]`, copied from py's `py_repl`. It reaches a `pktpy` by `@name`; the first one without a name is `__main__`. Running code cannot be interrupted.

- `source/scripts/sync_upstream.py` (`make sync-check`, `make sync`) merges upstream commits into `pktpy_code`, `pktpy_repl` and their grammars. The merge is three-way, so renames and local edits survive, and a conflict aborts before any file is written.

- CI: `.github/workflows/build.yml` builds and tests on macOS (universal) and Windows.

- CI: a `package` job merges both platforms' externals with the help, examples and reference pages into one Max package, the `pktpy-package` artifact. It is a `.tar.gz` because that keeps `.mxo` file modes.

- Assist strings for the inlets and outlets of `pktpy` and `pktpy_ext`.

- Reference pages for all four externals in `docs/refpages/pktpy/`.

- Help: `pktpy_ext.maxhelp` and `pktpy.maxhelp` are rewritten to cover every message and outlet. `examples/pktpy/hello.py` serves the files tab.

- Regression patches in `patchers/tests/`: two instances, Overdrive, `api.Clock`, and a Clock free-versus-tick stress test.

- `patchers/tests/test_api.maxpat` and `test_api_ext.maxpat` run `examples/tests/*.py` inside Max and show the totals. Most of the old test files only posted text; they now assert.

- `pktpy_api_test`: tests `api` against fake Max functions, with pocketpy's assertions and AddressSanitizer on. Runs in `make test` and in macOS CI.

- `pktpy_ext`: outlets send lists and messages: `self._outlets[0].list([1, 2])`, `.anything("note", 60, 100)`. `_outlets` is now a tuple of `api.Outlet`, replacing a separate class with only `int`, `float` and `bang`.

- `api.Dictionary("foo")` shares the dictionary of `[dict foo]`, creating it if needed. It holds a reference, so the data outlives the `[dict]`.

- `api.Dictionary.to_dict()` and `update(dict)` convert nested Python dicts and lists; `d[key]` also accepts dict, tuple and `None` (JSON null). `AtomArray.to_list()` converts nested items, which raised before.

- `api.Patcher.connect(src, outlet, dst, inlet)`, `disconnect` and `find(varname)`; `api.Box.varname`; `api.External.get_box()`. `connect` raises for a bad inlet or outlet, or boxes of different patchers; Max itself reports success for these.

- `api.Hashtab.to_dict()` and `update(dict)`, `api.Linklist.to_list()` and `extend(items)`. Neither structure keeps types, so objects and symbols come back as int pointers; `to_dict(cls)` and `to_list(cls)` wrap them, e.g. `patcher.get_boxes().to_list(api.Box)`. `wrap(pointer, owned=True)` frees a structure that Max returned for the caller to free.

- `api.send(name, *args)` sends to every `[receive name]`, and to bound names such as `dsp`.

- `api.ITM.tempo`, `api.clock_getftime()`, `sys_getsr()`, `sys_getblksize()` and `sys_getdspstate()` read the transport, scheduler and audio state. The tempo can be set.

- `api.this()`: the running `pktpy` or `pktpy_ext` object, as an `api.External`. It gives a script its own pointer and patcher, which `Buffer.ref_new`, `Outlet` and `Patcher.wrap` need. It raises `RuntimeError` in a `Clock`, `Qelem` or `defer` callback, where no object is running.

- `api.Buffer.read(start=0, count=None, channel=0)` and `write(values, start=0, channel=0)` transfer a range of one channel under a single lock. `peek` and `poke` lock for each sample.

- `api.Outlet`: `list` accepts a list or tuple, and `anything` accepts plain arguments. Both took only an `AtomArray`.

- `source/scripts/update_pocketpy.py`: updates the vendored pocketpy to a release tag. Locally edited files are merged with `git merge-file`; any conflict aborts before a file is written. Replaces `source/scripts/update.sh`, which overwrote local edits.

- `api.schedule(time, outlet, message, *args)` and `api.unschedule(outlet)` send messages at exact scheduler times. With Overdrive on, a busy main thread does not delay them, as it does `api.Clock` callbacks. Times are absolute, because a delay would add the lateness of the code that computes it. See `examples/pktpy_ext/sequencer.py`.

- `[preset]` support. `api.preset_store(owner, message, *args)` saves a message that recall sends back. `[preset]` calls the script's `preset` method in `pktpy_ext`, and runs the `@onpreset` code in `pktpy`. The calls raise where Max fails silently: outside a store, for ints over 32 bits, and for more than 29 arguments, which overrun a buffer in Max.

- `pktpy_ext`: `[pattr]`, `[pattrstorage]` and `[autopattr]` store an object's value through the script's `getvalue` and `setvalue` methods. A script reports its own changes with `api.object_notify(ptr, "modified", 0)`. One value per object was chosen over named parameters, which would have to be added and removed as scripts reload.

- `pktpy_ext @thread scheduler` runs a script on the thread that delivers the message, so with Overdrive on a busy main thread does not delay it. `api.Clock` callbacks run there too. These objects share a second interpreter, guarded by a mutex; one interpreter for both threads would let a slow main-thread script block the scheduler. Calls that Max allows only on the main thread raise there.

- `api.Worker(source)` runs Python functions on a background thread and delivers results to a callback on the main thread: `worker.call("rms", samples, done=show)`. Arguments and results are copies, because each worker has its own interpreter. It adds what `pkpy.ComputeThread` lacks: queued calls, completion callbacks, console output, and safe release while a call runs.

- `api.Database.query(sql, params)` puts the values of a list or tuple in place of each `?`, escaped: `db.query("SELECT * FROM notes WHERE title = ?", [title])`. Max's database API cannot bind values, so they are written into the SQL as literals.

- `examples/pktpy_ext/arpeggiator.py`, for `@thread scheduler`, and a "timing" tab in `pktpy_ext.maxhelp` that plays it and `sequencer.py`.

- `examples/pktpy_ext/euclidean.py`, and a "euclidean" tab that plays it next to the same rhythm made of Max objects. `docs/dev/timing.md` compares their timing, measured with `patchers/tests/test_timing.maxpat`.

- `patchers/pktpy_ext/arpeggiator.maxpat`, playable from a keyboard and in time with Max's transport, and `euclidean.maxpat`, a drum pattern of three `euclidean.py` rhythms.

- `pktpy_ext @autowatch 1` reloads the script when its file is saved, in `pktpy_code @file` or any other editor; see `patchers/pktpy_ext/live_edit.maxpat`. Sending code from `pktpy_code` through a patch cord was rejected: the running script could then differ from its file.

- `pktpy`: `eval` and `exec` are optional, as in `py`. `2 + 2` outputs 4 and `x = 1` runs as a statement. The code is compiled first to choose between the two, so nothing runs twice. Misspelled messages now give a Python error instead of "doesn't understand".

- `pktpy @call <function>` calls a Python function with the numbers it receives, one argument per number, and outputs the result: `[pktpy @call snap]`. The function is called directly, because generated code would be compiled again for every number. One call takes at most 1024 numbers. See `patchers/pktpy/call.maxpat`, which uses `examples/pktpy/note_functions.py`, and the "call" tab in `pktpy.maxhelp`.

- `patchers/pktpy/api.maxpat` and `examples/pktpy/api_demo.py` demonstrate the `api` module: console, `dict`, `buffer~`, `Clock`, `schedule`, `Worker`, patcher scripting, and audio and transport state.

### Removed

- `docs/`: 12 finished plans, designs and status notes. The pocketpy and Max C API rules worth keeping are in `docs/implementation_notes.md`.

- `api.Person` and `api.print_args`: demo and debug code.

- `api.ITM.bbutoticsk`, a misspelling. Use `bbutoticks`.

- `api.SysThread`. Its thread could not run the callback: pocketpy cannot run one interpreter on two threads. Use `api.Worker`.

### Fixed

- `pktpy`: setting `@name` in an open patch cut the object off from its patch cords, because Max drops them when an object is registered again. The name now belongs to a separate handle, which `pktpy_repl` looks up, so the two externals must be updated together. If two objects have the same name, the first keeps it.

- `pktpy`: `eval` and `exec` take unquoted code. `eval 2 + 2` ran only `2`, and `eval 42` was an error.

- `pktpy_ext`: after a failed `load`, the editor saved the running script over the file that failed to load.

- `pktpy_ext`: closing the editor after shortening a script left the end of the old text in the file. If the file cannot be written, the editor now posts an error instead of reloading the old script.

- `api.sysfile_read` returned binary data as an invalid `str`, and indexing one made pocketpy abort, which quits Max. It now raises `ValueError` for text that is not UTF-8; the new `api.sysfile_readbytes` returns `bytes`, and `sysfile_write` accepts them. Both read functions return what remains near the end of the file instead of raising. Zero bytes no longer cut the data short.

- `api.path_createsysfile` empties an existing file. Before, writing a shorter text left the end of the old one.

- `api.SysMutex.lock()` raises `RuntimeError` if the script already holds the mutex. Before, it waited for itself and froze Max.

- pocketpy: `pickle.loads` of a list of more than about 16,000 items, or a dict of more than 8,000, wrote past the end of the value stack and crashed. `dumps` now stores containers in parts of 256 items, and `loads` raises `ValueError` if the stack is full. Local edit to the vendored `pickle.c`.

- `pktpy_ext`: `reload` and `load` sent from the scheduler thread ran pocketpy there. They are now deferred to the main thread.

- `pktpy` and `pktpy_ext` objects are registered in the `box` namespace at creation. `object_post` and `object_error` register an unregistered object as `nobox`, and `[preset]` silently drops the state of such objects.

- `api.proxy_new`, `inlet_new`, `intin`, `floatin` and `api.Outlet(owner, type)` add inlets and outlets that the box shows and can connect. Before, the object gained them but the box did not. New ones go on the right, so existing cords stay.

- `pktpy_ext`: `load` and `reload` of a script with other `inlets` or `outlets` counts change the box, for the same reason. `api.intin` and `floatin` inlets call the script's `in<n>` and `ft<n>` methods.

- Deleting a `pktpy` and creating another crashed Max. The interpreter was finalized with the object, and pocketpy cannot start again after that. It is now finalized when Max quits.

- `pktpy` and `pktpy_ext` crashed when called from the scheduler thread, e.g. from a `metro` with Overdrive on, where pocketpy has no interpreter set. Such calls are now deferred to the main thread, so their output comes later than the triggering event. `@thread scheduler` avoids this.

- `api.Clock` was unusable: `__init__` checked the wrong argument count, the callback pointer was stale by the time of the tick, and the destructor corrupted memory, as did `api.Outlet`'s. Callbacks now run on the main thread, or on the scheduler thread with `@thread scheduler`.

- `eval` of a list or tuple output an empty list: iterating overwrote the result. Floats in it would have come out as 1.0, and bools were dropped; bools now output 0 or 1.

- Getting `@name` could return an unset atom: the name was written only when Max passed no buffer.

- The first `pktpy` of a session posted `class_attr_addattr: error, class pktpy does not have attr name`: the label was set before the attribute was declared.

- Windows: ints from `eval` were truncated to 32 bits through `long`, and the `__repr__` of `Atom`, `Dictionary`, `Hashtab` and `Linklist` printed 64-bit values with `%ld`.

- `pktpy_ext`: `reload` and `load` removed the second outlet. Only the difference in count is now added or removed, so unchanged outlets keep their patch cords. A script that fails to load leaves the object as it was.

- `pktpy_ext`: a script could not tell its inlets apart. During a call, `self.inlet` is now the inlet the message came in on (0 is the left), as `inlet` is in `js`. An extra argument was rejected because it would break every existing script.

- `pktpy_ext`: a message with more than 3 arguments corrupted pocketpy's VM, because arguments overran its 14 registers. Up to 255 are now accepted.

- `pktpy`: `exec` or `eval` with no argument read past the message, and `exec 42` ran an empty string and reported success. Both now post an error and bang the error outlet. With more than one atom, a warning says only the first is run.

- `pktpy` and `pktpy_ext`: code that raised left its exception pending and its values on the stack. The next error then aborted in a debug build, and overwrote the stale state in release. `run` and `import` now also print a traceback.

- `api.defer` and `api.defer_low` could not work: they kept pointers that were stale by the time the call ran. The signature is `api.defer(owner_ptr, callback, *args)`, which calls `callback(*args)` and covers both earlier forms.

- `pktpy`: `execfile` leaked its file buffer on every call, and ran a NULL buffer when the file could not be opened. It now frees the buffer and reports the file as unopenable.

- `pktpy`: `eval` of `None` posted an error, so every side-effect call such as `eval "api.post('hi')"` did. Success now means the code ran without raising. `None` outputs nothing; a `dict` or other value with no Max form posts a warning.

- `print`, `api.post`, `api.error` and `External.post` passed their text to Max as a format string, so a `%` printed garbage or crashed.

- `api`: calls that crashed. `AtomArray.to_list()` and `Object.getattr()` overwrote the list they were filling. 21 error paths returned failure without raising, which crashed even inside `try`. `Atom(True)` read an instance as a type. `Qelem` wrote to slots it had not allocated, and its callback never ran.

- `api`: ownership. Collecting the result of `Patcher.get_boxes()` or `get_lines()` would delete the patch's boxes and cords, and collecting an `Inlet` deleted the inlet. A nested `Dictionary` or `AtomArray` now keeps its parent alive; storing one that another dictionary owns stores a copy. A failed `Dictionary.read()` left a freed pointer.

- `api`: a nested `Dictionary` or `AtomArray` held in Python pointed at freed memory once its entry was replaced, deleted or cleared. It now raises `RuntimeError`. Storing a dictionary inside itself raises `ValueError`.

- `pktpy_ext`: `_outlets` kept pointers to freed outlets after a delete, or a reload with fewer outlets. A running `api.Clock` could then send to one. The old script's outlets now raise `RuntimeError`.

- `pktpy_ext`: after a script used `@api.external`, a later script that named its class `External` ran the first script's class. A script with no class now fails to load instead of running another script's.

- `pktpy`: `eval` of a number, string, bool or list banged the success outlet twice.

- README, help and reference said `pktpy` and `pktpy_ext` share one interpreter. Each links its own pocketpy, so each has its own `__main__`.

- `api.Outlet` rejected every call: its argument counts left out `self`, as did `AtomArray.to_ints`, `to_floats`, `to_symbols` and `to_text`. `Outlet()` and `Outlet.wrap(ptr)` now work as `test_outlet.py` describes.

- `api`: type tests used `py_checktype`, which raises on a mismatch. `AtomArray.append(2)`, `Symbol == str` and some `Dictionary` assignments succeeded with a `TypeError` left pending, and equal Symbols compared unequal.

- `api`: an int passed for a float was read as raw bits, about 0. This affected `set_rect`, `send_float`, `Outlet.float` and the `ITM` conversions. `Buffer.poke` and `Dictionary.getfloat` defaults also accept ints now.

- `api.Buffer` kept using a `buffer~` after it was deleted or replaced, because neither external forwarded Max's notification. `ref_new` raises `ValueError` for an owner of another class, since that object cannot forward it.

- `api.Buffer.peek` and `poke` checked the frame index before locking, so a resize in between could put it out of bounds. They now check under the lock.

- `f(*items)` with more than 64 arguments could crash Max: pocketpy unpacked them into a 64-slot buffer without a bounds check. The vendored copy (`ceval.c`, `vm.c`) now takes about 8000 and then raises `RecursionError`. Reported as [pocketpy#597](https://github.com/pocketpy/pocketpy/issues/597).

- `int(x)` and `float(x)` raised `TypeError` for an object with `__int__` or `__float__`, including `api.Atom`. The vendored pocketpy now calls them (`py_number.c`). `int(atom)` is `int(atom.value)`, so a symbol that is not a number raises; `atom.getlong()` still returns 0.

- `api.Hashtab.wrap` and `api.Linklist.wrap` with the object's own pointer freed it and kept using it.

- `str(api.Atom(42))` returned an empty string; every atom was read as a symbol.

- `api.Hashtab.clear()` always raised in Max 9.2, where `hashtab_clear` returns non-zero after clearing. It now checks the size.

- `api.Hashtab`: a stored 0 raised `KeyError` and floats were truncated. str and float values are now stored as atoms, because a hashtab keeps no type.

- `api`: `PATH_*` and `SYSFILE_*` were set in `__main__` instead of `api`. `sysfile_readtextfile` always returned `""`. `External.get_outlet_middle` and `get_outlet_right` returned the object itself. `Buffer.getinfo()` ended with three literal strings. `Box.get_rect` and `set_rect` now use the patching rect. `ITM(ptr)` needed a dummy second argument.

## [0.0.1]

- Added `pktpy2_import`

- Added basic methods

- Added `pktpy2.maxhelp`

- Created new external from backwards incompatible pocketpy version 2.0.5
