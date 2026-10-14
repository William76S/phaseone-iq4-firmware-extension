# Phase One IQ4 firmware extensions

Source-built extensions add external mechanical shutter standby, manual white balance, composition masks, JPEG card storage, native Dual EXP adjustment, two-shot overlay/compositing and internal H.264/MP4 recording. This repository does not contain the proprietary camera source. Extensions link into the exact User binary from XFSystem 8.02.0 / P1Linux 6.03.21; the package replaces User only.

**Current test build: 7.1.6 · 2026-10-15**, P1Linux/IQ 7.01.6 / System 9.01.6. Fixes the 7.1.5 playback thread defect. System Settings → Melody Test retains three finite single-tone excerpts, Stop and native alert priority; the existing original Buzzer thread now executes tones. Retains the 7.1.4 standby changes. Device acoustic and compatibility validation is pending. [Test procedure](RELEASE_7.1.6.md).

[7.1.6 firmware](../deploy/iq4_7.1.6/IQ4_7.1.6.fwp) · [Release](RELEASE_7.1.6.md) · [Installation and recovery](../deploy/iq4_7.1.6/README.md) · [Build](../BUILD.md) · [Contributor entry](AGENT_START_HERE.md) · [Manual WB guide](features/manual-white-balance.md) · [JPEG guide](features/jpeg-8k.md) · [Timing guide](JPEG_8K_TIMING.md) · [Known limits](KNOWN_ISSUES.md)

7.1.5 rebooted when playback was selected: a plain pthread entered a stock Igloo mutex that requires registered CThread state. 7.1.6 schedules notes through a resident event and executes tone calls on the existing original Buzzer thread, with verified thread identity, cancellation and delivery receipts. The defect is reproduced offline; the new package still needs device sound, stop and shutdown validation.

## Features

**Factory 8.03.3 compatibility:** Offline comparison found all 18 non-User IQ4 components and the entire XF package byte-identical to the 8.02.0 baseline. User and XShutter Code changed. Installing the existing extension replaces the newer User; it does not preserve its changes. This mixed configuration has not been camera-tested. Builds still require the exact 8.02.0 input; a 6.04.4 User port needs new interface/address verification. [Evidence and scope](../analysis/firmware/baseline_803_95/README.md)

- Delay Capture test: both original LV-properties and Camera/TechCam entries use a same-page numeric editor, Off / 1–30 seconds. Tap changes one second, hold repeats, Apply commits, and leaving without Apply does not. The separate XShutter delay is unchanged. [Operation and downgrade guide](features/delay-capture.md).
- Standby Mode test: Camera → Standby Mode → Original / Always On. Original is the default at every boot. An admitted external mechanical setup waits for a real sync and prepares again after a successful native capture and cleanup. Selecting Original cancels the owned pending wait and stops re-arming; an already-triggered photograph retains native readout and required Black Ref. Triggers during readout, Black Ref or re-arming are not guaranteed to be accepted. [Scope and interfaces](../tools/firmware/low_latency_preparation_96/README.md)
- Perspective Correction test: left LV building icon, tap to enable, hold to set focal length including105mm. Corrects new4K/24MP ordinary JPEGs after capture; LV remains an unwarped guide. Same-aspect cropping reduces field of view. RAM-only settings reset at boot; unknown pose/source or processing failure retains RAW.

- Manual WB: existing left-side LV WB entry or IQ Settings → White Balance → Manual. Temperature 2500–10000 K in selectable 10 / 50 / 100 K steps; Tint −30 to +30 in selectable steps of 0.1 / 0.5 / 1. Edit a draft, then press Apply. The original Custom3 selection is labelled Manual, and its current-WB icon shows K. Requires a color sensor with a valid native conversion table.
- Ratio Mask: LV toolbar toggle and blue enabled dot; long press for ratio/opacity. Includes landscape 17:6. Saved settings, zoom and adapted guides; display only.
- JPEG: 4K / 24MP, quality 100; XQD IIQ Only / JPEG Only / IIQ+JPEG and native SD primary/archive/overflow coupling. Paired deletion and standalone JPEG replay registration.
- JPEG tether test: fresh cached RAW renders 4K/24MP without requiring a card. Storage Setup → JPEG Size → Tether Transfer is read-only; native ACK proves queue receipt, not application save. In7.0.28, the empty-template workaround passed one 4K IIQ+JPEG capture; its naming cost and remaining limitations are described below.
- Dual EXP: up to +5EV through the original two-capture/fusion path. Base shutter/readout bounds remain; the gain frame no longer has the extension’s incorrect one-second cap. Effective JPEG Only requests an IIQ-containing output.
- Two-shot overlay: first shot becomes a reference, second ends a pair; optional **4K / 24MP** composite JPEG matching JPEG Size, originals follow ordinary output. RAW Only forces composite saving off.
- Video: LV toolbar arms video, shutter starts/stops, red recording border. XQD default, H.264/MP4, 764p/480p, no audio or camera movie playback.
- Chinese/English menus, titles, status and remaining-photo estimates with separate 4K/24MP observations.

