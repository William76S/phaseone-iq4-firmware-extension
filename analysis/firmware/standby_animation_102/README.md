# Always On elapsed-time presentation

7.1.8 device feedback reported changing seconds over the shutter symbol while
Always On remained selected. The examined widget has a static native shutter
icon and a text overlay. A separate spinning animation was not established.

`check_native.py` runs the exact original StateTime DTO constructor, both
100-pixel and 170-pixel capture-button constructors, and native state/timer
events. It links the frozen 7.1.8 production timer object by default. With
`--current-source`, it compiles the current production adapter using the same
target flags and reruns those original constructors and events. Services for
OS timers, observers, memory reads, allocation and ownership queries are
explicit doubles. No camera, filesystem or display is operated.

The original production input SHA-256 is
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.

## Native UI evidence

| Item | Exact source |
| --- | --- |
| Main/secondary vtables | Constructor `0x56d590` installs `0xbadbb0` and `0xbadd10` |
| Child button | `0x549d78` installs `0xba6ef8` for both native sizes |
| Capture-state DTO | IQ Misc group `+0x29c0`; `0x57f424` calls `0x581d24`, which installs `0xbb2078` |
| CaptureExposing entry | `0x56dea8..0x56def0`: state 1 uses increasing seconds, no delay, status resource `0x560`, and clears child `+0x98` |
| Both status-image flags | `0x56d730` and `0x56d77c` set control `+0xa0` to zero |
| Elapsed formatter | `0x56e360`, old bytes `f46efa97`, target `0x409f30` |
| Formatter arguments | `x0=control+0x2a1`, `x1=32`, `x2=0xbadab0` (`%s%us`), `x3=0xbadaa8` (empty prefix), `w4=seconds` |
| Text binding | `0x56e37c` calls `0x54ab50`, storing the text buffer pointer in child `+0xc0` |
| Text drawing | `0x54a79c` calls `0x47b1cc` over the native static button drawing |
| Native timer rearm | `0x56e3c0` calls `0x715948` with 1,000 ms; unchanged |

Both constructor variants satisfy the old adapter's identity and field checks.
The checked 7.1.8 output's timer pin windows also still match the original
input. With a positive old ownership service result and state 1, the original
production adapter suppresses the text. Thus the observed device failure was
not reproduced as a wrong constructor offset, prefix or missing formatter
hook.

## Lifecycle distinction

The old predicate ends when the matching DoneFlushing observer returns.
That is a software phase boundary, not proof of the physical lens-shutter
edge. The native ordinary body can still be executing with UI state 1 after
that result:

1. `0x799e80..0x799ee0` publishes CaptureExposing (1).
2. `0x79a114` enters `0x788d98`.
3. `0x788f58` waits for DoneFlushing at CM `+0x12c8`.
4. On the matching result, `0x789098` calls the controller's native `+0x58`
   method. This analysis does not assign an unproven electrical meaning to it.
5. The tested 1/40-second request reaches `0x789310`, waiting for DoneIntegration
   at CM `+0x1438`, while CaptureState remains 1.

The final two native-chain fixtures return an explicit simulated matching
DoneFlushing result and stop at that subsequent integration wait. They do not
simulate a sensor or claim that a device naturally produces this result at a
particular time.

The event names are separate native sources: DoneFlushing (`+0x12c8`),
DoneIntegration (`+0x1438`), XTrigStartEvent (`+0x15a8`) and XTrigEndEvent
(`+0x1660`). CM `+0xf80` belongs to **CmForceStopIntegration**, not
DoneIntegration. LongExposing (2) is published by `0x789514..0x789580` after a
later native timed-wait path times out.

Child `+0x98 == NULL` is also not a precise physical pre-trigger marker. The
CaptureExposing initialization clears it and it remains clear during actual
short exposure; the state-2 branch does not restore it.

## Presentation-only correction and limits

The new adapter uses the exact live owned ordinary body until it returns,
while retaining the native state-1, direction, no-delay and identity checks.
It still leaves Original/unowned captures, LongExposing (2), Black Ref (3),
Delay Capture and all capture-state DTOs and native timers alone.

This deliberately also hides state-1 seconds during an owned short exposure,
not merely during a claimed pre-trigger period. State 2 continues to use the
factory long-exposure display. No acquisition or sync event is changed.

The fresh adapter passes eight native constructor/event cases. The actual
device cause and current on-camera appearance still require a user test.
`NATIVE_EVIDENCE_718.json` and `NATIVE_EVIDENCE_102.json` retain separate old and
fresh-object results and hashes.
