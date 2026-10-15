# Stock Boot: idle power evidence

Static analysis only, 2026-10-16. No camera access, runtime command, register write, firmware modification, rootfs mounting or new rootfs copy. Reproduce with `python3 analysis/firmware/idle_power_111/boot_power_probe.py`. Exact offsets and original script lines are in `boot_power_evidence.json`.

## Result

There are existing CPU frequency, system suspend, clock and PMU interfaces worth measuring. This does **not** establish that FPGA switching causes the reported heat, that any clock is currently unnecessarily running, or how much power a change would save. Screen blanking, ordinary application inactivity, CPU idle and system suspend are separate states.

| Layer | Exact stock evidence | Implication and limit |
|---|---|---|
| CPU idle | Kernel config line 437: `# CONFIG_CPU_IDLE is not set`; lines 65–70 enable tickless idle. Both DTs still describe `cpu-sleep-0`, with 300 µs entry, 600 µs exit and 10000 µs minimum residency. | The Linux cpuidle framework is absent. A DT deep-state declaration does not itself enable it. **This does not mean idle CPUs busy-spin or cannot execute architecture-level WFI**; shallow architecture idle and system suspend remain separate. |
| CPU frequency | Lines 442–461 enable CPU_FREQ and CPUFREQ_DT, with userspace as the sole built/default governor. Other ordinary governors are disabled. | No compiled ondemand/schedutil policy. Actual rate, current governor and private control remain unknown. This is a useful first measurement, not proof the CPU stays at full speed. |
| CPU operating points | Both DTs advertise 1199999988 / 599999994 / 399999996 / 299999997 Hz; each has 1000000 µV and 500000 ns latency. | Approximately 1.2 GHz / 600 / 400 / 300 MHz are described. Same advertised voltage means this table does not establish voltage reduction. Frequency changes could affect image/UI latency and must not be applied without measuring activity and restoring the original policy. |
| Suspend and runtime PM | Lines 407–425 enable SUSPEND, PM_SLEEP, PM_AUTOSLEEP, PM, PM_CLK and generic domains. Lines 468, 484–485, 3381–3382 enable PSCI, ZynqMP firmware/debug, ZynqMP power and PM domains. | Framework and firmware interfaces exist. No evidence that the camera's screen-off menu actually enters suspend or that all drivers safely resume. |
| PL clocks | CONFIG_XILINX_FCLK and COMMON_CLK_ZYNQMP are enabled. Both DTs mark `/fclk0`–`/fclk3` okay, referencing clock IDs 71–74. The second DT's PL top-level node consumes fixed clocks named for sensor data/reference, HDMI and shared AXI buses. Nominal fixed-clock nodes are 100 / 297 / 148.5 MHz. | DT presence is not an actual enable count or gating measurement. Fixed clock nodes are descriptions; editing these frequencies does not implement hardware clock division/gating. Shared clocks must not be gated based only on screen or LV state. |
| PL domain management | `/firmware/zynqmp-firmware` provides SMC and one-cell power domains. PL top-level and video PHY nodes have no `power-domains` property in the second DT. Stock scripts separately request/release PL node 69 and expose direct PMU power/load operations. | There is an explicit vendor PL management path, not evidence of automatic per-device runtime power saving for those PL nodes. Lack of the DT property does not exclude private MMIO/PMU control. |
| Thermal handling | CONFIG_THERMAL is disabled. | This only describes the generic Linux framework. It does **not** imply missing camera thermal protection; preserve all original vendor temperature and shutdown handling. |

## Concrete original interfaces, not instructions to execute

Original rootfs `/p1/scripts/pl.functions`, SHA `681f230e6bfc264b205bcfaf4de5ebd2e5eef91786d07fcb606095edf48a9790`:

- Lines 36–72: firmware debug interface, R5 wake/power-down workaround, node 69 release/request retries.
- Lines 75–83: FPGA manager programming after power request.
- Lines 104–117: reserved-memory PL load through `/sys/kernel/p1/pm_fpga_load`.
- Lines 125–131: PMU read/write helpers and PL power bit 23. These are whole-domain operations and **were not executed**.