Always On requires Electronic Shutter and Live View off, ordinary sensor operation, and no Frame Averaging, Dual EXP or conflicting capture tool. Waiting checks cancellation in 100 ms intervals before returning to native cleanup; this is not a 100 ms completion guarantee for exposure, Black Ref or shutdown. Thermal handling retains its immediate native path. Sustained operation and shutdown still need device tests.

## Capture One naming compatibility

The 7.0.28 IIQ+JPEG device test produced a valid **3840×2880 JPEG, 1,744,167 bytes**, alongside normal RAW. The receiver retained `.JPG` and extension property `0x012F00BE=JPG`, but Capture One 16.7.7.19's Phase One provider naming override changed the final suffix to `.iiq`, causing automatic catalog insertion to fail. The original was preserved; a separate `.JPG` copy displayed correctly in Capture One. [Host diagnosis](../analysis/firmware/jpeg_host_transfer/CAPTURE_ONE_EXTENSION_OVERRIDE.md) and [protocol boundary](../analysis/firmware/jpeg_host_transfer/IQP_FORMAT_SIGNAL_7_0_28.md).

The **temporary host configuration has now passed one real 4K IIQ+JPEG capture**: clear Format in the current session's Next Capture Naming panel, where Sample becomes `EmptyName`. The new `EmptyName.IIQ` and `EmptyName.JPG` saved with correct extensions and automatically appeared in the collection; selecting the JPEG displayed it. The user reported no error. The RAW was 119,652,878 bytes and the 3840×2880 JPEG 1,736,923 bytes. Base names become `EmptyName`; selecting `Name and Camera Counter` restores the previous naming, including its still-unfixed JPEG extension override. No firmware change or rebuild was made.

Repeated captures, JPEG Only, 24MP tether, cardless output, reconnection and failure/shutdown handling still need device tests. Standalone DE-composite transfer and historical standalone-JPEG enumeration through camera USB are not implemented. The earlier card-reader UI check showing 19 JPEG files is a separate import path.

## Cold replay and mode messages

The factory enumeration interface requires a directory: it checks and opens that path before reading entries. The extension previously appended `/*.*`, which prevented the cold scan from starting; the host mock incorrectly accepted it. The scanner now passes the current DCIM photo directory and filters JPEG entries itself. It also requires a live native search handle, since a failed open may return a nonzero status, and compares only the valid directory string and terminating NUL. [A real-directory regression with the old source](../analysis/firmware/jpeg_cold_scan_83/README.md) fails deterministically; the corrected source passes 34 scenarios. Busy-card retries, batches and registration after native rescans remain. It does not scan every historical directory. JPEG Only and DE composite replay after restart still need current-version camera confirmation.

JPEG Only still rejects native Dual EXP and Frame Averaging. The native 800×480 dialog reserved a left icon column and bottom-anchored text; hiding the icon did not reflow that layout or wrap the text. Existing panels and the 128×128 confirmation target are now repositioned, English uses three explicit lines and Chinese two, and the meaningless #000 footer is hidden. No child is attached twice; native projection, confirmation, closing and the mode restriction remain.

## Manual white balance

Open the original WB settings page and use its added Manual submenu, beside the existing WB mode selector. Manual in the mode list selects the former Custom3 slot; it does not open the numeric page. Apply in the submenu also selects Manual mode.

User photographs from7.0.12 showed the Manual label only, without the numeric page or K grid icon. Runtime validation rejected an existing registered extension branch, and the backend read the enum label at the wrong offset. The new checks model the final linked instruction and complete native DTO layout; a separate hook covers the WB grid cell. The revised UI still requires device confirmation.

The LV and IQ Settings entries share one draft and native backend, while each retains its own native menu objects. Arrow presses and holds only edit the draft. Each Apply activation submits one request to the original SettingsHandlers queue and shows Applying... while the native queue transaction runs. Applied means that the active WB and Custom3 values have both completed their typed setters and passed RAM readback; it does not acknowledge storage or prove restart persistence.

Every write requires an immutable private snapshot of the original Custom3 slot, active WB and selected mode. Backup, conversion or backend validation failures do not show Applied. The native conversion uses the sensor-specific factory tables and typed Custom3 properties, and source tracing connects it to LV, subsequent JPEG processing and as-shot WB metadata in new RAW captures. RAW pixels, Black Ref and calibration follow their original paths. Existing JPEGs and historical RAW files are not rewritten. The tint scale maps to the native internal displacement and is not promised to match Capture One or another camera's numeric scale. Achromatic, unknown or unusable tables show Unavailable; native WB controls remain. See the [usage and acceptance guide](features/manual-white-balance.md).

## 24MP processing and optimization

Storage Setup → JPEG Size → 24MP uses one whole-frame native ≤0.5 processing request. The float32 scale is approximately 0.39848. Source long edge must be ≥11320; 150MP Sensor+ does not qualify. Fresh ordinary captures require accurately retained RAW/mono caches; historical IIQ file loading remains unsupported. Exact geometry, native OOM checks, independent buffers and the complete consumer fence remain required.

