# CPUFreq request backend

`backend.h` and `backend.cpp` implement the frequency-request part of the optional power policy. The caller owns the POD state, serializes every call and decides when camera work permits a lower request. This backend does not infer idle, create threads, modify governor or limits, control voltage, disable thermal protection, or access a clock register.

## Admission and original state

`prepare` reads fixed attributes under `/sys/devices/system/cpu/cpufreq/policy0/`. It may use `/sys/devices/system/cpu/cpu0/cpufreq/` only if every inspected policy0 attribute is absent; a partial or inaccessible policy0 is an error. The selected path is retained for the session. Required readable attributes are:

- `scaling_governor`, which must be exactly `userspace`, and `scaling_driver`;
- `scaling_available_frequencies`, `scaling_min_freq`, `scaling_max_freq`, `cpuinfo_min_freq`, and `cpuinfo_max_freq`;
- `scaling_setspeed`, `scaling_cur_freq`, and `cpuinfo_cur_freq`;
- `related_cpus` and `cpuinfo_transition_latency`.

The exact stock Linux 4.19 Image returns `policy->cur` from `scaling_setspeed`; it does **not** expose the saved userspace request. `show_speed` at kernel offset `0x595060` loads `policy+0x3c`. By contrast, `cpufreq_set` stores its requested value through the pointer at `policy+0x58`. The callback table and instructions are reproduced by [probe_setspeed.py](../../../analysis/firmware/power_policy_117/probe_setspeed.py) and recorded in [SETSPEED_BOOT_AUDIT.json](../../../analysis/firmware/power_policy_117/SETSPEED_BOOT_AUDIT.json). Exact recovery of the original hidden userspace request is unavailable through this interface.

Two complete snapshots must agree on metadata and the initial visible `scaling_setspeed` value. Both frequency reports must be stable within 1% (at least 1 MHz tolerance), positive, at least half the initial visible value and no more than 1% above it. The accepted restoration snapshot is RAM-only and must not be discarded while `restore_needed` is nonzero. A separate `observed_valid` snapshot retains complete readable policy information even when the governor or frequency range is unsupported. It permits display only: `snapshot_valid` remains false, no thread is admitted and no write is authorized. Missing attributes, an incomplete table, contradictory bounds or excessive latency prevent all writes.

All numbers are unsigned decimal with a strict trailing-whitespace check. Frequency is capped at 10,000,000 kHz, lists at 64 distinct frequencies and CPU IDs at 0..63. Related CPU lists must contain CPU0, use the standard whitespace-separated form and contain no duplicates. Transition latency must be 0..10,000,000 ns. These are admission bounds, not a device frequency table. Unsupported forms remain disabled.

The candidate is the greatest available frequency below the initial visible value, inside the policy limits, and at least half the initial visible value. No device-tree OPP or platform frequency is hardcoded. The backend also finds the first permitted table entry at or above that initial visible value: this is the possible policy report when the stock relation-L target is canonicalized to an OPP. If either candidate is unavailable, admission remains disabled.

The admission write sends the initial visible value back to `scaling_setspeed`. It may change the hidden userspace request even when actual hardware performance stays unchanged; it is not a byte-exact restoration of all kernel governor state. The hardware report must remain within 1% of its initial value. Visible and policy reports may match the original observation, the permitted canonical OPP, or the initial hardware report. For example, visible 1,066,666 can canonicalize to policy 1,200,000 while hardware remains 1,066,666. Admission does not test the lower frequency.

## Lowering and restoration

`set_low` verifies policy metadata and known visible state twice before writing the selected lower request once. The hardware report must decrease by more than the 1% tolerance and remain at least half its initial value. A first successful lower hardware report is retained; later lower hardware readings must remain within 1%. Visible and policy reports must match the requested lower OPP or the hardware report. Stock `__cpufreq_get` can synchronize `policy->cur` to hardware and queue policy work, so these readbacks need not equal the number just written. A locked frequency, unexplained visible state or unexpected hardware movement disables further lowering. A failed low transaction makes at most one guarded restoration attempt.

`restore` writes the captured initial visible value at full kHz precision. It does not substitute a maximum OPP or a rounded MHz display. No write can exceed that initial visible value. Success requires the original hardware report within 1% and a known original/canonical policy report, and clears `restore_needed`. It establishes restored observed hardware performance, not recovery of the unreadable original userspace request. A restoration pre-read, write or readback failure remains explicit as `RESTORE_FAILED` and is not retried on subsequent calls. Disabled sessions cannot lower again even if guarded restoration succeeds.

Before each write and during readback, metadata must match the snapshot: governor, driver, related CPUs, limits, table and transition latency. An unknown visible state or a metadata change produces `EXTERNAL` and stops further writes, including restoration, preserving changed thermal limits or another governor. `restore_needed` can remain set, meaning initial observed hardware performance has not been verified restored. Another actor can change the hidden request while leaving the same visible frequency; this interface cannot detect such a change, establish exclusive ownership or restore that unreadable value.

Sysfs does not provide an atomic compare-and-write transaction across these attributes. Repeated checks detect observed changes and the kernel still enforces its current policy limits. They cannot prove that no external writer raced between the final read and write. This backend must not be described as acquiring an exclusive kernel frequency-policy lease.

## Bounded I/O and integration

Only `scaling_setspeed` is opened for writing, with `O_WRONLY | O_CLOEXEC`. A decimal request plus newline is sent in one syscall. Short writes and interrupted writes are not appended or retried. Reads have fixed buffers, at most four open attempts and at most 32 read attempts. A failed close is an error; close is not retried.

Each post-write verification has at most three complete readbacks. Between readbacks there is one sleep of the reported transition latency clamped upward to 1 ms; the accepted maximum is 10 ms. Thus normal verification adds at most 20 ms of deliberate waiting per transaction. Interrupted sleeps fail the transaction. There is no unbounded retry loop or periodic work in this module.

`init` is for a new object or one whose restoration obligation has already cleared. `prepare` refuses to overwrite an existing snapshot. Callers must call `restore` before relinquishing their active policy session, and must inspect both its result and `restore_needed` before presenting restoration as complete. The runtime must arrange early restoration before performance-sensitive camera work; this backend alone cannot establish that all capture, RAW, Black Ref, LV, media, DMA or original native owners are covered.

## Validation

`test_backend.cpp` uses a syscall stub and verifies runtime table selection, the stock policy-current readback, canonicalized policy versus rounded hardware, restoration by the original visible input, unsupported-but-readable observations, absence and incomplete fallback, invalid bounds/tables/numbers, interrupted and short reads, locked frequency, delayed readback, short/interrupted/failed writes, close failures, observable external changes and failed restoration without repeated writes. The stub rejects every write path other than `scaling_setspeed` and asserts that writes never exceed the initial visible value. Runtime tests verify the three separate visible/policy/hardware display values, including unavailable admission with readable information.

The backend passes host AddressSanitizer/UndefinedBehaviorSanitizer tests and independent AArch64 Linux compilation. These are host checks. They do not establish device frequency transitions, complete early camera restoration, power savings or hardware acceptance.

The exact stock Image is authoritative for readback semantics. General Linux documentation must not be used to claim that this Image exposes the hidden userspace request.
