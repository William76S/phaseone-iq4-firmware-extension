# IQ4 Always On admission review for 7.0.30

2026-10-13. Offline static review of the shipped 7.0.29 build and its unchanged native input. This is evidence for corrective work, not a 7.0.30 build or device acceptance report. No camera connection, device operation, process-memory capture or production-source edit was performed for this record. Earlier evidence files are retained unchanged.

## Result and scope

Two admission problems are reproducible from the reviewed control flow: admission requires a complete 500 ms interval without an interface event, and the native `CM+0x8112` flag can remain set after the normal Live View exit path. Either can prevent an Always On request from being issued while the menu continues to show Always On. The latter flag also carries a real native resume action; simply deleting its check is not a complete correction.

The final 7.0.29 runtime byte pins, installed hooks and external-wait argument mapping checked here are consistent. No positive evidence was found that the DoneFlushing snapshot address, external flag register or abort DTO stack offset is wrong. The checked ordinary plan fields do not change between plan admission and the first ordinary stage body along the admitted native path.

The user reported selecting Always On with ES off, then seeing a 10-second countdown and “CamIf aborted capture” when using the manual shutter; the user also reported that the setting had returned to Original afterward. These are user observations, not a trace of `transaction`, `CM+0x8112`, event cadence or the selected native branch. This review does **not** establish which admission problem, if either, caused that particular run.

## Inputs and final-build checks

| Artifact | Size | SHA-256 |
|---|---:|---|
| `analysis/firmware/extracted/P1Linux_6.03.21.bin` | 11,874,544 bytes | `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb` |
| `build/repro7.00.29/linked/P1Linux_RatioMask_JPEG_7.00.29.bin` | 14,641,752 bytes | `fbe4de6165e14edb9dc61f6c3e88a45c7741ccc2ff71773150bcefad83ca4e14` |

All addresses below are ELF virtual addresses. Mapping the final User file through its `PT_LOAD` segments and comparing every `standby_pins96` entry from the 81-entry `tools/firmware/low_latency_preparation_96/pins.h` at the start of this review produced **81 matches, zero mismatches**. The later corrective pin additions are reviewed separately below. An independent UI review also reported all seven standby UI pin windows matching this same final User. These checks establish compatibility with the final file; they do not claim that memory was read from the user's running camera.

The following final instructions decode to the listed extension symbols, matching `build/repro7.00.29/linked/LINK_REPORT.json`:

| Native callsite | Final instruction bytes | Final target | Symbol |
|---|---|---|---|
| `0x4f30b0` | `de4dfa94` | `0x4386828` | `iq4_standby_camera_append_96` |
| `0x8f6660` | `e926ea94` | `0x4380204` | `iq4_standby_interface_wait_96` |
| `0x79cd94` | `6591ef94` | `0x4381328` | `iq4_standby_capture_plan_96` |
| `0x79c5cc` | `4894ef94` | `0x43816ec` | `iq4_standby_capture_body_96` |
| `0x788eb0` | `11f6ef94` | `0x43866f4` | `iq4_standby_virtual_wait_wrapper_96` |
| `0x788ec8` | `7ce3ef94` | `0x4381cb8` | `iq4_standby_arm_96` |
| `0x788f58` | `e2f5ef94` | `0x43866e0` | `iq4_standby_external_wait_wrapper_96` |
| `0x78928c` | `8be2ef94` | `0x4381cb8` | `iq4_standby_arm_96` |
| `0x6b51dc` | `4b45f394` | `0x4386708` | `iq4_standby_power_write_wrapper_96` |
| `0x6b1fe4` | `2240f394` | `0x438206c` | `iq4_standby_manager_wait_96` |

This is a focused list of checked hooks, not the complete firmware hook inventory. No patch overlap was found in the 81 runtime pin windows. Native disassembly is reproducible with `build/native-audit-env/bin/python analysis/firmware/manual_white_balance/backend/disasm_local.py 0xADDRESS:0xSIZE` against the input above.

## External-wait ABI and snapshot identity

At native `0x788f58`, `x0` is the current native thread returned by `0x710b0c`, `w1=w21` is the original timeout, and `x2` is the observer loaded at `0x788f50`. The final wrapper at `0x43866e0` adds the following arguments before tail-branching to `iq4_standby_snapshot_wait_96` at `0x4381878`:

```asm
ldr x3, [sp, #0x238]  // native CMAbort DTO
mov w4, w25          // native external-shutter flag
mov x5, x24          // native capture properties
mov w6, #1           // DoneFlushing snapshot
b   0x4381878
```

The virtual-ready wrapper at `0x43866f4` supplies the same argument mapping with `w6=0`.

