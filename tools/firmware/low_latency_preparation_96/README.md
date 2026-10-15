# Standby Mode for external mechanical shutter sync

This module adds **Main → Camera → Standby Mode** to the native technical-camera menu. The choices are **Original / 原版** and **Always On / 总是待命**. Original is the boot default; this module does not persist the selection across restart.

Always On requests an ordinary native capture so the back can prepare and wait for an external mechanical shutter sync. It sustains that owned wait and requests the next capture after the previous photograph reaches native RAW queue success and Done cleanup. The request, sensor preparation, hardware trigger program, exposure/readout, required Black Ref and RAW processing continue through the original IQ4 routines.

The earlier 7.0.34 repair replaced an uninitialized capture-notification cache check with checks of both initialized native current request DTOs, retaining the native active-capture byte. It also retains 7.0.33 final readiness/rejection recovery, the earlier admission/completion and input/re-enable repairs, and the RAW receipt and read-only diagnostics. Original-instruction emulation and host fixtures establish those software changes, not valid first device photographs or sustained hardware readiness.

## 7.1.16: preserve standby selection at tool and LV inputs

While Always On remains selected, native Dual EXP and Frame Averaging entry is rejected with a bilingual explanation asking for Original. This uses the public selected-mode getter, which includes internal mode 1 (effective) and mode 2 (paused for LV), before the original tool show path can change capture mode. See [capture-mode coupling](../capture_mode_coupling_79/README.md).

Ordinary touch/XT LV photo-shutter input is likewise consumed while Always On is selected. Recording start/stop remains with the existing recording controller; paired releases must not leak into a later ordinary capture. This replaces the earlier 7.1.10 input policy that allowed native LV still capture during the pause. The pause itself, real cleanup and automatic preparation after leaving LV remain unchanged. Display hiding continues to use effective standby, not the broader selection predicate. See [LV input evidence](../../../analysis/firmware/standby_lv_input_109/).

Shutdown still waits for required extension and native cleanup. If extension cleanup alone defers shutdown and the native unsaved-photo count is zero, the extension no longer opens the misleading “Saving 1 of 0” page. Real RAW/JPEG saving and thermal handling retain their native path; this is a progress-display correction, not a promise of faster power-off. See [shutdown evidence](../../../analysis/firmware/standby_shutdown_109/).

The user confirmed the 7.1.15 standby-counter, delay-icon and Dual EXP / Frame Averaging countdown fixes. This does not establish 7.1.16 device acceptance; tool gating, LV transitions, recording controls and shutdown need the [current test procedure](../../../docs/RELEASE_7.1.16.md).

## 7.1.14: retained standby display, shared native delay

This revision retains the7.1.13 effective-mode foreground gate and its explicit ordinary/long-exposure overlay tradeoff. It does not claim a new Always On device result. Dual Exposure and Frame Averaging countdown presentation now reads the existing TechCam delay ticket and uses native UI property notifications; it does not relax standby admission or add a timer. First-frame FA cancellation uses an immediate native UI Abort followed by owner XI cleanup, preserving native restoration, RAW, Black Ref and readiness. See the [delay module](../delay_capture_98/README.md) and[7.1.14 test notes](../../../docs/RELEASE_7.1.14.md).

## 7.1.13: skip the native foreground layer

The user still reports the Always On symbol/counter on7.1.12. Its two formatter filters did not resolve the camera display. Original instruction/pin review did not identify a hook self-conflict; the device's exact transient-policy failure remains unproven.

Both formatter hooks are restored to their stock calls. A single gate at`0x54a2b0`, after the native base button draw, checks effective `iq4_standby_active_103()` before and after the typed parent/child/state queries. With the exact native bindings, UI Delay false, the original typed TimeToCapture getter≤1000ms and known native state0/1/2, it jumps to`0x54a7a0`, skipping the independent foreground image and both numeric/elapsed text branches. It does not depend on the short-lived request/body display policy, write the UI seconds cache, change a DTO or stop an acquisition timer. Exceptions and unknown identities keep native drawing.

