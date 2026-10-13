# Cold standby admission reads a native notification cache

2026-10-13. Original input: `P1Linux_6.03.21.bin`, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. This is offline native analysis, original-constructor emulation, and host service verification. No camera was accessed.

The former admission condition requires `I+0x6ac==0` before issuing the first standby request. Native allocation and construction leave this 96-byte notification cache uninitialized. A nonzero initial byte therefore prevents automatic admission while Always On remains selected. The correction reads initialized current command DTOs and retains the native active-request guard.

This is a confirmed software defect, **not a proven explanation of the reported camera sequence**. Ordinary RemoteCapture does not populate this cache, so the audit does not establish that an ordinary first photograph necessarily clears it or accounts for later success. First-shot device acceptance remains required.

## Allocation, initialization, and consumers

| Native location | Contract |
| --- | --- |
| `0x41ec48–0x41ec50`, `0x41eda4–0x41eda8` | Allocate 0x8e0 bytes, then pass the allocation directly to interface constructor 0x8f5574, without value initialization or memset. PLT 0x409e60 resolves through ELF relocation at GOT 0xf43148 to `_Znwm`. |
| `0x8f5574–0x8f59c0` | Constructor initializes busy byte I+390 and active-request byte I+698, adjacent flags and pointer slots. It does not initialize I+6ac..I+70b. Base constructor 0x7131d8 initializes its own fields through+1a0. |
| `0x8f6e64–0x8f6eb8` | Compute cache destination I+800−154=I+6ac; getter 0x5d081c reads ExtendedCaptureSettings at LV+7a8, then 96 bytes are copied before the first-byte test. |
| `0x8f70ec–0x8f7144` | Same copy-before-read contract, using XtCaptureSettings at XT+d58. |
| `0x8f6f18`, `0x8f7214` | True command sets initialized active-request byte I+698. False-command paths clear it at 0x8f70a4/0x8f7350. Capture-input completion also clears it at 0x8fa178 without clearing the cache. |

[Original constructor emulation](COLD_CONSTRUCTOR_EMULATION.json) executes the native constructor, base/member constructors and readiness helper with controlled OS services. Across poison 00/01/a5/ff and readiness 0/1, I+698 becomes0 and all 96 cache bytes retain their original contents. Native getter 0x5d081c subsequently copies 96 payload bytes through the ABI's x8 destination. [Driver](check_cold_constructor.py).

## Initialized current requests

`LV=*(I+618)` owns **ExtendedCaptureSettings** at LV+7a8 (constructor 0x6053f0–0x60544c, name0xbd4dd0). `XT=*(I+648)` owns **XtCaptureSettings** at XT+d58 (constructor 0x5cd180–0x5cd1dc, name0xbc3488). Both use native constructor 0x5cd8bc and shared initial payload 0x3eaace0 in the ELF zero-filled region.

The constructor installs vtable 0xbc3b60 at 0x5cd8f0–0x5cd8fc and copies 96 current payload bytes to DTO+0xc0 at 0x5cd920–0x5cd958. The live first bytes are therefore **LV+868** and **XT+e18**. These custom DTOs are not direct bool DTOs and cannot use the bool getter 0x41497c.

Current admission validates that custom vtable, requires both live first bytes false, and retains I+698 false. It never modifies the cache or either native command. The interface does not automatically clear the source DTOs: an asserted source remains the producer's current request until a false payload is published. Retaining rejection in that state preserves conservative exclusion of native sequence work.

## Remaining raw gates

The bounded audit found no additional wrong type, offset, or uninitialized raw admission field. Constructor defaults do not establish the camera's later dynamic state.

| Gate | Initialization/type evidence |
| --- | --- |
| I+390 / I+698 bytes | Explicit zero stores 0x8f5668 /0x8f5828. |
| CM+8113 byte | x20=CM+8000 at 0x7993c8; zero word store [x20+0x110] at 0x799420 covers 0x8110..0x8113. Resume-history 0x8112 remains excluded from admission. |
| S+f08 sensor mode | Enum DTO S+e48, default 0 at 0x57eeac–0x57eec8; u32 current value written to +0xc0 by 0x580dd0. |
| S+3798 averaging mode | Enum DTO S+36d8, default 0 at 0x57f624–0x57f644; u32 current value at+c0 written by 0x582030. |
| S+28c0 delay | U32 DTO S+2800, default 0 at 0x57f3a4–0x57f3c4; u32 current +0xc0, not the DTO's vtable address. |
| P+13a8 / P+1488 | Production frame-average / compare-image DTOs at P+0x12e8 / P+0x13c8, default 0 at 0x5d7508–0x5d754c; u32 current +0xc0. |
| Bool DTO gates | ES, production enable, tool ownership, LV states, BlockCapture, FA active/progress, CMStart, DoCapture and RemoteCapture construct direct bools with default 0. Native bool ctor installs 0x9f18e0 and writes current +0xc0 at 0x4153c0. |
| CMReady / final DBReady | Both are initialized direct bools, initially false. CM initialization can publish true at 0x793ac4–0x793ad0 without a prior photograph; manager combines and publishes final readiness at 0x6b27bc–0x6b29f4. These gates remain intact. |

## Reproduce the admission controls

```sh
python3 analysis/firmware/low_latency_preparation_96/check_cold_gate.py \
  --out analysis/firmware/low_latency_preparation_96/COLD_GATE_NEGATIVE_CONTROL.json
```

The [driver](check_cold_gate.py) and [probe](cold_gate_probe.cpp) use the current production runtime and existing host fixture. Generated source variants and executables live only in a temporary directory, which is removed afterward; production files are verified unchanged. They do not execute firmware addresses or contact a camera.

Both runs use cache 0xa5, live commands 0, and the same periodic-event service cadence. Current code issues request 1 and reaches phase 1. Restoring exactly the former cache predicate in otherwise current code leaves request 0/phase 0 while mode stays 1. Expected exit 42 is a controlled return, not an assertion abort. [Recorded source hashes and outputs](COLD_GATE_NEGATIVE_CONTROL.json). This comparison isolates the predicate and is not a frozen 7.0.33 binary run.

The strict complete runtime host fixture additionally covers cache poison 1/a5/ff across first arm/receipts/rearm, active/native command exclusions, unknown DTO types, and a live command asserted during the 1 ms queue probe. The post-NULL admission check must reject that race before issuing a standby request.
