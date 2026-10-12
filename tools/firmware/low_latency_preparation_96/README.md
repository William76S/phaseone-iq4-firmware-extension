# Standby Mode for external mechanical shutter sync

This module adds **Main → Camera → Standby Mode** to the native technical-camera menu. The choices are **Original / 原版** and **Always On / 总是待命**. Original is the boot default; this module does not persist the selection across restart.

Always On requests an ordinary native capture so the back can prepare and wait for an external mechanical shutter sync. It sustains that owned wait and requests the next capture after the previous photograph reaches native RAW queue success and Done cleanup. The request, sensor preparation, hardware trigger program, exposure/readout, required Black Ref and RAW processing continue through the original IQ4 routines.

The source includes the 7.0.30 admission/completion repair and 7.0.31 input/re-enable protection. Static analysis and host fixtures do not establish device operation, measured shutter latency, sustained sensor stability, heat or battery behavior. See the current build and acceptance records for the actual delivery status.

## Operation and admission

The native interface event loop returns every real observer to its original dispatcher. An otherwise-ready initial request or completed phase-3 transaction uses a 1 ms empty-queue probe; phase 3 can retire even in Original. Other states wait 500 ms. Every real observer returns to native dispatch first. After a NULL result all admission, idle and generation checks repeat before Always On sets the existing RemoteCapture DTO true. It does not manufacture a Done event or expose timeout NULLs to the original dispatcher.

Admission requires the validated native technical-camera type 3, Electronic Shutter off, ready/idle capture state, and the conservative ordinary stage plan `[1,9,0,0]`. Production and compare-test modes, Frame Averaging, nondefault sensor operation including Dual EXP, Live View/pending Live View, active capture tools, active Frame Averaging work, XT capture requests and the longer native delayed-release route are excluded. Invalid object layouts or instruction pins also prevent activation. A selection made while initial admission is unavailable remains dormant; a conflicting condition during an owned transaction cancels that transaction's standby generation.

At the outer ordinary stage, the extension owns the CM/thread identity and generation. Only that scope can extend the exact native readiness and DoneFlushing observers in 100 ms cancellable waits. Other stages and unrelated captures retain their native waits. Both native arm call sites respect cancellation before arming. A returned matching DoneFlushing observer is retained even when the user selects Original at the same time; the original exposure/readout continues and another capture is not requested.

Before trigger, selecting Original cancels the owned capture through native abort/failure cleanup. After the matching sync phase, it stops automatic re-arm while allowing the native photograph and required Black Ref to finish. A normal body return of 1 asks the native plan to append a Black Ref; it is not treated as a failure.

Re-arm requires all of the following for the owned transaction:

- The existing ordinary RAW classifier accepted the frozen CM/capture identity and the original RAW queue push returned exactly 1.
- The matching interface Done observer arrived with current CM Done=true.
- Original Done handling ran, the interface in-progress flag cleared, RemoteCapture returned false, readiness returned true, and queued notifications drained.
- The selected mode and live configuration still permit another request.

The RAW receipt proves successful handoff to native processing, not successful card writes or JPEG publication. Existing RAW/JPEG/DE ownership, policy, exceptions and file handling are unchanged by this additional observer. The notification stores a capture identity, never a retained RAW node or pixel pointer.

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

- `runtime.cpp`, `runtime.h`: mode, owned capture phases, waits, re-arm and cancellation.
- `wrappers.S`: preserved native calling context at the specific wait/arm/control boundaries.
- `ui.cpp`, `ui_pins.h`, `test_ui.cpp`: native menu insertion, backend selection and layout/ownership checks.
- `../jpeg_only_retire_75/receipt.cpp`: additive `iq4_standby_raw_queued_96(cm, number)` after successful native ordinary RAW enqueue; its host stub and regression are in `test_receipt.cpp` beside it.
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

The focused RAW receipt case has passed 78 host groups. Added coverage verifies queue false/invalid results, native exceptions, observer exceptions, frozen identity after node recycling, RAW-only admission and nonordinary rejection. The full suite and complete build must bind the final source identities; this focused result does not stand in for them.

Device acceptance, when separately authorized and performed by the single device operator, should record the exact firmware hash and cover:

1. Cold boot defaults to Original; both menu languages select the backend's actual mode. Original still captures normally.
2. An admitted external mechanical setup reaches the first prepared wait, remains there beyond the stock timeout, captures one actual sync, completes any native Black Ref and becomes prepared for the next real sync. Measure first-shot and repeated-shot timing and the re-arm gap.
3. Select Original before sync, during exposure/readout and during Black Ref. Confirm native cleanup and no extra photograph or automatic re-arm. Repeat rapid Original/Always On changes without overlapping transactions.
4. Enter or request Live View, Frame Averaging, Dual EXP, capture tools, delayed release and unsupported Black Ref modes. Confirm no wait extension or automatic capture in those paths. A native failure, rejected RAW enqueue or unmatched Done must not grant re-arm.
5. Exercise missing/full/removed cards, existing JPEG modes, ordinary and required Black Ref captures, power off, thermal shutdown and restart. Confirm existing image ownership/storage behavior and native safety cleanup; record what was actually tested without inferring untested hardware outcomes.