`bring-up-pl-and-sfp.sh`, SHA `582e65146cdf41a7ff2f489d4953022863f2e89b3b174fb72039514257dc7e76`, contains the same bring-up contract. `10g-network-script.sh` invokes it only in its debug-file branch. These scripts demonstrate available load/debug plumbing; they do not establish a safe idle/resume contract, nor show that the debug branch runs normally.

Original User contains PmuManager and TryLoadPl.pmu_direct strings; the root agent's User call-chain analysis must establish their actual lifecycle. Bounded inspection found no `cpufreq`, `cpuidle`, `scaling_governor`, `scaling_setspeed` or `/sys/power/state` tokens in that User, or in the surveyed rootfs ELF and small `/etc`/`/p1` text files. This is not proof no private frequency policy exists. The sampled static bootargs contain no `clk_ignore_unused`; live boot arguments were not read.

## Next measurement boundary

Use only an already authorized device diagnostic owner and an established Linux read channel. Existence/accessibility of the following runtime nodes is **not** established by this analysis. The probe provided here never reads them or connects to the camera.

1. Compare exact stock Original non-LV screen-on idle versus screen-off idle, with the same card/link state and stabilized ambient conditions. Record input watts/current, original camera temperature readings and wake/capture latency. Repeatable watts are more useful for attribution than touch temperature alone.
2. Read CPU policy (`/sys/devices/system/cpu/cpufreq/policy*/scaling_driver`, `scaling_governor`, `scaling_cur_freq`, `scaling_available_frequencies`, `scaling_min_freq`, `scaling_max_freq`) and deltas of `/proc/stat`/`/proc/interrupts`. These distinguish rate/activity from simple screen state. Missing cpuidle sysfs is expected to be possible and does not show lack of WFI.
3. If already mounted and readable, inspect `/sys/kernel/debug/clk/clk_summary`, `/sys/kernel/debug/pm_genpd/pm_genpd_summary` and device `power/runtime_status`, `runtime_active_time`, `runtime_suspended_time`, `control`. The kernel contains `clk_summary` at kernel+`0x9a3870` and `pm_genpd_summary` at +`0x9b81f8`; symbol presence alone is not proof nodes exist at runtime.
4. Read `/sys/power/state`, `/sys/power/autosleep`, `/sys/power/mem_sleep` if present, and existing kernel suspend entry/exit logs. Reading supported modes does not mean suspend has happened. Do not write `mem`, autosleep, raw PMU requests or clock controls during this measurement phase.
5. Correlate known native sensor/PL idle transitions with shared-clock usage and power. Only then evaluate a bounded native idle policy or individual clock gate with DMA/AXI quiescence, in-flight save/capture guards and a verified wake sequence. Whole-PL power removal, bitstream alteration and kernel deep-idle changes are broader work requiring their own recovery and lifecycle proof.

No watts, degrees, CPU residency or heat-source fraction has been measured. No proposed optimization is implemented or device-accepted by this review.

## Input identity

- Original FWR: `a52758ffb163023e5323297e450450f91002175b69bed7590fe2cd037c2ab300`.
- Boot_4.00.13.bin: `7a3a3d6f62c61e7d627a9f55d844d74be9111b26eb7a7fa42f5bdd7be7dabe9e`.
- Kernel partition Boot+`0x97400`, 13881352 file bytes: `b3e801100db33beeae16213f909e51c0be83b3955b56519497a36899b7feb042`; partition record complement and ARM64 magic verified.
- Embedded config gzip Boot+`0x891de0`; complete decompressed config hash and selected source line numbers in JSON.
- Original User: `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
- DT Boot+`0x86430`: `e084f1bbe9bb3161449f68813c019c773c7a0e6862c8bc278199f12f60a80224`; DT Boot+`0xdd4440`: `7158b89a3c1308093dcb506f5ea4f5785b8a0ac6c37e920b6e4fd0f776411b10`.
- CRC-validated ext2 rootfs: `2ca2a497fb22cb3b16009f5dab2aad1f744982aaafb6c928ac688c0a3f9dbccb`; inspected in memory only. Separate squashfs and live filesystem contents were not independently surveyed here.
