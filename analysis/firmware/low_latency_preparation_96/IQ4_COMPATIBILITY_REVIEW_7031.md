# IQ4 standby compatibility review for 7.0.31

2026-10-13. Read-only runtime and native-flow review following the user's 7.0.30 feedback. No camera, SDK session, device command, production-source edit or repository-test edit was performed by this reviewer. A small host probe reused the existing fixture from compiler stdin and placed its executable in a temporary directory; it did not execute firmware addresses.

## Scope and result

The user reports that Always On still permits the back's virtual shutter, and that not supplying an external trigger for ten seconds produces CamIf abort and returns the mode to Original. Direct mechanical triggering has not been tested in this report. This does not identify whether automatic admission, a user-requested capture or an extended owned wait ran on that device.

The existing runtime has no user-input suppression boundary. Its own RemoteCapture request intentionally uses the same native DTO consumed by the original interface. Suppression must therefore be at positively identified user entry points, not at the shared bool setter or observer dispatcher. That UI implementation is separate work and is not certified here.

One switching defect was reproduced with the actual runtime and existing host service doubles: an old requested or active transaction can cancel a newer Always On selection. The selected minimal correction rejects re-enabling while the old transaction remains. It must also allow completed canceled work to retire with a short queue probe while Original is selected; otherwise the previous 500 ms silence requirement returns at that boundary. The root task has applied those two changes; this reviewer inspected the resulting source without editing it.

No new positive stage-classification, external-wait ABI, ES/LV guard or Black Ref regression was found in this bounded review. A separate existing shutdown retry starvation condition and request-ownership limitations are described below; neither is asserted to have occurred on the user's device.

## Identities and evidence level

The reviewed 7.0.30 `tools/firmware/low_latency_preparation_96/runtime.cpp` at the start of this review had SHA-256:

`27e0bff7841b74ab5c9cc26a56d4eba51830942ea41adb47528bfa6e5b2e37fc`.

The root's subsequent two-part runtime correction inspected here has SHA-256:

`18bef3014a13d70c5bd383523d3ee9d3484be82d5bf52029e9a03d8f32cb76c5`.

The native input remains `analysis/firmware/extracted/P1Linux_6.03.21.bin`, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. Addresses below are native ELF virtual addresses. This report is source/native analysis plus the explicitly described host reproduction, not a 7.0.31 final build check or hardware acceptance. Prior ABI, timers, final 7.0.29 pins, 7.0.30 source review and host results remain in [IQ4_ADMISSION_FIX_7030.md](IQ4_ADMISSION_FIX_7030.md).

## Reproduced defect: an old transaction clears a newer selection

`set_mode(0)` increments `epoch` and clears `mode`, but correctly leaves native transaction ownership intact for cleanup. Before the correction, `set_mode(1)` could immediately increment the epoch again and set mode true even though transaction 1 or 2 still belonged to the earlier request.

Two deterministic schedules demonstrate the problem:

| Existing transaction | Schedule and outcome |
|---|---|
| 1: requested, not yet admitted | Issue the request; select Original then Always On; the old `capture_plan` claims transaction 1, detects that `requested_epoch` is no longer live, and calls unconditional `cancel()`. The newer selection becomes Original. |
| 2: active native plan/body | Select Original then Always On before the old owned body next checks cancellation. Its snapshot check sees the old generation mismatch, sets native CMAbort and `body_canceled`; the body's unconditional `cancel()` after native return clears the newer selection. |

These are not fabricated sensor outcomes. Both were run through the existing `test_runtime.cpp` memory and native-call doubles against the initial source hash. The temporary probe used `reset()` and `enable_and_request()`, performed the two mode writes, then invoked the old plan or stage-1 body. It observed `mode==0`, native CMAbort true, and the expected canceled/completed transaction state. The active-body schedule placed the fixture in phase 2 before invoking that body's actual wrapper; it does not claim a hardware exposure was underway.

The relevant source operations are `cancel()`, `iq4_standby_set_mode_96`, the stale-generation branch in `iq4_standby_capture_plan_96`, and the `!body_waited || body_canceled` branch in `iq4_standby_capture_body_96`. This is a stale transaction overwriting a newer selection, not evidence for the user's ten-second failure branch.

### Minimal correction and why both parts are needed

The inspected revised source now rejects a new enable request before changing `touched`, `epoch` or `mode` when either `transaction!=0` or `body_cm!=0`. Disabling remains allowed. Re-selecting an already selected mode remains a no-op. The UI should render the getter's actual mode; a rejected enable must not display a successful selection independently.

The old native transaction still completes through its existing cleanup. No UI code clears a transaction, abort flag or history byte to manufacture idleness. In particular, neither a phase-1 request nor a phase-2 capture is discarded merely because a fixed delay has elapsed.

