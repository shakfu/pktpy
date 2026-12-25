# Built-in Modules: Python and C

`clocking`, `music` and `sequencer` are Python. `_clocking`, `_music` and `_sequencer` are C variants with the same algorithms, in `source/projects/pktpy/modules_c/`. The externals contain both.

Measured on 2026-12-26 on an Apple M1, macOS 26.7.4.

To repeat the CPU times, measured outside Max:

```sh
cmake -S . -B build && cmake --build build --config Release --target pktpy_modules_bench
build/source/projects/pktpy/pktpy_modules_bench
```

## Method

- Both variants run in the same program and the same pocketpy build. Their runs alternate.
- Each figure is the least CPU time of a call over 100 runs of about 1 ms, the best of three launches. The cost of the loop is subtracted.
- `api` is a stub in C. The time of a `Metro` step includes `step`, `pattern.play` and `metro.send`, but not Max's own work.
- Times differed by up to 7% between launches, except for `import` and for calls below 0.1 us.

`make test` checks that the variants agree: `test_clocking.py`, `test_music.py` and `test_sequencer.py` run with both, and `modules_diff_test` compares 22949 results.

## Results

| Call | Python, us | C, us | Python / C |
|-|-|-|-|
| `music.note('F#3')` | 0.91 | 0.06 | 15.2 |
| `music.name(61)` | 0.22 | 0.13 | 1.7 |
| `music.mtof(60)` | 0.18 | 0.13 | 1.4 |
| `music.step(9, 60)` | 0.32 | 0.12 | 2.7 |
| `music.scale('C3', 'dorian')` | 3.59 | 0.22 | 16.3 |
| `music.in_scale(61, 60)` | 0.33 | 0.12 | 2.8 |
| `music.snap(61.3, 'C')` | 4.23 | 0.24 | 17.6 |
| `music.transpose(64, 2, 'C')` | 4.97 | 0.26 | 19.1 |
| `music.chord(60, 'm7', 1)` | 1.13 | 0.22 | 5.1 |
| `music.symbol('F#m7/E')` | 2.46 | 0.23 | 10.7 |
| `music.numeral('V7', 'C')` | 2.50 | 0.28 | 8.9 |
| `music.lead(4 notes, 4 notes)` | 25.37 | 0.50 | 50.7 |
| `music.progression(4, smooth)` | 91.63 | 2.21 | 41.5 |
| `music.identify(4 notes)` | 9.22 | 0.63 | 14.6 |
| `music.identify(unknown)` | 64.73 | 3.53 | 18.3 |
| `music.find_scales(4 notes)` | 85.75 | 7.33 | 11.7 |
| `sequencer.euclid(5, 16)` | 1.02 | 0.22 | 4.6 |
| `Pattern(8 steps)` | 0.26 | 0.25 | 1.0 |
| `pattern.at(n), 1 note` | 0.95 | 0.10 | 9.5 |
| `pattern.at(n), chords` | 1.09 | 0.16 | 6.8 |
| `pattern.play(n), 1 note` | 1.16 | 0.22 | 5.3 |
| `pattern.transpose(12)` | 1.66 | 0.39 | 4.3 |
| `pattern.map(snap)` | 35.54 | 2.67 | 13.3 |
| `clocking.ms('8nt', 120)` | 0.57 | 0.06 | 9.5 |
| `Metro step, empty` | 2.54 | 0.33 | 7.7 |
| `Metro step, 1 note` | 4.73 | 0.65 | 7.3 |
| `Metro step, chords + swing` | 6.46 | 0.90 | 7.2 |
| `import clocking` | 131.00 | 13.00 | 10.1 |
| `import music` | 287.00 | 42.00 | 6.8 |
| `import sequencer` | 86.00 | 20.00 | 4.3 |

| | Python | C |
|-|-|-|
| Lines | 614 | 1916 |

## Timing in Max

A `Metro` with a `Pattern` in `[pktpy_ext clocking_client.py]` plays a note every 25 ms, for 10 seconds per case, next to a `[metro]`. In the "blocked" cases another script holds the main thread for 40 ms, then releases it for 20 ms, repeatedly. Two runs per variant, alternating, with audio off and 400 steps expected.

Difference between each interval and 25 ms, as median / 99th percentile in ms. Where two runs differ, both are given.

| Overdrive on | Python | C |
|-|-|-|
| Idle: main thread, lookahead 100 | 0.003 / 0.013, 0.014 | 0.003 / 0.012, 0.010 |
| Idle: main thread, lookahead 0 | 0.012 / 0.18, 0.08 | 0.007 / 0.030, 0.034 |
| Idle: scheduler thread, lookahead 0 | 0.005 / 0.043, 0.044 | 0.002 / 0.011 |
| Blocked: main thread, lookahead 100 | 0.004 / 0.015, 0.014 | 0.005 / 0.015, 0.014 |
| Blocked: main thread, lookahead 0 | 21, 22 / 35; a quarter of the steps lost | 22 / 39, 35; a quarter of the steps lost |
| Blocked: scheduler thread, lookahead 0 | 0.005 / 0.028, 0.023 | 0.002 / 0.012 |

`[metro]` had 0.001 / 0.005 in all of these. With Overdrive off and the main thread blocked, both variants and `[metro]` had medians of 15 to 25 ms and lost steps.

The maximum is left out: it was 163 ms in one Python run and below 1 ms in the others, except in "blocked: main thread, lookahead 0". The machine was busy.

These runs used separate builds. `exec "run_tests('bench_clocking')"` in `patchers/tests/test_timing.maxpat` now measures both variants together.

## Conclusions

- **Playing:** a step with one note costs 4.7 us in Python. 16th notes at 120 bpm are 8 steps per second, or 0.004% of a core. 100 `Metro` objects with 25 ms steps would use about 2%.
- **Timing with lookahead**, the default: the same in both. Python or C works out a step 100 ms early, and `api.schedule`, which is in C, sends it.
- **Timing without lookahead on the scheduler thread:** C is about 4 times more regular, 0.011 ms instead of 0.044 ms at the 99th percentile. One audio sample at 44.1 kHz is 0.023 ms.
- **Timing without lookahead on the main thread:** when it is blocked, both fail in the same way. They wait for the thread.
- **Overdrive off:** all four fail when the main thread is blocked, `[metro]` included.
- **Slow functions:** none takes more than 0.1 ms with these inputs.
- **Algorithms:** `lead` tried 21 octaves, and `find_scales` looked up the scale for each pitch and root. Better algorithms, now in both variants, made the Python functions about 6 times faster: 144 to 25 us and 530 to 82 us.
- **Creating a `Pattern`** is not faster in C.

## Differences

The C variants take the same arguments as the Python ones, and give the same results. Except:

- They raise `TypeError` for some wrong arguments where Python raises `AttributeError`.
- They also take a `range` or a generator in places where the Python variants raise `TypeError`.
- Pitches are exact up to 2^53.

`@timeout` stops them: `vm_timeout_check()` is called in each loop whose length depends on the arguments.
