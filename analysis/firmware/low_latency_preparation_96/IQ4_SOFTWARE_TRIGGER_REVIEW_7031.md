# Always On software-trigger entry review

This is an offline static review for the proposed 7.0.31 input restriction. No device, camera session or SDK was opened. The source input is the unchanged OEM `P1Linux_6.03.21.bin`, 11,874,544 bytes, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. Addresses below are native virtual addresses in that input, not addresses inferred from another camera.

## Scope and minimum boundary

The requested boundary is to consume the back/XT user's software shutter input while Always On is selected, preserve the extension's native preparation request, and preserve external mechanical sync. This is not a restriction on every software producer of `RemoteCapture`. In particular, the native IQP remote-capture command remains independent and should not be reported as blocked by the UI change.

The useful interception points are the existing BoolButton setter call sites, with positive shutter-button/property identity, and the existing XT capture-button forwarder. The common native BoolDTO setter or the `RemoteCapture` consumer must not be globally blocked: the standby runtime deliberately uses that same property to request native preparation, and native Done/timer cleanup clears it.

## Back UI BoolButton

The native BoolButton press method `0x54ab98` calls its base implementation at `0x54abb4`, loads its bound property from button `+0x90`, obtains that property's virtual setter at `VT+0x48`, obtains the button's current value through button `VT+0xe8`, and calls the setter at `0x54ac10`. The matching release method `0x54ac24` does the equivalent through the setter call at `0x54ac98` after its base release call. These are generic BoolButton sites, so the wrapper must positively identify a shutter bound to the correct `LiveViewData+0xe0` property; unrelated buttons must retain their original setter.

A consumed press must retain ownership of its matching release across mode changes or page changes. Otherwise a release after switching Original could write false into a request that was not started by that finger press. Entry-time mode alone is not a complete paired-edge contract.

This review did not complete an independent proof of every back hardware-key-to-widget dispatch route. The BoolButton virtual slots and the enclosing view/control construction evidence belong to the UI implementation review. It is not sufficient to infer complete hardware-key coverage merely from the presence of these two generic setter hooks.

## Native enabled state

`0x56e41c` recomputes the capture control's local enabled BoolDTO at control `+0x198`. In the normal branch it combines the native properties at control `+0x278`, `+0x298`, and `+0x290`, then calls `0x4149b0(control+0x198, value)` at `0x56e554`. A separate control `+0x2a0` branch can enable the control at `0x56e470..0x56e478` and change its presentation.

Consequently, a one-time direct change to an enabled byte is not a persistent visual policy: native updates can recompute it. If gray/disabled rendering is implemented, it should be an additional UI-local restriction after native recomputation and refreshed when the mode changes. Do not force global native readiness or `CaptureButtonUsedByTool` false/true to obtain a gray button; those properties also participate in capture admission and tool ownership. Consuming positively identified input is the functional boundary even when the stock button presentation is retained.

## XT user capture button is not mechanical sync

`*(I+0x650)` is `XtBodyEventGroup`, vtable `0xbc4218`, RTTI name at `0xbc4238`. Its constructor `0x5d1480` binds:

| Member | Evidence | Native name |
| --- | --- | --- |
| `+0x710` BoolDTO | `0x5d15b0..0x5d15c8`, string `0xbc40f0` | `XtCaptureButtonHalfPress` |
| `+0x7e8` BoolDTO | `0x5d15d0` onward, string `0xbc4110` | `XtCaptureButton` |

Interface observer `I+0x8c0` subscribes to the latter DTO's event at `+0x7f0` (`0x8f6548..0x8f656c`). Its handler `0x8f8cb8..0x8f8d34` requires `CaptureButtonUsedByTool=false` through `*(I+0x388)` and reads `XtCaptureButton=true` before forwarding `RemoteCapture=true` at `0x8f8d30`.

That forwarder is a software start request from a named user capture-button property. Suppressing this particular request does not suppress the sensor's external-sync completion event. The ordinary external wait remains the separate snapshot around `0x788f58` for the native DoneFlushing event at `CM+0x12c8`; the associated hardware arm remains `0x7856b8`. This review does not establish the physical wiring of every external accessory.

## Confirmed IQP producer retained outside this change

An IQP command can set exactly the same `RemoteCapture` property without either BoolButton site or the XT forwarder:

1. Main `0x424ca4..0x424ca8` obtains `LiveViewData+0xe0`, and `0x424d50` passes it in caller stack `+8` to `0x85cb64` at `0x424d78`.
2. Constructor `0x85ccc4..0x85ccc8` stores that argument at API object `+0xf0`.
3. `0x85d46c` loads that field, `0x85d4a8` passes it as `x7`, and `0x85d4cc` constructs `IqpSettingsAndControlHandler` at `0x880d88`.
4. `0x880e14..0x880e18` stores it at handler `+0x1c0`.
5. Command branch `0x881c40..0x881c60` selects request field `+0x10 == 1`. If the native readiness DTO at handler `+0x1c8` returns true (`0x881c64..0x881c90`), `0x881c94..0x881cb8` calls the `RemoteCapture` property's virtual setter with `w1=1`.

The handler name at `0xda1310`, source-path diagnostic at `0xdac3b8`, and `Not ready for capture` diagnostic at `0xdac640` identify this native protocol path. This is positive evidence of an additional producer, not proof of its behavior during every standby state. It can pass a native readiness check during an idle/re-arm window; the current UI interception does not add ownership arbitration to that protocol command.

The 7.0.31 UI scope should therefore preserve IQP request/response semantics and document remote software capture mixed with Always On as untested. It must not silently fabricate success for a suppressed protocol command. Ordinary tethered image transfer is separate from issuing a remote capture command.

## Verification boundary

These findings identify original call sites and data flow. They are not device acceptance of gray rendering, back hardware keys, physical sync, repeated capture, or mixed Capture One remote-trigger use. The implementation's identity tests, paired-edge tests, native-byte checks and final linked hooks must be recorded separately.
