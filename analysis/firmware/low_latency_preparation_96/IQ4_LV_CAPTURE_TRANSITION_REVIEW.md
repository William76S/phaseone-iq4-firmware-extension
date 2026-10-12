# IQ4 Live View → external mechanical capture transition

2026-10-13. **Original-binary static review only.** No camera connection, hardware experiment, production change, firmware build, or device acceptance. Input: `analysis/firmware/extracted/P1Linux_6.03.21.bin`, 11,874,544 bytes, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. All addresses below are original AArch64 ELF virtual addresses; ranges are half-open.

## Result and the two different timing questions

The original application has a concrete, reusable **software-requested capture from running LV** path. It pauses LV, calls the native LV stop routine, performs capture-FSM reset and capture preparation, then reaches the ordinary external-trigger arm/wait routine. The stop routine changes live-preview enable, frame interrupt mask, processing mux, capture-FSM reset and downscale DMA enable. This is more than a software admission flag. Removing the extension's LV gate alone would not make this original path preserve continuously acquired LV frames while awaiting the mechanical shutter.

This does **not** establish that the hardware is fundamentally incapable of concurrent modes. It establishes that the reviewed native LV and ordinary external-capture paths reconfigure shared resources in sequence. No parallel LV/external-standby contract was identified in these paths.

Two questions must remain separate:

| Question | Static conclusion |
| --- | --- |
| Can a software capture request issued while LV is running initiate a native LV → capture transition? | Yes, the specific stop/reset/prepare sequence below exists. It can be reused as a whole native transition, subject to its existing caller/state contract. This review does not authorize calling its interior helpers arbitrarily. |
| Can the back keep acquiring LV until the PC-sync edge, and only then perform that transition in time for the same mechanical exposure? | Unproven. The reviewed code gives no bound for total transition latency and no electrical timing relation between PC-sync, shutter opening, sensor readiness and exposure integration. It does not prove either “late” or “early enough.” |

A live display of the last frame would also not prove continuous sensor acquisition. A sequential preview → preparation → external wait workflow differs from simultaneously acquiring new LV frames throughout the external wait.

## Capture from an already running LV session

`CM` denotes the original CaptureManager. Its `+0x20a8` is the PL object used by both paths; `+0x20c8` is the same native controller passed to their virtual/configuration routines. Relevant DTOs are `CM+0x488` (`CmEnableLiveView`), `+0x560` (`CmPauseLiveView`) and `+0x710` (`CmIsLiveViewRunning`); prior identity evidence is in [the ordinary-stage review](IQ4_ORDINARY_STAGE_REVIEW.md). The separate byte `+0x8113` records native LV active state; `+0x8112` records the intent/history used for subsequent LV resumption.

The capture callback beginning at `0x79cb08` executes this sequence:

| Original site | Operation |
| --- | --- |
| `0x79cc68–0x79cc70` | Lock `CM+0x1a8` through `0x712130`. |
| `0x79cc90–0x79cc98` | Clear native capture Ready and notify. |
| `0x79cca8–0x79ccac` | Test `CM+0x8113`; if zero, bypass the LV-stop subsection. |
| `0x79ccb0–0x79ccd4` | If necessary set `CmPauseLiveView=true` and notify through `0x70f2f8`. |
| `0x79ccd8–0x79cce0` | Call `0x792d58(CM, false)`, the actual LV-stop sequence below. |
| `0x79cce4–0x79ccf4` | Invoke `(*(CM+0x20c8))->vtable[0xb8/8]` on that controller. This review does not assign an unproven “join” or “flush-complete” meaning to this virtual call. |
| `0x79ccfc` | Store `CM+0x8112=1`, preserving intent to resume LV later. |
| `0x79cd04–0x79cd18` | Call `0x7821e0(PL)` for capture-FSM reset, then `0x7951f0(CM)` and `0x7958c0(CM)` for native capture preparation. |
| `0x79cd40–0x79cd5c` | Reset native `CmAbortCapture` to false with its normal notification when required. |
| `0x79cd8c`, `0x79cd94` | Run native plan preparation `0x7941f8`, then stage plan `0x79c3c8`. |

