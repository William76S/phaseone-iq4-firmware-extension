# IQ3 Zero Latency standby lifecycle — offline static evidence

This investigation addresses **prepared standby for repeated external mechanical-shutter sync**, not extending a capture timeout. IQ3 contains an explicit `Zero` latency mode whose normal Ready entry prepares the sensor and whose post-readout standby entry re-arms capture. The mode is a persistent setting consulted by the state machine. It is not implemented solely by increasing a wait timeout.

**Validation level:** static analysis of the original binary. No camera connection, SDK, session, device control, firmware patch, deployment or hardware test was performed. This evidence describes IQ3; it does not establish that IQ4 has the same addresses, ABI, registers or electrical behavior.

## Input and reproduction

- Original input: `analysis/firmware/vendor_downloads/iq3_latency_96/IQB5_MainCode.bin`, 4,729,164 bytes, IQ3 MainCode 9.10.45 as identified in the companion native audit.
- SHA-256: `a9cf3f87858e5a3754c4da39d4e2c623114d4163981ae054124ae09336d3a327`.
- Decoding: ARM32, little-endian, mapped base `0x90000000`; all addresses below are virtual addresses. File offsets are VA minus base.
- [check_iq3_lifecycle.py](check_iq3_lifecycle.py) reads the original directly with Capstone, refuses a different complete-image identity, and checks the instruction pins, native RTTI/vtables, enum table and register descriptors. It does not use the cached research disassembly or execute firmware. [IQ3_LIFECYCLE_CHECK.json](IQ3_LIFECYCLE_CHECK.json) records 41 instruction pins, seven state tables and 26 window hashes.

```sh
build/native-audit-env/bin/python analysis/firmware/low_latency_preparation_96/check_iq3_lifecycle.py \
  --output analysis/firmware/low_latency_preparation_96/IQ3_LIFECYCLE_CHECK.json
```

The positive check passed. An in-memory one-byte-corrupted input was also checked and rejected at the full-image identity guard; the original was not modified.

## Native enum identity: 1 is Zero

This mapping does not depend on guessing a helper's name:

1. `0x90094AC0–0x90094ADC` constructs the `ShutterLatency` property using the literal at `0x903A9324` and stores it at settings `+0x8C`. Its getter `0x901AA0C0` returns the word at property `+0x30` under the existing synchronization calls.
2. `0x90095F10–0x90095F1C` loads that same settings `+0x8C` and calls the UI factory `0x903256E0`.
3. The factory passes table `0x90480F54`, count two, into `0x9031EAD8`. That object's native RTTI is `EnumUiDataObject<ShutterLatencySetting>` at `0x9044D97C`.

| Record | Language ID | Native label | Stored enum | Flags |
| --- | --- | --- | --- | --- |
| `0x90480F54` | `0x28` | `Normal` at `0x9044B4EC` | `0` | `0x101` |
| `0x90480F64` | `0x29` | `Zero` at `0x9044B4F4` | `1` | `0x101` |

Each record is four little-endian words: language ID, label pointer, enum, flags. The English language table independently maps IDs `0x28`/`0x29` to `Normal`/`Zero` at `0x903F1FC4`/`0x903F1FCC` (label-pointer words are `0x903F1FC8`/`0x903F1FD0`).

## Objects and the two cooperating state machines

Notation: `C` is CaptureManager; `H = C+0xA1C` points to CaptureHardwareSetup; `E = C+0xA20` points to ExposureManager. These are object members containing pointers, not absolute hardware addresses. `C+0x280` is the active ShutterLatency enum.

CaptureManager constructs and links its native state objects at `0x901D2DA0–0x901D2FF8`:

| Object slot | Native state | Update / entry / exit |
| --- | --- | --- |
| `C+0xBB0` | CaptureStatePowerSave | `0x901D0E78` / `0x901D0D88` / `0x901D06C0` |
| `C+0xBB4` | CaptureStateReady | `0x901D14C8` / `0x901D1090` / `0x901D1068` |
| `C+0xBB8` | CaptureStatePrepare | `0x901D1D10` / `0x901D1C58` / `0x901D06C8` |
| `C+0xBBC` | CaptureStateExposure | `0x901D2120` / `0x901D1F80` / `0x901D1E10` |
| `C+0xBC4` | CaptureStateLiveView | `0x901D2748` / `0x901D2690` / `0x901D2620` |

