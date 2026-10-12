# IQ3 Live View and external-sync standby review

The inspected IQ3 native path does **not** maintain Zero Latency preparation concurrently with its active Live View state. It explicitly unprepares Zero before entering Live View, and the hardware-origin capture-start helper accepts only the separate Ready state. IQ3 also contains a real Live View pause/stop lifecycle; the presence of a Live View screen or a “capture under Live View” setting is therefore not evidence that fresh Live View frames continue while an external-sync still capture is armed.

This is offline static evidence, not a hardware timing test or a conclusion that every possible sensor implementation is physically impossible. It does not establish that the user's third-party shutter and Multiport-to-PC cable can supply an advance preparation signal while Live View is running. No device, SDK or camera session was accessed; no production firmware was changed.

## Input and notation

- Original: `analysis/firmware/vendor_downloads/iq3_latency_96/IQB5_MainCode.bin`, 4,729,164 bytes, identified as IQ3 MainCode 9.10.45 in the existing audit.
- SHA-256: `a9cf3f87858e5a3754c4da39d4e2c623114d4163981ae054124ae09336d3a327`.
- ARM32 little-endian; image base `0x90000000`; file offset equals VA minus base.
- `C` denotes CaptureManager. `H=*(C+0xa1c)` denotes CaptureHardwareSetup. `D=*(C+0xa2c)` denotes the shared property group used by CaptureManager. State object member layouts differ; offsets in one state must not be transferred to another.
- The native `ShutterLatency` enum maps `0=Normal`, `1=Zero`, as independently established by its UI enum table in [IQ3_LIFECYCLE.md](IQ3_LIFECYCLE.md).

New property identity evidence refines the older report's unnamed Live View predicate:

| D member holding a property pointer | Construction | Native name literal |
| --- | --- | --- |
| `+0x144` | `0x90099e80..0x90099e9c` | `LiveViewActive`, `0x903a9f58` |
| `+0x16c` | `0x9009a070..0x9009a08c` | `LiveViewRequest`, `0x903a9950` |
| `+0x170` | `0x9009a0a0..0x9009a0bc` | `CaptureUnderLiveViewEnabled`, `0x903a99fc` |
| `+0x180` | `0x9009a168..0x9009a184` | `LiveViewStandbyEvent`, `0x903a9ff0` |

The predicate used in Ready's transition below is **LiveViewActive**, not the separately named LiveViewRequest. The earlier report's generic “Live View request” wording for `D+0x144` should be read as LiveViewActive; this new identity evidence does not rewrite that frozen report.

## Active Live View displaces Zero standby

1. CaptureManager owns separate state pointers: Ready at `C+0xbb4` and Live View at `C+0xbc4`. The latter's construction is `0x901d2e98..0x901d2edc`, using constructor `0x901d25b8`. Native Live View vtable `0x903e96f0` resolves to update `0x901d2748`, entry `0x901d2690`, and exit `0x901d2620`; its native state name is `CaptureStateLiveView`.
2. Ready update `0x901d14dc..0x901d150c` recognizes the event of `D+0x144` and requires its current bool to be true. If active latency `C+0x280` is `1`, it writes `0` at `0x901d1528`, then calls `0x901d88c8(H)` at `0x901d1534`.
3. That unprepare helper writes control register index `0x5c=0` at `0x901d88d0..0x901d88e8`, clears named `OnCCD` through descriptor ID `0x1a7` at `0x901d88ec..0x901d8904`, and releases the original clock/power ownership. Existing descriptors identify `CaptureEnable` and `OneShotTrigger` as bits in register `0x5c`; this is removal of preparation, not an idle timer adjustment.
4. Ready then returns its Live View link at `0x901d155c`. The link is explicitly set to `C+0xbc4` at `0x901d2f84..0x901d2f98`. The shared transition engine `0x901d0c40` exits the old state and enters the new state.
5. Live View entry calls `0x901d4110(C,4,0x40,0,...)` at `0x901d26e4`, performs native status/control updates, and sets `H+0x44=1` at `0x901d2728..0x901d2734`. It does not re-enter Zero preparation in the reviewed entry body.