The separate pause function `0x796278–0x7962e8` repeats the same substantive sequence: set/notify Pause (`0x7962a0–0x7962ac`), call `0x792d58(CM,false)` at `0x7962b8`, call controller virtual `+0xb8` at `0x7962d0`, set `CM+0x8112=1` at `0x7962d8`. Thus native pause is also not just a UI flag.

The capture preparation switches the shared controller as well: `0x7952a8–0x7952b8` loads `CM+0x20c8` and invokes `0x80ccc0` with capture settings and `w4=0`. LV start loads the same pointer and invokes that helper at `0x79d3dc` with `w1=4, w2=12, w3=1, w4=CM[0x476c]`. These are observed arguments; no undocumented sensor-mode meaning is assigned to their numeric values here.

## Stop and start change the same PL configuration

`0x792d58` clears/notifies `CM+0x638`, updates native LV bookkeeping, clears controller `+0xe9`, calls that controller's virtual `+0x10` with `w2=1`, writes zero through `0x7827a0`, then calls `0x788248(PL, stop_argument)` at `0x792e00` and clears `CM+0x8113` at `0x792e04`.

The following are **logical register IDs passed to `0x77cee0`**, not guessed raw MMIO addresses. Names come from the original descriptor records. LV setup `0x787e38` identifies itself with native log string `Setup LiveView` (`0xc45de0`, source string `../../Src/Fpga/PlFunctions.cpp` at `0xc44d10`).

| ID / native name | Descriptor VA | LV setup writes | LV stop `0x788248` writes |
| --- | --- | --- | --- |
| `0x145` / `LIVE_PREVIEW_SETUP_EN` | `0xf5f458` | `1` at `0x787f54` | `0` at `0x788278` |
| `0x180` / `PL_INT_MASK_SENSOR_FRAME` | `0xf5d858` | `1` at `0x7881c8` | `0` at `0x788288` |
| `0x13a` / `IMG_PROC_CTRL_CAL_OUT_MUX` | `0xf5e9f8` | `2` at `0x788188` | `0` at `0x788298` |
| `0xe1` / `GTH_SENSOR_FRONT_END_CTRL_RATE_LIMIT_ACTIVE` | `0xf5f0b8` | `1` at `0x7881b8` | `0` at `0x7882e8` |
| `0x152` / `MASTER_CTRL_MASTER_RESET` | `0xf5f4b8` | `0` at `0x787e80` | `0` at `0x7882f8` |
| `0x151` / `MASTER_CTRL_CAPTURE_FSM_RESET` | `0xf5f4f8` | `1` at `0x787e90`, then `0` at `0x7881a8` | `1` at `0x788308` |
| `0x11` / `BLACK_EVALUATED_VAL` | `0xf5ea38` | `0` at `0x787ea0`, then `1` at `0x7881d8` | `0` at `0x788318` |
| `0x7e` / `DMA_DOWNSCALE_WR_CTRL_EN` | `0xf5e458` | `0` at `0x787ec4`, then `1` at `0x787f24` | `0` at `0x788328` |

Between disabling LV enable/interrupt/mux and the final reset, `0x78829c–0x7882d4` optionally polls `CAPTURE_STATUS_STATE` (ID `0x2a`, descriptor `0xf5f698`) for value `2`. It uses a counter initially `1000` and calls `0x710a64(100)` between attempts. The poll is conditional on the stop argument; counter exhaustion logs at `0x788338–0x788350` and proceeds to reset. This is not an unconditional successful hardware-stop acknowledgment, nor a measured transition-time bound. No delay-unit conversion is inferred here.

The common reset helper `0x7821e0–0x782224` writes `0x152=0`, `0x151=1`, `0x11=0`. It runs after the LV stop in the capture callback, and again at the ordinary body's `0x799be0`. Both LV startup and capture preparation therefore operate on the same capture FSM, not two independent capture-manager resources.

LV setup also fetches a buffer selected from `CM+0x2170` (`0x787ea4–0x787eb0`) and programs its pointer through `0x77c324` before enabling downscale DMA. Those `0x77c324` numeric offsets must not be confused with the descriptor IDs used by `0x77cee0`. This review does not prove an exclusive allocation relationship between every LV and still-image buffer.

## External preparation follows the transition

