# Last eyedropper temperature and tint

The factory eyedropper produces three white-balance components. Those components
are not an unambiguous Kelvin/tint measurement: the camera's sensor-specific
inverse model provides an approximate interpretation. The new read-only page
shows that interpretation without applying a new white balance.

## Native observation points

- LV: `0x51ce58` calls the dedicated result property's getter, `0x52147c`, after
  matching the picker completion event. Its argument is RawWb + `0x4a8`; the
  three-float result returns in AArch64 `s0/s1/s2`. The wrapper calls the getter
  once, observes the result, and returns those same bits. This precedes the
  auto-save branch, so disabling preset auto-save does not disable observation.
- Playback: `0x50266c` calls shared-handle accessor `0x48dbd4`. The caller retains
  the handle until `0x502868`. A successful result has flag `+0x90` and RGB at
  `+0x94`. The wrapper copies while the handle is alive and returns the original
  borrowed pointer. It retains neither a pointer nor a reference.
- These are narrow call-site replacements. General WB getters, RAW processing,
  preset application, exposure and Black Ref callbacks are not intercepted.

`inspect_native.py` binds both calls to the immutable stock SHA-256 and current
production manifest. The existing backend checker owns five additional runtime
windows, excluding the replaced calls. The original getter and surrounding
branch instructions remain checked. No camera, SDK or network is used.

## State, conversion and UI

The UI owner keeps only the last result, source and status in RAM. An absent
result displays **No sample yet / 尚未取样**. It does not read a preset and infer
that the preset came from an eyedropper. Normal mode changes and Manual Apply
leave the stored observation alone. Restart clears it; use the eyedropper again.

Conversion uses the same validated sensor table and calibration factors as
Manual WB, copied into a local context. The new readout preserves native integer
Kelvin and rounds tint to one decimal. It is independent of the manual editor's
100 K grid and −30…30 range. Results outside the native table, non-finite values,
unsupported/monochrome sensors and invalid components are unavailable; they are
never clamped to a plausible-looking number. Tint follows the factory internal
scale, not a claimed Capture One or Nikon equivalent. Conversion runs once per
observed completion, not on every LV frame or menu repaint.

Both factory WB menu trees gain their own **Pick: Get current values /
选择时：当前值获取** submenu, sharing the result. It contains temperature, tint,
last source and approximate/unavailable status. All rows are read-only. There is
no Apply action, preset write, private-file write, extra worker or retained image
buffer. The existing Manual editor, two eyedropper preset destinations and native
auto-save behavior remain separate.

## Validation limits

Host tests cover exact returned RGB/pointer, auto-save-independent observation,
unchanged RAW settings, no extra setters/backup/notifications, mode/Manual changes,
failed conversion, wrong thread, reset, precise readout versus editor rounding,
two independent menu trees and inert read-only rows. Language tests cover English,
Chinese and UTF-8 truncation. Host fixtures do not execute the original image
algorithm or prove physical-camera UI events. Test both LV and playback pickers
on the delivered firmware, with auto-save Off and C1/C2, then change WB mode and
confirm this page still shows the last pick. Cold boot should show no sample.