Native completion rewrites its ROI extent to 14204×10653, differing from input 14204×10652. Submission and completion are checked separately. Failed or malformed results cannot bypass the consumer fence. Capacity preflight is conservative, not a measured memory peak.

The 7.0.10 optimizations apply to 24MP only: bounded NEON packing copies bytes 1/2/3 from each four-byte pixel, mono copies valid rows, and a nonrotated result exchanges independent pixel descriptors after the full consumer fence to avoid a final RGB copy. Rotated images keep bounded orientation conversion. Factory 4K packing, RAW decoding, calibration, Black Ref, native processing and JPEG quality remain unchanged.

JPEG Only retires the exact ordinary RAW only after every required JPEG closes and publishes. Failure, Black Ref, calibration and unknown identity are excluded. DE composites follow 4K/24MP selection, blending same-sized RGB into an independent first-image copy. Device image quality, dynamic range, Black Ref and speed need current-version tests.

A fully validated legacy v1 configuration value 1 loads as 4K without rewriting the record. A later successful save of 4K or 24MP uses the existing atomic save and backup procedure. 8K is retired from the current menu, ordinary production routing and capacity accounting; historical source and frozen evidence remain available.

## Timing and historical feedback

JPEG Size → **JPEG Timing** has 13 rows, including RGB/mono packing. It shows the most recent ordinary 4K or 24MP task with a frozen source mode. Changing the current selection does not rename the result; restarting clears it. 4K tracking observes an exact fresh ordinary receipt and native job without modifying the native request or pixel packer. Render includes decode/cache/processing/packing; do not add parent and child timings. Unobserved native 4K packing must not be inferred from a zero packing value.

After the 7.0.9 delivery, the user reported a working 24MP shot with 9781ms total, 6467ms render, 934ms decode, 216ms cache, 3843ms processing, 1058ms assembly, 2091ms encoding and 156ms write. These values were mapped in the old page order; installed identity, original image and repeated saving were not independently checked. [The 7.0.9 feedback](verification_7.0.9/DEVICE_TIMING_USER_REPORT.json) is not a current-version result. The historical [7.0.8 8K readout](verification_7.0.8/DEVICE_TIMING_USER_REPORT.json) uses a different output size and is not a same-size speed comparison.

## Verification and development

The [current verification directory](verification_7.1.6/README.md) records finalized static, host and complete source-build results. Object/hook counts and User/FWP sizes and hashes come from [release.json](../tools/repro/release.json) and its receipts. Manual WB checks cover conversion, the Custom3 backend, private snapshot and both UI entries; earlier cold-directory negative controls, bilingual warnings and existing-feature regressions remain. Host fixtures do not execute the proprietary RAW pixel algorithm or camera WB processing. macOS builds from one source root do not establish Linux, independent-clone or device acceptance.

The 7.1 report showed missed first captures and repeated warm-up after idle. Version 7.1.1 corrected ordinary sensor-mode admission; later feedback reported successful single-trigger capture but automatic return to Original while idle. The 7.1.2 retained diagnostic identified a rejected ordinary native plan (`2/2/6`); 7.1.3 admits the exact second class/plan/stage combination. **Current-version cold first-shot, sustained standby and single-trigger capture after idle remain unverified.** [Current test and evidence](RELEASE_7.1.4.md).

Standby checks still include sustained waiting, the re-arm interval, return to Original, native Black Ref, shutdown, temperature and battery use. Both Delay Capture entries, arrows, Apply/cancel, actual delay and restart persistence also remain to be tested. The single 7.0.28 tether result does not replace current-version regression. Further acceptance must validate repeated captures with the empty template, then JPEG Only, 24MP and cardless transfer. Existing checks include both WB entries, the K icon, bilingual numeric controls, Apply feedback, LV color, 4K/24MP JPEGs, new IIQ as-shot WB readback, auto/preset/manual switching and restart persistence. JPEG Only and DE replay after restart, complete bilingual warnings, actual dimensions/content, all orientations, repeated 24MP saves and timings, fresh 4K timing identity, JPEG Only success/failure RAW retention, dual-card failures, Black Ref and shutdown also remain to be checked. A legally obtained matching stock package is required for `tools/repro/bootstrap.py` and `tools/repro/build.py`.

Full-size JPEG, LUT, standalone DE-composite tether, historical standalone-JPEG camera-USB enumeration, 1080p60 internal recording, dedicated hardware encoding, video replay and complete XF physical-shutter validation remain unavailable or unverified. One ordinary 4K IIQ+JPEG capture passed automatic import/display with the empty template; the original template remains blocked as described above. Working-menu rollback does not establish recovery when User cannot boot. Stock binaries, SDK, device backups, private photos and security records are excluded from public source.

Third-party license texts remain intact. Project-owned source has no separate open-source license grant. This software is based in part on the work of the Independent JPEG Group.
