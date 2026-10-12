# IQ4 live view and external synchronization

Date: 2026-10-13. Evidence level: read-only analysis of the original application. No camera was connected, no register was written, and no firmware was changed for this review.

## Conclusion

The original IQ4 application contains a concrete external-input-to-software-capture route. `MultiConnS2` or `MultiConnXTrig` can set `ExternalTriggerDataEvent`; a separate multiplexer normally forwards that property to `LiveViewData.RemoteCapture`. Neither of the two inspected handlers explicitly tests the live-view-active property before forwarding. This is stronger evidence than a string name alone that an external software request route exists.

It is **not** proof that the sensor is ready to expose synchronously with a mechanical shutter while it is still producing live-view frames. The ordinary capture entry positively checks for active LV, pauses/stops it, reconfigures the sensor, builds its capture plan, and only subsequently arms the ordinary external one-shot capture. In that route, using a shutter's exposure-sync edge merely to start preparation can be too late for that exposure; the actual time and electrical relationship have not been measured.

The mapping of `MultiConnS1/S2/XTrig` to the user's specific Multiport-to-PC synchronization cable is not established here. Nor has this review established that their hardware event producer remains enabled in LV. A surviving software handler is not by itself a live electrical listener. These are remaining questions, not proof that the hardware can never support the desired mode.

Keeping the last LV frame visible after stopping the stream does **not** meet a requirement for continuous live view while waiting for mechanical synchronization.

## Exact input and reproduction

All addresses below refer to the unchanged AArch64 User application:

- Input: `analysis/firmware/extracted/P1Linux_6.03.21.bin`
- Bytes: `11874544`
- SHA-256: `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`
- Disassembler: `analysis/firmware/manual_white_balance/backend/disasm_local.py`, run with the local Capstone environment at `build/native-audit-env/bin/python`.

Representative reproduction:

```sh
build/native-audit-env/bin/python analysis/firmware/manual_white_balance/backend/disasm_local.py \
  0x41c224:276 0x6a4090:1116 0x7912f0:1072 \
  0x79cc70:296 0x79d3a8:872 0x787e38:1032 0x788248:244
```

This is an original-application review, not a test of the 7.0.31 extension's final image. The separate 7.0.31 linked-byte checks remain separate evidence.

Core input-routing windows, hashed from the unchanged ELF using its PT_LOAD mapping:

| VA:length | SHA-256 |
| --- | --- |
| `0x6712ac:0xc4` | `f2d7f8bd084c8e78f18135e66652fc1134f38e1d521f9bb79791919154b8ac63` |
| `0x41c224:0x114` | `c3e8907bfa043daa3d075f9d1fecd69ecfd8b3c9d9c424fc709ba4f8eb099a32` |
| `0x6a4090:0x45c` | `3811cd37ed02488479d9f1863d5d2dc5fc3e21f6a081706ae5c83ed8fb000fb3` |
| `0x7912f0:0x430` | `e3fed4a34c495ebcdb535588d633f110a13772a34d49a1885dc0c85af2c4c5e4` |

The ELF hash/window verifier in [the capture-transition review](IQ4_LV_CAPTURE_TRANSITION_REVIEW.md) applies to these rows as well: point `doc` at this report and change the expected row count from 15 to 4. These hashes identify evidence bytes, not executed hardware behavior.

## 1. External software capture path

### Native input properties

Constructor `0x6712ac` creates a native group with these named properties:

| Group offset | Name | Construction |
| --- | --- | --- |
| `+0x8` | `MultiConnS1` | `0x6712cc..0x6712e8` |
| `+0xe0` | `MultiConnS2` | `0x6712ec..0x671308` |
| `+0x1b8` | `MultiConnXTrig` | `0x67130c..0x671328` |
| `+0x368` | `RepeatCapture` | `0x67134c..0x671360` |

Startup keeps this group at main initialization frame `sp+0x1bb0` (`0x41a4b0..0x41a4c4`). It creates the separate Boolean `ExternalTriggerDataEvent` at `0x41c224..0x41c248` and passes the actual group properties to the handler at `0x41c258..0x41c29c`.

