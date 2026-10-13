# Standby Mode for external mechanical shutter sync

This module adds **Main → Camera → Standby Mode** to the native technical-camera menu. The choices are **Original / 原版** and **Always On / 总是待命**. Original is the boot default; this module does not persist the selection across restart.

Always On requests an ordinary native capture so the back can prepare and wait for an external mechanical shutter sync. It sustains that owned wait and requests the next capture after the previous photograph reaches native RAW queue success and Done cleanup. The request, sensor preparation, hardware trigger program, exposure/readout, required Black Ref and RAW processing continue through the original IQ4 routines.

The 7.0.33 candidate adds final native readiness admission and recovery from an explicitly rejected preparation request. It retains the 7.0.30 admission/completion repair, 7.0.31 input/re-enable protection, and 7.0.32 RAW receipt repair and read-only diagnostics. Static analysis and host fixtures do not establish device operation, measured shutter latency, sustained sensor stability, heat or battery behavior. See the [current release](../../../docs/RELEASE_7.0.33.md) and [verification record](../../../docs/verification_7.0.33/README.md).

## Operation and admission

The native interface event loop returns every real observer to its original dispatcher. An otherwise-ready initial request, completed phase-3 transaction or cleaned-up rejected phase-4 request uses a 1 ms empty-queue probe; phases 3 and 4 can retire even in Original. Other states wait 500 ms. Every real observer returns to native dispatch first. After a NULL result all admission, idle and generation checks repeat before Always On sets the existing RemoteCapture DTO true. It does not manufacture a Done event or expose timeout NULLs to the original dispatcher.

Admission requires the validated native technical-camera type 3, Electronic Shutter off, both `CmReadyForCapture` and the manager's final `DbReadyForCapture`, idle capture state, and the conservative ordinary stage plan `[1,9,0,0]`. Final readiness retains the native combined camera/storage policy. Production and compare-test modes, Frame Averaging, nondefault sensor operation including Dual EXP, Live View/pending Live View, active capture tools, active Frame Averaging work, XT capture requests and the longer native delayed-release route are excluded. Invalid object layouts or instruction pins also prevent activation. A selection made while initial admission is unavailable remains dormant; a conflicting condition during an owned transaction cancels that transaction's standby generation.

If readiness changes after admission, the 7.0.33 observer recognizes only the native manager's exact not-ready rejection branch. After validating the manager thread, manager identity and both DTO bindings, it atomically moves an outstanding owned request from phase 1 to phase 4. Already-admitted phase 2 and completed phase 3 cannot be marked rejected. The observer preserves the native logger and subsequent request cleanup; it performs no capture, cancellation or retry. A common DoCapture clear is not a rejection receipt.

Only the recorded interface thread retires phase 4, after native events have drained, DoCapture and RemoteCapture are false, both readiness checks are true and ordinary idle/admission checks pass. This waits for the native RemoteCapture reset timer as well as request cleanup. A live Always On generation may then retry; Original retires it without restarting. Phase 4 needs no RAW/Done receipts because no capture was admitted. Accepted captures still require both receipts. The native MultiUnit branches are excluded from this rejection observer. See the [cold-start analysis and instruction evidence](../../../analysis/firmware/low_latency_preparation_96/COLD_START_REJECTION_7033.md).

At the outer ordinary stage, the extension owns the CM/thread identity and generation. Only that scope can extend the exact native readiness and DoneFlushing observers in 100 ms cancellable waits. Other stages and unrelated captures retain their native waits. Both native arm call sites respect cancellation before arming. A returned matching DoneFlushing observer is retained even when the user selects Original at the same time; the original exposure/readout continues and another capture is not requested.

Before trigger, selecting Original cancels the owned capture through native abort/failure cleanup. After the matching sync phase, it stops automatic re-arm while allowing the native photograph and required Black Ref to finish. A normal body return of 1 asks the native plan to append a Black Ref; it is not treated as a failure.

Re-arm requires all of the following for the owned transaction:

- The existing ordinary RAW classifier accepted the frozen CM/capture identity and the original RAW queue push returned exactly 1.
- The matching interface Done observer arrived with current CM Done=true.
- Original Done handling ran, the interface in-progress flag cleared, RemoteCapture returned false, readiness returned true, and queued notifications drained.
- The selected mode and live configuration still permit another request.

