# pktpy -- pocketpy externals for Max/MSP

A lightweight Python 3.x interpreter for Max/MSP, built with [pocketpy](https://github.com/pocketpy/pocketpy) v2.2.1.

> pocketpy is a small Python 3.x interpreter written in C11, designed for embedding in games and other C/C++ applications. The core interpreter has no third-party dependencies.

## Overview

`pktpy` runs Python inside Max. Use it to compute values in a message box, write Max objects as Python classes, and script patches. The interpreter is built into the externals, so no Python installation is needed.

There are four externals:

| External | What it does | Use it to |
|-|-|-|
| `pktpy` | Runs Python code sent as messages or loaded from a file | Evaluate expressions, transform numbers and lists, script the patch |
| `pktpy_ext` | Turns a Python class into a Max object, as `js` does for JavaScript | Write objects with their own inlets, outlets and state, such as sequencers |
| `pktpy_code` | Code editor in the patch, with Python highlighting | Write and run code beside the objects it controls |
| `pktpy_repl` | Interactive Python console in the patch | Try code and inspect the variables of a running `pktpy` |

### Features

- **Python in messages:** `[2 + 2(` sent to `pktpy` outputs `4`. Python lists come out as Max lists.

- **Functions as objects:** `[pktpy @call snap]` passes incoming numbers to your Python function `snap` and outputs the result.

- **Live coding:** redefine a function while the patch runs, or reload a `pktpy_ext` script each time its file is saved.

- **Access to Max:** the `api` module reads and writes buffers, tables and dictionaries, sends messages to named objects, and creates and connects boxes in a patcher.

- **Saved state:** scripts work with `[preset]`, `[pattr]` and `[pattrstorage]`.

- **Timing:** scripts can schedule output ahead of time or run on Max's scheduler thread.

- **Music theory:** the built-in `music` module has 29 scales, chords, roman numerals and voice leading. `music.snap(61.3, 'C')` gives `62`.

- **Sequencing:** the built-in `clocking` module calls a function on each step, early enough to send on time, and can follow Max's transport. `sequencer` has patterns with chords, rests, chance and repeats, and Euclidean rhythms. Both, and `music`, also come in faster C versions.

- **Protection from endless loops:** `@timeout 500` stops code that runs longer than 500 ms.

- **Background work:** `api.Worker` runs long computations without blocking Max.

- **Separate or shared variables:** each object has its own global names, or shares them with objects you choose.

pocketpy implements a subset of Python 3 and its standard library; "Built-in Modules" in `docs/api_reference.md` lists the modules. It cannot load CPython packages such as `numpy`.

To start, open `help/pktpy.maxhelp`. `patchers/pktpy/api.maxpat` demonstrates the `api` module, `docs/api_reference.md` describes all of it, and `examples/pktpy_ext/` has a sequencer, an arpeggiator and a Euclidean rhythm generator.

## Usage in Max

Each external has a help patch (`help/`) and a reference page (`docs/refpages/pktpy/`).

### `pktpy`

```text
[2 + 2(  ->  [pktpy]  ->  [print]     prints 4
```

A message that is not listed below runs as Python code: an expression sends its value out the left outlet, other code runs as statements. Max changes some code before `pktpy` receives it:

- A comma or semicolon ends the message. Quote the whole message, `"max(1, 2)"`, or escape the comma, `max(1\, 2)`.

- Double quotes are removed. Write strings with single quotes: `x = 'a'`. In a longer message, quoted text with spaces stays a string: `x = "a b"`.

If the code starts with the name of a message or attribute, use `exec` or `eval`: `exec run = 1`, `eval name`. An assignment to an attribute's name needs neither: `name = 1` runs as code, and `name foo` sets the attribute. `import math as m` also needs `exec`. Without `@call`, a number alone is ignored; `eval 42` outputs it.

`@call <function>` sends numbers to a Python function, one argument per number:

```text
[add = lambda *n: sum(n)(  ->  [pktpy]                     define it
[call add(                 ->  [the same pktpy]
[60 0.5 -3(                ->  [the same pktpy]            outputs 57.5
```

A message with a symbol in it, such as `2 + 2`, still runs as code. The name is looked up at each call, so the function can be defined or redefined later, in this object or another of the same `@namespace`. `patchers/pktpy/call.maxpat` is an example. With Overdrive on, calls are deferred to the main thread; for exact timing, use `pktpy_ext`.

| Message | Effect |
|-|-|
| int, float, list of numbers | Call the `@call` function; at most 1024 numbers |
| `<code>` | `eval` if the code is an expression, otherwise `exec` |
| `eval <expr>` | Evaluate an expression; its value goes out the left outlet |
| `exec <code>` | Run statements |
| `import <module>` | Import a module into the object's globals |
| `execfile <file>` | Run a `.py` file from the Max search path |
| `read <file>` | Read a file into the editor without running it |
| `run` | Run the editor's code |
| `load <file>` | `read`, then `execfile` |
| `bang` | Run a short demo |
| double-click | Open the editor. Save writes to its file, or asks for one; closing runs the code, unless Run just did |

Attributes: `@name` (patch-wide name; `pktpy_repl` links by it), `@namespace` or `@ns` (share globals), `@file` (file to read into the editor when the patch opens; Load and Save As in the editor set it), `@call` (function that receives numbers), `@onpreset` (code to run when a connected `[preset]` stores), `@timeout` (stop code that runs longer, in ms) and `@debug` (post trace messages).

`@file` does not run the code. To run it when the patch opens, connect `[loadbang]` to a `run` message.

Outlets, left to right:

1. value of an expression or `@call` function: int, float, a symbol for `str`, 0 or 1 for `bool`, a list for a list or tuple

2. bang on error: Python raised, or the message was malformed. The traceback goes to the Max console.

3. bang on success: the code ran without raising. `None` outputs nothing; a `dict` or other value with no Max form posts a warning and outputs nothing.

### `pktpy_ext`

```text
[pktpy_ext my_script.py]
```

<img src="media/pktpy_ext.png" alt="The pktpy_ext help patch: a pktpy_ext object running simple.py, with the script open in pktpy_code" width="700">

```python
import api

@api.external
class MyExternal:
    def __init__(self):
        self.inlets = 2
        self.outlets = 1

    def float(self, f):
        if self.inlet == 1:          # right inlet
            self.factor = f
        else:
            self._outlets[0].float(f * self.factor)
```

- `bang`, `int`, `float` and `list` call methods of the same name; any other message calls the method it names.

- `self.inlet` is the inlet the message came in on (0 is the left).

- `reload` runs the script again. Inlets and outlets are added or removed only as their counts change, so the others keep their patch cords.

- `@namespace <name>` (or `@ns`) shares the script's globals with other objects of that name.

- `@autowatch 1` reloads the script whenever its file is saved, in any editor.

- `load <script.py>` switches to another script.

- A `preset` method saves the object's state when a connected `[preset]` stores, with `api.preset_store`.

- `getvalue` and `setvalue` methods let `[pattr]`, `[pattrstorage]` and `[autopattr]` store the object's value.

- `@timeout <ms>` stops code that runs longer, such as an endless loop.

- `@thread scheduler` runs the script on the scheduler thread; see [Timing and threads](#timing-and-threads).

- Double-click to edit the script. Save, or closing the editor after an edit, writes the file and reloads it.

See `examples/pktpy_ext/README.md`.

### Separate and shared names

Each `pktpy` and `pktpy_ext` object has its own global names. Objects with the same `@namespace` share them:

```text
[pktpy @ns synth]    [pktpy @namespace synth]    [pktpy]
 x = 1                       x is 1               x is not defined
```

- `@ns` is short for `@namespace`.

- `@namespace` is fixed when the object is created. Its names are cleared when the last object that uses it is deleted.

- `pktpy_repl` uses the names of the `pktpy` it links to.

- `pktpy`, `pktpy_ext` and `pktpy_ext @thread scheduler` run in three separate interpreters. A namespace does not cross them.

- Objects in one interpreter share imported modules, but each must import a module to use its name. `api` is read-only: `api.x = 1` raises `AttributeError`.

### `pktpy_code` and `pktpy_repl`

`[pktpy_code]` is an editor box with Python highlighting; connect its outlet to a `pktpy`. Cmd-Return sends the block at the caret, Shift-Return the line. It is built without a language server (`PYC_LSP` OFF), since Python language servers complete against CPython, not pocketpy.

<img src="media/pktpy_code.png" alt="The pktpy_code help patch: a Python editor connected to a pktpy object" width="600">

To edit a `pktpy_ext` script in it, give both boxes the same file. No patch cord is needed:

```text
[pktpy_ext my_script.py @autowatch 1]
[pktpy_code @file my_script.py]
```

Right-click the editor and choose "Save to .py" to reload the script. A reload resets the script's state. Leave `@autowrite` off: it saves 400 ms after each edit, so it would load unfinished code. `patchers/pktpy_ext/live_edit.maxpat` is an example.

`[pktpy_repl @pktpy <name>]` is a console that runs code through the `pktpy` with that `@name`; the first `pktpy` without `@name` is `__main__`. If two have the same name, the first keeps it.

<img src="media/pktpy_repl.png" alt="The pktpy_repl help patch: a console that fills the Max dictionary api_demo" width="700">

The console above fills the Max dictionary `api_demo`. Double-clicking `[dict api_demo]` shows the result:

<img src="media/dict_editor.png" alt="Max's dictionary editor showing the values set from Python" width="450">

### Built-in modules for music

`clocking`, `sequencer` and `music` need no files. This `pktpy_ext` script plays a line in C minor; `1` starts it and `0` stops it. Connect it to `[makenote]` and `[noteout]`.

```python
import api
import clocking
import music
from sequencer import Pattern, euclid, rhythm

@api.external
class Line:
    def __init__(self):
        self.inlets = 1
        self.outlets = 1
        self.pattern = rhythm(euclid(5, 8), music.scale("C3", "minor"), velocity=[110, 80])
        self.metro = clocking.Metro(self.step, bpm=120, division="16n")

    def step(self, n, time):
        self.pattern.play(n, time, self.metro, self._outlets[0])

    def int(self, on):
        if on:
            self.metro.start()
        else:
            self.metro.stop()
```

- `clocking.Metro` works out each step 100 ms early, and Max's scheduler sends it on time. Turn on Options > Overdrive.

- With `transport=api.ITM()`, it follows Max's transport.

- `_clocking`, `_sequencer` and `_music` are the same modules in C: `import _clocking as clocking`. They are usually 3 to 20 times faster, but with the default lookahead they do not play more evenly. [`docs/dev/modules_in_c.md`](https://github.com/shakfu/pktpy/blob/main/docs/dev/modules_in_c.md) has the measurements.

"Built-in Modules" in `docs/api_reference.md` describes all functions.

### Timing and threads

Python runs on Max's main thread by default, so a busy patch delays it and a long computation blocks Max. Three options avoid this:

| Need | Use |
|-|-|
| Send computed events, such as MIDI notes, on time | `api.schedule(time, outlet, message, *args)` |
| Answer messages and clocks on time | `[pktpy_ext my_script.py @thread scheduler]` |
| Run a long computation in the background | `api.Worker(source)` |

The first two need Overdrive on. A worker takes its functions as source code and returns copies:

```python
worker = api.Worker("def total(xs): return sum(xs)")
worker.call("total", [1, 2, 3], done=lambda n: api.post(str(n)))
```

To stop code that never ends, set `@timeout`. Each has limits; see "Timed Output" and "Threads" in `docs/api_reference.md`.

### Timing compared with Max objects

The same rhythm, played by Max objects and by Python, with Overdrive, audio and Scheduler in Audio Interrupt on:

| Version | Spacing error between hits (median / worst) | Delay from metro to hit (worst) |
|-|-|-|
| Max objects | 3.7 / 7.4 ms | 0.040 ms |
| Python, `@thread scheduler` | 3.7 / 7.4 ms | 0.059 ms |
| Python, `api.schedule` | 3.7 / 7.4 ms | not measured |
| Python, default thread, while another script blocks the main thread | 14.0 / 47.4 ms | 42.3 ms |

In this mode Max runs its scheduler once per audio buffer, which causes the 3.7 ms. With audio off and Overdrive on, the median spacing error of the first three is under 0.01 ms.

Measured on one Apple M1 with Max 9.2.2. See [`docs/dev/timing.md`](https://github.com/shakfu/pktpy/blob/main/docs/dev/timing.md) for the method, all results and limits. To repeat it, open `patchers/tests/test_timing.maxpat`.

## Building

```bash
make setup    # clone submodules; symlink the repo into Max 8/9 Packages
make build    # clean build of all four externals into externals/
make test     # C/C++ tests (ctest) and Python tests (pytest, through uv)
```

After `make setup`, Max loads the package from the repo: the repo is symlinked to `~/Documents/Max 8/Packages/pktpy` and/or `~/Documents/Max 9/Packages/pktpy`.

To update the vendored pocketpy, keeping local edits:

```bash
python3 source/scripts/update_pocketpy.py 2.2.2 --dry-run
```

### CI and package

`.github/workflows/build.yml` builds and tests on macOS (universal) and Windows. Its `package` job merges both platforms into one Max package with the help, examples and reference pages, uploaded as the `pktpy-package` artifact (`.tar.gz`).

## Project Structure

```text
source/
├── projects/
│   ├── pktpy/              # Python interpreter external
│   │   ├── pktpy.c/h       # Max external with message handlers
│   │   ├── pktpy_api.h     # Python C API bindings for Max
│   │   ├── api/            # Per-type Max API bindings (api_*.h)
│   │   ├── editor.c/h      # Double-click editor window; editor_abi.h is its interface to pktpy_code
│   │   ├── repl.c/h        # py_repl_abi.h interface used by pktpy_repl
│   │   ├── convert.c/h     # Python values to Max atoms, atoms to code and calls
│   │   ├── deferred.c/h    # api.defer calls kept alive until they run
│   │   ├── object_module.c/h # Global names of each object, or of a @namespace
│   │   ├── vm_timeout.c/h  # @timeout
│   │   ├── builtin_modules.c/h  # Embeds modules/ in the externals
│   │   ├── modules/        # The built-in modules clocking, music and sequencer
│   │   ├── modules_c/      # Their C variants: _clocking, _music and _sequencer
│   │   ├── preset_call.h   # Calls Max's variadic preset_store
│   │   └── tests/          # api, convert, deferred, modules, object_module, preset, repl and timeout tests (no Max needed)
│   ├── pktpy_ext/          # Write-externals-in-Python external
│   │   ├── pktpy_ext.c/h   # Max external for Python-based objects
│   │   ├── call.c/h        # Calls script methods, sets self.inlet
│   │   └── tests/          # call_test.c (no Max needed)
│   ├── pktpy_code/         # Python code editor for [pktpy] (mx-code)
│   │   ├── pktpy_code.cpp  # Editor external
│   │   ├── py_syntax.*     # tree-sitter-python highlighting
│   │   ├── core/           # Python environment for the language server
│   │   ├── lsp/            # LSP client (built only with PYC_LSP ON)
│   │   └── tests/          # C++ unit tests (make test)
│   └── pktpy_repl/         # Python console linked to a [pktpy] object
├── thirdparty/
│   ├── pocketpy/           # pocketpy v2.2.1 (vendored)
│   ├── mx-code/            # Max code editor and console UI (git submodule)
│   ├── tree-sitter-python/ # Python grammar for pktpy_code
│   └── nlohmann/           # JSON library for the LSP client
├── scripts/
│   ├── update_pocketpy.py  # Update vendored pocketpy, keeping local edits
│   ├── sync_upstream.py    # Merge upstream pktpy_code/pktpy_repl (make sync)
│   ├── embed.cmake         # Python file to C array
│   └── tests/              # pytest tests for the Python scripts
└── max-sdk-base/           # Max SDK (git submodule)
examples/
├── pktpy/                  # Example scripts for pktpy
│   ├── hello.py            # Used by pktpy.maxhelp
│   ├── note_functions.py   # Functions for @call
│   └── api_demo.py         # Functions that use the api module
├── pktpy_ext/              # Example scripts for pktpy_ext
│   ├── README.md           # Complete pktpy_ext documentation
│   ├── simple.py           # Basic example
│   ├── counter.py          # Counter with state
│   ├── scale.py            # Multi-inlet example
│   ├── sequencer.py        # Step sequencer with clocking and sequencer
│   ├── arpeggiator.py      # Arpeggiator for @thread scheduler
│   ├── euclidean.py        # Euclidean rhythm for @thread scheduler
│   ├── life.py             # Game of Life as a melody
│   └── live_edit.py        # Script to edit while it plays
└── tests/                  # Python tests that run in Max, for pktpy and pktpy_ext
help/                       # .maxhelp files, one per external
docs/api_reference.md       # The api module and the built-in modules
docs/dev/                   # Timing in Max, and the built-in modules in Python and C
docs/refpages/pktpy/        # Reference pages (.maxref.xml), one per external
patchers/pktpy/             # Patches for note_functions.py and api_demo.py
patchers/pktpy_ext/         # Patches for arpeggiator.py, euclidean.py, life.py and live_edit.py
patchers/tests/             # Regression patches, and the api tests that run in Max
```

## About pocketpy

[pocketpy](https://github.com/pocketpy/pocketpy) is a portable Python 3.x interpreter written in C11. It aims to be an alternative to Lua for embedding scripting capabilities, with elegant syntax, powerful features, and competitive performance. pocketpy has no dependencies other than the C standard library and can be easily integrated into C/C++ projects.

## Requirements

- macOS (arm64/x86_64) or Windows 10 or 11

- Max 8 or Max 9

- CMake 3.19+

- Clang (macOS) or MSVC (Windows), C11 and C++17

- `uv`, for the Python tests in `make test`

## License

See LICENSE file for details.
