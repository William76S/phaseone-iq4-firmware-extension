# Native orientation contract for portrait perspective correction

This is an offline audit of the exact IQ4 User application from XFSystem
8.02.0. It does not access a camera and is not a portrait-image acceptance
record. The companion checker binds the complete stock SHA-256, verifies
23 exact instructions, and executes 12 finite AArch64 cases covering
landscape, both portrait directions, inverted landscape, and negative/zero/
positive optical tilt. An additional 12 exact/near-boundary comparisons
execute the native selection and the compiled production helper.

Run using an environment with Capstone and Unicorn:

```sh
python analysis/firmware/perspective_portrait_101/check_native_axes.py \
  --output analysis/firmware/perspective_portrait_101/NATIVE_AXES.json
```

## Pitch is already optical elevation

The actual pair-publication path uses the calibrated gravity vector. Native
`0x4a7f94..0x4a8024` computes:

- roll = `atan2(Ax, -Ay)`;
- pitch = `atan2(-Az, sqrt(Ax² + Ay²))`.

`0x4a8114..0x4a814c` publishes `(roll,pitch)` into OrientationGroup's pair
member at `+0xe8`. The pair setter stores eight bytes at member `+0xc0`,
which is group `+0x1a8`. Pitch is therefore the optical-axis elevation; its
value and sign do not change merely because the camera rotates around the
optical axis. It must **not** be replaced with the approximately ±90° roll
when a portrait image is processed.

The native nearest-direction table at `0xb83918` is `{0,90,180,270}`.
The native selection and integer mapping windows execute successfully:
roll `+90` selects rotation `90`, and roll `-90` selects rotation `270`.
The opposite sign convention is not supported by this native path.

The native comparison uses strict `<`: equal distance keeps the earliest
table index. Exactly 45° selects 0°, 135° selects 90°, −45° selects 0°, and
−135° selects 180°. The actual production `pc90_pose_rotation_101` helper
was compiled in a temporary host process and matched those four ties and
eight neighboring float32 values. Boundary fixtures directly supply the
observable float32 roll to the native double selection instructions; they
do not claim that physical sensor rounding has been measured.

Native capture `0x795ab4..0x795abc` swaps `(roll,pitch)` to `(pitch,roll)`.
The unchanged capture metadata copy makes payload `+0x1c` the photograph's
pitch and payload `+0x20` its roll. None of these capture instructions
remap pitch according to portrait direction.

## RGB has already been rotated before JPEG encoding

The original 4K consumer copies Request angle into Settings `+0xc` at
`0x7b7b38..0x7b7b3c`. The renderer constructs a width/height/angle transform
at `0x964050..0x964090`, and calls the actual RGB transform at `0x96418c`.
The JPEG worker then reads the resulting packed RGB descriptor and its
width/height before encoding (`0x8e1b40..0x8e1b78`). This is a pixel
transform, not just an EXIF orientation label.

The current private 24MP renderer explicitly maps source pixels for 90°
clockwise and 270° counterclockwise orientation, and swaps output width,
height and row stride for quarter turns. Its exact source is hashed in the
record.

Consequently, corrected JPEG coordinates should operate on this upright
RGB, using the same capture pitch sign. For 90°/270°, sensor geometry is
40.0 mm wide by 53.4 mm high, instead of landscape 53.4 by 40.0 mm. Do not
rotate this RGB a second time. LV guides require a separate conversion
back into the native display/sensor coordinate system.

## Limits of the evidence

The emulation starts with synthetic **post-calibration** gravity vectors.
Python's libm supplies `atan2` and `sqrt`, and an explicit memcpy boundary
copies the native metadata. The sensor calibration, actual RGB renderer,
threading, card publishing, cancellation, and camera shutdown are not
executed here. Physical pitch sign retains the existing landscape convention;
this audit establishes orientation invariance and the native direction enum,
not new hardware calibration or portrait image-quality acceptance.

No RAW pixels, processing parameters, Black Ref records, or camera state
are modified by the checker.

## Capture pin closure

`check_pin_windows.py` compares all 16 current capture/orientation windows
with the exact stock ELF, checks each is at most 64 bytes for the runtime
read contract, and verifies no intersection with any of the 140 current
production hooks. The input header/generator and production specification
are hashed in `CAPTURE_PIN_AUDIT.json`. Run again when those files change:

```sh
python analysis/firmware/perspective_portrait_101/check_pin_windows.py \
  --output analysis/firmware/perspective_portrait_101/CAPTURE_PIN_AUDIT.json
```