**Tradeoff:** ordinary and long-exposure button overlays are also hidden while Always On is effectively active. Black Ref state3, Original, real Delay Capture and LV suspension retain native display. The170px main button retains its native round base image while skipping the separate foreground image. The100px button uses the same resource ID for base and foreground; retained base pixels have not been decoded, so a completely blank small-button symbol is not claimed. Capture, RAW, Black Ref, readiness, sync waits and re-arming are unchanged.

Implementation: `timer_ui.cpp`, `draw_wrappers.S`, `draw_pins_106.h`. [Native constructor/draw evidence](../../../analysis/firmware/standby_draw_106/NATIVE_DRAW_EVIDENCE.json) is an original-instruction control-flow model with explicit service doubles; [Production bridge evidence](../../../analysis/firmware/standby_draw_106/PRODUCTION_DRAW_EVIDENCE.json) executes the current ARM gate and original draw across30 cases plus2 ABI checks with explicit service doubles; full build outcomes remain separate current release records. No camera was accessed;7.1.13 display, input, capture and shutdown require device acceptance.

## 7.1.12 historical formatter filters: device result failed

The7.1.11 user report still showed a shutter symbol with17s. The previous adapter intercepted the capture control's elapsed member at`0x56e360`, but its child `UiBoolButton` has a separate, higher-priority numeric DTO branch. That branch formats`%ds` at`0x54a6bc` and draws the stack text over the static shutter icon without using the elapsed member. [Original draw reproduction](../../../analysis/firmware/standby_timer_105/README.md) records this overlooked route.

In7.1.12, both formatters used the separate read-only `iq4_standby_display_policy_105()`. These hooks are no longer connected in7.1.13. Native state1 is filtered only for an exact live ordinary request in phase1 or its body in phase2. Native state2 additionally requires that the same request is still in its pre-sync wait. The query rechecks generation/owner and never supplies acquisition state. This must not be replaced with the public Always On selection or merged with the real synchronization wait predicate.

Only checked display text is hidden. The numeric DTO and capture state remain unchanged; the existing elapsed adapter resets only its UI seconds cache. Static shutter icon, real later LongExposing after the matching sync receipt, Black Ref, actual Delay Capture, Original and foreign controls retain native presentation. Initial state1 exposure text can remain hidden inside the owned body, as in the previous guard; the acquisition timer and photograph are not changed.

The native draw test executes the actual original branch with the production ARM formatter and explicit graphics/ownership doubles. Source/host tests cover old and new display paths, pre/post-sync, phase1/2 ownership, Off and unrelated controls. The later user report confirms that7.1.12 still displayed the symbol/counter; this host result did not establish device repair. This revision also retains7.1.10 automatic preparation after leaving LV and the original RAW/Black Ref/readiness guards.

## 7.1.1: admit all ordinary native sensor modes

The reported `Idle`, `RAW Mode unsupported` and zero Request / Arm counters identify a rejection before any standby preparation request. The old `SensorOperationMode == 0` condition wrongly excluded two ordinary file formats. Native menu metadata and the original `CaptureFormatEventHandler` establish this mapping:

| Sensor mode | Native label | Ordinary RAW formats |
| --- | --- | --- |
| 0 | Normal | IIQ16 Large, IIQ14 Large, IIQ14 Smart |
| 1 | Low Noise | IIQ16 Extended |
| 2 | Binning | IIQ14 Sensor+ |
| 3 | Dual Exposure | Excluded from Always On |

7.1.1 validates the typed settings object and a stable read, then admits values 0, 1 and 2. It does not change the selected RAW format. Dual EXP, Frame Averaging, production modes, Electronic Shutter, Live View and unknown sensor modes remain excluded. Native ordinary-plan classification and required Black Ref stages retain their existing checks and execution.

