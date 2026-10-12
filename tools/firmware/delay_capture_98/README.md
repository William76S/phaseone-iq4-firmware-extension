# Delay Capture editor

Target: **7.0.29 test firmware**. Replace the factory Delay Capture list (`Off`, 1, 2, 3, 4, 8 seconds) with a native numeric editor on the same page: centered value, left/right arrows, and an explicit Apply button. The range is **0–30 seconds in one-second steps**, with zero displayed as Off. English and Chinese use the camera's existing language mechanism.

The two original Delay Capture leaves—LV properties and Camera/TechCam settings—use the same editor behavior and native setting, with separate UI objects for their original parents. They are not the independent XShutter delay control, whose original 1–60-second range is unchanged.

## UI and settings contract

Opening either page binds and reads the original setting into a draft. Short presses change the draft by one second; holding repeats one-second changes, clamped at 0 and 30 without wraparound. The native repeat parameters are counters, not a measured millisecond guarantee. Existing native numeric/stepper controls provide physical-key and touch handling. Apply is on this same page; leaving without Apply does not write the draft, and reopening reads the current setting again. Callbacks from an inactive page must not change or apply the active draft.

`backend.cpp` binds the original named unsigned DTO `TechCamDelayedCaptureDelayMs` from the validated enum adapter's `+8` pointer, not a guessed global Settings address. The old 8-second limit is list metadata; the native unsigned setter has no matching 8-second whitelist. The extension still bounds its own editor to 30 seconds:

- `iq4_delay_bind_98(raw)` validates the object and records its identity without changing it.
- `iq4_delay_get_98(&seconds)` returns only a stable, whole-second native value in 0–30000 ms. Unknown, fractional-second or out-of-range values are not rounded or silently overwritten.
- `iq4_delay_apply_98(seconds)` accepts only 0–30, converts to milliseconds, calls the original notifying setter and verifies its RAM value. UI-thread identity and a non-reentrant guard protect the binding.

Apply success means the native setter completed and RAM readback matches. Factory notification/save consumers remain responsible for storage; this is **not a persistent-storage ACK or restart test**. A setter can change RAM before a notification throws, so failure must refresh from the backend and must not claim the former value was restored. Cancellation must never call Apply.

The factory timer, capture preparation, exposure, readout, RAW processing and Black Ref consumers are retained. This change does not create a new shutter sequence or bypass native readiness, external-sync waiting or safety checks. Always On remains a separate mode with its existing environment gate; increasing Delay Capture must not silently relax that gate.

## Native evidence and integration

The frozen original input and instruction windows are recorded in [backend_native.json](../../../analysis/firmware/delay_capture_98/backend_native.json). The backend uses getter `0x414b28`, notifying setter `0x4175a8` and the original DTO name/vtable checks. UI derives from the original leaves at `0x4eeb50` / `0x4f3bec`, retains title `0x382`, and follows numeric control `0x545600` / touch stepper `0x4d277c`. These addresses belong only to the exact checked IQ4 binary, not another firmware or camera.

7.0.29 completed two matching 182-object source builds, 118 hooks and 1222 original windows; 43 formal host groups and 61 build-tool tests passed. No device result is asserted. Production identity and actual outcomes are in the release records. Host fixtures must cover editing without Apply, both entries, inactive callbacks, 0/30 bounds, invalid settings, setter failures and RAM readback. Device testing must separately verify layout, keys/touch, actual delay, normal capture/Black Ref and restart persistence.

## Downgrade

Before returning to firmware with the original preset-only list, use the new editor to Apply **Off, 1, 2, 3, 4 or 8 seconds**. These correspond to the old values 0/1000/2000/3000/4000/8000 ms; a value such as 5 or 30 seconds is outside that list even though the new editor can represent it. No automatic migration or rounding is performed on exit or downgrade.

See the [user guide](../../../docs/features/delay-capture.md) and [7.0.29 release notes](../../../docs/RELEASE_7.0.29.md).
