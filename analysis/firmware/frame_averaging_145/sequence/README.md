# Frame Averaging sequence overhead review

2026-10-24. Read-only audit of the exact original P1Linux 6.03.21 User, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
No camera session, benchmark, production edit or firmware patch was performed.

## Conclusion

The examined setup, restore and acquisition event loops contain **no proven large,
removable delay**. There is a small opportunity to avoid repeated percentage
formatting, and fixed per-sequence diagnostic formatting can be eliminated at the
cost of observability. Neither supports a claim of seconds saved or faster sensor
cadence. The sensor/FPGA accumulation and final output path are separate reviews.

## Waits that must not be removed on this evidence

- `0x7a0340` starts the original Setup 500 ms timer. Capture begins from the
  independently checked LastFrameUpdate and shutter readiness event at
  `0x79f940..0x79f9cc`. The timer is not an unconditional 500 ms exposure delay.
- `0x79fe48` / `0x7a0364` schedule Restore after completion/abort. The original
  restores ShutterMode, exposure and TechCamES at `0x79ffd0`. No evidence proves
  earlier restoration is safe while sensor/observer work is draining.
- `0x79ba8c` / `0x79beac` use 200 ms `0x713a18` event waits. At
  `0x713a68..0x713a88`, an already-arrived completion returns immediately; otherwise
  this is a condition/event wait with a timeout. It is not a fixed sleep per frame.
- The 1000 ms capture-plan wait and 4000 ms compression wait have the same contract.
  Shorter limits could falsely abort slow processing, and do not speed normal
  completion.
- `0x79ba3c..0x79ba60` calculates the remaining time before a scheduled next
  trigger and conditionally sleeps for that amount. Removing it changes timing;
  it is not just wasted time.
- Sensor/register polling via `0x77d350` / `0x77ca88` reads native counters and
  hardware state. Caching these values would alter completion and stop semantics.

## Candidate A: redundant progress formatting (small)

At `0x79f6a8..0x79f78c`, each CurrentFrame event computes the integer percentage,
formats `%u%%`, and invokes string and integer setters. For N frames there are N
format attempts but normally at most 101 different percent values (0..100).

The original string setter `0x7129c0` already compares bytes and emits an event
only when changed. The integer setter `0x4175a8` already compares the current value
and suppresses unchanged events. Therefore there is **not** an N-fold UI redraw
bug here. An adapter could suppress only redundant formatting/locking, provided
it preserves the original state dispatch, startup/final values, same-handler
lifetime, current text ownership, denominator changes and out-of-range behavior.
It must never cache or skip native CurrentFrame publication because other native
consumers observe that event.

Maximum removable work: repeated `snprintf` and two already-deduplicating setter
calls for equal percentages. Sensor exposure/readout/accumulation remains
identical. No timing estimate in milliseconds is justified without a device or a
representative target runtime benchmark. **Not selected for a production patch**:
additional hook/lifecycle risk is disproportionate to the demonstrated benefit.

## Candidate B: fixed diagnostics (safe domain, insignificant proven gain)

`0x74649c` prepares variadic arguments and calls `0x746d08`, which formats a
message into the native diagnostic ring and may notify its logging service.
The main per-frame polling loop `0x79b9e8..0x79bb0c` contains no direct calls to
`0x74649c` or `0x74654c`.

Normal summary logs occur around entry/setup/end, for example `0x79b360`,
`0x79b428`, `0x79b694`, `0x79b888`, `0x79bb38`, `0x79bc38`, `0x79bc54`,
`0x79bc8c`, `0x79bcfc`, `0x79bd38`. `0x79c0f0` reports an adjusted divider after
an early Stop. `0x7a0308` logs a state transition. These are not unconditional
per-frame stdout/disk writes. Suppressing only these exact informational calls
would avoid a fixed number of formatting operations; error/warning calls must
remain. Return values at these sites are unused. **Not selected**: removes useful
failure/performance evidence with no demonstrated material latency reduction.

## Repeated settings

The Setup setters change real mode, ES and sequence state and reset abort/stop.
Restore writes the original saved values. Their native setters already avoid
same-value notifications. Idle `0x7a0054` recalculates timing on related changes,
including ISO, shutter, output/sequence state and total time; caching that result
without complete dependency tracking risks stale duration/frame count. No such
cache is proposed.

## Validation limits

These are instruction/data-flow observations, not camera timings. No assertion
is made that the complete Frame Averaging implementation is optimal. In
particular this note does not rule out gains in buffer management, arithmetic,
compression, optional UI work elsewhere, or final JPEG processing.