The enum error is proven by [native instruction and metadata evidence](../../../analysis/firmware/low_latency_preparation_96/SENSOR_MODE_ADMISSION_711.json). It does not establish a forced one-minute sleep command or prove that every first-shot/idle recurrence has the same cause. Test the first physical shutter trigger and another after at least 60 seconds of natural idle on the exact firmware, excluding readout, saving and Black Ref busy intervals. See [7.1.1 installation and test notes](../../../docs/RELEASE_7.1.1.md) and its [verification manifest](../../../docs/verification_7.1.1/FINAL_VERIFICATION.json). Device acceptance remains separate from offline verification.

## Operation and admission

The native interface event loop returns every real observer to its original dispatcher. An otherwise-ready initial request, completed phase-3 transaction or cleaned-up rejected phase-4 request uses a 1 ms empty-queue probe; phases 3 and 4 can retire even in Original. Other states wait 500 ms. Fully drained Original skips standby admission/configuration reads and native writes; its finite polling remains necessary to observe a later enable, which publishes only extension atomics. Every real observer returns to native dispatch first. After a NULL result all admission, idle and generation checks repeat before Always On sets the existing RemoteCapture DTO true. It does not manufacture a Done event or expose timeout NULLs to the original dispatcher.

Admission requires the validated native technical-camera type 3, Electronic Shutter off, both `CmReadyForCapture` and the manager's final `DbReadyForCapture`, idle capture state, ordinary sensor operation 0/1/2, and an exact ordinary class/plan/stage match: BlackControl 0–3 uses `[1,9,0,0]` / stage 1; BlackControl 4 uses `[6,9,0,0]` / stage 6. All other combinations remain rejected. Final readiness retains the native combined camera/storage policy. Production and compare-test modes, Frame Averaging, Dual EXP and unknown sensor modes, Live View/pending Live View, active capture tools, active Frame Averaging work, XT capture requests and the longer native delayed-release route are excluded. Invalid object layouts or instruction pins also prevent activation. A selection made while initial admission is unavailable remains dormant; a conflicting non-LV condition during an owned transaction cancels that transaction's standby generation. From 7.1.10, a positively validated LV request instead records temporary pause intent; ordinary standby admission still requires LV off.

The interface constructor initializes its active byte `I+0x698` but leaves the 96-byte capture-settings cache `I+0x6ac..I+0x70b` untouched. Native observers fill that cache only when handling a request; it is not current request state before the first notification. The former unconditional zero check at `I+0x6ac` could therefore prevent cold preparation. Current admission checks the initialized `ExtendedCaptureSettings` DTO at `*(I+0x618)+0x7a8` and `XtCaptureSettings` DTO at `*(I+0x648)+0xd58`, validating their native vtable `0xbc3b60` and current request byte at DTO `+0xc0`. It also retains `I+0x698==0`. It never writes the cache to make admission pass.

The ordinary interface wait hook is reached before the first capture. Main constructs the interface at `0x41eda8` and starts its thread at `0x41ede4`; the run entry `0x8f59c4` constructs its observers and reaches the hooked wait at `0x8f6660`. Mode selection publishes atomics; the existing finite wait provides the next admission check without an extra shutter trigger.

If readiness changes after admission, the 7.0.33 observer recognizes only the native manager's exact not-ready rejection branch. After validating the manager thread, manager identity and both DTO bindings, it atomically moves an outstanding owned request from phase 1 to phase 4. Already-admitted phase 2 and completed phase 3 cannot be marked rejected. The observer preserves the native logger and subsequent request cleanup; it performs no capture, cancellation or retry. A common DoCapture clear is not a rejection receipt.

Only the recorded interface thread retires phase 4, after native events have drained, DoCapture and RemoteCapture are false, both readiness checks are true and native idle checks pass. This waits for the native RemoteCapture reset timer as well as request cleanup. From 7.1.4, retirement of phases 3 and 4 is independent of `environment()` admission: changing ES, LV, delay, RAW mode, tools or production settings after Off must not retain an old ownership token. Owner/binding validation and native cleanup barriers remain required. Retirement uses one phase snapshot throughout; a concurrent CM `2→3` or manager `1→4` publication after that sample is handled on a later checked probe. A new Always On request still requires full current admission and a live generation; Original retires without restarting. Phase 4 needs no RAW/Done receipts because no capture was admitted. Accepted captures still require both receipts for re-arm. The native MultiUnit branches are excluded from this rejection observer. See the [cold-start analysis and instruction evidence](../../../analysis/firmware/low_latency_preparation_96/COLD_START_REJECTION_7033.md).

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

