# Frame Averaging: extension overhead audit

2026-10-24. Audit of the 7.5.19 sources followed by a bounded UI optimization for
the pending 7.5.20 candidate. Only `tool_ui_107.cpp` and its host regression were
changed in production/test sources. No firmware package, device state or status
file was changed by this subtask.

## Implemented negative fast paths

`tools/firmware/delay_capture_98/tool_ui_107.cpp::remaining` verifies the complete
native widget / settings graph before asking whether a delay countdown exists.
After the initial countdown has committed, including during the actual frame
average capture, the delay extension has nothing to draw. Nevertheless each
eligible native redraw still performs those guarded reads.

`iq4_delay_countdown_107` in `cancel.cpp` already rejects an absent or committed
ticket using extension-owned atomic fields, before reading any native memory.
An advisory negative query at the button/label entry, before the original
`remaining` checks, avoids unnecessary work. For a positive query, retain the original full
identity / ticket / identity validation; this adds one read-only ticket query
only while a genuine countdown is present. Do not remove the final identity
checks, rewrite the native bindings, or treat the preflight as authority to draw.

Separately, `iq4_delay_tool_input_107` currently validates both registered tool
graphs before testing whether a button/property belongs to either tool. Test
the stored scalar identity first and retain the full `identity(t,true)` for any
matching candidate. A mismatch may reject the extension cheaply; it never
authorizes native mutation.

An isolated host comparison reuses the existing `test_tool_ui_107.cpp` fixture:

| Callback | Before guarded reads | After guarded reads |
| --- | ---: | ---: |
| FA button draw, no delay ticket | 64 | 0 |
| FA progress draw, no delay ticket | 72 | 0 |
| Unrelated button press, both tools registered | 84 | 0 |
| FA button draw, active delay ticket | 136 | 136 |

The active-ticket candidate makes two snapshot calls rather than one. Counts
above exclude native reads performed inside a real snapshot because the
existing fixture supplies that service. The no-ticket production snapshot does
not perform native reads, so that particular reduction is directly grounded in
`cancel.cpp`. The real `native_runtime_01/self_read.c` calls both `getpid` and
`process_vm_readv` for every guarded read. No device microsecond estimate is
inferred from these counts.

Both versions pass the original tool UI regression suite, including the
current-thread and graph checks, missing/invalid countdown values, modal pages,
exceptions, input matching, widget destruction and fallback drawing. A
production regression now additionally covers a ticket appearing/disappearing
between the new preflight and original query, changing to a newer countdown
value, an exception in the second query, and invalidated native ownership after
the second query. A negative first query simply keeps the native draw; the test
then delivers the normal timer notification and verifies the next draw works.
Wrong-thread matching inputs and draws remain rejected, and destruction removes
the binding so neither button nor label calls the snapshot with a null identity.

Run `python3 analysis/firmware/frame_averaging_145/extension/measure.py` to
reproduce. The script fetches the two unchanged baseline files from local commit
`1062313207994e69294e3a41b8401c08c8101143`, verifies their pinned SHA-256 hashes,
compares the current production source using the same measurement fixture, and
also executes the expanded current regression. It writes `COUNTS.json` with
both source identities; it does not modify production sources.
The expanded regression also passed host AddressSanitizer and
UndefinedBehaviorSanitizer; `SANITIZERS.json` binds that run to its two sources.

## Capture routing findings

`capture_mode_coupling_79/runtime.cpp` caches immutable code pins after success.
The external RemoteCapture hook first calls the original getter and immediately
returns for a false request. A positive request checks Sensor+ Dual EXP
compatibility and the registered frame averaging group's active / in-progress
state. It redirects only an idle active tool to `StartFromIqp`; the sequence's
internal request is passed through. The `frame_averaging_144` native investigation
shows this is not a CPU callback for each hardware-accumulated pixel or each
frame. Removing these checks is not a supported way to improve accumulation
throughput and risks restoring the previous single-frame routing failure.

The capture-manager event wrapper preserves the native dispatch and the
standby/shutdown admission counters. Its current pending-Dual checks are only
expanded when the native start request is true. No measured hot-path bottleneck
has been demonstrated there.

## Keep the current performance protection

`low_latency_preparation_96/runtime.cpp::iq4_standby_capture_plan_96` holds
`Iq4DvfsWork117` across the complete original capture plan, including unowned
Original mode, frame averaging, and independent or appended Black Ref. The native
device request hooks acquire additional scoped leases before hardware work.
`power_policy_117/runtime.cpp::owners_idle` immediately rejects downshift while
any lease exists; the one-second tick already skips full CPUFreq metadata scans
when busy at working frequency. No per-frame frequency polling or repeated
native-owner scan was found on this busy path.

Do not bypass the frequency I/O lock just because the active reference count
is nonzero: the first entrant increments that count *before* waiting for the
lock and restoring frequency. A concurrent second entrant could otherwise run
while the first is still waiting and the camera is still at low frequency.
Skipping this synchronization would trade correctness for an unmeasured gain.

## Scope of expected benefit

The changes reduce avoidable UI-side system calls while FA or Dual
EXP is visible, and reduce unrelated button routing work. They do not shorten
the requested integration time, alter the sensor readout floor, change the
FPGA accumulator/normalization, remove the native restore delay, or change RAW,
black reference, cancellation and thermal behavior. Whether the reduced UI load
measurably affects responsiveness, power or capture completion time requires
device measurements.
