# Conservative optimization review of native frame accumulation

Read-only examination of `0x79b2d8–0x79c3c8` in the hash-bound original
6.03.21 User application. The current extension does not replace this
accumulation routine. `check.py` verifies the recorded call sites and finite
windows; no production patch, device access or new firmware was performed.

## Result

There is a small, separable diagnostic overhead candidate, but no demonstrated
large avoidable delay in this acquisition loop. Do not promise a percentage
or seconds saved from this static evidence. A speedup in the outer FA state
machine, if identified independently, is a different candidate.

### Candidate: omit selected successful phase-detail logging

The routine contains 14 direct calls to `0x74649c`; 13 describe phases/results
and one reports an invalid unsupported mode. The 13 phase/result sites and
their exact format strings are listed in `EVIDENCE.json`.

`0x74649c` is not an already-disabled trace macro. It saves a variadic call
frame and calls `0x746d08` with level 1. That implementation allocates a ring
sequence with atomic instructions (`0x746e18–0x746e24`), chooses a 280-byte
entry, writes metadata, and calls the original `vsnprintf` PLT at `0x40af10`
with capacity 244 (`0x746fd4–0x746fdc`). This formatting/ring-write path is
executed even when the runtime log mode is not 2. Mode 2 adds timing/thread
details and can notify the logging worker after the entry is published.

A narrow candidate would replace only these ordinary detail calls with NOPs:

| Call | Detail |
|---|---|
| `0x79b360` | Requested frames, mode and capture mode |
| `0x79b428` | Estimated buffer size and offset |
| `0x79b694` | Extra-samples setting readback |
| `0x79b888` | Slice/integration timing estimate |
| `0x79bb38` | Completed capture elapsed time |
| `0x79bc54` | Divisor formatting |
| `0x79bc8c` | Exposure integration-time detail |
| `0x79bcfc` | Compressed/preview sizes |
| `0x79bd38` | Compressed/preview offsets |

Keep the actual-count/overflow diagnostic (`0x79bc38`), changed-divisor
diagnostic (`0x79c0f0`), Black-related diagnostics (`0x79bfc8`, `0x79c254`), the
unsupported-mode diagnostic (`0x79b704`), and **all** calls to warning/error
logger `0x74654c`. Retaining useful fault evidence has higher value than
squeezing out another handful of formatting calls.

This candidate does not remove the argument calculations, register reads,
counter changes or original capture operations. It avoids at most nine
format/ring operations on a path that reaches all nine sites. Its expected
benefit is control overhead only; the physical exposure, sensor transfer,
FPGA accumulation and compression time remain. Actual IQ4 time is unmeasured.
It would be misleading to present this as a major FA optimization.

Before shipping, verify original vs candidate native execution with the same
register/event doubles: all non-log call arguments, register writes,
notifications, exception paths and returned state must match. Verify that
the skipped calls' return values and caller-clobbered registers/flags are not
used afterward, and check exact instruction pins plus candidate differences.
Do not change the global logger or all calls to it.

## Rejected or deferred ideas

### Reduce the 200 ms / 4 s constants

`0x79ba8c` calls the native waiter `0x713a18` with 200 ms; `0x79bb04` uses 4 s
for a terminal compression event. These are **maximum condition-wait
durations**, not mandatory sleeps. The waiter checks the event predicate at
`0x713a6c` and immediately takes the already-signalled route; otherwise it
waits on the condition with a deadline at `0x713b10`. A delivered event can
wake it early. Reducing constants can increase CPU wakeups or create false
timeouts; it does not prove removal of 200 ms/4 s from normal capture.

The explicit short sleeps in the extra-samples/timing branch near
`0x79ba38–0x79ba78` use elapsed time and a calculated exposure deadline.
They cannot be shortened without changing acquisition timing. Leave them.

### Cache all repeated register reads

The read of `EXTRA_SAMPLES_VAL` at `0x79b67c` is consumed by a diagnostic, and
the final `ACC_FRAMES` read at `0x79bc0c` repeats the result obtained at
`0x79bba4`. However, the latter block also reads overflow at `0x79bc1c`.
Register side effects and consistency semantics have not been established
for these accesses. Removing them requires proving read-only/non-clearing
behavior and a stable final hardware state. Their expected count is small;
defer them. Repeated reads inside the active acquisition loop are observing
live hardware and must not be replaced with a stale cached count.

### Skip or shrink the shared DMA buffer setup

Channels 7 and 8 use a native circular accumulation region, not redundant
full-frame CPU copies. No repeated CPU clear/copy of the full accumulated
image was found in this routine. The size/offset check prevents wrapping into
live data, and channel reset/disable calls establish the next capture's
state. No safe removal has been demonstrated.

### Skip histogram fetch because it is UI-only

The post-capture histogram call at `0x79c010` is already conditional on the
native mode/flag (`0x79bcd0–0x79bce0`). Its helper `0x782988` reads four hardware
histograms, verifies the histogram-ready state before and after, checks total
counts against the crop area, and sets failure flags before returning.
Those checks and the histogram data can feed native image metadata and
preview consumers. It cannot be removed under a blanket UI-only assumption.
The arithmetic already uses vectorized summation, and the caller requests
512 bins, not a full RGB frame.

### Change normalization, compression depth or Black handling

These are quality/capture behavior changes, outside this optimization scope.
The 26-bit coefficient is not output bit depth, and old labels claiming
Settings+0x828 is BlackControl are incorrect. No RAW arithmetic, black mux,
gain, offset control, exposure schedule or native compression setting was
changed by this review.

## Evidence and practical next step

`python3 analysis/firmware/frame_averaging_145/accumulation/check.py` checks the
original identity, call targets, key deadline/formatter instructions and
window hashes. This is static evidence, not an IQ4 performance measurement.
The optional nine-site trace reduction is feasible to prototype, but should
be secondary to measuring the state-machine and real hardware intervals if
the objective is a perceptible reduction in total capture duration.
