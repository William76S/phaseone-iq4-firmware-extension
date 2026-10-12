# IQ4 standby lifecycle insertion evidence

2026-10-12. Offline review of unchanged P1Linux 6.03.21 User, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. All addresses are ELF VAs. No camera, SDK, production edits, firmware build or hardware acceptance. Exact window hashes and a bounded original-instruction emulation are in [IQ4_LIFECYCLE_HOOKS.json](IQ4_LIFECYCLE_HOOKS.json). This supplements [the cancellation review](IQ4_CANCEL_REVIEW.md); proposed extension behavior is identified separately from original behavior.

## Result for implementation

A synchronous lock/unlock of CM+0x1a8 before the shutdown register write is **not a complete lifecycle fence**. The stronger insertion is the single CM event dispatch call, with atomic admission closure and full-callback lifetime accounting. Ordinary accepted shutdown can then defer through the native pending branch without blocking the digital-back manager. A native pending flag alone does not guarantee a retry: add a retry opportunity on the manager's own thread, and preserve the separate signal-shutdown acknowledgment order.

Thermal shutdown must remain immediate. Its handler is reached through the same manager dispatcher as ordinary shutdown, so blocking that dispatcher while waiting for CM can delay newly queued thermal protection.

## Exact hooks and ABI

| Hook | Original bytes / target | ABI and continuation |
|---|---|---|
| Accepted shutdown, before first PL write | `0x6b51dc`: `411f0394`, `bl 0x77cee0` | x0=PL, w1=0x479, w2=1. Existing 0x40-byte native frame: manager at sp+0x18, request value 1..3 at sp+0x14, saved FP/LR at sp+0/8. Normal return resumes at 0x6b51e0. |
| Native pending alternative | `0x6b5194` | With the original native frame restored, reads manager+0x3ac38, calls its virtual +0x48 setter with true, branches to 0x6b5370, pops native 0x40 and returns. No PL write. |
| Full CM callback | `0x792d4c`: `40003fd6`, `blr x2` | x0=CM, x1=event object, x2=callback. Stock callback 0x79cb08 from CM vtable+0x18; vtable base 0xd73008 and slot 0xd73020. Preserve native target/ABI and exception propagation. |
| DB manager ordinary queue wait | `0x6b1fe4`: `1a860194`, `bl 0x71384c` | x0=manager, w1=0. The native caller explicitly accepts NULL at 0x6b1ff4 and loops. Non-NULL observer must be returned unchanged. |
| Native stage plan, after native abort reset | `0x79cd94`: `8dfdff97`, `bl 0x79c3c8` | x0=CM. Native CMAbort reset occurs earlier at 0x79cd40..0x79cd5c. This point can recognize a stale owned request and set native CMAbort=true before delegating the plan. It is too late to be the only shutdown entry guard. |
| System-signal acknowledgment | `0x6b4b94`: `40003fd6`, `blr x2` | x0=manager's SystemSignalEvent DTO, w1=0, x2=its virtual setter. This runs after shutdown request 3 returns, including an extension-deferred return. |

Shutdown's CM pointer is `*(manager+0x3ac30)`, proven by 0x6b523c..0x6b5248. PL is `*(manager+0x3acd8)`, proven by 0x6b51c8..0x6b51dc. At accepted shutdown entry the native unsaved-count and override checks have already run; entering at 0x6b5028 alone identifies only a request, not acceptance.

The pending branch was executed in a bounded Unicorn run of original instructions, with synthetic manager/DTO/vtable and a virtual-setter stub. It executed 16 instructions, made exactly one pending=true setter call, made no PL call, and returned with sp advanced by the native 0x40. This validates branch/frame mechanics, not event delivery or shutdown progress.

## Why the native capture mutex is insufficient

The capture branch acquires CM+0x1a8 at 0x79cc70 and releases it at 0x79d0d4, including failure cleanup, sensor power release, Done notification, buffer reclamation and Ready publication. An exception unlock is at 0x79d38c.

The per-shot reset at 0x79a3c0 is earlier than this completion: the handler can later call `0x782228` and `0x79c748(false)` at 0x79d288/0x79d294. The latter writes PL register 0x150 and power-control registers. Therefore a per-shot reset acknowledgment is too early.

Two races remain even with the larger capture mutex:

1. A queued owned request may not have acquired the mutex when shutdown acquires and releases it. The request can then run native PL reset/preparation at 0x79cd08..0x79cd8c, before the stage wrapper at 0x79cd94 rejects the stale request.
2. The CM sensor-powerdown timer event takes 0x79cf1c..0x79cf48, calling PL release and `0x79c748(false)` **without acquiring CM+0x1a8**.

Native try-lock `0x71208c` exists (x0=OsMutex*, bool result w0), with owner/count accounting and unlock `0x712204`. It is the appropriate native primitive if a bounded lock attempt is needed elsewhere. `0x712130` is an unbounded lock, not a timed primitive. Neither primitive eliminates the two lifecycle races above.

`0x792d20` is CM's ordinary run loop: wait for an observer, unwrap its event object, call vtable+0x18 at 0x792d4c, repeat. Wrapping this dispatch covers both capture and timer branches. A proposed extension state machine must atomically combine CLOSED and ACTIVE; separate check-then-increment operations allow a callback to enter after shutdown sees zero active callbacks. Release full-callback ownership only after the native callback returns, and also on exception unwind before rethrow. Closing callback admission permanently after accepted shutdown is a policy change for teardown; it must not be used as the normal standby-off behavior.

This still is not a universal inventory of all direct CM callers. The Xf Done handler calls `0x79d830` directly. If CM+0x8112 is zero it immediately returns at 0x79d8ec; otherwise it acquires CM+0x1a8 at 0x79d878 and calls `0x792d58` (which writes PL), `0x7975d0`, and `0x79d3a8`. That caller lies outside the CM queue wrapper. The native capture callback sets 0x8112 true when 0x8113 is true at 0x79cca8..0x79ccfc. This resembles a Live View restoration path but that semantic identification is not proven here. Admit only the positively excluded state or include this native completion's lifetime before treating CLOSED/inactive as sufficient for the extension-owned transaction. Do not generalize the fence to every native capture mode.

## Nonblocking ordinary shutdown and retry

The proposed safe ordering for an extension-owned wait is:

1. Publish permanent stop/cancellation and atomically close full CM dispatch admission.
2. If no callback is active, preserve the original `0x77cee0(PL,0x479,1)` call and continue native shutdown.
3. If a callback is active, retain a pending request scalar and branch to native 0x6b5194 with the existing native stack frame. Do not wait on the manager thread and do not perform the PL shutdown call yet.
4. Existing owned CM polling sees stop, sets native CMAbort=true for that admitted generation, and returns the real timeout result so native cleanup completes. Closing admission prevents another callback starting afterward.
5. Retry native shutdown from the manager's own queue-wait wrapper once the callback state proves CLOSED and inactive. While this extension deferral exists, a finite queue wait can provide this opportunity. The manager pointer is the current native call's argument, not a saved cross-thread pointer. Retain request 1/2/3 exactly; do not silently turn reboot into poweroff. Continue to return every real observer to the native dispatcher so thermal and other native events remain responsive.

This is an implementation design, not an already completed production proof. If native callback cleanup does not finish, deferral must remain explicit rather than treating timeout as quiescence and proceeding to PL shutdown. The hardware reset/late-edge limitations in the cancellation review remain.

### Native pending does not guarantee this retry

The pending bool is UI data group `0x64270c` member +0x9d8, **named `UiShowPowerDownDialog`** at literal 0xbe4218; constructor 0x642890..0x6428ac. It is a dialog request, not an independent manager retry engine. Main binds it through 0x425c5c..0x425c64 / 0x425e24 and derived manager constructor 0x6b4690..0x6b469c to manager+0x3ac38.

UI object constructor 0x53dcc4 binds that same bool to +0x238 at 0x53dd6c..0x53dd80, unsaved-count DTOs to +0x240/+0x248, and power-state DTO to +0x250. Handler 0x53e2a4 distinguishes the events:

- Pending=true event: 0x53e2f8..0x53e448 reads counts, initializes progress and opens the dialog. It does not immediately retry shutdown even when the count is already zero.
- Either count event: 0x53e44c..0x53e554 reads their sum; only sum zero plus Pending=true reaches retry. It sets the power state to 2 when currently zero, otherwise explicitly signals its +8 event at 0x53e620..0x53e62c.
- The power-state event reaches manager 0x6b4a20..0x6b4a8c, which invokes virtual +0x40 (`0x6b5028`) with the current request value.

An aborted waiting capture can leave both unsaved counts unchanged at zero. No count transition or later UI event is guaranteed. A count event can also arrive before the full CM callback has exited. Therefore this native UI retry alone does not close the new deferral contract.