In 7.0.34, Admission distinguishes `Capture Request Active / 拍摄请求未结束`, `XT Request Active / XT请求未结束`, `System Not Ready / 整机尚未就绪`, and `Camera Not Ready / 拍摄模块未就绪`. These labels identify the observed gate without exposing native offsets in the camera UI.

Snapshots and record updates make a single nonblocking attempt. `Observation Losses` reports dropped records / clock errors; counters may be lower bounds. A missed lifecycle record invalidates current timings until the next successfully recorded request. `Not Measured`, `Busy` and `Unavailable` must not be interpreted as successful preparation. Admission `No Block Observed` alone also does not prove hardware readiness.

## Human input and mode changes

While Always On is selected, recognized ordinary main-page/LV virtual shutter edges and the existing XT-button forwarder are consumed by `f4_shutter_control_64`. The public selected-mode getter includes the temporary LV pause; the effective-only `iq4_standby_active_103()` remains separate for display and active-capture decisions. Recording input still goes through its existing start/stop controller. Mechanical sync and the extension's own native request do not traverse that input hook. Original restores manual capture, preserving paired releases. See [input proof](../f4_shutter_control_64/STANDBY_INPUT_7031.md). The complete silver-back-key dispatch chain is not independently established; IQP host capture remains native and mixed triggering is untested.

Original can always cancel. Re-enable is rejected while an older transaction/body is still present; after its native cleanup and interface retirement, an explicit enable can succeed. The UI does not clear ownership to make it appear idle. Entering verified LV now pauses an owned standby transaction while preserving Always On selection; leaving LV resumes only after real cleanup and full admission. This is sequential operation and does not promise mechanical standby during LV.

## Completed Live View and shutdown

CM+0x8112 is a native LV resume-history flag, not a running-state gate. The current admission uses actual request, active, pause and running DTOs plus CM+0x8113; it does not write the historical byte. The Done hook at 0x8f7a2c skips resume only for a completed owned transaction on the recorded interface thread, with a matching CM binding and LV still off. Other calls retain native resume. Capture callbacks (bit 1) and interface completion (bit 4) may overlap; accepted shutdown closes admission (bit 2) and waits for both, with exception-safe release. See [repair evidence](../../../analysis/firmware/low_latency_preparation_96/IQ4_ADMISSION_FIX_7030.md).

## Deliberate limits

The admitted subset pairs captured black classes `0..3` with plan `[1,9,0,0]` and outer stage `1`, or class `4` with plan `[6,9,0,0]` and outer stage `6`. The latter is another ordinary photograph path, added in 7.1.3 after a device diagnostic identified its rejection. Class `5`, explicit Black Ref/calibration, first/calibration frames, unknown classes, inconsistent pairs and special shutter paths are excluded. The module never changes the user's Black Ref configuration to make admission succeed. Native Black Ref appended to an admitted ordinary capture remains intact.

The interface idle interval and native preparation create a re-arm interval between photographs. This is not a guarantee that a shutter edge at any point during readout or re-arm can be accepted. A continuously armed valid wait, electrical sync timing, first-shot behavior and repeated-shot timing still require measurement on the exact built firmware. This implementation does not claim a hardware latency figure.

The queue-empty observation is not an atomic exclusion of all other native event producers. Ownership, generation checks and current mode guards restrict the extension's own requests; static reasoning cannot replace concurrency and mode-transition testing on the device. Power/shutdown handling has separate native callback gates in `runtime.cpp`; it must be tested together with the capture path.

## Source and native evidence

