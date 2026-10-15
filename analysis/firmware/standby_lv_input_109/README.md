# Preserve the Always On choice while using Live View

The preparation runtime deliberately pauses Always On during Live View: internal mode 2 retains the user selection but reports effective preparation inactive. The old shutter guard used only that effective state, so an ordinary LV shutter press reached the factory RemoteCapture setter and canceled the preserved selection.

The existing touch and XT forwarding adapters now block ordinary still-photo input whenever Always On remains selected. During its LV pause, the existing video controller can still consume the key for armed recording, stop, or finite failure; an unarmed key does not fall back to still capture. Explicit Original restores the normal still-photo route. Press/release ownership, earlier native releases, lost releases on page transitions, unrelated controls, and delay cancellation retain their existing handling. Once a selected-mode press is recognized, an optional video-dispatch exception keeps that press and its matching release consumed; it cannot escape into the native still-photo setter.

No capture state, RAW/Black Ref state, acquisition timeout, settings DTO, or standby-generation field is written by this change. Mechanical sync and IQP host commands are outside these human-input hooks. The UI icon remains visually pressable; this change blocks its ordinary still-photo action. The complete silver-back-key hardware dispatch remains unverified.

## Evidence

`HOST_AND_NATIVE_CHECKS.json` binds the changed sources and unchanged original input. All 69 existing native pin windows match the original. The existing hook sites are unchanged:

- `0x54ac10` / `0x54ac98`: BoolButton down/up call the bound setter with the pressed value; the button target is `+0x90`.
- `0x519170`: LV creates the shared capture control with LV `+0x308` as the bound RemoteCapture.
- `0x8f8d30`: the native XT event handler forwards XtCaptureButton to the shared group `+0xe0` RemoteCapture. This is separate from mechanical sync.

Host commands:

```sh
clang++ -std=c++17 -O2 tools/firmware/f4_shutter_control_64/test_shutter.cpp -o /tmp/iq4-shutter-109-test
/tmp/iq4-shutter-109-test
clang -std=c11 -O2 tools/firmware/f4_video_clean_77/test_control.c -o /tmp/iq4-video-controller-109-test
/tmp/iq4-video-controller-109-test
```

The shutter suite passes 61 focused cases. It models native getters and the recorder request boundary. The separate existing controller suite confirms deferred recording start/stop, stop despite lost photo readiness, and Hold consuming keys without native still fallback. These are host tests, not end-to-end hardware acceptance. Device checks must confirm a paused Always On LV shutter press leaves the mode selected, exit from LV restores automatic preparation, explicit Original permits photos, and recording stop remains usable.