### `MultiConnEventHandler`

Constructor `0x7912f0`, event handler `0x7914b0`:

| Handler field | Actual startup binding |
| --- | --- |
| `+0x28` | `MultiConnS1` |
| `+0x30` | `MultiConnS2` |
| `+0x38` | `MultiConnXTrig` |
| `+0x40` | `ExternalTriggerDataEvent` |
| `+0x50` | `RepeatCapture` |

The constructor subscribes to all four input events (`0x7913bc..0x791488`). The S1 branch (`0x7914c4..0x791598`) takes a separate native device-control route: true calls `0x8ca598`, false calls `0x8ca708`, using the native `MultiConnector` registration. This review does not rename those calls to a guaranteed sensor wake or preparation operation.

The other branch (`0x79159c..0x79170c`) reads S2 and XTrig. If either is true, and the shared external-trigger Boolean is false, it sets that Boolean true. A `RepeatCapture` event causes the conditions to be reconsidered; it does not bypass the requirement that S2 or XTrig be true. There is no explicit `IsLiveViewActive`/`LiveViewActive` condition inside this handler.

This proves the property-to-request code. It does not establish the lower-level GPIO/interrupt producer's enable state, polarity, debouncing, connector pin assignment, or its timestamp relative to shutter opening.

### `ExternalTriggerMuxEventHandler`

Constructor `0x6a4090`, event handler `0x6a4260`; actual startup wiring is at `0x41c2f0..0x41c334`.

| Handler field | Actual binding |
| --- | --- |
| `+0x18` | `FirmwareUpdateActive` (`Db` group `+0x6d0`) |
| `+0x20` | `ExternalTriggerDataEvent` |
| `+0x28` | `CaptureButtonUsedByTool` |
| `+0x30` | Camera-type DTO (`Settings+0x748`) |
| `+0x38` | `CaptureButtonToTool` |
| `+0x40` | `LiveViewData.RemoteCapture` (`LV+0xe0`) |
| `+0x48` | Internal destination-selection Boolean, initialized true |

`FirmwareUpdateActive` is confirmed by the native Db property constructor `0x5dddc4..0x5ddde0` and the startup `Db` binding at `sp+0x1ca0`. `LiveViewData` is the object constructed by `0x605288` and stored at `sp+0x1b78` (`0x41a558..0x41a56c`). The two standalone tool Boolean names are at `0x9f4950` and `0x9f4968`.

The complete inspected selection behavior is:

1. If `FirmwareUpdateActive` is true, ignore the event (`0x6a4274..0x6a42bc`).
2. On an `ExternalTriggerDataEvent` event, copy its Boolean value to either RemoteCapture or CaptureButtonToTool according to the internal destination flag (`0x6a42c0..0x6a43b4`). It forwards the value, not only a synthesized true edge.
3. On another subscribed event, choose **CaptureButtonToTool only when** `CaptureButtonUsedByTool == true && camera_type == 1`; otherwise choose RemoteCapture. Copy the chosen destination's current value back into the external Boolean (`0x6a43b8..0x6a44dc`).

Thus the multiplexer is not unconditionally a RemoteCapture forwarder. The selector is part of the contract, and `FirmwareUpdateActive` is not its only decision. For the established technical-camera type 3, the inspected selector chooses RemoteCapture. The native constructor subscribes to the external Boolean, tool-use Boolean, both destinations and camera type (`0x6a4138..0x6a4238`). No direct LV-active check appears inside this handler.

## 2. Capture from LV is a stop-and-prepare route

At ordinary capture entry `0x79cc70..0x79cd94`, CaptureManager checks its live-view-running flag `CM+0x8113` at `0x79cca8`.

When true, it:

- Publishes `CmPauseLiveView=true` (`0x79ccb0..0x79ccd4`).
- Calls the native stop routine `0x792d58(CM, 0)` at `0x79cce0`.
- Calls the shared controller's virtual method at `+0xb8` at `0x79ccf4`; the exact completion/flush meaning of this call has not been established.
- Marks `CM+0x8112=1` at `0x79ccfc` to remember that LV needs resuming.