Completed phase 3 was already retired by the interface on a NULL queue wait after `environment()` and `idle()` passed, even with mode zero. However, the old short-probe condition also required mode one. Once Original was selected, phase-3 retirement again required an uninterrupted 500 ms without a real observer. A continuous event stream can prevent that retirement, so adding only the enable rejection could leave every later enable rejected despite repeated gaps between events.

The inspected revised short-probe condition is:

```text
not halted
and environment admitted
and native idle
and ((mode is Always On and phase is 0) or phase is 3)
```

Thus a canceled completed transaction can obtain a 1 ms retirement opportunity in Original, while phases 1 and 2 retain the slower wait. Every real observer is still dispatched normally. After the NULL result, the code again checks environment, idle and receipts before clearing phase 3, and it checks the current mode before any new capture request. Retiring phase 3 in Original does not issue RemoteCapture.

The temporary probe also confirmed the original behavior: repeated real events preserve phase 3 and require 500 ms waits while mode is zero; a subsequent NULL permits retirement to zero; a later enable then succeeds. This supplies a specific regression case for the revised condition rather than evidence that the device had that event cadence.

Suggested formal fixture cases, using the existing helpers:

1. Requested phase 1: Original then attempted Always On leaves mode zero and the old request intact; native stale-request admission cancels and completes through phase 3.
2. Active phase 2: attempted re-enable remains rejected until old body cancellation and plan completion; Black Ref/readout already in progress remains native.
3. Completed phase 3 in Original: return several real observers with a 1 ms requested wait; then NULL; assert phase becomes zero with no new RemoteCapture. A later explicit enable succeeds.
4. An active real LV/ES/special-mode conflict can keep phase-3 retirement unavailable. After that conflict ends and native idle plus empty queue are observed, retirement and a later explicit enable can proceed. Do not reset ownership from the menu to bypass the conflict.

This correction prevents the identified synchronous old-transaction overwrite. It does not promise that every late native abort notification is distinguishable from a fresh user abort: the native `I+0x790` abort observer continues to cancel selected standby, including when no extension transaction is active.

Follow-up source review confirmed both changes at the revised runtime hash above. The root task also added fixture cases for rejection in phase 1, rejection during the ready/flush waits, completed-state retirement under periodic events, and explicit re-enable afterward. This reviewer read those additions but did not independently rerun the revised formal suite; its run result belongs in the root task's final host-test record. The independent temporary reproduction described above applies to the pre-correction hash.

## Compatibility by boundary

| Boundary | Checked behavior and remaining limit |
|---|---|
| Never-enabled Original | Mode defaults to zero; no automatic request is issued. Unowned plan/body/snapshot calls delegate to native routines. `touched==0` preserves ordinary accepted-shutdown behavior. The generic wait wrapper may use finite internal waits, but returns every real observer unchanged. |
| Selecting Always On while initially unsupported | With transaction zero, selection can remain dormant until exact environment/idle checks pass. A menu selection alone is not proof of a prepared sensor. The new user-entry suppression, if keyed to mode alone, will also suppress that entry while selected but dormant; this is a UI policy choice, not runtime readiness. |
| Original before external sync | The owned generation becomes invalid. The snapshot wrapper sets native CMAbort and returns the native failure path; the arm wrapper prevents its matching owned arm when cancellation is already visible. No fabricated DoneFlushing is used. Hardware-edge/reset ordering still needs device testing. |
| Original after a matching sync | A real matching snapshot wins the checked Off race. The native exposure/readout and required black stages continue; mode zero prevents rearm. The correction does not alter this existing rule. |
| ES, camera type, LV or special-mode changes | The interface rechecks the live environment on real events and timeout opportunities during an owned transaction, and cancels standby on rejection. Its ordinary configuration excludes ES, non-type-3, nondefault sensor operation, FA/production/compare modes, owned tools, the decoded XT request state and longer delayed capture. These reads are not an atomic exclusion against all producers. |
| CM-thread cancellation | The capture thread follows its owned CM, abort DTO and exact snapshot only. It checks generation/halt plus CMAbort, EnableLiveView and PauseLiveView. It does not dereference the stored interface pointer to inspect settings. Non-CM configuration changes are therefore observed through interface cancellation publication, not all within the 100 ms CM poll itself. |
| Live View completion | The `0x8f7a2c` wrapper only suppresses historical resume for completed extension ownership, matching interface/CM identity, current interface thread, and actual LV-off checks. It does not clear `CM+0x8112`. Other permitted native calls delegate and remain counted by interface-active bit 4. |
| Own RemoteCapture | Admission invokes the original setter at `LV+0xe0`. Its true notification must reach native dispatch; native timer/Done false notifications must also remain effective. Blocking the shared setter or observer would break automatic preparation. |
| Other request producers | The same native queue/DTO does not attach an extension generation to a request. Queue-empty plus DTO reads do not lock out another producer. Current ownership claims the next matching CM plan while phase 1 is outstanding. Blocking a known local user entry narrows that conflict but does not prove exclusivity against every host/tool/native producer. |
| Re-preparation | Requires native RAW queue receipt, matching Done, interface idle, RemoteCapture false, native ready and a drained queue. It does not establish card/JPEG publication success or zero busy time. The new phase-3 Original retirement adds no automatic request. |