The reverse transition is also explicit: Live View update recognizes the `LiveViewStandbyEvent` property (state `+0x30`, constructor wiring from `D+0x180` at `0x901d2eb4..0x901d2ed0`). When that event's bool is true, `0x901d27c8..0x901d27f8` returns state `+0x20`, linked to Ready at `0x901d2fd8..0x901d2fe0`.

Ready subsequently re-evaluates latency eligibility and configuration at `0x901d10fc..0x901d1148`; its Zero preparation call is `0x901d1388`. This is conditional, not an unconditional promise to arm on every LV exit. Ready entry also checks LiveViewActive and a pending-state property at `0x901d11a0..0x901d11c8`; in one branch it immediately returns to Live View.

## Listening for hardware status is not accepting a still capture

The reviewed hardware callback `0x901cab60` reads a status word through a hardware object and calls `0x901d3068(C)` for mask `0x1` at `0x901cab98` or mask `0x4` at `0x901cabdc`.

`0x901d3068` compares `C+0x78` (current state) with `C+0xbb4` (Ready) at `0x901d3070..0x901d307c`. If they differ, it returns. Only equality permits per-capture setup and `0x901e6908(ExposureManager)` at `0x901d308c`. Live View is the distinct `C+0xbc4` state, so the inspected helper cannot start its normal still-exposure path while that state is current.

An interrupt/status callback existing during LV would therefore not, by itself, establish simultaneous LV and armed capture. The relevant consumer is state-gated. Conversely, this evidence does not establish that every physical edge is discarded by every possible hardware path; it describes the inspected native path and leaves electrical mapping unresolved.

## Pause actually stops the Live View acquisition path

The CMOS Live View manager has an explicit frame lifecycle. Native object linking at `0x901e59c0..0x901e5a08` connects StandBy → Exposing → ReadOut → Done, with Done able to return to Exposing or branch to StandBy/Pause, and Pause returning to StandBy. Native vtable entries identify these state implementations:

| State | Vtable | Entry / update |
| --- | --- | --- |
| CmosLiveViewStateStandBy | `0x903eb708` | `0x901e53a8` / `0x901e5468` |
| CmosLiveViewStateExposing | `0x903eb8ec` | `0x901e51f0` / `0x901e54e8` |
| CmosLiveViewStateReadOut | `0x903eb908` | `0x901e5550` / `0x901e5240` |
| CmosLiveViewStateDone | `0x903eb7a4` | `0x901e55e8` / `0x901e5268` |
| CmosLiveViewStatePause | `0x903eb84c` | `0x901e5740` / `0x901e5790` |

Pause entry invokes `0x901e00e0(H)` at `0x901e575c`. That helper checks its native active flag `H+0xcc`, clears it, and writes descriptor ID `0x1b0=0` at `0x901e0150..0x901e0168`. Descriptor `0x904766e8` binds ID `0x1b0` to register `0x86`, mask `0x1`, name **LiveViewEnable**. The helper continues native stop/cleanup beyond that write. The StandBy ending path also calls this helper at `0x901e543c`, then raises its standby property at `0x901e5450`; the diagnostic at `0x903eb790` says `Ending LiveView`.

Thus “Pause” is not proof of an independently running preview sensor pipeline. It disables the live-acquisition path. The reviewed code does not determine whether the LCD retains the last frame, displays a blank frame, or overlays a status indicator. If an image remains visible during a pause, its presence alone cannot establish that it is being updated.

`CaptureUnderLiveViewEnabled` is a real native setting, but its name alone does not establish concurrent exposure. Helper `0x901d3098` uses `LiveViewActive && CaptureUnderLiveViewEnabled` as one acceptance predicate; the actual capture-start helper still has the Ready-state gate above. This review does not fully resolve every camera-specific sequence that moves from that permission predicate through pause, preparation and resumption. It therefore does not use that permission bit to claim single-edge capture while fresh LV frames continue.

## Wake, sync, and the single cable question

