# IQ4 external standby: native cancellation and shutdown review

2026-10-12. **Offline static review with one bounded host emulation of original instructions. No device session, CameraSDK, firmware patch, build, or hardware acceptance.** Input: original P1Linux 6.03.21 User, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. Addresses below are ELF VAs, not file offsets. Window identities and the emulated cleanup write sequence are in [IQ4_CANCEL_STATIC.json](IQ4_CANCEL_STATIC.json).

## Result

A cancellation-aware wrapper around the **owned external DoneFlushing wait** can return through the native timeout/failure route and retain a real native capture-FSM reset. This is a plausible implementation route, not a completed safe continuous-standby contract. Setting the native timeout to zero alone is insufficient: the wait predicate does not admit abort or shutdown events, and native thermal shutdown asserts a different `BlockCapture` object rather than directly satisfying this wait.

The previous concern that timeout cleanup had no visible external-trigger disable is narrowed: it **asserts `MASTER_CTRL_CAPTURE_FSM_RESET`**, although no explicit `CAPTURE_ONE_SHOT_TRIGGER=0` write was found there. The native software reset sequence is proven; its electrical suppression of a late PC-sync edge and the state of the one-shot latch after reset are hardware/PL-contract questions not answered by these instructions.

## External timeout and native reset

`0x788f58` calls snapshot wait `0x713a18` with the DoneFlushing snapshot. The external timeout route writes `CAPTURE_CMD_FLUSH_EN (0x21)=0` at `0x788f68..0x788f74`, signals the caller-provided FailedCapture event at `0x788fd0..0x788fd4`, returns `1`, and reaches the CaptureManager failure cleanup at `0x79a2f8` via its caller.

The common cleanup `0x79a338..0x79a3c4` performs these writes in order, all through the original `0x77cee0` register setter:

| Register IDs | Values | Meaning established here |
| --- | --- | --- |
| `0x189, 0x182, 0x18a, 0x185, 0x186, 0x181` | all `0` | PL interrupt masks: sensor readout done, done flushing, extra samples, compression done, integration done, XTRIG_N respectively |
| `0x5e, 0x68` | both `0` | Original `0x7813a8` calls for channels 0 and 1; names not required to infer the reset below |
| `0x152` | `0` | `MASTER_CTRL_MASTER_RESET` |
| `0x151` | `1` | **`MASTER_CTRL_CAPTURE_FSM_RESET`** |
| `0x11` | `0` | `BLACK_EVALUATED_VAL` |

The last three writes are helper `0x7821e0..0x782224`, called at `0x79a3c0`. Helper `0x786348` called earlier is a single `RET`; it is not a stop primitive. Register descriptor records are `0xf5f4b8` (0x152, hardware word 101 mask 1), `0xf5f4f8` (0x151, word 101 mask 4), `0xf5f4d8` (0x153, word 101 mask 2), and `0xf5ea38` (0x11). The corresponding native names are `MASTER_CTRL_MASTER_RESET`, `MASTER_CTRL_CAPTURE_FSM_RESET`, `MASTER_CTRL_IMAGER_INPUT_RESET`, and `BLACK_EVALUATED_VAL`.

Host emulation executed that complete cleanup window and its original helpers, intercepting only `0x77cee0`; the resulting 11-write sequence matches the table. No real register writes or PL execution were modeled. This shows the reset is actually reached by the common software cleanup, rather than inferring it from a nearby unused helper.

Native reset release also exists: `0x782238` queries register `0x161`; its branches clear `0x151`, or first clear `0x153` then clear `0x151`. Do not invoke it independently to invent a rearm sequence. The next capture should retain native preparation and trigger programming.

## Abort does not complete this wait

`0x7139ac` returns whether thread `+0x98` is nonzero. It does not inspect abort, quit, temperature, queue length, or the notification flag at `+0xc0`. Delivery `0x713c6c` only sets `+0x98` for the awaited snapshot; other eligible events go into the thread's queue at `+0x40` and notify the condition variable. Notification alone cannot satisfy the predicate. `0x713a18` with timeout `0` selects the unbounded condition-variable wait at `0x713b38`.

The native `AbortCaptureEventHandler` constructor is `0x78d0bc`, its callback is `0x78d1b0`, and its real wiring is at `0x422a68..0x422aec`:

| Handler field | Bound object |
| --- | --- |
| `+0x18` | DigitalBack group `+0x1c0`, `DbAbortCapture` |
| `+0x20` | CaptureManager `+0xc20`, FailedCapture event |
| `+0x28` | CaptureManager `+0xb48`, `CmAbortCapture` bool |
| `+0x30` | CaptureManager `+0xf78` bool, whose event is `+0xf80` |
| `+0x38` | Heap event named `DummyMultiCameraEvent` (name at `0x9f5730`) |
| `+0x40` | CaptureManager `+0x1438` event |

On `CmAbortCapture=true`, `0x78d230..0x78d254` signals CM `+0x1438`, CM `+0xf80`, and the dummy event. **It does not signal CM `+0x12c8` DoneFlushing.** On FailedCapture delivery it sets DbAbortCapture true if false (`0x78d25c..0x78d2f8`). Do not rename the two other CM events to DoneFlushing or fake DoneFlushing to cancel a wait.

XfCameraInterface `0x8f9f70` consumes CmAbortCapture, clears interface capture state and signals CM `+0x1130` through the `+0x1128` accessor (`0x8fb66c`). That is another distinct event, not evidence that an external flush wait is released. Returning through failure also produces these native failure/abort effects, so an extension must latch cancellation and suppress auto-rearm rather than treating every cleanup as success.

Consequently an unbounded external snapshot wait can indefinitely hold its calling capture thread when no matching event arrives, even while unrelated abort/shutdown notifications are queued. This does **not** prove every device shutdown path hangs: native power/reset may independently affect hardware, and the complete process/thread teardown contract is not yet traced. It does prove that unrelated event notifications alone cannot guarantee the wait returns.

## Thermal protection and an accessible cancellation gate

The exact original `CriticalTemperatureHandler` is constructed at `0x8f42c4`, main call `0x4269fc`:

- first source is IQ4Temperature group `+0x1c8`, named `TemperatureSysmonPs` by `0x5f9134..0x5f9158`;
- second source is that group `+0x7e8`, named `TemperatureSensorBoardLocal` by `0x5f924c..0x5f9270`;
- outputs are group `+8` (`TemperatureMonitorState`) and `+0xe8` (`TemperatureMonitorStateFiltered`), named by `0x5f8110..0x5f816c`.

The classifier `0x8f4498` assigns 0/1/2 for the first source below 70 / from 70 to below 75 / at least 75, and overrides state to 3 when the second source is at least 70. These are observations of this original handler, not proposed thresholds or a complete inventory of protection mechanisms. The native transition/hysteresis logic starts at `0x8f4590` and uses `0x8f4698`; it must remain intact.

The digital-back manager observes its `+0x260` filtered-state DTO. State 3 takes `0x6b2eb0..0x6b2ed8`, then virtual `+0x38`. IQ4DigitalBackManager vtable `0xc07738` resolves that slot to `0x6b4f70`. This thermal shutdown function first asserts `*manager(+0x210)=true`, requests shutdown on native power-device objects via `0x8ca9f8`, then sets manager `+0x3ac01=true` and logs `Thermal shutdown`.

**Manager `+0x210` is BlockCapture, not CmAbortCapture.** Its binding is fully traceable:

1. DigitalBack group constructor `0x5ddc94`, at `0x5dde48..0x5dde60`, constructs bool `group+0xa40` named `BlockCapture` (`0xbc7dd8`).
2. Main `0x425ccc/0x425dd4` passes this pointer at caller `sp+0x78`; IQ4 manager constructor `0x6b4574` copies it via `0x6b45dc..0x6b45e0`; base constructor `0x6b18f0` stores it at manager `+0x210` at `0x6b19f0`.
3. CmAbortCapture is separately passed at main `sp+0x58` (`0x425c40`, `0x425de4`) and becomes manager `+0x200` at `0x6b19d8`.

It is also reachable from the existing interface object: main `0x41ec5c..0x41ec64` computes DigitalBack group `+0x10` (`DbDoCapture`), stores it in caller `sp+0x58` at `0x41ed2c`, then interface constructor `0x8f569c..0x8f56a0` stores it at interface `+0x3a8`. Therefore the proven pointer relationship is:

```text
DbDoCaptureDTO = *(XfCameraInterface + 0x3a8)
BlockCaptureDTO = DbDoCaptureDTO + 0xa30
```

Use its native bool getter contract, not a foreign camera ABI. Interface `+0x1b0` separately points to `DbAbortCapture`: main `0x41eca8..0x41ecac`, `0x41ecf0`, constructor `0x8f55e0..0x8f55e4`. A policy that polls only CM Abort misses the directly asserted BlockCapture gate. BlockCapture is also asserted by firmware-update shutdown at `0x6b4bb4`.