For user-input wiring specifically, a swallowed press must not later produce an unmatched native release that changes RemoteCapture after mode switches. Conversely, native automatic/timer/Done writes must not be mistaken for button edges. This report does not approve a UI implementation solely from those requirements.

### Follow-up user-entry source inspection

At the UI owner's request, this reviewer also read the additive changes in `tools/firmware/f4_shutter_control_64/shutter.cpp`, SHA-256 `52fcc5bda2ecb35297fb823da50d143365b53daacd591d3e379882c8763d8646`. No blocking defect was found in that inspected edge adapter: it validates the BoolButton class, bound property, direct bool class and LiveViewData base; it leaves the shared setter and observer dispatcher unchanged. A standby-consumed press retains ownership of its release across a switch to Original. An already native press retains its native release across a switch to Always On. A fresh down following a lost native up rechecks mode, and existing video-owned edges retain their pairing.

The inspected XT forwarding addition is scoped to its existing validated user-button route and does not intercept mechanical PC-sync or the runtime's direct RemoteCapture setter. This source check does not establish that every physical silver-key route reaches these entry points. That native dispatcher coverage was still under separate review at this bounded checkpoint. The UI owner's focused tests were not rerun by this reviewer; their final source and results belong to the build's test record.

## Stage classification and native completion remain scoped

The stage gate still requires the captured plan `[1,9,0,0]`, admitted captured black class `0..3`, external-mechanical properties and ordinary settings/production configuration. Only the outer stage argument 1 acquires `body_cm`. Inside the native body, that stage may be rewritten according to the native black decision; the wrapper does not retest a late register value as though it were the outer stage.

The native return from `0x799b78` is preserved. Its nonzero value can ask the plan to append `[8,5,9]`; it is not treated as a failure solely for being nonzero. Stages 8/9 use their own handshakes, and unowned or non-stage-1 bodies retain native waits. No new source change reviewed here bypasses Black Ref, calibration, RAW enqueue or image processing.

The exact external wait still binds native abort `CM+0xb48`, properties `CM+0x2278`, the actual thread/CM, snapshot vtable `0xc23c90`, source `CM+0x12c8` or `CM+0x1b10`, and snapshot receiver. Prior final-build and stack/register evidence remains applicable to the unchanged wrappers. This is not proof that the user's particular capture satisfied those scope checks.

Native `ResetRemoteCaptureTimer` at `I+0x400` is a 500/1,000 ms pulse reset, not a separate ten-second total-capture timer. Its type-3 false-event path does not issue abort. `TechCamSelfTimer` at `I+0x4f0` is the pre-capture Delay Capture countdown. The detailed native chains are recorded in the [7.0.30 admission evidence](IQ4_ADMISSION_FIX_7030.md). No new cause for the observed ten-second path was established here.

## Shutdown: retained ordering and an existing retry limitation

The CM callback and direct interface completion share atomic active bits 1 and 4, with permanent closure bit 2. They may overlap. Accepted ordinary shutdown after standby has been touched closes new entries and defers while either owner remains active. Each normal or exceptional exit clears only its own active bit. The retry requires state exactly 2. Native thermal entry still publishes stop and immediately continues original thermal handling; it does not wait for this ordinary shutdown fence. Direct process-exit limitations from the earlier lifecycle record are not resolved by this review.

An existing liveness limitation is visible in `iq4_standby_manager_wait_96`: deferred power/signal work selects a 100 ms wait, but retries only if that wait returns NULL. If a real manager observer arrives in every 100 ms interval, the wrapper returns it to native dispatch and never performs the retry, even after active state has become exactly 2. This is a reproducible control-flow starvation schedule. It was not shown to be the camera's actual manager cadence, and is unrelated to proving the reported ten-second capture failure.

Preserving all real manager events is required, especially thermal events. Any separate correction should make retry opportunity depend on completed callback ownership rather than requiring continuous event silence, while retaining event delivery and native signal acknowledgment order. This review does not propose a timed forced hardware shutdown or claim that elapsed time proves cleanup has finished.

## Unproven cases must not become forced recovery

The source does not provide a universal completion guarantee for a phase-1 request that is never admitted by native code. This review did not prove a concrete device path that loses that request. It is therefore recorded as an unresolved ownership/recovery limit, not an asserted observed defect. Do not retire phase 1 solely because a timer expires, clear native request DTOs speculatively, or borrow the interface on the CM thread to force progress.

Likewise, native failure may leave readiness unavailable; retaining rejection in that state is preferable to calling it clean and rearming. The new guard does not establish that every error becomes re-enableable within a fixed interval. Formal host tests and the final linked build must bind the final source, and device confirmation is still needed for real external triggering, mode transitions, cancellation, native black/readout, repeated capture and shutdown.