- `runtime.cpp`, `runtime.h`, `test_runtime.cpp`: mode, owned capture phases, waits, re-arm, cancellation, retirement and nonblocking diagnostic snapshots. `iq4_standby_waiting_96()` publishes the actual owned pre-DoneFlushing acquisition wait. The historical `iq4_standby_display_policy_105()` and body-only display query remain separate interfaces; the current foreground gate does not use their transient policy. None may replace the acquisition predicate.
- `timer_ui.cpp`, `timer_ui.h`, `draw_wrappers.S`, `draw_pins_106.h`, retained original pin headers and `test_timer_ui.cpp`: one mid-draw gate at`0x54a2b0` skips only the checked foreground layer under effective Always On. The two old formatter sites are stock again; control/child memory, numericDTO, native timers and original output rectangle remain unchanged.
- `wrappers.S`: preserved native calling context at the specific wait/arm/control boundaries and the rejected-request logger call.
- `ui.cpp`, `ui_pins.h`, `test_ui.cpp`: native menu insertion, backend selection and layout/ownership checks.
- `../jpeg_only_retire_75/receipt.cpp`: additive `iq4_standby_raw_queued_96(cm, number)` after successful native ordinary RAW enqueue; its host stub and regression are in `test_receipt.cpp` beside it.
- `../standby_trace_99`: software observations of native sync/flush notifications and external arm calls, including unowned native calls.
- [Ordinary stage, field and ABI evidence](../../../analysis/firmware/low_latency_preparation_96/IQ4_ORDINARY_STAGE_REVIEW.md).
- [Native interface lifecycle and queue review](../../../analysis/firmware/low_latency_preparation_96/IQ4_REARM_REVIEW.md).
- [Positive RAW handoff receipt and byte-window hashes](../../../analysis/firmware/low_latency_preparation_96/IQ4_RAW_SUCCESS_RECEIPT.md).
- [Cancellation and native shutdown evidence](../../../analysis/firmware/low_latency_preparation_96/IQ4_CANCEL_REVIEW.md).
- [Original constructor emulation](../../../analysis/firmware/low_latency_preparation_96/check_cold_constructor.py) and [eight-case result](../../../analysis/firmware/low_latency_preparation_96/COLD_CONSTRUCTOR_EMULATION.json).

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

Host fixtures cover final native readiness, the exact rejection observer, phase-4 cleanup/retry, mode changes, receipt-lock contention, queue rejection, exceptions, frozen identity after node recycling, RAW-only admission and nonordinary rejection. Diagnostic fixtures cover first rejection, actual observer counts, missing timing records, contention and concurrent shutdown polling. Cold-start cases seed the unused interface cache with nonzero bytes, confirm the former predicate would reject, and verify current admission requests preparation without an external trigger or cache write. Both live request sources still block admission when active.

The 7.1.4 runtime cases add 18 completed/canceled/rejected cleanup combinations with excluded settings, four native cleanup barriers, and two deterministic phase-publication interleavings. Later unowned captures retain the original 10,000 ms wait, RAW/Done accounting isolation and native LV resume. Restoring the former environment requirement in a negative control leaves phase 3 attached after Original plus ES-on. The registered `standby_timer_ui` case covers waiting suppression, post-sync text resume, Original, long exposure, Black Ref, Delay Capture, invalid identities/pins, cancellation races and native formatter failures. [7.1.4 verification](../../../docs/verification_7.1.4/README.md) records 46 formal host cases, 61 tooling checks and two matching builds of 185 source objects; these are offline results.

### Historical 7.0.34 investigation and test plan

The following cold-start evidence and device procedure describe the 7.0.34 investigation. Its frozen build results remain in the [7.0.34 verification record](../../../docs/verification_7.0.34/README.md).

The independent Unicorn check executes the original interface constructor, native base-thread and member constructors, and readiness helper with explicit OS/event/timer/lock/property service boundaries. Initial storage bytes `00/01/a5/ff` crossed with CM Ready `0/1` give eight cases: `I+0x698` becomes zero, while all 96 cache bytes remain untouched. The actual native DTO getter `0x5d081c` subsequently fills that cache through its `x8` aggregate-result pointer. This proves the initialization defect; it does not measure the device allocator's cold contents or establish hardware behavior.

