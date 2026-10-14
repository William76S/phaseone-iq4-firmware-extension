# Always On: ordinary RAW sensor-mode admission

The reported diagnostic `Idle / RAW Mode unsupported / Request/Arm 0/0`
identifies an admission failure before the extension requests a capture.
The old `SensorOperationMode == 0` predicate excluded two ordinary RAW formats.
This finding supersedes the older default-0-only assumption in
`IQ4_ORDINARY_STAGE_REVIEW.md`; it does not broaden the capture-stage classifier.

## Original firmware evidence

All addresses are original IQ4 ELF virtual addresses. The companion JSON binds
the complete input, instruction windows, tables, and strings to SHA-256.
The original input is `P1Linux_6.03.21.bin`, 11,874,544 bytes, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.

`CameraSettings + 0xE48` is the `SensorOperationMode` enum DTO. Its vtable is
`0xBB33F8`, and its current uint32 value is at `CameraSettings + 0xF08`.
The constructor's default of 0 is not the only ordinary capture value.
The native UI metadata at `0xF52450`, bound by `0x595EB0–0x595ED8`, names:

| Value | Original sensor-mode name | Standby admission |
|---|---|---|
| 0 | Normal | Ordinary |
| 1 | Low Noise | Ordinary |
| 2 | Binning | Ordinary |
| 3 | Dual Exposure | Excluded |

The native `CaptureFormatEventHandler` constructor at `0x6ACC20` is wired at
`0x41C194–0x41C1CC` to settings DTOs `+0x9E8` (CaptureFormat), `+0xAC8`
(Compression), and `+0xE48` (SensorOperationMode). Its table at `0xC05630`
contains five 12-byte rows. The actual handler at `0x6ACD64` applies these
rows in both directions:

| Capture format | Original UI name | Compression | Sensor mode |
|---|---|---|---|
| 1 | IIQ16 Extended | 5 | 1 — Low Noise |
| 2 | IIQ16 Large | 5 | 0 — Normal |
| 3 | IIQ14 Large | 1 | 0 — Normal |
| 4 | IIQ14 Smart | 3 | 0 — Normal |
| 5 | IIQ14 Sensor+ | 3 | 2 — Binning |

Capture-format names come from the native UI table `0xF52120` and string
registry `0xC10FA0`, rather than a guessed correspondence with bit depth.
Original handler execution in Unicorn produced all five rows above. Only the
DTO virtual event/get/set calls were stubbed; the mapping instructions and
table came from the original input.

The sensor backend independently distinguishes mode 2 as Binning, mode 3 as
Dual Exposure, and mode 4 as LiveView nonbinning. Its mode conversion routine
`0x80CB88` handles modes 0 and 1 with their separate register-mode mappings.
Modes 0 and 1 use the same full-size dimension source in `0x44E0E0`; mode 2
uses binning dimensions and mode 3 doubles the source size. These are valid
native sensor configurations, not malformed RAW settings.

## Fix boundary and remaining checks

Validate the enum DTO and admit only values `{0, 1, 2}`. Continue rejecting
Dual Exposure, Live View, unknown values, and failed reads. Do not change the
selected RAW format, sensor setting, compression, or Black Ref configuration.
Keep the existing production, sequence, Frame Averaging, ownership, and exact
ordinary capture-plan checks.

The native planner `0x7941F8` selects `[1,9,0,0]` from the captured BlackControl
class, not from SensorOperationMode. Normal property initialization at
`0x82A47C–0x82A494` clears the flags at properties `+0x490` and sets BlackControl
at `+0x484` to 1. Camera-interface classification at `0x8F9A0C–0x8F9BC4`
derives properties `+0x493/+0x494` from camera type and electronic shutter.
None of these normal paths requires a different stage plan for Low Noise or
Binning. Separate Black Ref/sequence override paths remain excluded by the
existing narrow classifier; this finding is not justification to admit them.

This is static and offline native-instruction evidence. It explains why the
reported configuration never submitted an Always On request. It does not
prove electrical synchronization, first-trigger success, indefinite standby,
or re-arm behavior on the camera after the admission fix.

## Reproduce the evidence

From the repository root, with the existing native-analysis environment:

```sh
build/native-audit-env/bin/python - <<'PY'
import hashlib, json, struct, sys
from pathlib import Path
sys.path.insert(0, 'analysis/firmware/low_latency_preparation_96')
from inspect_native import Image, Emulator, OBJECTS, END
from unicorn.arm64_const import UC_ARM64_REG_X0, UC_ARM64_REG_X1
p = Path('analysis/firmware/low_latency_preparation_96/SENSOR_MODE_ADMISSION_711.json')
d = json.loads(p.read_text())
x = Image(Path(d['input']['path']))
for s in d['spans']:
    b = x.span(int(s['start'], 16), s['bytes'])
    assert hashlib.sha256(b).hexdigest() == s['sha256'], s['label']
for a, s in d['strings'].items():
    b = x.span(int(a, 16), s['bytes_including_nul'])
    assert b == s['text'].encode() + b'\0'
    assert hashlib.sha256(b).hexdigest() == s['sha256']
assert list(struct.iter_unpack('<III', x.span(0xc05630, 60))) == [
    (1, 5, 1), (2, 5, 0), (3, 1, 0), (4, 3, 0), (5, 3, 2)]
e = Emulator(x)
e.allowed = [(0x6acd64, 0x6ad068)]
h = OBJECTS
fmt, compression, sensor, vt = [OBJECTS + n * 0x1000 for n in range(1, 5)]
event, get, put = [END + n * 0x1000 for n in range(1, 4)]
for dto in (fmt, compression, sensor):
    e.put(dto, '<Q', vt)
for off, fn in ((0x10, event), (0x40, get), (0x48, put)):
    e.put(vt + off, '<Q', fn)
e.put(h + 0x18, '<QQQ', fmt, compression, sensor)
e.stubs[event] = lambda: e.ret(e.u.reg_read(UC_ARM64_REG_X0) + 8)
e.stubs[get] = lambda: e.ret(e.get(e.u.reg_read(UC_ARM64_REG_X0) + 0xc0, '<I'))
def set_value():
    e.put(e.u.reg_read(UC_ARM64_REG_X0) + 0xc0, '<I', e.u.reg_read(UC_ARM64_REG_X1))
    e.ret()
e.stubs[put] = set_value
for row in d['native_capture_format_mapping']:
    e.put(fmt + 0xc0, '<I', row['capture_format'])
    e.put(compression + 0xc0, '<I', 0xffffffff)
    e.put(sensor + 0xc0, '<I', 0xffffffff)
    e.run(0x6acd64, h, fmt + 8)
    assert e.get(compression + 0xc0, '<I') == row['compression']
    assert e.get(sensor + 0xc0, '<I') == row['sensor_operation_mode']
print('PASS: original spans, strings, table, and five native handler cases')
PY
```
