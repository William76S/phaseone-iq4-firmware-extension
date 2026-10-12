# IQ4 ordinary-stage admission evidence

Offline static follow-up for Standby Mode, 2026-10-12. Original IQ4 `P1Linux_6.03.21.bin`, size 11,874,544, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. All addresses are ELF virtual addresses. No production code or original firmware was changed; no camera or SDK operation was performed.

## Recommended narrow boundary

The call at `0x79C5CC` is `0x799B78(CM, stage)` with `x0=CM`, `w1=stage`, returning a boolean-like value in `w0`. The caller publishes that same stage to `CM+0x1E90` before the call (`0x79C488–0x79C4B0`). A wrapper around this call can retain an extension-owned, per-capture-thread context for the duration of the **original** routine, then clear it on exit. It must preserve original arguments/return and avoid transferring ownership to unrelated captures.

A conservative admitted subset is outer `stage==1`, plan `[1,9,0,0]` at `CM+0x2718`, black-class field `CM+0x26FC <= 3`, special flag `CM+0x26AA==0`, first-frame/calibration flag `CM+0x2708==0`, and captured properties `CM+0x270B==0`, `CM+0x270C==1`. These checks supplement, rather than replace, extension ownership/generation, the live technical-camera/ES-off admission, production/Frame Averaging/Dual/tool/Live View/sequence exclusions and cancellation fences.

This is a deliberately restricted subset. Do not describe it as complete ordinary-mode coverage. The linked postcapture RAW receipt classifier accepts black classes `0..4`, and native class 4 uses a different plan. Do not change the user's black-reference setting to make this guard pass.

Native stage plans (`0x7941F8–0x7942AC`):

| `CM+0x26FC` | Original plan | Table |
|---|---|---|
| 4 | `[6,9,0,0]` | `0xD73300` |
| 5 | `[8,3,9,0]` | `0xD73310` |
| other | `[1,9,0,0]` | `0xD73320` |

Production mode can override these stages using fields in the ProductionTools group, so matching a stage number without production exclusion is insufficient. The default branch includes unknown values; a check of merely `class!=4 && class!=5` admits unclassified values >=6. The narrow `<=3` check closes that hole without claiming to decode all enum names.

Stage 8 performs the separate native prepare-for-black acknowledgment at `0x79C5F8`; stage 9 uses the native completion handshake at `0x79C5D4`. Other stages can reach `0x799B78`. Inside it, stage 1 is intentionally rewritten to stage 2 or 4 according to native black decision `0x793FD0` at `0x79A8C0–0x79A8DC` and `0x79B0E0–0x79B104`. Therefore a late test of live `w22==1` is wrong. Retain the original outer stage in the owned context, and let native black/readout processing remain untouched.

**Return-value correction for implementation:** `0x799B78` returns byte `CM+0x26A0` at `0x79A3E0–0x79A3FC`. The decision above stores that byte. At `0x79C530–0x79C554`, a nonzero return from the first stage asks the caller to replace the remaining plan with `[8,5,9]`: the pair at `0xD733F8` is exactly `[8,5]`. Thus `result==1` is not a failure indication; canceling Always On for every nonzero body result disables re-arm after a normal photograph requiring Black Ref. Preserve the original result. The return is also not a success receipt: require matching successful native completion and reject late readout/black failure independently.

The class-5 plan's stage 3 is rejected by this subset. Stage 5 is explicitly logged as `Capture Black` / `Chs::BlackExposure Start`; no other stage should be admitted merely because it is not 5. The meaning of all black-class enum values is not completely decoded here.

## Exact wait and arm binding

At `0x788F58`, original `0x713A18` receives `x0=current thread`, `w1=stock timeout`, `x2=DoneFlushing observer`. `0x788F4C` obtains the current thread through `0x710B0C`; `0x788F50` loads the observer from callee stack `+0x268`.

The observer is created by `0x799DBC–0x799DCC` in the outer routine: source `CM+0x12C8`, receiver `CM`, storage at outer stack `+0x148`. It is passed on the stack at `0x79A0B8–0x79A0C4`, hence the inner `+0x268` reference. Constructor `0x710524` installs vtable `0xC23C90`, base constructor `0x4E5E5C` stores source at observer `+8`, and `0x710574` stores the receiver/thread at observer `+0x30`.

Consequently a concrete binding check at this exact wait is:

```text
owned outer context is active on this native capture thread
wait_thread == owned_CM
observer.vtable == 0xC23C90
observer.source_at_8 == owned_CM + 0x12C8
observer.thread_at_30 == owned_CM
owner/generation and ordinary-stage guards remain admitted
native external arm was actually executed for this owned context
```

`0x788F58` alone is not an ordinary-photo classifier. The inner external flag `w25` originates in caller `w28`. On the ordinary `CM+0x26AA==0` path it is formed from `CM+0x270C && stage!=5 && !CM+0x270B` (`0x799EE4–0x799F24`), but special branch `0x79A494–0x79A4AC` bypasses the stage-not-5 condition. Binding the outer owned stage and excluding `CM+0x26AA` avoids that ambiguity.

There are two original trigger-program calls in the inner routine: `0x788EC8` and `0x78928C`, both call `0x7856B8` with `w4=w25`. The zero-timeout readiness wait at `0x788EB0` is a different observer, and its return value is ignored before the first arm call. Returning NULL from it does not on its own prevent arming; cancellation must also suppress the matching owned arm call. The external wait's NULL result follows existing failed-capture/reset cleanup. This document does not prove the hardware timing of a cancellation racing a shutter edge.

`0x7A18B4` returns the captured-properties base `CM+0x2278`. Thus properties `+0x493/+0x494` are exactly `CM+0x270B/+0x270C`; do not invent a separate layout. Native `0x8F9A0C–0x8F9A2C` makes property `+0x493 = (camera_type != 3)`. Native `0x8F9B58–0x8F9BC0` sets `+0x494` for type 3 with Electronic Shutter false. Field `CM+0x26AA` is property `+0x432`, set on a separate camera/shutter path; its full semantic name remains unresolved.

## Proven live-mode and production offsets

Use native getters where available and distinguish a DTO address from its stored value at `+0xC0`. All group pointers must be obtained from the validated object being handled, not transplanted to a similarly named group.

| Condition | Proven object and current-value location | Evidence |
|---|---|---|
| Production tool off | `P=*(CM+0x80F8)`; bool DTO `P+0xE0`, current byte `P+0x1A0` | Constructor `0x5D725C–0x5D7278`, literal `ProductionToolEnable`; native plan override reads `P+0x1A0` at `0x794238` |
| Production Frame Average zero | u32 DTO `P+0x12E8`, current `P+0x13A8` | Constructor `0x5D7508–0x5D7528`, literal `ProductionToolFrameAverage`; native dispatch reads it `0x79C4EC` |
| Compare image test off | enum DTO `P+0x13C8`, current u32 `P+0x1488` | Constructor `0x5D752C–0x5D754C`, literal `CompareImageTestMode`; linked RAW receipt independently excludes nonzero |
| Frame Averaging default/off mode | `S=*(CM+0x80F0)` or interface settings `*(I+0x608)`; enum DTO `S+0x36D8`, current u32 `S+0x3798` | Constructor `0x57F624–0x57F644`, literal `FrameAveragingMode`, default 0; native dispatch tests nonzero `0x79C4E8` |
| Sensor operation default only | enum DTO `S+0xE48`, current u32 `S+0xF08` | Constructor `0x57EEAC–0x57EEC8`, literal `SensorOperationMode`, default 0; Dual EXP dialog sets mode 3 at `0x537C20–0x537C68`. Default-0-only is conservative; other enum names not decoded |
| Capture button tool ownership inactive | bool DTO pointer `*(I+0x388)` | Literal `CaptureButtonUsedByTool` at `0x9F4950`; ctor `0x41C2A0–0x41C2C4` → main stack `+0x1738` → `0x41ECE4–0x41ECE8` caller stack `+0xC8` → interface constructor `0x8F5658–0x8F5660` |

Native dispatch `0x79C4D4–0x79C528` enters the separate Frame Averaging routine `0x79B2D8` when its capture flag `CM+0x26A1` and relevant Frame Averaging/production settings are active. Requiring zero mode values is stronger than relying solely on which call site was reached.

`CaptureButtonUsedByTool=false` is a meaningful native gate: `0x8F8CCC–0x8F8D30` requires it before generating native RemoteCapture; the rejection diagnostic says the button belongs to a tool. It is not, by itself, proof of no pending Frame Averaging, Dual EXP or sequence work.