The original caller `0x799b78` has `x19=CM`. It builds `CM+0x2278` in `x24` at `0x799d8c..0x799d98`; at `0x79a09c..0x79a0ac` it stores `CM+0xb48` at caller `sp+8`. The observer pointer is stored at caller `sp+0x38` at `0x79a0b8..0x79a0c4`, and the external boolean is stored at caller `sp+0x50` at `0x79a104`. It passes the properties in `x4` at `0x79a10c` and calls `0x788d98` at `0x79a114`.

The callee reserves `0x230` bytes, assigns `x24=x4` at `0x788dcc`, and loads `w25` from its `sp+0x280` at `0x788dd8`. Consequently, the wrapper's `sp+0x238` is the caller's `sp+8`, and native `sp+0x268` is the caller's observer slot. These offsets are internally consistent.

The DoneFlushing snapshot is constructed at `0x799dbc..0x799dcc` from `CM+0x12c8`, receiver `CM`, and storage at the outer frame's `sp+0x148`. Constructor `0x710524` installs vtable `0xc23c90`, preserves its source at snapshot `+8` through `0x4e5e5c`/`0x4e5e84`, and stores its receiver at `+0x30` at `0x710570..0x710574`. The separate ready snapshot at `0x788e1c..0x788e30` is built from `CM+0x1b10` and passed to `0x788eb0`.

Thus the runtime checks for the exact observer vtable, `observer+0x30==CM`, `observer+8==CM+0x12c8` or `CM+0x1b10`, abort DTO `CM+0xb48`, and properties `CM+0x2278` match the native construction. This audit found no basis for replacing the snapshot or weakening its identity checks. Whether a particular device call acquired `body_cm` ownership still requires runtime evidence.

## Plan admission versus first ordinary body

The reviewed `ordinary_plan` predicate requires plan words at `CM+0x2718` to be `[1,9,0,0]`, byte `+0x26aa==0`, word `+0x26fc<=3`, bytes `+0x2708==0`, `+0x270b==0`, `+0x270c==1`, and the ordinary settings/production configuration. The plan wrapper at `0x79cd94` runs after native plan preparation `0x7941f8` at `0x79cd8c`.

On the accepted ordinary route through native `0x79c3c8` to the first body call at `0x79c5cc`, native code publishes current-stage notifications and writes other fields including `CM+0x1f50`, `CM+0xe88+0xc0`, and the `CM+0x1e90` DTO. It does not alter the listed `ordinary_plan` fields before that first body call. The write to plan slot `CM+0x2724` at `0x79c554` follows the frame-averaging path through `0x79b2d8`; the reviewed ordinary configuration excludes that route by requiring both relevant settings/production selections to be zero.

Later stage-plan changes following the body, including a requested native Black Ref, are separate from the first-body admission check. There is no static evidence here that ordinary native progression alone invalidates `ordinary_plan` between the two wrappers. This is not a proof against a concurrent external setting change; those changes must remain cancellation causes.

## Why a visible 10-second failure does not identify ownership

Native `0x788f00..0x788f2c` selects a DoneFlushing timeout from 1,000, 2,000, 10,000 or 11,000 ms. In particular `0x788f10` materializes `0x2710`, and the conditional selections at `0x788f24..0x788f2c` determine the supplied `w21`. The original call at `0x788f58` waits for the exact DoneFlushing observer. Its failure route clears PL register `0x21`, emits FailedCapture at `0x788fd0..0x788fd4` on the external route, returns the native failure result, and reaches the native cleanup path at `0x79a2f8` and following code.

For a correctly scoped owned external wait, the extension repeatedly invokes `0x713a18` with 100 ms and has no accumulated 10-second deadline. It exits on the real snapshot or cancellation: changed mode/generation, permanent halt, native CMAbort, PauseLiveView, or EnableLiveView. An unmatched scope delegates the original timeout unchanged. Therefore a 10-second outcome is compatible with the original fallback path, but the observed duration alone does not prove that path or its cause.

Returning to Original after the error also does not prove that ownership had been acquired. In the reviewed 7.0.29 interface wrapper, an event equal to `*(I+0x790)` calls `cancel()` whenever mode is nonzero, without requiring `transaction!=0`. Native construction at `0x8f5d4c..0x8f5d7c` binds that observer to `LV+0xe68`, the event of the `LV+0xe60` bool. Native abort cleanup sets that bool and notifies the event at `0x8fa0dc..0x8fa0fc`. An ordinary timeout can therefore produce the later mode change even if the extension transaction remained idle throughout.

