# Native IQ4 idle power actions

This is a static review of the exact original `P1Linux_6.03.21.bin` User application, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. No camera operation, production modification, or FPGA programming was performed. The scope is normal original idle operation, not the extension's Always On mode.

## What the application actually requests

The original application already has power-saving actions below the display layer. They are not merely labels called “Working” and “Idle.” However, their existence does not establish that a particular camera reached them, that a power rail actually went down, or how much heat they save.

| Component | Exact application evidence | Meaning and limit |
| --- | --- | --- |
| Working/Idle coordinator | `0x8ce634` calls `0x8cea5c`; settings are read by `0x8ce9e8` | Working requests PL first (`0x8ceb10`), then PL_MGT_EN/GTH (`0x8ceb6c`). Idle releases GTH (`0x8ceba4`) when HDMI is unused, then releases PL last (`0x8ced98`). |
| PL worker | Requested-state dispatch `0x78c020`; on `0x78c238`; off `0x78c33c` | These are real worker actions downstream of the ownership API. They should not be replaced with an unconditional register write. |
| PL power release | `0x78c410` → `0x8cf5c4`; `0x78c474` → `0x8cf604`; both pass node `0x45` | Wrappers use original strings `pm_request_node %u` at `0xdb73a0` and `pm_release_node %u` at `0xdb73b8`. Original trace names this `NODE_PL`. The release is a PMU request, not direct evidence of the physical rail state. |
| PL access barrier | `0x78c390` → `0x8d0be8`, timeout 10,000 ms | Sets atomic inhibit bit `0x400` and waits until no remaining access count is present. Timeout logs `Unable to poweroff` and skips the release and reported off state. Real users of PL must finish first. |
| PL resume | `0x78cd6c`, `0x78ce40`–`0x78cfb8`, then `0x78c238` | Enforces at least 100 ms since recorded power-off. Depending on original configuration, requests PMU before the FPGA loader or runs the loader directly; checks power-good. Restores register setup, compares version registers, clears the access inhibit through `0x8d0ba0`, then publishes ready via `0x8cb66c`. |
| GTH enable | Main construction `0x41d464`; API off `0x8cd27c` | The API is named `PL_MGT_EN`. Its off path calls the hardware control's off operation. Hardware-profile paths bind either MIO pin 66 (`0x441ec0`) or an I/O expander bit 3 (`0x4422a8`); `0x7b1468` shows the latter set/clear path. This does not decode individual internal GTH PLL controls. |
| Sensor deferred power-down | Timer scheduling `0x79ca98`; handler `0x79cf1c`; `0x79cf40` → `0x79c748(false)` | There is a separate approximately 1,000 ms delayed sensor off path. It is not proof that every PowerManager Idle transition powers off the sensor. Capture/Black Ref state controls its lifecycle. |
| Sensor clock/input resets | `0x79c8e4` sets ID `0x150`, `0x79c8e8` → `0x77cee0`; `0x782228` writes ID `0x153` | Original descriptors `0xf5f518` and `0xf5f4d8` name them `MASTER_CTRL_SENSOR_REF_CLK_RESET` and `MASTER_CTRL_IMAGER_INPUT_RESET`. This proves those register writes, not whole-ISP clock gating or a particular power saving. |

## Conditions that can retain power

- **Other clients:** `0x8ca708` removes only one registered client bit. At `0x8ca7e8`–`0x8ca84c`, the API computes whether it was the last owner before dispatch. Releasing the PowerManager's PL ownership does not force every other client off.
- **HDMI:** `UseHdmiOverlay` or `UseHdmiLiveView` makes `gth_needed = working || hdmi`; Idle therefore retains the coordinator's GTH ownership when HDMI needs it. Ethernet is governed by its separate setting, rather than automatically disabled at Idle.
- **Debug skip:** PLThread member `+0x1e9` skips normal PMU power cycling. Its constructor input is read at `0x41d3ec` with file/configuration ID `0x21`; the exact descriptor at `0xf56648` names `doNotTouchPlAnd10g`, described as a debug file created after PL and 10G are brought up. The script records this descriptor. Its presence on the user's camera has not been checked.
- **Access-drain failure:** PL power-down can fail its drain barrier. The worker then returns without performing PMU release. There is no basis here for ignoring that barrier.

The original Working resource has a timed last-client grace period. Existing evidence in `../../low_latency_preparation_96/IQ4_NATIVE_IDLE_POWER_REVIEW_711.md` binds the default WorkingTime to 10,000 ms. This grace, the separate sensor deferred-off timer, and whole-system suspend are different mechanisms.

## What can be optimized next

The useful next measurement is whether normal idle reaches these paths: Working owner mask, PL owner mask and requested/actual state, GTH state, HDMI flags, access-drain result, and the debug skip setting. Compare power/current with and without the observed owners. That separates an unnecessary persistent owner from a native idle state that still consumes power in Linux/PS, memory, display or other always-powered components.

No result here justifies rewriting FPGA logic, bypassing RAW/Black Ref owners, disabling thermal protection, or assuming the entire SoC powers off when Idle is reported. Internal ISP/PLL clock gating, Igloo rail state, actual PMU response on this camera, and a measured temperature/power benefit remain unverified.

## Reproduction

Run `python3 analysis/firmware/idle_power_111/native_power/inspect_native_power.py` from the repository root. The script rejects any other input identity, emits bounded code windows and named register descriptors, and verifies 13 direct branch destinations. `NATIVE_POWER.json` contains the original bytes and per-window hashes; it is static evidence, not a hardware test result.