## Ordinary powerdown/reboot

IQ4DigitalBackManager virtual `+0x40` is `0x6b5028`. Native request values 1..3 enter the powerdown/reboot branch. It checks two unsaved-image counts and an override bool (`0x6b509c..0x6b51c4`); when permitted, it calls CM close-down `0x792e18` at `0x6b5248`, then performs native power-device shutdown with existing timeouts.

CM close-down `0x792e18` examines the enum pointed to by CM `+0xf70`. Only value 1 calls full PL close helper `0x782010`; other values log `Not done: Pl is not loaded`. `0x782010` includes the same capture FSM reset plus original interrupt/reset/peripheral shutdown writes. That is a native broad shutdown operation, not a safe replacement for per-shot cancellation.

The inspected `0x6b5028` body does not itself assert BlockCapture or CmAbortCapture. A continuous standby implementation therefore needs an independently latched ordinary powerdown/reboot request or acceptance gate in addition to the thermal BlockCapture gate. A hook at `0x6b5028` entry observes a request that may still be refused for unsaved images; conservatively stopping standby on such a request is reasonable, but it is not equivalent to proving native shutdown acceptance. Do not set the latch only after `0x792e18` because hardware reset/shutdown has already begun by then.

## Follow-up: abort ownership, quit and object lifetime

**Both abort properties can be true outside an owned capture.** DbAbortCapture is constructed true: `0x5ddd04..0x5ddd20` constructs DigitalBack group `+0x1c0` with `w2=1`. CmAbortCapture is also asserted in the interface's idle cleanup (`0x8fa1ac` onward). Neither is an unconditional admission prohibition or proof that the user has just cancelled.

The native DbAbortCapture reset/forwarding cycle is explicit:

- Main `0x425c88/0x425e14` passes group `+0x1c0` at caller `sp+0x10`; derived constructor `0x6b4634` loads it into x5 and base `0x6b196c` stores it at manager `+0x1b8`.
- `0x6b229c` clears it when manager `+0x1d8` (`DummyIxLinkSyncRequired`, constructed at `0x425b98..0x425bbc`) becomes true.
- The DbDoCapture=true admission branch `0x6b22cc..0x6b2630`, when manager `+0x274` permits capture, clears it at `0x6b24d4` before calling native CaptureStart `0x7a0808` at `0x6b24e4`. This is an admission reset, not an after-shot reset.
- On its event, `0x6b2af0..0x6b2c50` reads DbAbortCapture. If true and manager `+0x274` is false it sets CmAbortCapture true at `0x6b2bf0`; it always sets manager `+0x1e0` true, calls sequence abort `0x7a0ce4`, clears `+0x275`, signals the `+0x1f8` event and calls `0x6b2f84(true)`. The meaning of `+0x274` is not generalized beyond these native branches.
- XfCameraInterface's start branch separately clears CmAbortCapture at `0x8f7b2c`, clears DoneCapture at `0x8f7b54`, then sets interface active `+0x390=true` at `0x8f7b60`.

The interface has a real UI abort input: `0x8f5d58..0x8f5d7c` makes interface snapshot `+0x790` observe LVdata `+0xe68`, the event of its AbortCapture bool at `+0xe60`. On that snapshot, `0x8f825c..0x8f82d8` sets interface `+0x392=true` and DbAbortCapture=true if DbAbortCapture was false. The branch does not test the input bool's value before raising DbAbortCapture. It logs `Received AbortCapture` through `0xdc20f0`. Therefore an extension can publish an atomic cancellation generation at this exact interface event branch without borrowing the interface pointer on the CM thread. This is not proof that every camera UI view exposes a usable cancel control during standby.

Cancellation checks must be armed **after the owned native admission has cleared the native abort state**, and must latch cancellation across later native resets. FailedCapture itself also raises DbAbortCapture through the previously described handler; this is a failure consequence and must not be reinterpreted as a new successful transaction. An extension should not clear either native abort property merely to achieve admission.

### Native quit and shutdown entry points

The ELF `.rela.plt`/`.dynsym` maps `0x40a0a0` to `exit`, `0x409d20` to `_exit`, and `0x40a860` to `std::condition_variable::~condition_variable`. These identities are obtained from the input itself, not inferred from call patterns.