The RAW receipt proves successful handoff to native processing, not successful card writes or JPEG publication. Existing RAW/JPEG/DE ownership, policy, exceptions and file handling are unchanged by this additional observer. The notification stores a capture identity, never a retained RAW node or pixel pointer.

In 7.0.32, ordinary capture identity is frozen independently of the card receipt try-lock. Previously, contention could suppress the standby notification even after native RAW enqueue succeeded, preventing the next preparation. The callback now follows a native enqueue result of exactly 1 without requiring that card lock. This repairs the notification path; it does not bypass Done, idle or admission checks.

## Read-only sync diagnostics

**Main → Camera → Standby Mode → Sync Diagnostics** displays the owned phase, first admission/idle rejection, request/arm/RAW/Done counters and native sync notifications. Phase 4 appears as `Request Declined / 请求未获准`. Opening the page does not trigger a capture. `Request to Arm` measures software request to native arm call; `Arm to Sync` measures that call to the matching DoneFlushing observer return. Neither is an electrical edge measurement or a sensor-ready guarantee. Native event rows also report software observations.

Snapshots and record updates make a single nonblocking attempt. `Observation Losses` reports dropped records / clock errors; counters may be lower bounds. A missed lifecycle record invalidates current timings until the next successfully recorded request. `Not Measured`, `Busy` and `Unavailable` must not be interpreted as successful preparation. Admission `No Block Observed` alone also does not prove hardware readiness.

## Human input and mode changes

While Always On remains selected, recognized main-page/LV virtual shutter edges and the existing XT-button forwarder are consumed by `f4_shutter_control_64`. Mechanical sync and the extension's own native request do not traverse that input hook. Original restores manual capture, preserving paired releases. See [input proof](../f4_shutter_control_64/STANDBY_INPUT_7031.md). The complete silver-back-key dispatch chain is not independently established; IQP host capture remains native and mixed triggering is untested.

Original can always cancel. Re-enable is rejected while an older transaction/body is still present; after its native cleanup and interface retirement, an explicit enable can succeed. The UI does not clear ownership to make it appear idle. Entering LV may cancel an owned standby transaction and return to Original; the input guard does not promise mechanical standby during LV.

## Completed Live View and shutdown

CM+0x8112 is a native LV resume-history flag, not a running-state gate. The current admission uses actual request, active, pause and running DTOs plus CM+0x8113; it does not write the historical byte. The Done hook at 0x8f7a2c skips resume only for a completed owned transaction on the recorded interface thread, with a matching CM binding and LV still off. Other calls retain native resume. Capture callbacks (bit 1) and interface completion (bit 4) may overlap; accepted shutdown closes admission (bit 2) and waits for both, with exception-safe release. See [repair evidence](../../../analysis/firmware/low_latency_preparation_96/IQ4_ADMISSION_FIX_7030.md).

## Deliberate limits

The admitted subset requires captured black class `0..3`, not every ordinary-photo configuration. Native class 4 has a different stage plan; explicit Black Ref/calibration, first/calibration frames, unknown classes and special shutter paths are excluded. The module never changes the user's Black Ref configuration to make admission succeed. Native Black Ref appended to an admitted ordinary capture remains intact.

The interface idle interval and native preparation create a re-arm interval between photographs. This is not a guarantee that a shutter edge at any point during readout or re-arm can be accepted. A continuously armed valid wait, electrical sync timing, first-shot behavior and repeated-shot timing still require measurement on the exact built firmware. This implementation does not claim a hardware latency figure.

The queue-empty observation is not an atomic exclusion of all other native event producers. Ownership, generation checks and current mode guards restrict the extension's own requests; static reasoning cannot replace concurrency and mode-transition testing on the device. Power/shutdown handling has separate native callback gates in `runtime.cpp`; it must be tested together with the capture path.

## Source and native evidence

