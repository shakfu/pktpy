# TODO

## 0.4.0

- [ ] Open `pktpy_code` instead of `jed` when `pktpy` or `pktpy_ext` is double-clicked. See [`docs/dev/double-click.md`](docs/dev/double-click.md).
  - [x] First, test in Max: does the box receive Cmd-S, and does the close button close without a dialog? Yes to both, on macOS.

  - [x] Shared editor window for both externals, with `jed` as the fallback.

  - [x] Buttons, Cmd-S and the context menu save through the owner. Needs the new `mx-code`: commit it first, then the submodule.

  - [ ] Try it by hand on macOS: the tests called the box's key and mouse handlers directly.

  - [ ] Test on Windows.

- [x] Free the editor window when `pktpy` or `pktpy_ext` is deleted.

- [ ] `pktpy_code` in a patch: turn `@statusbar` off by default when `PYC_LSP` is off, as in the double-click window. The bar shows only language-server messages, so it is always empty in the default build. Alternative: show Python syntax errors in it. Then update `pktpy_code.maxref.xml`.

## Critical

## High

## Medium

- [ ] Extend `pattr` support. `pktpy_ext` has one value per object (`getvalue`, `setvalue`), tested in `examples/tests/test_pattr.py`.
  - [ ] Named parameters: let a `pktpy_ext` script declare attributes, added per instance with `object_addattr`. Check that `[pattr]` can bind to each one, and that they survive a script reload.

  - [ ] `pktpy`: decide whether it needs a value.

  - [ ] Add a `pattr` tab to `pktpy_ext.maxhelp`.

## Low