| Native path | Exact entry/observation | What is and is not established |
| --- | --- | --- |
| Ordinary powerdown/reboot | `0x6b5028`, w1 in 1..3; acceptance branch `0x6b51c8` | Entry may precede refusal due to unsaved images. The acceptance branch writes register `0x479=1` at `0x6b51dc`, then closes CM at `0x6b5248`. A stop generation must be published before these writes; publishing alone does not wait for CM cleanup. |
| Thermal | `0x6b4f70` | Native BlockCapture assertion and power-device shutdown, already proven above. Do not delay or replace protection to wait for an extension. |
| Firmware update shutdown | `0x6b4bb4` | Native BlockCapture assertion observed; this is another reason an extension must not clear the gate. |
| QuitCommand | Constructor `0x6c2ea0`, vtable `0xc153f8`, execute slot `+0x48 = 0x6c2f80` | Command 0 immediately calls `exit(0)` at `0x6c2fa4`. It does not wait for the interface's pending capture. A latch at command entry would suppress rearm but does not prove native capture cleanup occurs before process exit. |
| Other application quit command | `0x6c3c20..0x6c3c34` | Calls helper `0x6c321c(false)` then `exit(0)`. A QuitCommand-only hook misses this route. |
| Linux signal shutdown | Signal handler `0x45097c`; process pending-signal integer at VA `0x3d2a118` | The first signal is stored at `0x4509bc`. `0x450a30` registers this handler for signals 11, 15, 2. CrashHandlerThread `0x450be0` observes it and requests native shutdown via SystemSignalEvent. This is a real process-level pending-signal latch, not an interface run flag. |

The signal route is fully connected: startup constructs `SystemSignalEvent` at `0x40ba80..0x40baac`, stores its pointer at `0x3d29dc8`, passes it to CrashHandlerThread via `0x450a30`, and to main via x4. Main saves x4 at `0x418e3c` (`sp+0x450`), passes it at `0x425e30`, and IQ4DigitalBackManager stores it at `+0x3ac28` at `0x6b467c`. Manager `0x6b48b0..0x6b492c` subscribes and initializes the event to zero. CrashHandlerThread writes the signal value at `0x450d94`, then waits for the event to return to zero (`0x450d98..0x450de0`). Manager `0x6b4a94..0x6b4b98` handles a positive signal, sets its override `+0x3ac40=true`, invokes virtual `+0x40` (`0x6b5028`) with request 3, then clears SystemSignalEvent at `0x6b4b94`. CrashHandlerThread subsequently calls `exit` at `0x450e0c`.

This route gives an earlier process-level observation independent of the interface. It does not cover direct `exit` commands. It also does not establish that an arbitrary C++ read of the native signal integer is a synchronization contract; a production wrapper must use a defined cross-thread access mechanism or publish its own atomic generation from an exact hook. Additional fatal-error exits exist in the binary and are not enumerated as graceful-shutdown guarantees.

### Interface lifetime is not represented by a proven stop bool

XfCameraInterface vtable `0xdc2400` has nondeleting destructor `0x8fb70c`, deleting destructor `0x8fb76c`, and run entry `0x8f59c4`. Run's ordinary dispatch path loops at `0x8f6658`; no normal stop/return path was established. The nondeleting destructor destroys timers `+0x4f0`/`+0x400`, bool objects `+0x290`/`+0x1b8`, then calls OsThread destructor `0x713500`. That base destructor destroys conditions `+0x168`/`+0xc8` and queues `+0x68`/`+0x40`/`+0x18`, with no visible join, cancellation or wake. A destructor-entry latch cannot by itself guarantee a polling thread has released borrowed pointers before these objects are destroyed.

Do not use OsThread `+0x158` as a quit flag: `0x713704` sets it as a signal and `0x7135cc` consumes it; worker startup `0x713e40` also waits for and clears it before invoking run. Do not use `+0xb4` as one either: it is a diagnostic state changed by worker/wait scopes. No native Xf lifetime bool suitable for safe long-lived polling was proven.

A narrower design is supportable for further offline implementation review: the CM thread uses the CM/abort/snapshot already owned by its native capture call; interface-side code publishes only an atomic cancellation generation, and exact shutdown/quit hooks publish the same generation before stock behavior. This avoids extending an interface pointer's lifetime across threads. It **still needs proof of ordering against CM/PL close and object destruction**. For example, a 100 ms poll may return only after `0x6b5248` has started PL shutdown; blindly executing the normal register-writing failure cleanup then is an unresolved race. A stop latch guarantees neither quiescence nor disarm completion. Direct process exit also need not wait for that poll.

### The external flag is not a complete capture-stage guard