Only afterward does it reset the native capture FSM (`0x7821e0` at `0x79cd08`), perform capture setup, build the stage plan (`0x7941f8` at `0x79cd8c`) and enter it (`0x79c3c8` at `0x79cd94`).

The original LV start path configures the same controller with different native arguments: `0x79d3dc` calls `0x80ccc0(controller, 4, 12, 1, ...)`, followed by configuration calls and native PL LV setup `0x787e38` at `0x79d5b4`. The numerical mode arguments are observed, not independently named sensor modes. The application sets `CM+0x8113` only later, at `0x79d5ec`.

The register descriptor for `LIVE_PREVIEW_SETUP_EN` is ID `0x145`, descriptor VA `0xf5f458`, name VA `0xd7f110`. Native LV start sets that register to 1 at `0x787f48..0x787f54`. Native LV stop `0x788248` sets it to 0 at `0x78826c..0x788278`, disables the associated path/interrupt registers and resets the capture FSM. Its status polling is conditional on the stop argument, not an unconditional successful hardware-stop acknowledgment. See [the exact stop sequence](IQ4_LV_CAPTURE_TRANSITION_REVIEW.md); this is not merely a UI visibility change.

The ordinary DoneCapture handling at `0x79d830` checks the resume flag and returns to the separate LV-start route after capture. A paused stream's retained image or a restored LV screen does not demonstrate overlapping acquisition.

## 3. External one-shot and DoneFlushing are separate contracts

The exact ordinary external arm function is `0x7856b8`. With its external argument true, it writes the native sequence:

```text
0x1e=0, 0x23=0, 0x22=0, 0x21=0, 0x20=0, 0x1c=0, 0x1f=1
```

ID `0x1f` is `CAPTURE_ONE_SHOT_TRIGGER` (descriptor `0xf5f598`, name `0xd7f238`). The existing [native audit](NATIVE_AUDIT.json) executes these original instructions with register writes intercepted; it proves the sequence and argument handling, not its electrical timing.

The ordinary caller constructs a snapshot of `CM+0x12c8` named `DoneFlushing` at `0x799dbc..0x799dcc` and enables its interrupt mask `0x182` at `0x799dd0..0x799ddc`. Its later wait at `0x788f58` occurs after the arm call. This snapshot is not `ExternalTriggerDataEvent` and is not the software RemoteCapture request.

The same native PL register table has distinct descriptors:

| ID | Name | Descriptor VA |
| --- | --- | --- |
| `0x16f` | `PL_INT_DONE_FLUSHING` | `0xf5da58` |
| `0x169` | `PL_INT_XTRIG` | `0xf5dad8` |
| `0x16b` | `PL_INT_XTRIG_N` | `0xf5daf8` |

Distinct register names and the separate observer prevent treating an arbitrary XTrig notification as successful DoneFlushing. This bounded review did not close the full IRQ-producer-to-`CM+0x12c8` chain or prove that it is subscribed/enabled during LV. It did not identify a proven native operation that turns the ongoing LV readout into a synchronized full-resolution mechanical exposure on the same PC edge.

## What can and cannot be proposed from this evidence

- It is reasonable to investigate the original MultiConn route as a **request to leave LV and prepare a later capture**, if the accessory has a separate wake/preparation signal. This is not yet proven to work for the user's single PC synchronization signal.
- It is not justified to claim continuous-LV mechanical synchronization by forwarding XTrig to RemoteCapture, prolonging the ordinary wait, retaining a displayed frame, or manually publishing DoneFlushing.
- The known original stop/reconfigure sequence is positive evidence against describing the existing route as simultaneous LV and prepared mechanical capture. It is not an exhaustive proof about all sensor/FPGA capabilities.
- A stronger implementation claim would require exact connector signal mapping; event availability during real LV; native sensor/PL mode and timing evidence; and measurement that a shutter sync edge is accepted in time without a preceding manual wake. Repeated new LV frames must be observed before the edge, not just a frozen last frame.

No new candidate firmware follows from this report alone.