The transition engine at `0x901D0C40` invokes the old state's exit, invokes the next state's entry, and follows any immediately returned next-state pointer. The linkage at `0x901D2F84–0x901D2FD4` establishes Ready `+0x34 → Prepare`, Prepare `+0x20 → Exposure`, and Exposure `+0x24 → Ready`.

`E` has its own StandBy → Prepare → Exposing → ReadOut → StandBy graph, explicitly linked at `0x901E6840–0x901E6898`. The outer CaptureManager state describes the overall capture and the inner ExposureManager handles exposure/readout events.

## Preparation, trigger, completion and re-arm

1. **Enter Ready:** `0x901D10FC–0x901D1148` reads ShutterLatency if eligibility helper `0x901E43C0` permits it, otherwise selects Normal. `0x901D1370–0x901D1388` calls `0x901D86E0(H)` when the active enum is `1`. The Ready exit at `0x901D1068` only clears the ready-status property and calls `0x901D71A0`, which is a return-only function. It does not unconditionally disarm zero latency when moving into a capture.
2. **Prepare sensor and arm:** `0x901D86E0–0x901D88C4` contains the production-mode-specific sensor power/ready sequences. One branch sets `OnCCD = 1`; the other waits for `CMOS_READY != 0`. Both converge on the multi-register call at `0x901D889C` with `OneShotTrigger = 1` and `CaptureEnable = 1`. This is a hardware preparation program, not just a timer assignment.
3. **Hardware-origin start:** `0x901CAB60` reads register index `0` through a hardware object's virtual read at slot `+0x18`; mask `0x1` (`0x901CAB8C`) or mask `0x4` (`0x901CABAC`) dispatches to `0x901D3068` at `0x901CAB98`/`0x901CABDC`. That function compares the current CaptureManager state against `C+0xBB4` and starts only while Ready. It resets per-capture bookkeeping and invokes `0x901E6908(E)`.
4. **Signal inner state machine:** `0x901E6908–0x901E6A44` signals `E+0xE0`, which constructor argument wiring identifies as `C+0xAB0`, the native `CaptureStartSignal`. StandBy's update `0x901E60B0` recognizes that event and returns Prepare. Prepare entry `0x901E6148` calls `0x901D8948(H)` only when `C+0x280 == 1`; the helper is independently tied to the native `PrepareExposureInZeroLatency` diagnostic at `0x903E99BC`. Normal mode has a separate critical preparation signal at `0x901E6A24`; this signal is skipped for Zero.
5. **Publish exposure start:** Exposing entry `0x901E6258` calls the normal/black exposure start helper and sets `C+0xB04` (`ExposureStarted`) true through `0x90001A50` at `0x901E62C8`. Ready's update recognizes its data event `C+0xB08` at `0x901D1B28`; it returns CaptureStatePrepare at `0x901D1BA0`. Prepare entry sees the true property and returns CaptureStateExposure immediately (`0x901D1CE8–0x901D1CFC`). Event construction/names are at `0x901D29BC–0x901D2A14`, including `CaptureStartSignal`, `ExpManagerDone`, and `ExposureStarted`.
6. **Complete readout:** ExposureStateReadOut update `0x901E6490` handles its readout-done event, calls `0x901DD248(H)`, and returns StandBy at `0x901E64B8`. There is also a separate readout timeout/error path; that is not the standby lifetime.
7. **Re-arm for another capture:** StandBy entry `0x901E6118` calls `0x901DB9F8(H)`. At `0x901DBA20–0x901DBA7C`, **Zero explicitly re-arms `CaptureEnable = 1` and `OneShotTrigger = 1`**. In contrast, the Normal branch at `0x901DBA80–0x901DBAD0` releases the existing power/clock ownership and writes `OnCCD = 0`. StandBy entry then signals `ExpManagerDone` (`C+0xAD8`).
8. **Return overall capture to Ready:** CaptureStateExposure update recognizes `ExpManagerDone` via its `+0x38` event field at `0x901D22A4`. For the ordinary completed path it returns its `+0x24` Ready link at `0x901D23C8`; camera-specific legacy completion can wait for its second event and return Ready at `0x901D2428`. Black/multistage capture can route back through Prepare, and the focal-plane-shutter mode has its own states. On return to Ready, step 1 re-evaluates mode/eligibility and performs preparation again.