After the 7.0.33 delivery, the user still reported the first mechanical trigger after cold boot starting a ten-second sequence without a photograph, a second trigger producing a red-triangle replay item, and subsequent triggers working until restart. Always On remains selected. The newly confirmed cache defect is a concrete cold-admission failure, but fixing it is not yet proof that these device symptoms are resolved. The displayed seconds alone do not distinguish a timeout from exposure or Black Ref.

For the 7.0.34 cold-start test, record the exact installed version/package hash and results. **The first mechanical trigger must produce a valid image; a warm-up trigger or successful third photograph does not satisfy acceptance.**

1. Confirm installed version 7.00.34, shut down normally and start again. Connect an external mechanical shutter and matching sync cable. Use non-XF technical-camera mode, ES off, LV off, ordinary RAW mode, no active tools/Frame Averaging/Dual EXP, and Delay Capture applied Off. Retain native Black Ref settings and use a card with free space.
2. Select Always On and record the diagnostic phase, Admission and Request / Arm. Preparation should be requested before any mechanical trigger. If blocked or stalled, record that result rather than assuming the selected mode proves preparation.
3. Release only the external mechanical shutter once and check that the first photograph is valid. If it only starts the ten-second sequence, record the phase, Admission, Request / Arm and RAW / Done rows before further triggering. Do not use repeated triggers to warm up the camera. A fixed 30-second wait is not a normal-use requirement; the earlier wait tested persistence beyond the old timeout.
4. Let readout, saving and required Black Ref finish. Wait for the next Request / Arm before releasing the shutter again; check the second photograph. Do not treat the busy interval as an accepted sync window.
5. Select Original and check normal manual operation. Shut down normally, restart and confirm the Original default. Do not mix Capture One/IQP remote capture into this mechanical-sync test.

No camera was connected or operated for this revision. This version does not implement continuously updating LV with full-RAW external capture, and does not guarantee uninterrupted all-day readiness. Storage failures, thermal/battery behavior and wider mode combinations remain separate device tests. Follow the repository's existing installation/backup limits; normal-menu rollback while the application runs is not proof of recovery when it cannot start. See the [7.0.34 handoff](../../../docs/RELEASE_7.0.34.md).

## 7.1.2: retained stop diagnostics

This revision adds observation only. The 7.1.1 user reports a working first trigger followed by automatic Original, including when no photograph is taken. Sustained standby remains broken. Do not interpret a preserved `NONE` admission value as proof that the capture plan was admitted: normal cleanup overwrites that live field.

`Last Stop` is the first automatic cancellation since an accepted explicit enable. It uses one atomic compare/exchange, without waiting for a UI lock, and persists through later abort/Done/idle cleanup. `Stop Detail` is `phase / field / value`. The two UI rows are bilingual. Missing admission observation reports Invalid/None rather than retaining a stale success. There are no additional native setters, changed deadlines or relaxed guards.

The field namespace depends on the stop reason:

| Reason or field | Meaning |
| --- | --- |
| Environment Changed | Field is `iq4_standby_field96`; value is `iq4_standby_reject96`. |
| Missing Capture Receipt | Field 0; value bit 1 = missing RAW, bit 2 = missing Done. |
| Capture Plan Rejected, field 1 | CM object type could not be verified; value 0. |
| Plan fields 2–5 | First differing word of the native plan paired with captured black class (`[1,9,0,0]` or, from 7.1.3, `[6,9,0,0]`); value is the actual word. Field 2/value UINT32_MAX also denotes unreadable plan. |
| Plan fields 6–10 | Captured manual flag `26aa`, black class `26fc`, special first flag `2708`, flag `270b`, external flag `270c`, respectively. |
| Plan field 11 | Ordinary settings validation failed; value 0, not the specific settings value. |
| Fields 21–31 | Same plan checks repeated at owned stage-1 body entry, encoded as 20 + plan field. |
| Field 32 (from 7.1.3) | Body stage does not match the accepted plan; value is the actual outer stage. Delegates without extending the wait. |
| Wait fields 41–47 | External flag, owner scope, abort pointer, properties pointer, observer type, receiver, source, respectively. Value 0 = virtual-ready wait; 1 = flush wait. |
| Field 51 | Owned generation no longer live. |
| Fields 52–54 | Native CM Abort, Pause or LV DTO respectively; value is Boolean readout, UINT32_MAX means unreadable/type mismatch. |
| Power Shutdown | Value 1–3 is original accepted request when observed at its entry; 0 means later gate. |