The boolean vtable guard `0x9F18E0` is valid for the named direct bool DTOs. `0x415354` explicitly installs it at `0x415388–0x415394`. Settings `+0x670` is named `TechCamES` at `0x57ED8C–0x57EDA8` and calls that constructor, as do ProductionToolEnable and CaptureButtonUsedByTool. The production pointer `*(I+0x600)` is also proven: main `0x41A19C` calls ProductionTools constructor `0x5D721C`, stores it at main stack `+0x1C98`, passes it in `x4` to the interface constructor, which stores it at `I+0x600`.

Live View fields in `G=*(I+0x618)` must not be confused with readiness:

| Bool DTO | Name | Constructor evidence |
|---|---|---|
| `G+8` | CameraReadyForCapture; **not a Live View flag** | `0x6052A8–0x6052C4` |
| `G+0x11C0` | DoLiveView | `0x6055C0–0x6055E0` |
| `G+0x1520` | LiveViewActive | `0x605650–0x605670` |
| `G+0x15F8` | CameraLiveViewRequest | `0x605674–0x605694` |
| `G+0x16D0` | LiveViewFullyOpen | `0x605698–0x6056B8` |

All use `0x415354` and `0x9F18E0`. Requiring `G+8=false` as a Live View gate is an implementation error. CM also has `+0x488=CmEnableLiveView`, `+0x560=CmPauseLiveView`, `+0x710=CmIsLiveViewRunning` (constructor `0x798A..0x798B..`, strings `0xD73B08`, `0xD73B20`, `0xD73B48`). A check of Pause/Running alone omits pending Enable. CM constructor `0x798998–0x79899C` loads the same `0x9F18E0` vtable and installs it on these DTOs.

**XT correction:** interface `I+0x648` points to the XShutter group. Its DTO `+0xD58` is named `XtCaptureSettings` (`0x5CD180–0x5CD1DC`, literal `0xBC3488`). Getter `0x5D081C` copies 96 bytes from DTO `+0xC0`; the first live byte is group `+0xE18`, cached at `I+0x6AC`. Nonzero paths set `I+0x698` and issue DbDoCapture (`0x8F6EB4–0x8F6F84`, `0x8F7140` onward). Checking these false excludes this XT request path. This is **not a decoded generic UI-sequence gate**; earlier report wording has been corrected.

## Native Done ordering still required

The Done observer is `I+0x728`, bound to `CM+0xA70` via `0x8FB5B8`. Handler `0x8F7944–0x8F7A88` first clears native RemoteCapture at `0x8F7974`. When both current CM Done and interface in-progress byte `I+0x390` are true, it runs `0x79D830`, refreshes readiness as applicable, and clears `I+0x390`. The generated RemoteCapture=false observer can still be queued afterward.

Re-arm only after returning to and draining native dispatch, with the matching owned generation's successful Done already recognized. A Done observer may represent false or be stale; neither its identity nor the stage-9 event proves success. Queue delivery coalesces observer identities, not values, so setting true before the old false notification is processed reuses that notification as a new request. No queue-empty test is an atomic fence against other producers. Preserve the existing no-rearm-after-abort/shutdown generation policy.

An extended flush wait must also distinguish a matching native result from a timeout before handling an Off race. If the native wait has returned the matching DoneFlushing observer and the wrapper then notices Off, discarding that result as though no trigger occurred loses the available phase evidence. Mark the matching result/phase before applying pre-trigger cancellation policy. This ordering still does not establish an atomic hardware-edge fence; device timing remains unverified.

## Original instruction pins

| VA | Original bytes | Meaning |
|---|---|---|
| `79C5CC` | `6bf5ff97` | `bl 799B78`, outer stage boundary |
| `799B78` | `ff830bd1` | Original callee entry `sub sp,sp,#0x2E0` |
| `788EB0` | `da2afe97` | Native selected readiness wait |
| `788EC8` | `fcf1ff97` | First native trigger-program call |
| `788F58` | `b02afe97` | Native DoneFlushing wait |

Window `788EA0–788ECC` SHA-256: `6b8a9766ec1d4002a18678ee30a2a48670ac5783096939c1e9af639e921ae154`. Window `789260–7892C8`, including second trigger call `78928C`, SHA-256: `8ea5183278c0d571ef102eb90947fde17fca8246754e6bbd76dbf1271fffb4b2`.

The source identity and bytes above were checked directly against the original ELF using the existing hash-guarded `Image` reader. This is static evidence for a fail-closed implementation boundary, not a hardware acceptance result or proof that all ordinary capture configurations are supported.
