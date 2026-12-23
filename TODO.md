# TODO

## Critical

## High

## Medium

- [ ] Extend `pattr` support. `pktpy_ext` has one value per object (`getvalue`, `setvalue`), tested in `examples/tests/test_pattr.py`.
  - [ ] Named parameters: let a `pktpy_ext` script declare attributes, added per instance with `object_addattr`. Check that `[pattr]` can bind to each one, and that they survive a script reload.
  - [ ] `pktpy`: decide whether it needs a value. All `pktpy` objects share one set of globals.
  - [ ] Add a `pattr` tab to `pktpy_ext.maxhelp`.

## Low
