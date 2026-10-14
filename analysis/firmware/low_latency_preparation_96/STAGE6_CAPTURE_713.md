# BlackControl 4 and ordinary capture stage 6

The 7.1.2 device diagnostic `2 / 2 / 6` identifies the extension's plan guard:
phase 2, first plan word, value 6. It does not identify a sleep command or a
hardware failure. The old guard accepted only `[1,9,0,0]` and consequently
canceled this different native photograph path before taking ownership of its
external-sync wait.

## Native classification

The original planner `0x7941f8` reads captured BlackControl at CM + `0x26fc`:

| BlackControl | Native plan | Intended extension treatment |
| --- | --- | --- |
| 0–3 | `[1,9,0,0]` | Existing ordinary outer stage 1 |
| 4 | `[6,9,0,0]` | Additional ordinary outer stage 6 |
| 5 | `[8,3,9,0]` | Separate black-reference path; not admitted |

The class-4 plan comes from table `0xd73300`, selected at
`0x794298..0x7942ac`. The original settings mapper `0x6a951c` derives class 4 when
BlackReferenceMethod is 2. This audit does not change either setting or assign
an unverified user-facing name to those numbers.

Class 4 is **not** a maintenance-only transaction. The native black-reference
decision function `0x793fd0` handles it at `0x794048..0x79405c`, clears the reason
field CM + `0x22b4`, and returns false: this branch does not request a new black
exposure. Ordinary image publication at `0x79cd98..0x79cda8`, `0x79cf94`, and
`0x79d13c..0x79d150` accepts class 4 when the first/calibration and abort flags
are false. Class 5 takes cleanup instead. The accepted route continues through
the native photograph counter, metadata copy at `0x79ce78`, and image enqueue at
`0x79d300`.

Stage 6 uses the same ordinary body entry `0x799b78`, external-arm calls, and
DoneFlushing wait as stage 1. The plan dispatcher passes its original outer
stage at `0x79c5cc`. The body computes external triggering from the captured
technical-camera properties at `0x799ee4..0x799f24`. The executed stage-6 cases
reach external=1, CM + `0x2278` properties, CM + `0xb48` abort DTO, and the exact
CM + `0x12c8` DoneFlushing observer. The unextended wait remains 10,000 ms.

Native stage programming `0x7858e8` distinguishes stage 6 from explicit black
stage 5. For its normal variant, stage 6 writes registers
`0x5e=0, 0x68=0, 0x139=1, 0x13b=0, 0x13a=2`; stage 5 writes
`0x5e=1, 0x68=1, 0x139=2, 0x13b=1, 0x13a=1`. These numeric observations are not
permission to alter sensor registers. The extension must retain the original
stage and let the native body perform its own programming and RAW processing.

## Narrow implementation consequence

Accept precisely the existing class 0–3 / plan `[1,9,0,0]` / outer stage 1
combination **or** class 4 / plan `[6,9,0,0]` / outer stage 6. Keep all existing
production, first/calibration, special path, ES, Live View, frame averaging,
Dual EXP, identity and cancellation checks. Reject inconsistent pairings and
unknown classes. Do not admit every externally flagged stage.

Class 4 still produces a photograph. Re-arm must retain both the matching RAW
queue receipt and successful native Done receipt; a Done-only maintenance
exception would weaken the existing failure checks. Native stage 8/5 black
work appended to other admitted photographs remains separate and unchanged.

## Reproduction and limits

```sh
build/native-audit-env/bin/python analysis/firmware/low_latency_preparation_96/check_stage6_capture_713.py --out analysis/firmware/low_latency_preparation_96/STAGE6_CAPTURE_713.json
```

The JSON binds the exact original image SHA-256 and instruction-window hashes.
It contains six native plan selections, class-4 black-decision execution, four
actual dispatcher→body→wait chains (classes 0/4 × VirtualReady 0/1), 24 native
publication-gate cases, and six stage-program variants. Hardware, buffer and
OS services are explicit host stubs. Publication tests execute the decision
gates, not image processing. This is **host-native-instruction evidence**, not
an electrical-sync test, image-quality test, or 7.1.3 device acceptance.