## Thermal and signal priority

Manager ordinary queue wait/dispatch is 0x6b1fdc..0x6b2034. The filtered temperature event reaches base callback 0x6b2df0..0x6b2ed8; state 3 invokes virtual +0x38, IQ4 thermal handler 0x6b4f70. Thus synchronous waiting inside ordinary shutdown blocks dispatch of a newly queued filtered-critical-temperature event. A thermal-entry stop publication should delegate the original protection immediately; it must not wait for CM or extend native timeouts.

The signal path has an extra acknowledgment: manager 0x6b4b64 requests shutdown value 3, then clears SystemSignalEvent at 0x6b4b94. CrashHandlerThread waits for this clear and then calls exit at 0x450e0c. If shutdown returns via an extension deferral, clearing this event would allow exit before cleanup. A corresponding deferred acknowledgment must be handled on the manager thread, or an independently proven process-exit fence is required. Do not assume the permanent stop bit alone fixes this. Direct QuitCommand and the other native exit route retain the ordering limitations documented in IQ4_CANCEL_REVIEW.md.

## Native wait bounds and abort ownership

The stage plan `0x79c3c8` checks CMAbort at 0x79c4bc before entering each nonzero stage. Setting true at the phase wrapper rejects a stale admitted request before the first stage. Setting true when an owned external wait cancels is also needed; asynchronous FailedCapture-to-DbAbort propagation is not a synchronous stage barrier. After a stage returns, the plan can still wait up to 1000 ms at 0x79c564 before observing abort in its timeout branch 0x79c6a8. Stage 9 can wait 2000 ms at 0x79c5f0. Neither justifies a universal callback-time bound: stage 8 selects timeout zero at 0x79c648..0x79c654 when CM+0x270b is false. Preserve unclassified black/calibration waits and do not call that tail universally finite.

Both DbAbort and CMAbort may be true while idle, as previously proven. Only evaluate them as a cancellation cause after the extension's matching native admission has reset them; do not clear them to create admission. Never claim a failed/aborted completion is successful rearm eligibility.

## Additional interface admission mappings

`I`=XfCameraInterface, `S=*(I+0x608)`, `L=*(I+0x618)`:

| Property | Exact location/evidence |
|---|---|
| Camera type | DTO `*(I+0x398)=S+0x748`; type 3 is the native technical-camera branch. |
| Electronic shutter | Bool S+0x670, read at 0x8f9b6c..0x8f9b74. Native mechanical classification also requires node+0x493==0. |
| DoLiveView | Bool L+0x11c0, constructor 0x6055c0..0x6055e0. |
| CaptureEnabled | Bool L+0x1298, constructor 0x6055e4..0x605604. |
| CaptureUnderLiveViewEnabled | Bool L+0x1370, constructor 0x605608..0x605628. |
| StartCaptureInLiveView | Bool L+0x1448, constructor 0x60562c..0x60564c. |
| LiveViewActive | Bool L+0x1520, constructor 0x605650..0x605670. |
| CameraLiveViewRequest | Bool L+0x15f8, constructor 0x605674..0x605694. |
| Frame averaging | `*(I+0x3e0)` points to FA group's +0xe0 InProgress bool. FA base is that pointer minus 0xe0; +8=IsActive and +0x1b8=IsReady. |
| Frame averaging mode | Enum S+0x36d8; constructed with value 0 at 0x57f624..0x57f644. Exact enumerator semantics are not established by its default alone. |
| Sensor operation mode | Enum S+0xe48, named `SensorOperationMode` at 0xbb13b0; constructed with default 0 at 0x57eeac..0x57eec8. Native DualExposureDialog changes its sensor-operation selection to value 3 at 0x537c20..0x537c68, with explicit log literal 0xba2388. Its UI DTO is distinct from raw settings, so the current/pending binding must still be retained. |

FA pointer binding is exact: main constructs the group at 0x41a824 and stores it at main sp+0x1af8. Main 0x41ecb0..0x41ecb4 adds 0xe0 and stores that pointer as stack argument +0xc0 at 0x41ecec. Interface constructor's frame is +0x60, so its 0x8f56f0 load from sp+0x120 / 0x8f56f4 store puts it at I+0x3e0.

These mappings close individual field identities, not the full admission conjunction. The Dual EXP group pointer and pending launch exclusion, all sequence pending states, startup ownership and multi-producer request serialization remain separate obligations. An idle byte and empty queue alone are insufficient.
