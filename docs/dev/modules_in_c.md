# Built-in Modules: Python and C

Should `clocking`, `music` and `sequencer` be in C? `source/projects/pktpy/modules_c/` has a C variant of each, with the same algorithms. The externals do not contain them.

Measured on 2026-12-26 on an Apple M1, macOS 26.7.4, outside Max.

To repeat it:

```sh
cmake -S . -B build && cmake --build build --config Release --target pktpy_modules_bench
build/source/projects/pktpy/pktpy_modules_bench
```

## Method

- Both variants run in the same program and the same pocketpy build. Their runs alternate.
- Each figure is the least CPU time of a call over 150 runs of about 1 ms, the best of three launches. The cost of the loop is subtracted.
- `api` is a stub in C. The time of a `Metro` step includes `step`, `pattern.play` and `metro.send`, but not Max's own work.
- The machine was busy. Absolute times differed by up to 23% between launches, and the ratios by much less.

`make test` checks that the variants agree: `test_clocking.py`, `test_music.py` and `test_sequencer.py` run with both, and `modules_diff_test` compares 22842 results.

## Results

| Call | Python, us | C, us | Python / C |
|-|-|-|-|
| `music.note('F#3')` | 1.06 | 0.07 | 15.1 |
| `music.name(61)` | 0.27 | 0.15 | 1.8 |
| `music.mtof(60)` | 0.20 | 0.15 | 1.3 |
| `music.step(9, 60)` | 0.35 | 0.13 | 2.7 |
| `music.scale('C3', 'dorian')` | 3.91 | 0.20 | 19.6 |
| `music.in_scale(61, 60)` | 0.34 | 0.13 | 2.6 |
| `music.snap(61.3, 'C')` | 4.97 | 0.29 | 17.1 |
| `music.transpose(64, 2, 'C')` | 5.50 | 0.29 | 19.0 |
| `music.chord(60, 'm7', 1)` | 1.33 | 0.24 | 5.5 |
| `music.symbol('F#m7/E')` | 2.77 | 0.23 | 12.0 |
| `music.numeral('V7', 'C')` | 2.47 | 0.26 | 9.5 |
| `music.lead(4 notes, 4 notes)` | 28.39 | 0.43 | 66.0 |
| `music.progression(4, smooth)` | 108.42 | 2.17 | 50.0 |
| `music.identify(4 notes)` | 10.94 | 0.59 | 18.5 |
| `music.identify(unknown)` | 76.85 | 3.24 | 23.7 |
| `music.find_scales(4 notes)` | 95.43 | 8.40 | 11.4 |
| `sequencer.euclid(5, 16)` | 1.10 | 0.15 | 7.3 |
| `Pattern(8 steps)` | 0.29 | 0.28 | 1.0 |
| `pattern.at(n), 1 note` | 1.06 | 0.12 | 8.8 |
| `pattern.at(n), chords` | 1.24 | 0.19 | 6.5 |
| `pattern.play(n), 1 note` | 1.37 | 0.21 | 6.5 |
| `pattern.transpose(12)` | 1.93 | 0.41 | 4.7 |
| `pattern.map(snap)` | 41.61 | 3.21 | 13.0 |
| `clocking.ms('8nt', 120)` | 0.67 | 0.07 | 9.6 |
| `Metro step, empty` | 2.85 | 0.33 | 8.6 |
| `Metro step, 1 note` | 5.55 | 0.61 | 9.1 |
| `Metro step, chords + swing` | 7.29 | 0.79 | 9.2 |
| `import clocking` | 152.00 | 10.00 | 15.2 |
| `import music` | 326.00 | 52.00 | 6.3 |
| `import sequencer` | 98.00 | 14.00 | 7.0 |

| | Python | C |
|-|-|-|
| Lines | 613 | 1760 |

## Conclusions

- **Playing:** a step with one note costs 5.6 us in Python. 16th notes at 120 bpm are 8 steps per second, or 0.004% of a core. 100 `Metro` objects with 25 ms steps would use about 2%.
- **Timing:** C does not make notes more punctual. Python works out a step 100 ms early, and `api.schedule`, which is in C, sends it. `timing.md` measured an interval error of 0.007 ms at most for this method.
- **Without lookahead**, C would save about 5 us per step. With Overdrive on, waiting for the main thread costs up to 40 ms, for Python and for these C variants alike: both call `step`, which is Python.
- **Slow functions:** only `progression` with `smooth` takes more than 0.1 ms with these inputs.
- **Algorithms:** `lead` tried 21 octaves, and `find_scales` looked up the scale for each pitch and root. Better algorithms, now in both variants, made the Python functions 5 times faster: 144 to 28 us and 530 to 95 us.
- **Creating a `Pattern`** is not faster in C.

## Differences

The C variants raise `TypeError` for some wrong arguments where Python raises `AttributeError`. They also:

- accept only lists and tuples where Python accepts any iterable, except for the steps of a `Pattern`
- take the arguments of `metro.send` and most `Pattern` methods by position only
- do not call an overridden `at()` from `Pattern.play()`
