# Delay Capture editor

Current candidate: **7.1.13**, P1Linux7.01.13 / System9.01.13,2026-10-15. The original numeric editor was introduced in7.0.29. This revision retains the7.1.12 direct capture-screen shortcut fix and owner-scoped native countdown cancellation;7.1.13 changes only the separate Always On foreground drawing behavior. Camera UI, button behavior, cancellation timing and the next capture remain untested on this revision. [Release procedure](../../../docs/RELEASE_7.1.13.md). Replace the factory Delay Capture list (`Off`, 1, 2, 3, 4, 8 seconds) with a native numeric editor on the same page: centered value, left/right arrows, and an explicit Apply button. The range is **0–30 seconds in one-second steps**, with zero displayed as Off. English and Chinese use the camera's existing language mechanism.

The original Delay Capture leaves—LV properties and Camera/TechCam settings—use the same editor behavior and native setting, with separate UI objects for their original parents. The capture-screen shortcut directly shows an embedded enum dialog instead of activating its leaf;7.1.12 redirects both exact Show branches to the same numeric editor after validating their dialog/navigator/manager/root-leaf identity. The intentionally childless enum page is no longer opened. They are not the independent XShutter delay control, whose original 1–60-second range is unchanged.

## UI and settings contract

Opening either page binds and reads the original setting into a draft. Short presses change the draft by one second; holding repeats one-second changes, clamped at 0 and 30 without wraparound. The native repeat parameters are counters, not a measured millisecond guarantee. Existing native numeric/stepper controls provide physical-key and touch handling. Apply is on this same page; leaving without Apply does not write the draft, and reopening reads the current setting again. Callbacks from an inactive page must not change or apply the active draft.

`backend.cpp` binds the original named unsigned DTO `TechCamDelayedCaptureDelayMs` from the validated enum adapter's `+8` pointer, not a guessed global Settings address. The old 8-second limit is list metadata; the native unsigned setter has no matching 8-second whitelist. The extension still bounds its own editor to 30 seconds:

- `iq4_delay_bind_98(raw)` validates the object and records its identity without changing it.
- `iq4_delay_get_98(&seconds)` returns only a stable, whole-second native value in 0–30000 ms. Unknown, fractional-second or out-of-range values are not rounded or silently overwritten.
- `iq4_delay_apply_98(seconds)` accepts only 0–30, converts to milliseconds, calls the original notifying setter and verifies its RAM value. UI-thread identity and a non-reentrant guard protect the binding.

Apply success means the native setter completed and RAM readback matches. Factory notification/save consumers remain responsible for storage; this is **not a persistent-storage ACK or restart test**. A setter can change RAM before a notification throws, so failure must refresh from the backend and must not claim the former value was restored. Canceling or leaving the editor must never call Apply; canceling a running countdown is a separate operation below.

Normal countdown uses the factory timer, capture preparation, exposure, readout, RAW processing and Black Ref consumers. The owned cancellation path only stops that exact native countdown timer before exposure commits; it does not create a new shutter sequence or bypass readiness, external-sync waiting or safety checks. Always On remains a separate mode with its existing environment gate; increasing Delay Capture must not silently relax that gate.

## Cancel a running countdown

For an owned native TechCam **2–30-second countdown**, a second short press of the same recognized shutter requests cancellation. The input callback publishes only a generation-bound atomic request; it neither changes native settings nor clears capture state on the input thread. Paired press/release consumption prevents the cancel press from also launching a new still or video request.

The recorded `XfCameraInterface` owns the timer event and atomically chooses cancellation or native expiry commitment. When cancellation wins, it calls the original `Timer.Stop`, restores `TimeToCapture` to the configured delay, and clears the same `RemoteCapture` input. It skips that dequeued expiry branch, so it does not set `DbDoCapture` or re-arm the timer. The configured delay itself is unchanged.

A canceled-generation record remains until a genuine new initial Start. Late queued timer events are consumed, including when Stop or display notification throws, so they cannot revive the canceled photograph. A new countdown admits a new generation; an old notification cannot advance it while its actual timer is still waiting. Unknown or unrelated timer identities keep native behavior.

Cancellation cannot undo an exposure once native expiry has committed. Off/1-second settings and the independent XShutter timer are outside this long TechCam countdown scope. Sensor Ready/Active/Done, RAW, Black Ref and in-progress exposures are never rewritten. Cancellation takes effect on the owning timer event; host fixtures do not establish its physical response latency or every silver-back-key route.

## Offline evidence for7.1.12

- [Shortcut investigation](../../../analysis/firmware/delay_shortcut_105/README.md) executes the two original short/long Show paths and reproduces their zero leaf-activation calls; production UI tests cover the redirected editor, draft/Apply, reopening and unrelated-dialog fallback.
- [Timer instruction evidence](../../../analysis/firmware/delay_cancel_105/NATIVE_CHECK.json) records normal native decrement/expiry and Stop queue removal with OS doubles. `cancel.cpp`, `cancel_wrappers.S`, `test_cancel.cpp` and `test_cancel_wrappers.py` cover exact owner, second-press cancellation, expiry race, stale notification, exception and restart behavior.
- These are source, static and host evidence. They do not prove actual camera countdown timing, display, next-photo behavior or persistent settings.

## Native evidence and integration

The frozen original input and instruction windows are recorded in [backend_native.json](../../../analysis/firmware/delay_capture_98/backend_native.json). The backend uses getter `0x414b28`, notifying setter `0x4175a8` and the original DTO name/vtable checks. UI derives from the original leaves at `0x4eeb50` / `0x4f3bec`, retains title `0x382`, and follows numeric control `0x545600` / touch stepper `0x4d277c`. These addresses belong only to the exact checked IQ4 binary, not another firmware or camera.

7.0.29 completed two matching 182-object source builds, 118 hooks and 1222 original windows; 43 formal host groups and 61 build-tool tests passed. No device result is asserted. Production identity and actual outcomes are in the release records. Host fixtures must cover editing without Apply, both entries, inactive callbacks, 0/30 bounds, invalid settings, setter failures and RAM readback. Device testing must separately verify layout, keys/touch, actual delay, normal capture/Black Ref and restart persistence.

## Downgrade

Before returning to firmware with the original preset-only list, use the new editor to Apply **Off, 1, 2, 3, 4 or 8 seconds**. These correspond to the old values 0/1000/2000/3000/4000/8000 ms; a value such as 5 or 30 seconds is outside that list even though the new editor can represent it. No automatic migration or rounding is performed on exit or downgrade.

See the [user guide](../../../docs/features/delay-capture.md) and [7.0.29 release notes](../../../docs/RELEASE_7.0.29.md).