A body/wait scope hint can accompany a later native-abort/no-sync/body-canceled stop. It records a prior guard mismatch, not proof that the mismatch caused a subsequent abort. Native trace counts remain application-lifetime totals and can include unrelated captures. `phase` is a sampled software phase, not sensor hardware state. Concurrent stop producers preserve the first recorded cause, not a guarantee of electrical ordering.

Original plan→body→wait instructions were executed with explicit hardware/OS stubs; both VirtualReady branches produce the expected ABI. See [audit](../../../analysis/firmware/low_latency_preparation_96/CAPTURE_WAIT_CHAIN_712.md). No device tests or firmware deployment are performed by that script.

## 7.1.3: ordinary stage 6 compatibility

Device 7.1.2 reported `Capture Plan Rejected`, `2 / 2 / 6`: the first plan word was 6, but our guard demanded 1. The native class-4 path is a normal photograph with an external sync wait and normal RAW publication. This was an extension admission defect, not evidence of a forced sleep command.

The exact class/plan/outer-stage pairs above now enter the same owned wait. Native stage 6 is passed through unchanged; no Black Ref setting, register programming, pixel processing or receipt requirement is rewritten. A request still needs matching RAW queue success and Done before re-arm. Standby does not automatically recover from a genuine abort, missing RAW, power shutdown or thermal failure.

The new regressions exercise the real extension logic with host-owned native-service fixtures. Original-instruction evidence independently checks plan selection, the stage-6 arm/wait contract, ordinary publication and differing stage-program writes. [Native evidence](../../../analysis/firmware/low_latency_preparation_96/STAGE6_CAPTURE_713.md) · [7.1.2 device report](../../../analysis/firmware/low_latency_preparation_96/DEVICE_REPORT_712.json). Device acceptance was pending at the 7.1.3 delivery; the subsequent user report is distinguished below.

## 7.1.4: Original cleanup and standby elapsed text

The elapsed-display paragraphs below describe that historical adapter. Its formatter hook is restored to stock in7.1.13; current display behavior is the foreground gate above. The cleanup repair remains.

The user subsequently reported that Always On works, while Original with ES off still shows the earlier mechanical-trigger sequence: an initial trigger starts the ten-second flow, followed by direct capture on later triggers. The confirmed cleanup defect and its repair are described above. Neither that defect nor the native external-input-to-RemoteCapture route proves the cause of the reported Original behavior. No added manual register reset or guessed ready-state write is used; cancellation retains the native abort/failure and capture-FSM reset path.

The native UI starts elapsed display before external synchronization. `timer_ui.cpp` suppresses only the validated `CaptureExposing` elapsed-text call while `iq4_standby_waiting_96()` reports an owned ordinary body awaiting matching DoneFlushing. It clears the UI seconds cache so standby duration is not carried into later elapsed text. Matching DoneFlushing, Off, cancellation or body exit ends that software phase; a later native tick resumes ordinary text. Long exposure, Black Ref, Delay Capture and unowned Original formatting retain their native handling. The timer is not stopped or restarted, and no capture-state DTO is changed. [Original timer instruction evidence](../../../analysis/firmware/low_latency_preparation_96/TIMER_UI_714.json) records the exact source windows.

