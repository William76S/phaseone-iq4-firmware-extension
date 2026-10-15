# Current extension idle-path review — 7.1.17

Scope: static read-only review, 2026-10-16. No camera/Windows/card access, measurement, production edits, build or deployment. User reports factory firmware is also warm: extension findings below **cannot explain factory idle heat by themselves**. No claim of measured wattage, temperature, FPGA clocks, rail current, or actual CPU wakeup count.

Bound release: P1Linux/IQ 7.01.17, System9.01.17. User SHA256 `5b00d6cd5a97421ecaa6c3ad0637f7e42ac382849d6c3d8d80418fab08d4a0c0`; FWP SHA256 `47f85a4a7c307ab6a8ed0c3a3621da04d042e29526c0c790d40f945d5099d311`. Sources below are selected by current recipes; source identities and recipe roles are in extension_idle.json.

## Findings

| Path | Ordinary idle/off behavior established from source | Consequence and limit |
|---|---|---|
| Standby interface wait | `low_latency_preparation_96/runtime.cpp:497..583` checks original owner/pins, then always uses native `0x71384c` with `may_request ? 1 : 500`. With mode 0/Original, transaction 0, no maintenance, and NULL events it loops internally at a 500 ms wait. Cold mode is0. | About 2 timeout opportunities/s even if Always On was never used; finite polling rather than original supplied timeout. No prepare request is sent in mode 0: `setbool(...+0xe0,true)` only after mode 1/environment/idle checks. CPU wakeup opportunity does not prove FPGA activity or native Idle blocked. |
| JPEG/replay worker | `capture_capacity_70/storage_runtime.cpp:950..989` always caps accepted native JPEG worker wait to600 ms, even with no pending. Pending is atomic and native card notifications do not enqueue to this worker. | About 1.67 timeout opportunities/s if original timeout is0 or≥ 600. No pending => no scan/card lease/render, only identity/maintenance/pending checks. The poll was added intentionally to avoid missing later cold-scan requests. |
| Video, after first Start | `f4_video_clean_77/control.c:59..94` lazily allocates/starts session only on Start. `session.c:111..139` keeps worker alive whenW_IDLE, reads native clock and waits. `f4_native_source_02/thread_calls.cpp:27` uses fixed100 ms FUTEX_WAIT_PRIVATE. | About 10 timeout opportunities/s after one recording session, including after mode Off; none from this thread before first Start. In idle/off, no encode/MP4/card action and no periodicUI post (the200 ms post condition requires video-enabled/preparing/recording/stopping). Normal stop detaches frame observer, fences slots, destroys encoder, closes output and returns UI-owned card requests/activity. Hold may retain ownership deliberately. |
| Melody, after first playback | `melody_99/runtime.cpp:104..128` worker loops until closing; with no command calls backend.rest(20 ms). Start lazily creates; Stop merely changes atomic command/status. `native_backend.cpp:209` rest calls original sleep. | About 50 timeout opportunities/s after using melody, even afterStop/menu departure; no worker on cold boot before Start. It is not continuously sounding or invoking FPGA imaging. Exit / shutdown joins it via lifecycle. |
| JPEG cold rebuild | Active current implementation is`double_exposure_gallery_78/gallery.cpp` including`stock_jpeg_gallery_55/cold_scan.inc`, not59's synchronous ctor scanner. Binding/card refresh onlymarks pending. The existing JPEG worker drains ≤4 candidates periteration, exact current directory only. | Pending can hold short-lived card lease across read / probe batch; temporarily unavailable card/directory returns 3 and retries after native wait. Persistent lack of ready condition could repeat activity; success/absent card retires copied work. No evidence it continues scanning indefinitely when pending 0. |
| IQP JPEG | `tether_jpeg_97/router.cpp:159..168`: up to120×500 ms retry onlyinside an actual photo job whenIFM busy. | Active-transfer latency/work, not an always-on idle loop. No extra permanent tether thread introduced here. |

The rates above are derived from requested timeouts, not observed scheduling: real native events, interrupted calls and work durations change actual wakeups.

## Card/power and native Working distinction

`capture_capacity_70/storage_runtime.cpp:577..612` registers two namednative clients on existing XQD/SD owners. **Registration is not a persistent request bit**. Card requests occur in prepare_route/gallery/write paths; owned request release is explicit `0x8ca708` plus reread mask. In normal gallery leave, `active` and lease state are released; no pending => no cardenter. Formatting guards additionally rejectdisabled / maintained cards.

Movie card requests are only acquired on Start via `movie_binding.c` and `f4_card_acquire_64/card.c`. Normal finish closes directories before releasing precise owned request bits; errors with unproved cleanup retainHold rather than clearing unknown owners. The worker's continued100 ms idle wait does not itself reacquire a card.

`native_activity_01/activity.c` is an extension atomic actor / owner gate; it contains no original PowerClient or hardware call. It must not be equated with original camera Working or FPGA busy.

Original mode does not extend mechanical sync wait: `iq4_standby_snapshot_wait_96` delegates unchanged timeout whennot exactly scoped. Power gate returns 1 immediately if standby untouched; manager wait uses100 ms only when power / signal cleanup is deferred, otherwise passes original timeout. These paths preservefactory shutdown / thermal callbacks. Actual native Idle, power request mask and FPGA rail state on the user’s camera remain unknown.

## Controlled optimization candidates, no changes made

1. **Event-driven dormant melody worker** after first use, with explicit start / stop / closing wake and lost-wakeup-safe command epoch. Most frequent avoidable timeout in these paths; do not remove the real buzzer callback completion/retirement guard.
2. **Video indefinite/eventwait while truly Idle / Hold**, only timed wait during prepare / record / stop / UI poll need. Keep fence / owner handback and wake every transition. Not equivalent to killing thread / freeing observer.
3. **Original standby wait fastpath** whenmode 0, no transaction/body/maintenance/deferredcleanup: preserve native wait. Enabling Always On must explicitly wake the owner; simply restoring infinite wait would make menu changes stop working.
4. **JPEG explicitwake on pending publication**, allowing native wait when empty. Current600 mspoll prevents a real missed-notification case, so it cannot simplybe deleted without producer event / wake lifecycle.

These optimizations should reduce needless CPU wakeups, but neither staticcode nor their nominal rates establish a useful thermal improvement. There is currently no evidenced extension off path that continuously starts FPGA imaging; not observing one here is not proof that all hardware gates are inactive. Factory idle heat needs independent native power / FPGA / rail investigation.
