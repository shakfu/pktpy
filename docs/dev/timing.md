# Timing: Python and Max Objects

How late are notes from a Python script, compared with a patch of Max objects? Measured on 2026-12-24 with Max 9.2.2 on an Apple M1, macOS 26.7.4.

To repeat it, open `patchers/tests/test_timing.maxpat`. It uses the Overdrive and audio settings that you have, and posts the results to the Max console.

## Method

Four versions of the rhythm "5 hits in 8 steps", one step every 25 ms, for 13 seconds per case (324 or 326 hits):

- **Max:** `[metro]`, `[counter]`, `[expr]`, `[sel]`
- **Scheduler:** `[metro]` into `[pktpy_ext euclidean.py @thread scheduler]`
- **Main:** `[metro]` into `[pktpy_ext euclidean.py]`
- **Lookahead:** `api.schedule`, 100 ms ahead, as in `sequencer.py`

`[cpuclock]` timed each step and hit, stored by Max objects. In the "blocked" cases another script held the main thread for 40 ms, then released it for 20 ms, repeatedly.

- **Latency:** from the metro's bang to the hit.
- **Interval error:** difference between the time from one hit to the next and the ideal time.

## Results

Milliseconds, as median / 99th percentile / maximum. Lookahead has no metro, so no latency.

| Overdrive on | Latency, main thread idle | Latency, blocked | Interval error, idle | Interval error, blocked |
|-|-|-|-|-|
| Max | 0.014 / 0.026 / 0.031 | 0.013 / 0.017 / 0.017 | 0.002 / 0.017 / 0.018 | 0.002 / 0.013 / 0.048 |
| Scheduler | 0.023 / 0.042 / 0.060 | 0.021 / 0.027 / 0.032 | 0.003 / 0.026 / 0.035 | 0.003 / 0.017 / 0.020 |
| Main | 0.059 / 5.2 / 17.9 | 12.1 / 39.1 / 40.1 | 0.010 / 9.1 / 17.8 | 11.0 / 38.0 / 39.2 |
| Lookahead | - | - | 0.001 / 0.003 / 0.007 | 0.001 / 0.003 / 0.004 |

With Overdrive off, everything runs on the main thread:

- **Idle:** all four had a median interval error of about 0.01 ms, and a maximum of 2.2 ms.
- **Blocked:** all four failed. The metros sent 234 of about 520 steps, so the first three versions, Max included, lost over half their hits. Lookahead sent every hit, up to 88 ms off.

With Overdrive, audio and Scheduler in Audio Interrupt on, in a separate run of 10 seconds per case:

- **Interval error:** 3.7 / 7.4 / 7.4 for Max, Scheduler and Lookahead alike, idle or blocked. Max then runs the scheduler once per audio buffer, so events leave in groups. `[cpuclock]` shows this grouping, not the position of a sound in the audio.
- **Latency:** at most 0.040 for Max and 0.059 for Scheduler. Main was up to 42 when blocked.

## Conclusions

- With Overdrive on, `@thread scheduler` adds about 0.01 ms per step to the Max version.
- `@thread main` is not suitable for playing in time.
- Overdrive matters more than the choice between Python and Max objects.

## Limits

- One machine, which was also busy with other programs. The worst cases of Main and of Overdrive off vary most between runs. Not measured on Windows.
- It measures when Max sends the bang, not when a MIDI device or audio output sounds it.
- The script does little per step. Longer scripts on the scheduler thread delay everything else on it, Max objects included.