The menu checkmark reads the requested mode; it is not a positive indication that the native external trigger is already armed. No additional UI status or behavior is claimed in this report.

## Static defect: requiring 500 ms of event silence

The reviewed interface wrapper first calls `0x71384c(I,500)`. Every non-NULL observer returns unchanged to the original dispatcher. Only a NULL return reaches environment/idle validation and issues `RemoteCapture=true` for a new request.

Native wait `0x71384c` constructs a new timeout deadline on each call at `0x7138bc..0x7138e4`, returns one queued observer at `0x713958..0x713974`, and returns NULL on the timeout branch at `0x7138f8..0x713900`. After dispatching a real event, the next wrapper call starts a new 500 ms interval. An event arriving once every 400 ms, for example, can keep restarting the wait even when the queue is empty between events. This control flow allows indefinite admission starvation; it does not require a permanently full queue.

The interface has numerous DTO observers and native timers. Its `I+0x400` timer is bound through observer `I+0x838` at `0x8f6210..0x8f6230`; native sites start it with 500 ms at `0x8f66cc..0x8f66d8` and 1,000 ms at `0x8f80fc..0x8f8104` under their respective conditions. These examples confirm that real timed events share the dispatcher. This audit did **not** establish an unconditional idle telemetry source with a period below 500 ms, nor measure the user's event cadence. The defect is the silence requirement itself, not a claimed measured frequency.

A bounded correction can use a short nonzero empty-queue probe, such as 1 ms, only when mode/generation is live, the transaction is eligible for new admission or completed-state processing, and environment plus idle checks pass. Other states should retain the longer wait. In particular, requested-but-not-admitted and active states must not become a 1 kHz polling loop. Every real observer must still return to native dispatch unchanged, and the environment, idle state and generation must be checked again after the NULL return before publishing a request. A zero timeout is not the required probe: the native convention uses zero for an indefinite wait.

A NULL return is not a lock against another producer queuing an event immediately afterward. This correction improves opportunity to admit; it does not establish atomic exclusion of all request producers. Preserve the existing positive queue receipt, Done receipt and generation checks.

## Static defect and lifecycle obligation: `CM+0x8112`

The independent native lifecycle review identified the following state transitions; the principal instruction windows were also re-disassembled for this record:

| Native path | Relevant state change |
|---|---|
| Constructor `0x799420` | Initializes the word covering `CM+0x8110..0x8113` to zero. |
| Pause routine `0x796278` | Sets PauseLiveView (`CM+0x560`) true at `0x7962a0..0x7962ac`, calls `0x792d58(CM,0)` at `0x7962b8`, then sets `CM+0x8112=1` at `0x7962d8`. |
| Native stop `0x792d58` | Clears `CM+0x8113` at `0x792e04`; it does not clear `+0x8112`. |
| Capture entered from Live View | `0x79cca8..0x79ccfc` can set `CM+0x8112=1` when `+0x8113` was set. |
| Live View start `0x79d3a8` | Clears `CM+0x8112` at `0x79d3cc`; later sets `+0x8113` at `0x79d5ec`. |
| Normal Live View thread exit | Clears `+0x8113` at `0x79e5a4`, clears PauseLiveView and notifies at `0x79e5d4..0x79e5dc`, clears Running (`CM+0x710`) and notifies at `0x79e63c..0x79e644`; the reviewed exit path does not clear `+0x8112`. The alternate virtual setters receive false at `0x79e7a4..0x79e7a8` and `0x79e77c..0x79e780`. |

The sequence that first sets `+0x8112`, then follows the normal exit cleanup, can leave `+0x8112==1` while the active/pause/running state is false. Because 7.0.29 `environment()` requires both `+0x8112==0` and `+0x8113==0`, this retained flag can prevent automatic admission. With transaction zero, an environment rejection remains dormant and does not itself clear the selected mode. This establishes a reachable state mismatch in the admission predicate, not a measurement that the user's camera held that state.

However, `+0x8112` is **not merely a stale current-state flag**. The interface Done handler checks interface active state `I+0x390` and native CMDone at `0x8f79d0..0x8f7a20`, then directly calls `0x79d830(CM)` at `0x8f7a2c`. That function returns immediately if `+0x8112==0`; otherwise it clears PauseLiveView, locks `CM+0x1a8`, invokes the native PL stop `0x792d58` at `0x79d890`, calls preparation `0x7975d0` at `0x79d8c4`, and invokes Live View start `0x79d3a8` at `0x79d8cc`. That start clears the flag and can restore Live View.