Dispatcher `0x79c488..0x79c4b0` publishes each stage from CM `+0x2718` to enum CM `+0x1e90` (value at CM `+0x1f50`). Stage 8 takes the distinct black-preparation acknowledgment path `0x79c5f8`; stage 9 takes `0x79c5d4`; neither enters `0x799b78` and the `0x788f58` DoneFlushing wait. Other stages can call `0x799b78` via `0x79c5cc`.

In `0x799b78`, w22 is the stage argument. On the ordinary `CM+0x26aa=false` path, `0x799f08..0x799f24` forms the external flag from `(stage != 5) && !CM[0x270b]`, provided `CM[0x270c]` is true. However, the `CM[0x26aa]=true` branch `0x79a494..0x79a4ac` can bypass the `stage != 5` comparison and feed `CM[0x270c]` into the shared `!CM[0x270b]` calculation. Thus **external flag w25 in the callee is not itself a positive ordinary-photo or non-black identity**.

The native default plan data at `0xd73320` is `[1,9,0,0]`; the alternatives selected for CM `+0x26fc` values 4/5 are `[6,9,0,0]` / `[8,3,9,0]` at `0xd73300` / `0xd73310` (`0x7941f8..0x7942ac`). These numeric observations do not alone prove a full black/calibration taxonomy. Do not extend every externally flagged wait or infer that all Black Ref stages are excluded. Further integration must positively bind the owned ordinary exposure stage, retain the rest of the native plan, and preserve stock waits for every unclassified stage. This review stopped before closing that classification.

## Concrete implementation requirements and remaining proof

1. Scope a bounded wait wrapper to the exact owned external call at `0x788f58`. Reuse the **same snapshot** across polls so a real completion is neither recreated nor discarded. Retain the original behavior for all other waits and capture classes. `100 ms` is an extension policy, not a native proven bound.
2. After owned native admission, before and between polls and again before accepting a successful wait result, check native CmAbortCapture, safely published DbAbortCapture/BlockCapture cancellation, an extension off/cancel generation and native shutdown/quit observations. Both native abort properties can start true; do not use that initial state to reject every admission or clear it artificially. Avoid CM-thread reads through borrowed interface pointers. Preserve the native temperature handler and its filtered-state transitions.
3. On cancellation, return the original wait's timeout result (`nullptr`) into `0x788f5c` so the native failure route and `0x79a338` cleanup execute; do not return a fabricated successful snapshot or signal DoneFlushing. Set extension cancellation state before returning, because stock FailedCapture propagates asynchronously.
4. After a completed normal shot, rearm only through native RemoteCapture and native readiness/lifecycle gates. A queue-empty check is a momentary observation, not an ownership fence against a newly posted user capture or shutdown. Keep one explicit extension-owned transaction and a cancellation generation; distinguish success, failure and user/native abort, and let existing processing/Black Ref complete.
5. Before firmware integration, prove the positive ordinary-capture stage guard and cancellation ownership, then prove ordering against ordinary shutdown, thermal, application quit and relevant teardown. Exact native entries are now documented above, but a latch alone does not order failure-cleanup register writes before native PL close, prevent destruction of a borrowed object, or make direct process exit wait for cleanup. These are specific remaining blockers, not grounds for claiming a native stop bool exists.
6. Before hardware acceptance, exercise sync arriving on each side of cancellation and reset, disconnected/stuck sync, repeated off/on, card/buffer failure, thermal protection and ordinary shutdown while waiting. Verify reset actually suppresses late edges, no old snapshot or sample becomes a new exposure, and the next native capture resets/rearms cleanly.

The original native cleanup materially supports a bounded-cancel approach. It does not justify replacing hardware/PL proof, shutdown coordination, or completion ownership with a blanket timeout bypass.

## Reproduction

The standard disassembler verifies the untouched input hash before decoding:

```sh
build/native-audit-env/bin/python analysis/firmware/manual_white_balance/backend/disasm_local.py 0x79a338:0x8c 0x7821e0:0x44 0x78d1b0:0x158 0x6b4f70:0xb8 0x6b5028:0x350
```

The bounded cleanup emulation used `Image` and `Emulator` from the adjacent `inspect_native.py`; allowed original windows were `0x79a338..0x79a3c4`, `0x7813a8..0x781490`, `0x7821e0..0x782224`, and `0x786348..0x78634c`. CM `+0x20a8` was a synthetic PL object, x19 was CM, and only register setter `0x77cee0` was intercepted. The run stopped before `0x79a3c4`. Its output is captured in the JSON companion. This emulation neither executes a whole capture nor represents threading or electrical timing.
