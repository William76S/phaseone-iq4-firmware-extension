# Always On after leaving Live View

2026-10-15. Offline architecture and original-binary review. This is not a sensor test, camera session, deployed-firmware result, or electrical readiness claim.

## User behavior and current failure

The user selected Always On, entered Live View, then returned to the capture screen. Standby should resume without another menu selection. Live View and external mechanical-shutter standby are still sequential native modes; this change does not promise simultaneous live acquisition and external exposure.

In the 7.1.9 source, `iq4_standby_interface_wait_96()` calls `cancel_environment()` when an owned transaction's environment fails. `cancel()` clears the selected mode and advances its generation. A genuine LV request therefore loses the user's Always On selection together with active preparation. The code contains no separate temporary-LV pause intent. Existing periodic interface-owner polling provides an exit/resume opportunity without another native hook.

## Original fields: request, active operation, and retained history

The untouched input is `P1Linux_6.03.21.bin`, 11,874,544 bytes, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. ELF `PT_LOAD` translation, rather than a guessed file-offset relationship, was used to recheck this identity and the windows below.

| Member | Native identity | Role in this change |
| --- | --- | --- |
| `*(I+0x618)+0x11c0` | DoLiveView | Positive request evidence and mandatory zero on resume. |
| `L+0x1520` | LiveViewActive | Positive active evidence and mandatory zero on resume. |
| `L+0x15f8` | CameraLiveViewRequest | Positive request evidence and mandatory zero on resume. |
| `L+0x16d0` | LiveViewFullyOpen | Positive active evidence and mandatory zero on resume. |
| `CM+0x488` | CmEnableLiveView | A positive, CM-owned LV request can be checked inside the capture owner without following an interface pointer. Must be zero on resume. |
| `CM+0x560` | CmPauseLiveView | Native pause state, not sufficient by itself to reconstruct a user's LV request. Must be zero on resume. |
| `CM+0x710` | CmIsLiveViewRunning | Specifically LV running, not a generic CaptureManager-running flag. Must be zero on resume. |
| `CM+0x8113` byte | Native current LV active bookkeeping | Positive active evidence and mandatory zero on resume. |
| `CM+0x8112` byte | Native LV resume intent/history | Can remain set after native LV exit. Do not write it or add it to the off predicate merely to make admission pass. |

The direct bool DTOs use vtable `0x9f18e0` and the existing getter at `0x41497c`. `L+8` is CameraReadyForCapture, not a LV flag. The relevant constructor, pause, worker-exit and Done/resume paths are documented in the unchanged [ordinary-stage review](../low_latency_preparation_96/IQ4_ORDINARY_STAGE_REVIEW.md), [native LV transition review](../low_latency_preparation_96/IQ4_LV_CAPTURE_TRANSITION_REVIEW.md), and [admission repair](../low_latency_preparation_96/IQ4_ADMISSION_FIX_7030.md).

| Rechecked original window | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x6055c0` | 32 | `18e476238b639a57a885db85bdf408593e387d38a8776100dbc86fe91493cf79` |
| `0x605650` | 108 | `9082f37db438befb4337b3b208a4a0145ff66442e491272aa4e63abbe67bfa54` |
| `0x7993c8` | 100 | `681ef06366903965c56d6159d34f50bb0001846f40b07357243f4f9737014409` |
| `0x79e57c` | 208 | `03b56efa140766633d31af9b94031695f43c8c8b344322af6697e280a36cdbea` |
| `0x8f6658` | 16 | `b928de72d5f9f225aca63da95adb8d8d84055723b269417e48d75b091240806b` |

The reviewed interface constructor/run does not expose a direct DoLiveView observer at the checked LV-data event offsets. The separate native LV machinery may publish CM Enable/Pause before a periodic interface check. Therefore an owned CM wait must be able to recognize a verified CM Enable request without reading the borrowed interface on the capture thread. An interface-only pause publication can otherwise race the CM-side cancellation path.

## Recommended narrow runtime contract

Use three internal states: Original, active Always On, and Always On temporarily paused for LV. The public selection getter may map active and paused to Always On, while the shutter-input guard must use an effective-active getter so native LV shutter/video input remains available while paused. The original selected mode is remembered only for this verified LV pause, not for arbitrary capture failures, unknown object reads, ES changes, tools, shutdown, or maintenance.

1. Recognize genuine LV request/active evidence using checked native members. A lone retained Pause flag, diagnostics text, or unknown/type-mismatched read must not create resumable intent.
2. Bind pause generation and any no-RAW cancellation exception to the exact old owned request. Publish them before the paused mode can be observed by another owner, or explicitly treat incomplete publication as suspension without a fatal mode clear.
3. Before DoneFlushing, cancel only that owned standby through the existing native failure/abort route. A real already-arrived matching flush receipt wins the cancellation probe. After that receipt, let the native photograph, RAW processing and required Black Ref finish; suppress automatic rearm instead of forcing a new abort.
4. A specifically LV-canceled pre-sync request may retire without a RAW queue receipt only after the matching real Done notification and genuine native idle cleanup. No event may be fabricated, and another capture's Done/RAW must not retire this request.
5. Keep returning every non-null native observer unchanged. Retirement and resume belong to the recorded native interface owner after its queue-drain opportunity. Do not retain/follow the UI/interface on the capture thread.
6. Resume only with transaction zero, body zero, verified full LV-off state, full ordinary environment and native idle checks, and no maintenance/shutdown fence. A zero/unknown read is not an off receipt. A failing non-LV environment must retain the existing cancellation policy rather than being silently ignored as LV.
7. Use a compare/exchange from paused to active. Explicit Original must clear pause intent even if the public getter's mode mapping would otherwise make the old setter return early. Off, shutdown, thermal handling and a newer generation must win a concurrent resume. Recheck generation immediately before the native request.

Native cleanup currently clears Pause and Running after the LV worker exits; requiring their zero state is appropriate even if the screen has already returned to its capture page. The existing 500 ms interface wait bounds software reevaluation, not hardware-ready latency. The change must not impose an arbitrary fixed sleep or clear readiness/abort/LV DTOs to pretend the transition completed.

## Focused validation requirements

Host cases should cover active and idle entry into LV; each of the checked request fields; CM Enable arriving before interface observation; true flush concurrent with pause; canceled request with real Done but no RAW; missing/stale Done; a completed real image and native Black Ref; delayed native idle cleanup; repeated LV entry/exit; explicit Original while paused and during the resume CAS; failed identity/read; lone retained Pause/Running; ES/tool/delay/nonordinary changes; maintenance interaction; shutdown and thermal cancellation. Native LV capture/video must remain available while paused, and Original must retain its ordinary capture path.

The device check remains: select Always On, enter LV, leave LV, then trigger an external mechanical shutter once after native preparation has completed. This review establishes software implementation boundaries; it does not verify that first-shot result or transition latency.