This direct interface-thread call is outside the CM queue callback wrapper at `0x792d4c`. The earlier [lifecycle evidence](IQ4_LIFECYCLE_HOOKS.md) deliberately excluded the flagged state because the shutdown callback fence did not account for this direct completion work. Removing only the `+0x8112` admission check would open that unaccounted native PL/resume path. It cannot be described as a complete or established-safe fix.

A correction that admits this state must also account for the direct Done/resume call in accepted-shutdown ordering and preserve real Live View cancellation. Keep the actual Live View DTO checks, `CM+0x488`, `CM+0x560`, `CM+0x710`, and `+0x8113` relevant to current operation. Do not clear `+0x8112` merely to pass admission or suppress native restoration without a separately proven ownership and lifecycle contract.

The selected implementation plan adds one callsite wrapper at `0x8f7a2c`, original bytes `8197fa97` (`bl 0x79d830`), with native argument `x0=CM`, named `iq4_standby_resume_lv_96(cm)`. It may skip the retained native resume intent only for the matching completed extension transaction (`transaction==3`), on the verified interface owner thread with its recorded CM binding, when the actual current Live View state remains off. It leaves `CM+0x8112` untouched. Other permitted native Done calls delegate to the original function.

Every delegated interface completion must acquire an interface-active bit (`4`) in the same atomic state as the CM callback-active bit (`1`) and permanent closed bit (`2`). Accepted ordinary shutdown closes admission and defers while either active bit remains, then resumes only after both have exited. Entry after closure must not run an unaccounted native resume. Releasing either active bit must preserve the other bits, including closure, and must also occur on exception unwind. This maintains the nonblocking manager behavior and thermal priority described in the earlier lifecycle evidence.

These are the coordinated correction's intended conditions, not a statement that its source, final instructions or behavior have already passed review. In particular, scope mismatch must retain native behavior while admission is open; it must not become an unrestricted suppression of all Live View restoration. Native `0x79d884`'s `CM+0x2088` check is not a fallback EnableLiveView gate: its zero branch calls `0x793d58` and rejoins the same stop/preparation/start sequence at `0x79d888`.

## Follow-up: frozen correction source review

The subsequent read-only review found no blocking issue in the frozen implementation of the scope check, native delegation or shared shutdown state. This is a source and host-test result; the 7.0.30 final linked artifact is outside this check.

| Reviewed source | SHA-256 |
|---|---|
| `runtime.cpp` | `27e0bff7841b74ab5c9cc26a56d4eba51830942ea41adb47528bfa6e5b2e37fc` |
| `runtime.h` | `493307635505daec3ba8cb5f186a6081ef0cadb5d9e6bdb0e72927fe9734999e` |
| `test_runtime.cpp` | `d70d657b59e1cdf05a03959fe12219357c92d9db8f7d23120490ca1a9227ac98` |
| `test_shutdown.cpp` | `17104db7985f2be04fbb086e440e5ba5c6ea6a2df04e02f72517569776dc9e33` |
| `pins.h` | `ba82e0efc83831f2950f6f5c001c7f5c500bcb5e8ac661ee3d86d27770021e2b` |

Paths in this table are relative to `tools/firmware/low_latency_preparation_96/`. The current **85** pin windows all match the unchanged native input, and none overlaps the new patched instruction at `0x8f7a2c`. The new production manifest entry has original bytes `8197fa97`, original target `0x79d830`, and replacement symbol `iq4_standby_resume_lv_96`. This checks the new source-level registration, not final relocation output.

Specific behavioral checks:

- `requested_interface` is recorded with the request. The resume wrapper first requires completed transaction 3 and matching CM, then compares native current-thread identity to that interface before following its memory. Interface/CM vtables, the interface's CM binding, all retained Live View DTOs and `+0x8113` must match the off state before suppression. A failed checked read delegates to native behavior while the dispatch gate is open.
- The suppression does not depend on current mode or generation. Turning Original on the same completed owned request therefore cannot revive retained Live View history. It does not write `+0x8112`. A real Live View request/state causes native delegation; no completed owned transaction also causes delegation.
- Never-enabled Original has transaction zero and an open dispatch gate. Its Done call still reaches `0x79d830`; accepted shutdown retains the existing native behavior because `touched==0`. Tracking the entry does not itself defer this case.
- CM-active `1` and interface-active `4` can coexist as state `5`. Closing produces state `7`; leaving CM yields `6`, leaving interface yields `3`, and the last exit yields `2`. The manager's retry condition requires exactly `2`. Each exception path releases only its own bit. If closure wins before a new entry, that new native callback does not run. If entry wins first, closure observes the active bit and defers. The manager does not synchronously wait for either callback.
- The native instructions immediately following the new callsite (`0x8f7a30..0x8f7a88`) read Ready, may run `0x8fa1ac` to publish DTO state, and clear interface active `+0x390`. The reviewed `0x8fa1ac` body changes DTOs and does not add another direct PL resume call outside this new wrapper.
- The capture plan/body, stage classification and snapshot extension remain unchanged by this correction. Only stage 1 can acquire body ownership. The native body return flag is preserved, including the value requesting Black Ref. The new Done hook is after completion of the native stage plan; it neither replaces a black/calibration wait nor fabricates a snapshot or queue receipt.
- A 1 ms interface probe is selected only for mode enabled, not halted, phase 0 or 3, and current environment plus idle admission. A real observer is still returned unchanged. A NULL result rechecks current admission and generation. Phases 1 and 2 retain 500 ms waits, and publishing RemoteCapture immediately breaks the idle predicate, preventing a new-request polling loop.

