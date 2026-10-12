# IQ4 native re-arm insertion review

Offline static analysis only, 2026-10-12. Original IQ4 `P1Linux_6.03.21.bin`, 11,874,544 bytes, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. Addresses below are ELF virtual addresses, not file offsets. No camera, SDK, session, firmware modification, deployment, or hardware acceptance was involved.

**Finding:** `XfCameraInterface`'s ordinary event wait is a plausible place to admit a fresh native `RemoteCapture` request after startup or completed capture. The ABI, native dispatch route and previous-request cleanup are identified. This is **not yet a complete re-arm implementation proof**: special-mode admission, shutdown ownership, and races with other producers remain open. A larger flush timeout alone does not establish sustained standby.

The requested future UI contract is Main → Camera → Standby Mode, Original / 原版 versus Always On / 总是待命, default Original. This document adds no switch or runtime behavior. A disconnected setting or unconditional timeout bypass would not satisfy that contract.

## Native wait, queue and lifecycle

`XfCameraInterface` thread body starts at `0x8F59C4`; `0x8F59D4` saves `self` to stack `+0x88`. The candidate is exactly:

```text
8F6658  ldr x0,[sp,#0x88]    self
8F665C  mov w1,#0           timeout; zero is unbounded, not a poll
8F6660  bl  71384C          ordinary observer-queue wait
8F6664  str x0,[sp,#0x250]   observer returned to native dispatcher
```

Original bytes at `0x8F6658` (16 bytes): `e04740f9010080527b74f897e02b01f9`.

`0x71384C` locks the thread's mutex at `self+0xF8`, and waits on its condition variable at `self+0xC8`. The predicate `0x71381C → 0x6BEB50 → 0x70BD10` tests the observer queue at `self+0x40` for nonempty. Nonzero timeout takes `0x7140F8`; timeout returns NULL at `0x7138FC`. Zero takes `0x714184`, the unbounded predicate wait. There is no quit predicate in this examined path.

After waking, `0x713920–0x71395C` removes one queued wrapper (`0x7103F0`, removal argument 1), unwraps the observer, skips entries whose pending flag is already clear, and clears the returned observer's pending flag with `0x710864`. It unlocks at `0x713968` before returning. This is different from the selected-observer/snapshot wait `0x713A18` used elsewhere; those waits cannot be substituted indiscriminately.

Event delivery `0x713C6C` locks the same mutex. A matching selected/snapshot observer is stored to thread `+0x98`. Other observers go through `0x7144A8`: read the old byte at observer `+0x38`, set it to one, and queue the wrapper only if it was previously not pending. Queue insertion is `0x7104D8 → 0x70BC18 → 0x70BB78`; removal is `0x7103F0 → 0x70BC44`. The native queue coalesces observer identities. It does **not** store a historical boolean value for each notification. Handlers read the current property value.

Therefore a wrapper must return every non-NULL observer unchanged to the original dispatcher, then wait again on its next invocation. It must not pop or clear native events itself, synthesize a NULL event into the dispatcher, or set `RemoteCapture=true` while old Done/false notifications remain unhandled. A bounded native wait can supply an idle opportunity, but a timed-out queue is only a momentary observation: a producer can post immediately afterward.

The thread constructs its observers before the first candidate wait. It also emits startup notifications at `0x8F65E0–0x8F6654`, including events in groups at interface `+0x608` and `+0x618`. The first visit to `0x8F6660` does not mean initialization notifications have been dispatched. Startup admission must drain them and then read live readiness/inhibit state.

The native dispatch region `0x8F6658–0x8F8FA8` loops back to this wait; no ordinary return/end or quit branch was identified. `0x8F8FAC–0x8F94FC` is observer exception cleanup/rethrow, not a normal shutdown epilogue. The next function starts at `0x8F9500`. A finite wait wrapper must preserve native exception/lifetime behavior; NULL is not a shutdown signal. A persistent shutdown/cancellation fence must come from separately established lifecycle ownership, not an invented check at this function's end.

## Fresh RemoteCapture and completion ordering

Let `I` denote the interface and `CM = *(I+0x670)`.

