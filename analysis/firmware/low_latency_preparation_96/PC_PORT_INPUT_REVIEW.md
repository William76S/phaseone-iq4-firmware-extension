# Can the rear flash-sync socket become a capture input?

Date: 2026-10-13. Bounded, read-only inspection of original IQ4 User `P1Linux_6.03.21.bin`, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. No camera access or firmware changes.

**Result:** the inspected application positively exposes flash-output control and separately named MultiConn capture inputs. It does not provide positive evidence that the rear PC flash-sync socket has an external-level input, input interrupt, or a software-selectable input/output direction. A firmware-only conversion therefore cannot presently be promised. This limited negative finding does not establish the electrical circuit's capabilities or prove that conversion is physically impossible.

## Positive evidence

The native PL register descriptors include these flash controls. They share register offset `0x60`; descriptor IDs are the software field IDs, not connector pin numbers.

| Name | ID | Descriptor VA | Field mask |
| --- | --- | --- | --- |
| `FLASH_TRIG_DELAY` | `0xc9` | `0xf5f338` | `0x00ffffff` |
| `FLASH_TRIG_DELAY_UNIT_H_SYNC` | `0xcc` | `0xf5f358` | `0x08000000` |
| `FLASH_TRIG_H_SYNC_ARM` | `0xca` | `0xf5f378` | `0x10000000` |
| `FLASH_TRIG_MAN_RELEASE` | `0xc7` | `0xf5f398` | `0x20000000` |
| `FLASH_TRIG_DISABLE_XTRIG` | `0xc8` | `0xf5f3b8` | `0x40000000` |
| `FLASH_TRIG_EN` | `0xcb` | `0xf5f3d8` | `0x80000000` |

The actual manual flash-output routine is `0x7978e8..0x797924` (end exclusive): it emits the literal `MANUAL FLASH OUT` (string VA `0xd73880`), obtains the CaptureManager PL object, and tail-calls `0x786300` at `0x797920`.

At `0x786300..0x786344` (end exclusive), the original instructions write through native field writer `0x77cee0`, with the final write tail-called at `0x786340`:

```text
FLASH_TRIG_DISABLE_XTRIG = 1
FLASH_TRIG_MAN_RELEASE = 1
FLASH_TRIG_MAN_RELEASE = 0
```

The neighboring flash setup at `0x786230..0x7862fc` writes delay, enable and XTrig-related flash control. The presence of `DISABLE_XTRIG` in this output register must not be read as a PC-socket direction switch: the inspected routine uses it while generating a manual output pulse, and no input-direction contract was identified.

The separately named external inputs have their own status and interrupt descriptors:

| Name | Descriptor VA | ID / register offset / mask |
| --- | --- | --- |
| `MULTI_CON_STATUS_XTRIG` | `0xf5a638` | `0x8e / 0x63 / 0x20` |
| `INTERRUPT_1_MULTI_CON_XTRIG` | `0xf58e78` | `0x40 / 0x0c / 0x80` |
| `INTERRUPT_MASK_1_MULTI_CON_XTRIG` | `0xf590d8` | `0x57 / 0x10 / 0x80` |

Native integration-test text explicitly describes `MultiConnS1`, `MultiConnS2` and `MultiConnXTrig` as returning `0:closed, 1:open` (strings `0xb77a58`, `0xb77aa8`, `0xb77af8`). The property-to-capture wiring is documented in [IQ4_LV_EXTERNAL_SYNC_REVIEW.md](IQ4_LV_EXTERNAL_SYNC_REVIEW.md). This is evidence for MultiConn inputs; it does not identify them as the separate rear PC flash socket.

## What remains unknown

- No inspected descriptor or handler establishes independent external voltage/contact sensing on the rear PC flash socket, a flash-socket input interrupt, or a bidirectional pin-mode switch.
- A readable flash-output register would only prove register readback unless its contract explicitly says that it measures the connector's external level. It would not establish an input circuit.
- The physical mapping of these named internal nets to each connector has not been derived from a schematic here. In particular, `FLASH_TRIG`, `XTrig` and `MultiConnXTrig` must not be treated as interchangeable because they share the word “trigger.”
- Without the relevant schematic or hardware interface specification, this review cannot identify an output transistor, isolation arrangement, pull-up, allowable external voltage, or a usable return sensing path. No assumption about those parts is needed for the software finding above.

Scope was the original User's relevant strings, register descriptors, manual flash-output routine, adjacent flash setup, and the already traced MultiConn input route. It was not an exhaustive GPIO or FPGA audit. The evidence supports keeping the known external synchronization connector as the current implementation path; the rear PC socket conversion remains unproven.

## Reproduction

With the exact input above, from the repository root:

```sh
build/native-audit-env/bin/python analysis/firmware/manual_white_balance/backend/disasm_local.py 0x7978e8:0x3c 0x786300:0x44
```

ELF-mapped window hashes checked independently by the parent reviewer:

| VA:length | SHA-256 |
| --- | --- |
| `0x7978e8:0x3c` | `b235f3efac96c8131aed89b10df9fe5aa18878aa82427592d1cd844d58bcea06` |
| `0x786300:0x44` | `5ba664709d18c1a8ec54c8e856986e7cc34443bb4b0fee8b5a85ff6ce065aed0` |
| `0xf5f338:0xc0` | `0f23ee3319d4993cf22dd5f62a4740a717b629e4609d501c332a12c247c46c9a` |
| `0xf5a638:0x20` | `2c6f8b96fe641b6e69603c6bbe6850d4ec00239cbcdc4d3f0df651c6904f5a64` |
| `0xf58e78:0x20` | `c0b1118e051707c8bb2ac4dd58e978f6ed8a3d311396b97e5ef7cbd5256bdd44` |
| `0xf590d8:0x20` | `4a06cf44b60249d8d412990a40b81d3e0113ca02818249907f427d8fde0a2dec` |
