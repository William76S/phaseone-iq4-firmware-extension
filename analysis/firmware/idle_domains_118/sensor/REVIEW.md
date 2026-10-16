# Sensor standby and wake: incremental idle-power audit

2026-10-17. Exact original User application only; no camera access or production
changes. Reproduce with `python3 analysis/firmware/idle_domains_118/sensor/inspect_sensor_idle.py`.
The script uses the Python standard library, rejects another stock input, and
verifies 21 direct call destinations, five instruction conditions, three sensor
virtual-table slots and the relevant register descriptors. Its result is
[SENSOR_IDLE.json](SENSOR_IDLE.json). Addresses below are original ELF virtual
addresses; descriptive function names are analysis labels, not full source code.

## Result

**The original application already requests sensor power-down after ordinary
capture and LV exit. No additional sensor clock that is definitely left on by
mistake has been identified.** The current CPU idle criterion does not include
sensor state, so its successful 533 MHz readback cannot prove the sensor is off.
Conversely, a hot case does not prove this native power-down failed.

This extends [the earlier audit](../../idle_power_111/native_power/REVIEW.md)
with the actual completion conditions and sleep/wake ordering. Sensor sleep,
sensor power-off, PL ownership release, and whole-system suspend are different
operations.

## Actual capture-to-idle path

| Stage | Bound condition and action |
| --- | --- |
| Preparation | `0x79ca50` cancels `CM+0x1940` and tests sensor-prepared byte `CM+0x8116`. If false, it enters `0x79c950`. The normal capture handler repeats this check at `0x79cd24` and calls preparation at `0x79d250` before the stage plan. |
| Power-on | `0x79c950` asserts input reset through `0x782228`, then calls `0x79c748(true)`. The latter submits a control list to `CM+0x20b0`: ID `0x41c=0`, ID `0x41a=1`. It waits up to 200 ms for the power-ready event, then sets `MASTER_CTRL_SENSOR_REF_CLK_RESET` ID `0x150=0`. These platform IDs have not been independently assigned individual rail names here. |
| Additional ready requirement | Hardware-class helper `0x44dc84` is true for class values 30, 31, 32, 33. These enter the GTH power-good wait in `0x79c9b8..0x79ca24`, using register ID `0xe6`, positively named `GTH_SENSOR_FRONT_END_STATUS_PWR_RX_GOOD`. The current device's class was not read in this audit. |
| Completion retaining sensor | `0x79cfa8..0x79cfc4` first checks `CM+0x8112`. A nonzero value skips this power-release branch. Earlier LV evidence binds it to native LV resume intent/history, so globally clearing it to save power would interfere with LV restoration. |
| Ordinary completion release | When resume intent is zero and sensor-prepared is nonzero, hardware classes above schedule the deferred timer for 1000 ms at `0x79d128..0x79d134`; the other branch immediately stops that timer and powers down at `0x79d278..0x79d298`. |
| Timer completion | `0x79cf1c..0x79cf48` checks sensor-prepared, stops the timer, asserts input reset, calls sensor power-off, then clears `CM+0x8116`. It is dispatched through the native CM callback. |
| Power-off | `0x79c748(false)` asserts reference-clock reset first at `0x79c8dc..0x79c8e8`, then submits ID `0x41c=1`, ID `0x41a=0`, waits 7 ms, and clears software power bookkeeping (`CM+0x8111` and a global byte). This window has no demonstrated independent physical off readback. |
| LV exit | A native LV-thread tail at `0x79e744..0x79e764` powers down and clears prepared. The stop/wait routine `0x79e838..0x79e8a4` first waits on the native LV-running event, then performs the same release if prepared. A stopped screen is therefore not a substitute for completing native LV cleanup. |

The power-on timeout path logs `Sensor power ready wait timed out (200ms)` and
joins the normal post-wait bookkeeping path. The ready/power flags are useful
software diagnostics, but not independent voltage measurements. In particular,
the prior `Working=PL=PL_MGT_EN=0` software condition cannot be upgraded to a
claim about sensor rails.

## Sensor sleep is already part of capture timing

The IMX211, IMX461 and IMX411 sleep routines are at `0x813674`, `0x818f10` and
`0x81f9dc`, respectively. Their exact virtual-table slots are bound in the
script. IMX411's implementation changes multiple sensor-register shadows and
submits writes through `0x80e9a4`; it also controls platform ID `0x41d` and has
ordered delays. These are real operations, rather than trace strings alone.

The new caller trace is `0x79c15c` / `0x79ba78` / `0x79badc` → `0x786080`:

- Sleep first invokes the sensor's `vtable+8(true)`, then, when requested by its
  caller, releases the named `IQ4PowerManager` client through `0x8ca708`.
- Wake requests that resource through `0x8ca888`, calls native PL setup
  `0x785ef0`, then invokes `vtable+8(false)`.
- Capture wait/abort paths use that ordered wrapper. Bypassing it with a sensor
  register or shared clock write would bypass native ownership and readiness.

This establishes actual wiring of sensor sleep into capture. It does not prove
which sleep branch the user's last shot used, nor that the sensor remains in a
powered sleep state during ordinary five-minute idle.

## Safe next improvement

There is no justified production power mutation from this evidence alone. First
observe the prepared/power/LV flags alongside Working/PL/GTH states and native
on/off/timeout transitions. Prefer cached software observations; reading PL
registers for every diagnostic sample could itself require power or block
power-off. Persistent `prepared=1` with no native work or LV would be a concrete
lead to trace, not authorization to clear it.

Do not change `BlackControl`, black-reference generation/reuse, sensor bias,
reference-clock reset or sleep timing for this optimization. The retained
`0x6a94ac..0x6a95bc` evidence shows BlackControl is derived from the original
black-reference settings. Complete native capture/Black Ref, compression and LV
cleanup must precede any new power-down decision. No R5 firmware behavior,
physical rail state, temperature change or power saving was measured here.