| Native object | Evidence |
|---|---|
| `RemoteCapture` bool DTO at `*(I+0x618)+0xE0` | Constructor `0x6052C8–0x6052E4`, literal `0xBD4D58` (`RemoteCapture`), initial false |
| RemoteCapture observer `*(I+0x788)` | `0x8F5D18–0x8F5D48` subscribes to that DTO's `+8` event |
| `CameraReadyForCapture` bool at `*(I+0x618)+8` | Constructor `0x6052A8–0x6052C4`, literal `0xBD4D40` |
| Camera type DTO pointer `*(I+0x398)` | Initialized from settings group `+0x748` at `0x8F567C–0x8F5688` |
| Native CM ready DTO `CM+0x7E8` | Accessor `0x8FB584`; read by `0x8FA1AC` |
| Native CM Done DTO `CM+0xA70` | Accessor `0x8FB5B8`; observer `I+0x728` wired at `0x8F5A48–0x8F5A7C` |
| Interface capture-in-progress byte `I+0x390` | Initialized false `0x8F5668`; completion branch reads it and clears it at `0x8F7A84` |
| Native bool getter / setter | `0x41497C` / `0x4149B0` |

`0x4149B0` locks the DTO, compares its current byte at `+0xC0` against the requested value when change filtering at `+0xC4` is enabled, writes the new value, unlocks, and signals its `+8` event only when a change occurs. Calling it with true on an already-true `RemoteCapture` does not guarantee a fresh request. Calling it while a false notification is still pending can cause that same coalesced observer to be handled as true.

RemoteCapture dispatch compares the returned observer with `I+0x788` at `0x8F7D68`, reads the current bool at `0x8F7D7C–0x8F7D90`, then reads camera type. For type 3, a true value takes the technical-camera route. It reads the delay setting from `*(I+0x608)+0x2800`; delay greater than 1000 starts the native timer at `I+0x4F0`, otherwise `0x8F7E20–0x8F7E3C` sets `*(*(I+0x3A8))`'s bool via its original virtual setter (`DbDoCapture`). The route then retains the native RemoteCapture timer behavior at `0x8F80EC`. This branch contains no independent ready, Live View, Frame Averaging or Dual EXP admission check. Native request delivery is proved; permission to generate that request is a separate obligation.

The Done observer handler is `0x8F7944–0x8F7A88`:

1. Identify `I+0x728`, stop timer `I+0x400`, and set `RemoteCapture=false` at `0x8F7964–0x8F7974`.
2. Read current CM Done bool via `0x8FB5B8`. If true, set another native CM handshake at `CM+0xE88` (`0x8FB5D0`).
3. Only when `I+0x390` and current CM Done are both true, call native completion `0x79D830` at `0x8F7A2C`, optionally refresh native readiness via `0x8FA1AC`, then clear `I+0x390` at `0x8F7A84`.
4. Return to the native wait. The false RemoteCapture notification generated in step 1 must still be dispatched before an injected true.

An observer identity alone is not proof of successful completion: Done can change false as well as true, and old coalesced notifications can outlive the state that generated them. Likewise, the state/stage observer `I+0x758` seeing enum 9 at `0x8F77C0–0x8F78A4` invokes `0x8F9F70`, marks `I+0x699`, and calls `0x8FA2F0`; this is not the same boundary as the separate Done observer. The extension must retain its own generation/owner, recognize the matching successful Done value, allow original cleanup to finish, and reject canceled/failed generations.

## Admission evidence and remaining blockers

`0x8FA1AC` reads native CM ready (`CM+0x7E8`). Camera types 1/2 also require a false bool at `*(I+0x618)+0x5678`; type 3 does not take that extra check. The helper publishes interface ready DTO `I+0x290` and the CM handshake reached through `0x42FB50`. It does not prove that type-3 special modes or shutdown are safe.

The following are **necessary proposed admission requirements**, not a proven complete native conjunction:

- Exact technical-camera type 3, mechanical external shutter (electronic shutter off), native CM ready, `I+0x390=false`, `RemoteCapture=false`, no native capture request already pending, and no extension-owned transaction outstanding.
- Live View request and active state both false; no local/UI sequence, Frame Averaging, Dual EXP, black/calibration special workflow, or another capture owner active/pending.
- `DbAbortCapture`, CM abort/failure, thermal/global BlockCapture and accepted shutdown fences remain inactive; cancellation generation is unchanged immediately before admission.
- Admit only after native queue draining and native prior-completion dispatch, then use original `0x4149B0(RemoteCapture,true)` once. Let the resulting observer and DbDoCapture route run normally. Preserve native processing, black reference, storage and failure cleanup.

Exact unresolved or incomplete mappings at this bounded stop:

| Gate | Static evidence obtained | Still needed before a complete implementation claim |
|---|---|---|
| XT request path; generic sequences still unresolved | `0x8F6E..0x8F71..` dispatch paths copy `XtCaptureSettings` from `*(I+0x648)+0xD58` through `0x5D081C` into interface `+0x6AC`; active paths set `I+0x698` and issue native capture requests. Follow-up constructor proof: `0x5CD180–0x5CD1DC`, literal `0xBC3488`. This is not proof of a generic sequence structure | Complete current/pending sequence ownership and all entry/cancel paths; `I+0x390=false` alone does not cover sequence gaps |
| Frame Averaging | Native group constructor `0x685A8C–0x685AE8`: `+8=FrameAveragingIsActive`, `+0xE0=FrameAveragingInProgress`, `+0x1B8=FrameAveragingIsReady`. Settings constructor `0x57F624–0x57F644`: settings `+0x36D8=FrameAveragingMode` | Reachable group pointer from this interface or its existing dependencies, exact mode enum admission and pending start/stop lifecycle; do not guess these offsets onto another group |
| Dual EXP | Native constructor `0x69B154–0x69B190`: group `+8=DualExposureLaunchTool`, `+0xE0=DualExposureIsActive` | Reachable group pointer and native sensor-operation mode exclusion, including pending activation; an active-tool bool alone is not proved sufficient |
| Live View | Native `LiveViewActive` DTO constructor reference `0x605664`, literal `0xBD4F00`, in the same group constructor as RemoteCapture | Exact request/active member offsets and ownership transition conjunction remain unclosed here |
| Abort / global block | `I+0x1B0` is the DbAbortCapture pointer. `DbDoCaptureDTO=*(I+0x3A8)` and `DbDoCaptureDTO+0xA30` reaches BlockCapture; established in the companion cancellation review | Generation fence across queued/in-flight native abort, and verification of all relevant block sources; reading false once is not synchronization |
| Shutdown / lifetime | No ordinary quit branch in the native interface dispatcher or ordinary queue predicate | Exact accepted shutdown boundary, persistence of the inhibit through teardown, and wrapper's unwind/lifetime compatibility |
| Multi-producer race | Native queue releases its mutex before returning; DTO setter serializes that property only | A queue-empty observation plus multiple DTO reads is not atomic ownership acquisition. Establish that another capture/sequence/shutdown cannot slip between final checks and request publication, or conservatively suppress/revoke the extension generation without consuming user work |

See `IQ4_CANCEL_REVIEW.md` for the distinct flush-wait observer, failed-capture reset, abort sources and thermal/power boundaries. Its findings are complementary: canceling an armed hardware wait and safely admitting the next capture are separate lifecycle obligations.

## Source identity and reproducible window checks

The original file's full SHA was verified before this review's window checks using the existing hash-guarded `Image` ELF reader in `inspect_native.py`; Capstone/cached disassembly was used to inspect original instructions. No machine-code execution or synthetic concurrency test was performed for this re-arm review. Ranges are half-open ELF VA ranges, and SHA-256 is over original bytes in each range:

| Window | VA range | SHA-256 |
|---|---|---|
| Wait ABI | `8F6658–8F6668` | `b928de72d5f9f225aca63da95adb8d8d84055723b269417e48d75b091240806b` |
| Native ordinary queue wait | `71384C–7139AC` | `3d643f9b67f536cf428adad341847bca9882403290f92ca6ef628a1f11ede1fe` |
| Coalescing delivery | `713C6C–713D40` | `cbda9486e79ee617538ffc4b070abca05b04b3ffae62c23c1db6bd4292de17c5` |
| Remote observer wiring | `8F5D18–8F5D4C` | `12b03364db2a5e16e12183168a8ec3dbb08911d938a6e9897281aec754474c2e` |
| Technical-camera RemoteCapture route | `8F7D68–8F7E5C` | `b66486f34860482a006a165074215ccb3c046e1aadb4d843d6eeb6645443d69b` |
| Done dispatch | `8F7944–8F7A8C` | `9780bc473d24a93336cb4899a3fc952b0f4278aac9125330d88c4fe007e21591` |
| Readiness helper | `8FA1AC–8FA2F0` | `6bb313f49b07de7a9bcd05e06e493b9e069577d8a6c329a28986f845e04ce6d3` |
| Bool setter | `4149B0–414A60` | `5f1f29be3e97a6d8a3a65467acf3441e3f2ee2985467c7b1b7f02cc6a9e1e83a` |

This result supports continued offline implementation research. It does not establish hardware zero-latency timing, an indefinitely safe sensor-power state, or a deliverable Always On feature.
