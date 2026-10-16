# Power diagnostics

This module supplies an opt-in, read-only measurement sampler. Since 7.1.22 its menu also exposes the separate [idle-frequency policy](../power_policy_117/README.md); that policy has its own switch and worker. It does not implement a CPU governor or change frequency, voltage, power domains, auto power-down, display timeout, RAW processing, Black Ref, card policy or capture settings.

System Settings → Power Diagnostics starts a bounded 180-second run. A single lazy pthread reads Linux counters about once per second. Stop requests cancellation and wakes its own futex; a shutdown or critical-temperature request permanently closes diagnostic admission for that application run. The worker finishes any already-started read, then exits. No recurring diagnostic timer remains after completion. A later explicit Start joins the completed thread before resetting its state. No log is written to card, persistent storage or the network. Last readings and peaks remain in RAM until restart; use Refresh to redraw the menu. The diagnostic menu deliberately does not post periodic UI events or acquire a native Working/power lease.

## Meaning of the observations

- CPU Load is aggregate busy time across online cores, excluding idle and iowait. App CPU scales 100% to one CPU; a four-core application can exceed 100%. Both display current / run maximum. CPU Average is the arithmetic mean of valid sampled intervals; sampling intervals are approximately one second, not a watt or energy estimate.
- Policy Frequency is `scaling_cur_freq`, a kernel/driver report. Hardware Frequency is the separate `cpuinfo_cur_freq` report when available; it is still not an external frequency measurement. Min/max uses the policy report. The driver and governor are read independently, so a missing policy is explicitly unavailable rather than zero MHz.
- Sensor Temperature includes the kernel's thermal-zone type label. Only thermal_zone0..3 are inspected. No temperature is inferred from storage-card telemetry and no absent sensor is called a CPU sensor.
- Capture active/total is active / total native capture-plan calls since Start. A scope wraps the existing original-plan delegation and balances on exceptions. This is not the number of saved photographs and does not cover every asynchronous RAW/Black Ref consumer.
- LV Draws counts validated LCD Live View draw callbacks since the last sample. It is not sensor-frame rate, HDMI cadence, or proof that an unseen tethered LV stream is off.
- JPEG queued/work/render is ordinary JPEG receipt count / card actor / private renderer phase. Actor0 idle,1job,2settings,3format. Renderer0 none,1producer,2late consumer,3preparation/cleanup/uncertain release. A producer timeout must not hide the remaining late consumer.
- Tether Jobs is pending assigned transfer / active worker / transport state. Transport0 none,1active,2unknown. Historical unassigned card-only capture observations are not network jobs.
- DE Workers is worker count / second-shot pending / pixel borrowers. A retained first-shot reference can occupy memory without consuming processing time.
- Unknown Owners is a bitmask:1card,2renderer,4tether,8DE,16video,32standby. Lock contention yields unknown; it never authorizes sleep or lowering frequency.
- Sample max / dropped is maximum wall time spent on one diagnostic collection / dropped publication count. It includes scheduling delays, not just sampler CPU time.

All component observations are independently sampled. The summary is not a global atomic idle or sleep-admission decision. Original native RAW/Black Ref processing, replay, DMA, PL/GTH owners and whole-system suspend are not completely covered. An apparently idle UI or a zero extension counter cannot authorize a future low-power transition.

## First device observation

On 7.1.21 (P1Linux 7.01.21 / System 9.01.21, 2026-10-17), on XF keep the normal XF configuration; on a non-XF setup use Original standby. Exit LV and allow pending saves to complete. Start collection, return to the normal capture screen for approximately 30 seconds, then Stop and Refresh. Record CPU Load, App CPU, Policy Frequency, Governor and JPEG queued/work/render first; preserve any unavailable status/errno exactly. No repeated capture sequence is required. A subsequent independent run can compare LV or a single normal JPEG save under the same supply and display conditions. Starting a run resets its samples and peaks.

The user-facing instructions are in [the 7.1.21 release note](../../../docs/RELEASE_7.1.21.md). This build is the measurement prerequisite for a future idle-frequency policy; it neither changes frequency nor proves that every high-power task has drained before suspend.

## Integration and lifetime

`ui.cpp` is called after the existing pinned System Settings construction in `melody_99/ui.cpp`. It copies verified original menu tables and checks the original UI thread and active page for actions. Title1271 is routed through the original language wrapper, with English and Chinese labels.

`telemetry.cpp` accepts only fixed bounded proc/sysfs reads. There is no write, mount, clock-setting or arbitrary path API. Parsing rejects overflow, truncated required fields, invalid counters and malformed data. Reset counters and CPU topology changes invalidate intervals.

`activity.cpp` consumes pure own-state getters. The getters in card storage, cached renderer, tether router and DE core do not normalize, cancel, release or follow native image/UI pointers. DE/tether inspection takes at most one existing POD lock attempt; missing observations are marked unknown. Capture and LV markers reuse current verified connections, with no new binary hooks. RAW pixels, parameters, original arguments and return values remain unchanged.

## Validation scope

Host tests exercise read-only calls, parse failures, counter resets, cancellation before thread entry, stop during sampling, finite timeout, no sampling while disabled, failed thread creation/join, retained late consumers and UI owner checks. Original instruction pins, complete source builds and package identity remain required. These tests do not establish real device frequencies, governor binding, watts, temperatures, a safe low-frequency state or successful camera sleep.

Before implementing a frequency policy, obtain actual low-load and active observations on this build. Then verify driver binding, an original-state snapshot and rollback, early performance restoration for every capture path including Black Ref, and complete ownership/drain semantics. Power savings require an external meter covering the actual supply path; this package reports Power(W) as not measured.

7.1.23的独立自动调频控制器使用多档动态策略，增加“待机档位”，并将计数命名为“降档／升档次数”；该采样器本身仍只读。操作和精确阈值见[7.1.23说明](../../../docs/RELEASE_7.1.23.md)。