The examined Ready update and ExposureStateStandBy update do not contain an idle elapsed-time comparison that expires Zero after a fixed standby interval. This, together with the explicit post-readout re-arm branch, supports **repeatable prepared standby while the native gates permit it**. It is not evidence of an unconditional forever-powered mode through every global system condition.

## Native register descriptors

The table entries themselves bind the identifiers to names; register numbers are IQ3-specific.

| Descriptor | ID | Register index | Mask | Name |
| --- | --- | --- | --- | --- |
| `0x904765B0` | `0x1A0` | `0x07` | `0x01` | CMOS_READY |
| `0x90476658` | `0x1A7` | `0x08` | `0x40` | OnCCD |
| `0x90476688` | `0x1AC` | `0x5C` | `0x04` | CaptureEnable |
| `0x904766B8` | `0x1AE` | `0x5C` | `0x10` | OneShotTrigger |

**Unresolved:** the hardware status word read at `0x901CAB80` uses another object/read interface. The exact descriptor names and external connector/polarity mapping of its masks `0x1`/`0x4` are not established here. Do not label them “PC sync”, “flash sync” or “wake” without additional evidence.

## Cancellation, suspension and mode changes

| Native condition | Observed action / evidence |
| --- | --- |
| Live View request property event becomes true | Ready update `0x901D14DC–0x901D1560` changes active latency from Zero to Normal, calls full unprepare `0x901D88C8` at `0x901D1534`, clears capture-format fields and returns CaptureStateLiveView. The property's UI name remains unresolved; its destination state is explicit. |
| Power/readiness predicates cease permitting Ready while the inner exposure manager is idle | Ready update `0x901D15E8–0x901D1684` calls `0x901D88C8` for Zero and returns CaptureStatePowerSave. Entry also checks those predicates before initial arming at `0x901D11D0–0x901D1228`. Some underlying property names/enums remain unresolved. |
| ShutterLatency or related mode/capability setting changes | `0x901D1760–0x901D17F0` recalculates active latency. Zero prepares, Normal unprepares; one setting update defers the preparation until configuration has been recomputed, explicitly logged as `Delayed setup prepare zero latency` (`0x903E9468`, callsite `0x901D1A80`). |
| Timing/trigger override requested with third argument true | `0x901DC1B8` checks `C+0x280 == 1`, unprepares at `0x901DC218`, then sets active latency to zero at `0x901DC224`, before programming register index `0x3E`. The precise public name of this argument is unresolved. |
| Exposure abort accepted | `0x901DE928` has a readout-in-progress rejection gate (`H+0xD4`). Its accepted cleanup branch unprepares Zero at `0x901DEBC0`, waits, and signals native `ExposureAbortSignal` (`C+0xA88`) at `0x901DEBDC`. |
| Zero no longer eligible | `0x901E43C0` combines current mode/capability predicates and a boolean at `[H+0x5C]+0x188`; Ready uses its result to select the configured latency or force Normal. Full semantic naming of every predicate is not established here. |

Full unprepare `0x901D88C8` writes control register `0x5C = 0`, `OnCCD = 0`, releases the existing clock/power ownership, and invokes the original terminal cleanup helper. Black/reference preparation and native completion branches remain in the observed flow; this report does not propose bypassing them.

## What this does and does not establish for IQ4

The useful IQ3 design evidence is an explicit mode, eligibility gates, preparation before the physical trigger, separate capture/readout state machines, post-readout re-arm, and explicit unprepare paths. This is the lifecycle to seek in IQ4, rather than assuming a longer flushing timeout produces continuous readiness.

It does **not** prove IQ4 can safely inherit IQ3 instructions/register values, an IQ4 implementation exists, exposure latency is literally zero microseconds, standby lasts arbitrarily long under thermal/battery/system shutdown policy, or that a particular external mechanical shutter/cable has been electrically verified. Exact hardware status-bit identities, global shutdown/thermal gate reachability, and IQ4's equivalent ownership/trigger-completion contracts remain work to establish before implementation or device acceptance.
