# TODO

## 0.4.0

- [ ] Open `pktpy_code` instead of `jed` when `pktpy` or `pktpy_ext` is double-clicked. See [`docs/dev/double-click.md`](docs/dev/double-click.md).
  - [ ] First, test in Max: does the box receive Cmd-S, and does the close button close without a dialog?

  - [ ] Shared editor window for both externals, with `jed` as the fallback.

  - [ ] Cmd-S and "Save to .py" save through the owner. The menu item needs a change in `mx-code`.

  - [ ] Test on Windows.

- [ ] Free the editor window when `pktpy` or `pktpy_ext` is deleted. Neither does so now.

- [ ] `pktpy_code`: turn `@statusbar` off by default when `PYC_LSP` is off. The bar shows only language-server messages, so it is always empty in the default build. Alternative: show Python syntax errors in it. Then update `pktpy_code.maxref.xml`.

## Critical

## High

## Medium

- [ ] Extend `pattr` support. `pktpy_ext` has one value per object (`getvalue`, `setvalue`), tested in `examples/tests/test_pattr.py`.
  - [ ] Named parameters: let a `pktpy_ext` script declare attributes, added per instance with `object_addattr`. Check that `[pattr]` can bind to each one, and that they survive a script reload.

  - [ ] `pktpy`: decide whether it needs a value.

  - [ ] Add a `pattr` tab to `pktpy_ext.maxhelp`.

## Low