7.1.4 has not been tested on the camera. The waiting predicate is not sensor readiness or an electrical-edge measurement. Actual display transitions, Original mechanical behavior, late-sync cancellation/reset, repeated capture and hardware timing remain device checks; the offline cleanup and UI regressions do not establish those outcomes.


## 7.1.9: retain elapsed-text ownership across the native UI state

This section records the historical formatter/body-policy implementation; it is not the current7.1.13 display gate. Its old evidence is preserved.

The user tested 7.1.8 and still saw changing shutter seconds with a shutter symbol while Always On was selected. The symbol is the native button's static image, not an independent spinner. Original constructor/tick emulation covers both button sizes and shows that the old adapter suppresses text when its waiting predicate is true; the unique reason for the reported device display is not established.

Native DoneFlushing does not end the CaptureExposing UI state. State 1 can persist until DoneIntegration during an ordinary short exposure. 7.1.9 therefore uses `iq4_standby_display_body_102()`: a nonblocking read-only check of the live generation, exact requested CM, phase 2 and active ordinary body. The timer adapter still validates the original control, child, StateTime DTO, code, formatter and fields, and only hides state 1. It checks ownership again after the native getter to preserve Off/cancellation races. It does not use the selected mode or cumulative diagnostic counters as proof of ownership.

This also hides the initial state-1 portion of a real Always On exposure. Native long exposure (state 2), Black Ref (state 3), Delay Capture, unowned/Original bodies, and the static shutter icon retain their native presentation. Body return, Off or maintenance cancellation ends display ownership. The timer continues normally; capture DTOs, native synchronization, sensor preparation, exposure and readout are unchanged. `iq4_standby_waiting_96()` still ends at matching DoneFlushing and is not broadened for display.

[Current native evidence](../../../analysis/firmware/standby_animation_102/README.md) includes the old eight-case control, the fresh adapter cases and the two-size post-receipt contrast. The new package has not been camera-tested: elapsed text transitions, repeated mechanical sync, Original return, Black Ref and shutdown require actual device confirmation. See [7.1.9 installation and test notes](../../../docs/RELEASE_7.1.9.md).


## 7.1.10: automatically restore Always On after LV

A genuine native LV request temporarily changes internal mode 1 (effective Always On) to mode 2 (paused for LV), while the public selected-mode getter still reports Always On. The menu status reads Paused in LV / 实时取景中暂停; read-only sync diagnostics retain internal mode 2. Original is mode 0 and remains the restart default. The new effective-active getter drives touch/XT input interception so the native LV shutter and video actions remain available while paused. The full mapping of every silver-back key is still unverified.

Pause intent requires positive, typed request/active evidence in the existing LV DTOs or CM Enable/current-active fields. A lone Pause/Running history or an unreadable member cannot create resumable intent. The exact old pre-receipt standby request cancels through native abort and real Done/idle cleanup; a matching already-arrived DoneFlushing wins that race. An admitted real photograph retains its RAW/Done requirements and native Black Ref. The narrowly identified LV-canceled pre-receipt request alone may retire without a RAW receipt, after matching real Done and native cleanup; no other capture obtains this exception.

The recorded interface owner returns every native observer unchanged. Only after a NULL queue result, all eight existing LV-off checks, no transaction/body, full ordinary environment and idle/readiness checks can mode 2 change back to mode 1 and create one new-generation preparation request. It never clears CM's LV-history byte or manufactures completion. Explicit Original/Off, native UIAbort, power, thermal shutdown, non-LV errors and a newer generation defeat restoration. Maintenance must remain clear before resume. The existing finite interface poll is a reevaluation interval, not measured sensor-ready latency.

[The LV restore review](../../../analysis/firmware/standby_lv_resume_103/REVIEW.md) binds the native fields and software contract. [7.1.10 tests](../../../docs/RELEASE_7.1.10.md) must confirm LV input, automatic preparation after exit, first single-trigger photograph, repeated transitions, explicit cancellation and shutdown on the device. Live acquisition and externally synchronized mechanical exposure have not been made simultaneous.
