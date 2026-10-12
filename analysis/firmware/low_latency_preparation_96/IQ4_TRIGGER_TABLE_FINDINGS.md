# IQ4 alternate-trigger candidates: bounded follow-up

2026-10-13. Offline original-binary analysis only; no device access, register writes, production edits or build. Input `P1Linux_6.03.21.bin`, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.

**No new proven native entry for fresh LV plus externally synchronized full RAW was found.** One promising group of names belongs to another hardware table, and the actual IQ4 PL trigger alternative still belongs to the ordinary capture routine.

## The LEMO camera-ready controls are in the iXM table

| Original data | Meaning |
| --- | --- |
| `0xf5bff0`, ID `0xf3` | `XTRIG_CTRL_ARM_CAM_RDY_TRIG` |
| `0xf5c010`, ID `0xf4` | `XTRIG_CTRL_USE_LEMO_TRIG` |
| `0xf5c030`, ID `0xf5` | `XTRIG_CTRL_USE_LEMO_CAM_RDY` |
| Table `0xf5c790` | Name `IxmIgloo`; descriptor base `0xf5a870`, count `0xf9`, final ID `0xf8`. Contains those three descriptors. |
| Table `0xf5a838` | Name `IQ4Igloo`; descriptor base `0xf589d8`, count `0xf3`, final ID `0xf2`. Does not contain those three descriptors. |

Factory `0x44af90` selects IxmIgloo for argument 1 (`0x44afbc–0x44afd4`) and IQ4Igloo for argument 2 (`0x44afe0–0x44aff8`). IQ4 startup explicitly passes **2** at `0x41943c` before the factory call at `0x419440`. Therefore these LEMO names are not an established IQ4 control interface. Using the unrelated table or copying its descriptor IDs would be an unsupported hardware assumption.

The actual IQ4Igloo table instead contains `XTRIG_CTRL_DO_TRIG` (ID `0xf0`, descriptor `0xf59f78`), `XTRIG_CTRL_USE_MAN_TRIG` (`0xf1`, `0xf59f98`), `INTERRUPT_1_MULTI_CON_XTRIG` (`0x40`, `0xf58e78`), its mask (`0x57`, `0xf590d8`) and `MULTI_CON_STATUS_XTRIG` (`0x8e`, `0xf5a638`). These names do not establish a native parallel sensor mode or a lens-independent full-RAW transition. Igloo IDs also must not be confused with identical numeric IDs in the separate sensor PL table.

## The actual PL X_TRIG alternative still starts capture

At `0x7856b8`, `x0` is PL; `w4` is the external-selection Boolean saved to `w20`. With `w4!=0`, `0x7856ec` immediately selects `0x78579c`: the known external one-shot sequence ending with `CAPTURE_ONE_SHOT_TRIGGER=1`.

With `w4==0` and `w1!=0`, the other branch writes `CAPTURE_CMD_FORCE_INTEGRATION=1`, `CAPTURE_HOST_READY=0`, `X_TRIG_DELAY` (ID `0x1d9`) from `x2` at `0x78572c`, and `X_TRIG_EN` (`0x1d8`)=1 at `0x78573c`. If `x3!=0` it also sets HOST_READY; either way it reaches `HOST_CAPTURE` (`0x1c`)=1 at `0x785760`. With both Boolean arguments zero, it first disables X_TRIG_EN and again proceeds to native HOST_CAPTURE setup. No C++ parameter names or electrical delay units are inferred from this inspection.

The two direct original callers found in the decoded AArch64 executable remain `0x788ec8` and `0x78928c`, both inside `0x788d98`. This finding does not establish that every indirect or table-driven use has been excluded. Neither inspected branch is an independent full-RAW preconfiguration API that leaves the native LV path running; their caller uses the stop/reset/prepare transition documented in [the LV transition review](IQ4_LV_CAPTURE_TRANSITION_REVIEW.md).

## Exact unresolved boundary

The existing software request can transition from LV into capture. What remains unproved is a sensor/PL mode that preserves new LV frames **and** has full-RAW capture ready at the same physical sync edge, or a verified advance signal long enough to run the native transition. Reinterpreting camera-ready/LEMO names, forwarding a late edge to RemoteCapture, or controlling an electronic lens would not establish the requested single mechanical synchronization contract. No candidate production hook follows from these findings alone. A separately authorized measurement would need to distinguish input edge, final fresh LV frame, native arm/ready, sensor integration and completed RAW—not only an LCD image or software notification.

## Exact evidence windows

VA:length hashes use ELF PT_LOAD mapping, as in the verifier in the adjacent LV transition review. The four original instructions at `0x419438:0x10` are `f3130ff9 40008052 d4c60094 e00f0ff9`; the middle two are `mov w0,#2` and `bl 0x44af90`.

| VA:length | SHA-256 |
| --- | --- |
| `0x419438:0x10` | `86964719414c08c5f0586db2af35e4b5ca15768aeec4e4cccf86758b6d92a891` |
| `0x44af90:0x74` | `dc135c28868ca9cdfd2dc608a0559d788ce3ea51975df0af70a1109ef09bacbd` |
| `0xf5a838:0x38` | `a6ae032ccbe20d6894cfcd56335a4cec0ba8f1a30b20a52d390bd97dda6cba47` |
| `0xf5c790:0x38` | `6b022908cb642f433339071658893e4d4229bbcac855d92eaf2b8fe2b332dd07` |
| `0xf5bff0:0x60` | `44ef4fe6d20141a58a9c159168894e5833c3874c0a0dcc39fa59d27f6932e0b3` |
| `0x7856b8:0x1b0` | `ba9ffc83331791e8a166079376978448dabeb9b0ee89a6dde7383d638a151ec5` |

```sh
build/native-audit-env/bin/python analysis/firmware/manual_white_balance/backend/disasm_local.py 0x419438:0x10 0x44af90:0x74 0x7856b8:0x1b0
```