- `runtime.cpp`, `runtime.h`: mode, owned capture phases, waits, re-arm, cancellation and nonblocking diagnostic snapshots.
- `wrappers.S`: preserved native calling context at the specific wait/arm/control boundaries and the rejected-request logger call.
- `ui.cpp`, `ui_pins.h`, `test_ui.cpp`: native menu insertion, backend selection and layout/ownership checks.
- `../jpeg_only_retire_75/receipt.cpp`: additive `iq4_standby_raw_queued_96(cm, number)` after successful native ordinary RAW enqueue; its host stub and regression are in `test_receipt.cpp` beside it.
- `../standby_trace_99`: software observations of native sync/flush notifications and external arm calls, including unowned native calls.
- [Ordinary stage, field and ABI evidence](../../../analysis/firmware/low_latency_preparation_96/IQ4_ORDINARY_STAGE_REVIEW.md).
- [Native interface lifecycle and queue review](../../../analysis/firmware/low_latency_preparation_96/IQ4_REARM_REVIEW.md).
- [Positive RAW handoff receipt and byte-window hashes](../../../analysis/firmware/low_latency_preparation_96/IQ4_RAW_SUCCESS_RECEIPT.md).
- [Cancellation and native shutdown evidence](../../../analysis/firmware/low_latency_preparation_96/IQ4_CANCEL_REVIEW.md).

The original IQ4 input is `P1Linux_6.03.21.bin`, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. Addresses and object layouts in this module apply only to that original identity. Runtime pins must account for the final patched instructions; copied original bytes at a replaced call are not a valid runtime comparison.

The native shutter-delay DTO is settings `+0x2800`, with its current u32 value at `+0x28C0`. Native `0x8F7DDC–0x8F7DE4` passes the DTO address to getter `0x414B28`. Reading a u32 directly at `+0x2800` reads its vtable and would wrongly reject every valid native startup.

## Verification

Run the registered host suite with Python 3.12+:

```sh
python3 tests/run_current.py
```

Build through the current source build driver after the module's recipes and generated pins are integrated:

```sh
python3 tools/repro/build.py --jobs 4
```

Host fixtures cover final native readiness, the exact rejection observer, phase-4 cleanup/retry, mode changes, receipt-lock contention, queue rejection, exceptions, frozen identity after node recycling, RAW-only admission and nonordinary rejection. Diagnostic fixtures cover first rejection, actual observer counts, missing timing records, contention and concurrent shutdown polling. The 7.0.33 record includes 45 host groups, eight wrapper ABI cases and two matching complete 184-object builds with 122 hooks and 1249 original instruction windows. The full suite and complete build must bind the final source identities; host success does not establish device acceptance.

The latest user report is a first mechanical trigger after cold boot starting a ten-second sequence without a photograph, a second trigger within that sequence producing a red-triangle replay item, and subsequent triggers working until restart. Always On remains selected. The exact installed version is unconfirmed; 7.0.32 was the preceding delivery. The missing final-ready check is a confirmed software defect and a candidate explanation, not a proven cause of those device symptoms. The displayed seconds alone do not distinguish a timeout from exposure or Black Ref.

For the 7.0.33 cold-start test, record the exact installed version/package hash and results. **The first mechanical trigger must produce a valid image; a warm-up trigger or successful third photograph does not satisfy acceptance.**

1. Confirm installed version 7.00.33 and restart normally. Connect an external mechanical shutter and matching sync cable. Use non-XF technical-camera mode, ES off, LV off, ordinary RAW mode, no active tools/Frame Averaging/Dual EXP, and Delay Capture applied Off. Retain native Black Ref settings and use a card with free space.
2. Select Always On and record the diagnostic phase, Admission and Request / Arm. If blocked or stalled, record that result rather than assuming the selected mode proves preparation.
3. Release only the external mechanical shutter once and check that the first photograph is valid. If it only starts the ten-second sequence, record the phase, Admission, Request / Arm and RAW / Done rows before further triggering. Do not use repeated triggers to warm up the camera. A fixed 30-second wait is not a normal-use requirement; the earlier wait tested persistence beyond the old timeout.
4. Let readout, saving and required Black Ref finish. Wait for the next Request / Arm before releasing the shutter again; check the second photograph. Do not treat the busy interval as an accepted sync window.
5. Select Original and check normal manual operation. Shut down normally, restart and confirm the Original default. Do not mix Capture One/IQP remote capture into this mechanical-sync test.

No camera was connected or operated for this revision. This version does not implement continuously updating LV with full-RAW external capture, and does not guarantee uninterrupted all-day readiness. Storage failures, thermal/battery behavior and wider mode combinations remain separate device tests. Follow the repository's existing installation/backup limits; normal-menu rollback while the application runs is not proof of recovery when it cannot start. See the [7.0.33 handoff](../../../docs/RELEASE_7.0.33.md).