Both current host fixtures were independently compiled and run with C++17, `-O2 -Wall -Wextra -Werror -UNDEBUG -pthread`, using the macOS SDK and C++ header search paths used by `tests/run_current.py`. `test_runtime.cpp` and `test_shutdown.cpp` passed. The former includes retained-history admission, actual Live View exclusions, current-thread/binding mismatch, periodic-event delivery, no duplicate request, Off recheck, and 150 modeled 100 ms empty external waits before a real snapshot. The latter uses real separate host threads for both native callback doubles, both entry/exit orders, closure and exception cleanup, deferred signal acknowledgment, never-enabled Original, and immediate thermal stop publication. These are host models, not elapsed-time or hardware measurements.

## Follow-up: interface timers do not impose a separate 10-second cap

The exact constructor strings identify `I+0x400` as **`ResetRemoteCaptureTimer`** (`0xdc1f18`, constructor call `0x8f5730`) and `I+0x4f0` as **`TechCamSelfTimer`** (`0xdc1f30`, constructor call `0x8f5748`). They are separate timers with different purposes.

`ResetRemoteCaptureTimer` is bound to observer `I+0x838` at `0x8f6210..0x8f6230`. The reviewed native starts use 500 ms at `0x8f66d4..0x8f66d8` or 1,000 ms at `0x8f8100..0x8f8104`. Its event handler at `0x8f840c..0x8f8448` only clears `LV+0x1b8` and `LV+0xe0` (RemoteCapture), then returns to the interface wait loop. It does not count ten ticks or set DbAbort/CMAbort.

For the admitted camera type 3, the resulting RemoteCapture=false event follows `0x8f7dc8..0x8f7dd0` to `0x8f80ec`, and returns through `0x8f80f4` to the event loop. It does not execute the capture-command setter used by the true branch at `0x8f7e18..0x8f7e3c`. Thus this pulse-reset event is not an independent termination of the native external waiting capture. Native Done also stops this timer at `0x8f7958..0x8f7960` and clears RemoteCapture at `0x8f7964..0x8f7974`.

`TechCamSelfTimer` supplies the **pre-capture Delay Capture** countdown. The type-3 true branch copies settings `+0x2800` into `I+0x5e0`; values above 1,000 start the 1,000 ms timer at `0x8f7e04..0x8f7e10` before issuing the capture command. Its handler at `0x8f8460..0x8f84b4` subtracts 1,000 and updates settings `+0x28e0` for the countdown, then rearms. At the final stage `0x8f8500..0x8f8524` it sets the capture command true. The literal `10` stored at `0x8f852c..0x8f8530` is the marker checked at `0x8f84c4`; on the next 1,000 ms event that branch restores the displayed delay from settings and returns. It is not a ten-second capture timeout.

No separate 10-second terminating condition was found in either timer's inspected start/handler/TechCam-return chain. The original finite DoneFlushing wait remains the positively identified relevant 10-second failure path. This does not prove which countdown was displayed in the reported device run, and is not a claim that every timeout in the entire application has been inventoried.

## Verification boundary for the correction

This review supports focused host cases for interleaved native events and short idle gaps, retained `+0x8112` after Live View exit, native first-stage plan admission, and a Done/resume call racing accepted shutdown. Such cases must check delivery of every native event and the absence of premature shutdown, not merely exercise a modified predicate.

The 7.0.29 final-file compatibility checks and native instruction chains above do not validate a future 7.0.30 artifact. Its final linked pins/hooks and host cases must be checked separately. Device confirmation is still required for successful preparation, waiting beyond the original timeout, an actual external exposure, native Black Ref/readout, cancellation, and later rearm. No user execution path, thermal behavior, shutdown completion or repeated-trigger hardware behavior has been accepted by this static report.
