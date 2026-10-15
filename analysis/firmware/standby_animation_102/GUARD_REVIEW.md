# Always On animation ownership review

This is an offline review of the runtime used by 7.1.8. It does not establish
the camera's electrical trigger state or verify the screen on hardware.

## Existing boundary

`iq4_standby_waiting_96()` is deliberately narrower than the selected menu
mode. It returns true only when all these atomic conditions hold:

- `waiting_epoch` is nonzero and still the live Always On generation;
- the owned capture transaction is in native plan phase 2;
- `body_cm` is nonzero and equals the recorded request's CM;
- the recorded request generation equals the published waiting generation;
- no maintenance token, shutdown or explicit Off has invalidated that generation.

The owned ordinary body publishes `waiting_epoch` just before delegating to
the original body at `0x799b78`. Only the already validated ordinary plan/stage
1 or 6 reaches this publication. Unknown plans, production/calibration work,
unowned Original captures, Frame Averaging and native Dual EXP do not acquire
this display phase.

VirtualReady success (`flush == 0`) does not end the phase. A matching native
DoneFlushing observer (`flush == 1`) does end it, as do cancellation, Off,
maintenance invalidation, exception or body exit. Matching an observer pointer
is a native software receipt. It is not a measured electrical shutter edge.

## Why a false result can be correct

Immediately after the user enables Always On, no capture body may exist yet:
the mode is selected, but the interface has not requested a plan, or phase 1
has not entered the ordinary body. The predicate must remain false there.

After successful DoneFlushing, the native body, image processing and required
Black Ref may still run. The predicate is false then even though the menu still
says Always On. It also stays false during maintenance and Original cleanup.
Broadening it to `mode == 1`, plan phases 1–3 or a selected technical-camera
mode would hide real capture/Black Ref/delay presentation and cross the current
software ownership boundary.

For a prolonged owned external wait, no timer clears `waiting_epoch`. Repeated
100 ms native timeouts keep the phase true, including well beyond the original
10 seconds. The formal native-service fixture already exercises 15 seconds
and a minute of such waits without manufacturing any RAW or Done receipt.

## Existing text hook and the reported presentation

`iq4_standby_timer_text_96()` delegates the exact original formatter first. Its
validated output is the 32-byte text cache at control `+0x2a1`. Only native
`CaptureExposing` state 1, ascending elapsed mode and a current owned waiting
phase clear that text and the `+0x2c8` seconds cache. The original timer is
neither stopped nor restarted.

The user clarified that the reported animation consists of changing seconds
and a shutter symbol. The old evidence did not establish independent spinner
acceptance; that limitation must not be turned into a claim that a separate
spinner caused this report. Static tracing of the ordinary native control
shows its timer text drawn over the normal static shutter image.

The current adapter's prefix, direction, delay, image-bearing flag and known
vtables match the native constructor and state-1 initialization. Both button
sizes set `+0xa0 = 0`. State-1 handling at `0x56dea8..0x56def0` sets delay 0,
direction 1 and seconds 0. The elapsed formatter unconditionally uses the
empty prefix at `0xbadaa8`, format `0xbadab0`, length 32 and the control's own
`+0x2a1` output buffer. The 12 timer pin windows do not overlap current
production hooks. The actual 7.1.8 image has its `0x56e360` call patched to
`iq4_standby_timer_text_96` at `0x439b508`.

All eight direct calls to native control constructor `0x56d590` pass the
settings group's StateTime object at `+0x29c0` into control `+0x288`. The
ordinary CM body writes state 1 to that same group's value at `+0x2a80`, then
publishes its notification. There is only one file-backed function-pointer
reference to StateTime getter `0x58661c`, at `0xbb20b8`.

These checks do not establish which eligibility check fails on the actual
camera. Host tests that stub `waiting_96 = 1` prove only the adapter's behavior
given that input. They cannot establish the actual software phase, read
service success or native control identity on the device.

## Initial recommendation (before the native post-flush trace)

Keep the capture runtime and its metadata/receipt lifecycle unchanged. Repair
the presentation adapter without changing the global capture state, request
DTO, event queue or timer. Native instruction execution must distinguish a
bad adapter guard from the valid StateTime/ownership boundary. If redundant
secondary/child identity reads are removed, retain the exact patched native
callsite arguments, original instruction pins and current owned waiting
predicate; do not replace software ownership with the selected menu mode.
Preserve the normal static shutter image and native hit target. Native long
exposure, Black Ref and delayed-release presentation stay native.

Repeat the waiting predicate after the locked state getter, before the display
decision. The existing formatter does this to avoid suppressing after an Off,
maintenance cancellation or matching receipt delivered during that getter.
Do not persist a UI suppression flag: a later native repaint must use fresh
state. A receipt that arrives after the final check may race one paint; no
capture ownership, hardware state or metadata should be changed to resolve a
single-frame visual race.

The optional `standby_trace_99` counters are unsuitable as a new guard. They
aggregate PL DoneFlushing and external-trigger events across all capture work,
have no request-generation identity, may be unavailable, and intentionally
never gate native event delivery. Their cumulative values cannot substitute
for the scoped observer receipt.

## Required host cases for the new display path

Exercise the actual repaired presentation adapter, including repeated paints while
owned standby waits; native resume after the predicate turns false; Original;
native long exposure state 2; Black Ref state 3; delay; invalid control/DTO/
instruction pins; native exceptions; Off or receipt between ownership queries;
and preservation of the normal shutter icon/hit target. Do not claim a display
or electrical timing test from service doubles.

Relevant existing source/evidence:

- `tools/firmware/low_latency_preparation_96/runtime.cpp`
- `tools/firmware/low_latency_preparation_96/timer_ui.cpp`
- `tools/firmware/low_latency_preparation_96/test_timer_ui.cpp`
- `tools/firmware/low_latency_preparation_96/test_runtime.cpp`
- `tools/firmware/standby_trace_99/trace.cpp`
- `analysis/firmware/low_latency_preparation_96/TIMER_UI_714.json`
- `analysis/firmware/low_latency_preparation_96/CAPTURE_WAIT_CHAIN_712.json`

No production runtime or display code was changed by this review.

## Final 7.1.9 review

Native execution established that matching DoneFlushing does not end the
ordinary body or CaptureExposing (1): the subsequent DoneIntegration wait
can keep that UI state active. The initial recommendation to retain the
pre-receipt predicate is superseded for presentation, not acquisition.

`iq4_standby_display_body_102` checks the exact current body CM, requested
generation, live selection and native-plan phase twice. It reads atomics only.
The timer adapter uses this query before and after the native StateTime getter,
with all original constructor/variant/pin checks retained. State 2, state 3,
delay, Original and unowned bodies remain native. The initial actual-exposure
portion in state 1 is also hidden; no acquisition state or timer is modified.

The formal runtime fixture passed pre/post-flush ownership, body return, Off,
maintenance, rejected request, foreign CM, stale/zero epoch and shutdown checks.
Query calls did not write DTOs, arm or enqueue capture, or read the clock.
Native constructor/tick tests passed both sizes and compare the old and new
post-receipt behavior. These are host observations; the unique device cause
and actual 7.1.9 shutter display still require device verification.
