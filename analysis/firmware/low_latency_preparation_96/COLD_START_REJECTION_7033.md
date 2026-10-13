# Cold-start standby: admission and rejected requests

This review concerns the first external mechanical-shutter capture after restart. The reported failure is: Always On selected, first mechanical trigger starts a displayed ten-second sequence without a photograph, another trigger during that sequence produces an unreadable replay item, and subsequent triggers work until restart. The user confirmed Always On remains selected. The exact installed version and diagnostic counters have not yet been supplied; 7.0.32 was the preceding delivered build. These observations are not acceptance of cold-start capture.

## Confirmed software defect

The extension previously required `CmReadyForCapture` but omitted the original manager's final `DbReadyForCapture`. A request could therefore reach the manager while its combined camera/storage admission was false. The original manager rejects that request and clears its request DTO, but the extension retained phase 1 waiting for a plan that would never run. A later native external request could then claim that stale phase.

This is a reproducible software failure condition. It is a candidate explanation for the device report, not proof that it caused the displayed sequence or corrupt replay item.

All addresses below bind original `P1Linux_6.03.21.bin`, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.

| Original location | Established contract |
| --- | --- |
| `425c74–425c8c`, group constructor `5ddc94` onward | DoCapture is group+0x10, Ready is group+0xe8. Thus Ready is DoCapture DTO+0xd8. |
| `6b1954`, `6b1960` | Manager owns those exact pointers at +0x1a8 and +0x1b0. |
| `6b27bc–6b29f4` | Native admission combines camera and storage conditions, including native bypass, then publishes the final Ready DTO. The extension does not replace that policy with an independent card-presence check. |
| `6b2428–6b2434` | Manager checks its final ready state before admitting DoCapture. |
| `6b2578–6b2604` | Exact not-ready rejection path; no capture plan is dispatched. `6b2604` originally calls logger `74654c`, bytes `d24f0294`. |
| `6b2608–6b262c` | Native common cleanup clears DoCapture. This common clear also follows accepted requests and is **not** a rejection receipt. |
| `8f80ec–8f8104`, `8f8420–8f8444` | The original one-second RemoteCapture reset timer clears RemoteCapture independently of admission. It is not the ten-second capture timeout. |

## Correction

Before requesting preparation, check the original final Ready DTO as well as the existing CM/idle gates. If readiness changes after that check, observe only the exact native not-ready branch. The observer verifies the manager thread, manager identity and both DTO bindings, then atomically changes an outstanding owned request from phase 1 to phase 4. A request already admitted into phase 2 or completed in phase 3 cannot be marked rejected.

The observer performs no capture, cancellation, configuration write or retry. It preserves the original logger and subsequent native request cleanup. The assembly bridge preserves integer/vector arguments, caller stack and LR before tail-calling the original logger.

Only the recorded interface thread can retire phase 4, after native queued events have drained and original DoCapture/RemoteCapture are false, CM and manager readiness are true, and normal admission still holds. A live generation can then request preparation again. Original/Off retires the rejected generation without restarting it. Phase 4 does not require RAW/Done receipts because no capture was admitted; successful captures still require both original receipts.

The MultiUnit branches at `6b23dc` and `6b2420` are deliberately excluded: one redirects to a hardware-trigger notification, so neither is treated as a safe generic retry receipt.

## Hypotheses reviewed without changing behavior

- The native plan is built at `79cd8c → 7941f8` before the extension hook at `79cd94`. The ordinary-plan gate was not removed.
- Property +0x490 / CM+0x2708 is cleared in ordinary input refresh and explicitly set by a TimelapseSequence path. It is not established as a generic cold-start flag.
- The first ordinary photograph can require a new Black Ref because the native cache starts invalid. The extension preserves the appended native black-reference stages. UI seconds can also represent exposure or Black Ref, so the displayed number alone does not identify the timeout path.
- RemoteCapture reaches the native default sequence, which refreshes capture properties and signals CameraTrigEvent. That event establishes the original interface/virtual-trigger handshake. Directly setting CameraTrigEvent would bypass part of the native preparation and was rejected as a proposed fix.
- The owned wait repeats the same selected observer wait, not the hardware arm call. The external arm routine ignores its software exposure arguments; actual external exposure duration is read back through the original PL shutter-time register. These facts do not establish electrical timing or long-wait sensor quality.

## Required device result

The primary result is an effective **first** mechanical shutter capture after cold boot, followed by a valid second photograph after readout/Black Ref and re-preparation. A sacrificial first trigger, discarded warm-up photograph, or successful third trigger does not satisfy this requirement. Existing sync diagnostics distinguish requests, actual software arm calls and RAW/Done receipts, but none alone proves valid pixels. Live View remains outside the admitted standby mode.

This revision is tested on the host and packaged separately. No camera connection, firmware installation, shutter operation, or Black Ref setting change is part of this offline correction. The exact release record carries build hashes and validation results; device acceptance remains pending.