The native ordinary-body call at `0x79a114` enters `0x788d98` with `x0=*(CM+0x20a8)` and `x1=*(CM+0x20c8)` (`0x79a074–0x79a07c`), again the same PL/controller pair. The caller stores its external-selection byte at caller `sp+0x50` (`0x79a104`); the inner routine loads it into `w25` at `0x788dd8`.

After its native readiness wait at `0x788eb0`, the first arm call at `0x788ec8` is `0x7856b8(PL, ..., external=w25)`. A second native branch calls the same arm routine at `0x78928c`; see [the stage review](IQ4_ORDINARY_STAGE_REVIEW.md). The external branch of `0x7856b8` writes the following, in order:

| Original write site | Logical ID / native descriptor name | Value |
| --- | --- | --- |
| `0x7857a8` | `0x23` / `CAPTURE_CMD_FORCE_INTEGRATION` | `0` |
| `0x7857b8` | `0x22` / `CAPTURE_CMD_EN_ROLLING_SHUTTER` | `0` |
| `0x7857c8` | `0x21` / `CAPTURE_CMD_FLUSH_EN` | `0` |
| `0x7857d8` | `0x20` / `CAPTURE_HOST_READY` | `0` |
| `0x7857e8` | `0x1c` / `CAPTURE_HOST_CAPTURE` | `0` |
| `0x785808` | `0x1f` / `CAPTURE_ONE_SHOT_TRIGGER` | `1` |

The inner path subsequently writes `FLUSH_EN=0` at `0x788f48` and waits for the original DoneFlushing snapshot at `0x788f58`. The instruction order is **LV stop/reset → native capture preparation → readiness wait → external arm → DoneFlushing wait**. It would be inaccurate to collapse this into an assertion that a successful DoneFlushing acknowledgment necessarily occurs before the arm call, or that software notification time measures the electrical sync edge. The stock wait has its native finite timeout; the extended wait's mechanics and ordinary-stage scope are documented separately.

## LV event processing and later resumption

The LV worker at `0x79e208` loads CM through thread `+0x280`. In its loop, `0x79e270–0x79e2cc` checks Running, Enable and Pause before accepting the normal frame-event branch. `Pause=true` bypasses that branch; at `0x79e710–0x79e734`, even the accepted frame event only calls `0x797278(CM)` when `CM+0x8113` is nonzero. LV startup itself takes the same `CM+0x1a8` mutex at `0x79e38c–0x79e398` before changing Running and configuring the native stop/prepare/start sequence. These are positive software serialization points, not proof of the precise time the last in-flight physical frame ends.

Later `0x79d830` tests `CM+0x8112`. When set, it clears Pause, locks `CM+0x1a8`, calls stop `0x792d58` at `0x79d890`, LV preparation `0x7975d0` at `0x79d8c4`, and LV start `0x79d3a8` at `0x79d8cc`. LV start clears `CM+0x8112` at `0x79d3cc`, calls the PL LV setup at `0x79d5b4`, and finally sets `CM+0x8113=1` at `0x79d5ec`. This is a native resume flow after capture, not evidence that LV remained acquiring throughout capture standby. This report describes the original routine; current extension ownership/fence behavior is a separate contract.

## Remaining evidence needed for simultaneous LV and external standby

The reviewed path supports reuse of a software-requested transition **before** relying on the external exposure. It does not establish a PC-sync-driven transition with adequate lead time. Resolving that second question would require a verified sensor/PL mode contract or separately authorized timing measurements identifying new LV frames, the physical sync edge, readiness, integration start/end and completed RAW output. No such measurement was made here. No bypass of native capture preparation, Black Ref, reset, calibration or thermal handling is proposed by this review.

## Reproduction and exact windows

Run from the repository root. The disassembler is read-only:

```sh
build/native-audit-env/bin/python analysis/firmware/manual_white_balance/backend/disasm_local.py 0x79cb08:0x2a8 0x796278:0x70 0x792d58:0xc0 0x788248:0x110 0x7821e0:0x44 0x7951f0:0xcc 0x79d3a8:0x300 0x787e38:0x410 0x7856b8:0x154 0x79a064:0xb4 0x788d98:0x470 0x79e240:0x160 0x79e710:0x28 0x79d830:0xe0
```

