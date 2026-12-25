# Implementation Notes

For maintainers of the C code. The Python API is in `api_reference.md`.

## Layout

- `source/projects/pktpy/api/api_*.h`: one header per wrapped type or feature. A header comment states its design.
- `source/projects/pktpy/pktpy_api.h`: module functions, and `api_module_initialize()`, which binds everything. Both `pktpy` and `pktpy_ext` include it.
- `pktpy` and `pktpy_ext` each link their own pocketpy, so they share no interpreter.
- `object_module.c`: the module that holds an object's globals. The `_pktpy_ext_inst_*` instances and the class marked by `@api.external` are in `__main__`, which no object's code uses.
- `vm_timeout.c` (`@timeout`) and `builtin_modules.c` form the `pktpy_vm` library in the top `CMakeLists.txt`. `vm_timeout.c` sets a field of pocketpy's internal `VM` struct: check `watchdog_info` in `vm.h` and `ceval.c` after a pocketpy update.
- The modules in `source/projects/pktpy/modules/` run in pocketpy and CPython. Their tests run in both; `clocking` gets a fake `api` there. `modules_c/` has their C variants, `_clocking`, `_music` and `_sequencer`: change both together. In C, call `vm_timeout_check()` in each loop whose length depends on the arguments, or `@timeout` cannot stop it. `make test` runs the same tests on both and compares their results. See `docs/dev/modules_in_c.md`. To add a module, name it in `builtin_modules.c`, the top `CMakeLists.txt` and `source/projects/pktpy/CMakeLists.txt`.
- Tests in Max that use qelems, workers or `defer` time out while Max shows a modal dialog. After a crash or a `kill`, Max asks at the next launch whether to restore its windows: answer it before running the tests, and quit Max instead of killing it.
- A pocketpy closure sees only the locals that are set before its `def`.
- Local edits to the vendored pocketpy are listed in `CHANGELOG.md`. `source/scripts/update_pocketpy.py` keeps them.

## pocketpy C API rules

Each of these has caused a bug here.

- `argc` includes `self`. In a method, `argv[0]` is `self` and the first argument is `argv[1]`.
- A function that returns false must have raised. Otherwise the call crashes, even inside `try`.
- After a failed call from C, use `py_printexc()` and `py_clearexc(p0)`, with `p0 = py_peek(0)` taken before the call.
- `py_checktype()` raises on a mismatch. To test a type, use `py_istype()`.
- `bool` is not `int`, and `py_tofloat()` does not convert an int. Use `py_castfloat()`.
- `py_retval()` is one shared slot. Push a result before the next call.
- `py_getreg()` has 14 registers and does not check the index. Pass arguments on the stack.
- `argv` points into the stack. Do not keep it after the function returns; copy to a slot or a global.
- `py_newobject()` does not zero its userdata. A destructor gets the userdata, not the object.
- `py_setglobal()` can move the globals. Look up a `py_GlobalRef` again after it.
- Error formats have no `%ld`. Use `%i` for `py_i64` and `%d` for `int`.
- An interpreter runs on one thread at a time, and the current one is thread-local. See `api_vm.h`.

## Max rules

- Adding or removing inlets and outlets on a live object needs `dynlet_begin` and `dynlet_end` sent to its box. See `api_dynlet()`.
- `object_post()` registers an unregistered object as `nobox`, and `[preset]` then ignores it. Register in `box` first.
- Most patcher, box and file calls are for the main thread only. Guard them with `API_MAIN_THREAD_ONLY()`.
- Pass text to `post()` as `post("%s", text)`.
- Ad-hoc sign a hand-built `.mxo` as the last step. Max does not load one with an invalid signature.

## Tests

- `make test` runs the C tests against fake Max functions (`source/projects/pktpy/tests/api_test.c`) and the Python tool tests.
- `patchers/tests/` runs `examples/tests/*.py` inside Max.