This image contains separate concepts including `RequestCameraWakeup`, `LiveViewRequest`, `LiveViewStandbyEvent`, capture preparation and exposure start. They must not be conflated. The inspected status masks `0x1`/`0x4` in `0x901cab60` have not been bound to named connector pins, wake polarity, PC-contact transitions or an exact cable circuit. Their numerical resemblance to masks in other register tables is not evidence of the same signal.

To justify the requested behavior, evidence would need to establish a signal early enough to stop LV and prepare still acquisition before the desired exposure, or prove a hardware mode that safely captures from the running LV sensor state on the sync edge. Neither follows from the IQ3 Zero path above. The original has an explicit transition and cleanup sequence, not a proven simultaneous LV-plus-Zero mode.

No cable pinout, advance wake pulse, minimum wake-to-exposure interval, missed-edge behavior, latency figure or real shutter timing is proved here. A single physical cable could have behavior determined by its circuit and connector signals; its connector names alone do not establish that behavior. IQ3 code addresses/register IDs must not be applied to IQ4.

## Reproduction windows

The ranges are half-open and hashed directly from the unchanged image. They provide compact byte identity without publishing a firmware or disassembly dump. Core instruction windows were decoded with Capstone in ARM mode; the existing cached ARM disassembly was used to locate cross-references.

| Evidence | VA range | SHA-256 |
| --- | --- | --- |
| LiveViewActive identity | `90099e70–90099ea0` | `099054e81367fdb4a4f343bba7bb52f082764542ba8d08affc2cc058fb9e1b0d` |
| Request/permission identities | `9009a060–9009a0c0` | `768886cdb71e52b884c01a484270e8c847d717989bb1125361d91878886420fc` |
| Ready unprepares for LV | `901d14c8–901d1568` | `7ab6853597728b6edd8eee9514a233a09f7ebd60a9224efb1c86dedfd0c566fa` |
| Native LV state | `901d25b8–901d284c` | `43b1ea50d5e9156ce565b179e7329fe67fa85e0fda01ffee5cbce44a5128e71c` |
| Capture start Ready gate | `901d3068–901d3094` | `54c37a95e0fe3056510deca8b0d120f0e719f82fa1f44df639176ebda289a05c` |
| CMOS Pause entry | `901e5740–901e578c` | `d95af0ed2969b1fb902ba818e0d2e390b5ce22924bd40dd145af23c80d815269` |
| CMOS stop register write | `901e00e0–901e016c` | `2c0d3ae9d9846b3632781108c4e4905f834e2cdc38e7d38900d81b4365d634c1` |
| CMOS frame-state links | `901e59c0–901e5a0c` | `4d34ae4b334bb82c91c72573a4775d979952b924e5f4d87c1c1ce055242ca79c` |

From the repository root, this command verifies the full input and every table window, then decodes only the compact Ready-state start gate:

```sh
build/native-audit-env/bin/python - <<'PY'
from pathlib import Path
import hashlib
import re
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM, CS_MODE_LITTLE_ENDIAN

report = Path('analysis/firmware/low_latency_preparation_96/IQ3_LV_SYNC_REVIEW.md')
binary = Path('analysis/firmware/vendor_downloads/iq3_latency_96/IQB5_MainCode.bin').read_bytes()
assert len(binary) == 4729164
assert hashlib.sha256(binary).hexdigest() == 'a9cf3f87858e5a3754c4da39d4e2c623114d4163981ae054124ae09336d3a327'
base = 0x90000000
windows = re.findall(r'`([0-9a-f]{8})–([0-9a-f]{8})` \| `([0-9a-f]{64})`', report.read_text())
assert len(windows) == 8
for start, end, expected in windows:
    lo, hi = int(start, 16), int(end, 16)
    assert hashlib.sha256(binary[lo-base:hi-base]).hexdigest() == expected
    print('PASS', start, end)
decoder = Cs(CS_ARCH_ARM, CS_MODE_ARM | CS_MODE_LITTLE_ENDIAN)
for insn in decoder.disasm(binary[0x1d3068:0x1d3094], 0x901d3068):
    print(f'{insn.address:08x}: {insn.mnemonic} {insn.op_str}')
PY
```