Selected call instructions, in on-disk byte order: `79cce0=1ed8ff97` (stop), `79ccf4=20003fd6` (controller virtual), `79cd08=3695ff97` (reset), `79cd94=8dfdff97` (stage plan), `792e00=12d5ff97` (PL stop), `79d5b4=21aaff97` (PL LV setup), `788ec8=fcf1ff97` (arm), `788f58=b02afe97` (snapshot wait), `79d8cc=b7feff97` (resume LV start).

| VA:length | Original window SHA-256 |
| --- | --- |
| `0x79cb08:0x2a8` | `2a30852ec16a699722e0d7e794b37670ba3469f5cfdcea4483020a1e6d880d0c` |
| `0x796278:0x70` | `6747d304990460c1d3e6c3f903819795050f8c1e205bd9c4704799ea2e34a98d` |
| `0x792d58:0xc0` | `3121360f70a34bd468bb81b8a4564463cb2cad62f45800fb10277a0088c617c1` |
| `0x788248:0x110` | `43da5fbc7c655acf493715c6686aa910c3d4e2160cc0310b6ce51a2944047755` |
| `0x7821e0:0x44` | `50d259c80eba71b68c21b3f69d535ddf8464185f2c6606f5a03751af882fb762` |
| `0x7951f0:0xcc` | `6be7be83f7e9ea2d2eff509947f3cb82d5c7fc8f188cdc872cbd8473bf330218` |
| `0x79d3a8:0x300` | `a17a8a5ec60165f198294dc6bfd8efae9928a1cc6fe9b916bfc1296634084dbf` |
| `0x787e38:0x410` | `c34907c44725e63701643d0d24e5f66b68135c6319240eadabbd91fe9ca9db6e` |
| `0x7856b8:0x154` | `ee3be5818634d4b76f0f301c95fd5eea511dbe702300948c0addae3de1021528` |
| `0x79a064:0xb4` | `435f6af313120f384aef950159302b34bad5c036fb2cba73c7591766fb69c230` |
| `0x788d98:0x470` | `6178c5dc65e082d58a9c1d148132c16387326c993302d6c50ebda603053c115b` |
| `0x79e240:0x160` | `702496d92e342c658bb91a46bffced5ec33fdb1a221554b1ea5a61b4f58da504` |
| `0x79e710:0x28` | `d4f7f0ff266ce018bf1f573bb10e8cea2b05fe9aa8ac174a475d40115c1a9e72` |
| `0x79d830:0xe0` | `5d521fc266666d97c84294eb90836111815d0eb7033e3c229bb31e1c7d8eadf8` |
| `0xf5d858:0x1e60` | `857b75e19d66d7d4268fba1756098392456c1fcd9d4718405e0b80144a10f350` |

The final window covers the cited PL descriptor records, including native name pointers. To verify the whole input and every table row using ELF `PT_LOAD` translation rather than a guessed VA/file-offset relation:

```sh
python3 - <<'PY'
from pathlib import Path
import hashlib, re, struct
b = Path('analysis/firmware/extracted/P1Linux_6.03.21.bin').read_bytes()
assert len(b) == 11874544
assert hashlib.sha256(b).hexdigest() == '9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb'
ph = struct.unpack_from('<Q', b, 32)[0]
size, count = struct.unpack_from('<HH', b, 54)
segments = [struct.unpack_from('<IIQQQQQQ', b, ph + i*size) for i in range(count)]
def span(va, length):
    for s in segments:
        if s[0] == 1 and s[3] <= va and va + length <= s[3] + s[5]:
            offset = s[2] + va - s[3]
            return b[offset:offset + length]
    raise ValueError(hex(va))
doc = Path('analysis/firmware/low_latency_preparation_96/IQ4_LV_CAPTURE_TRANSITION_REVIEW.md').read_text()
rows = re.findall(r'\| `(0x[0-9a-f]+):(0x[0-9a-f]+)` \| `([0-9a-f]{64})` \|', doc)
assert len(rows) == 15
for va, length, expected in rows:
    assert hashlib.sha256(span(int(va, 16), int(length, 16))).hexdigest() == expected, va
print('PASS: original input identity and 15 static evidence windows')
PY
```
