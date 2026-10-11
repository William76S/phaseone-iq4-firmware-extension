# Phase One IQ4 firmware extensions

Source-built extensions add composition masks, JPEG card storage, native Dual EXP adjustment, two-shot overlay/compositing and internal H.264/MP4 recording. This repository does not contain the proprietary camera source. Extensions link into the exact User binary from XFSystem8.02.0 / P1Linux6.03.21; the package replaces User only.

**Current candidate:7.0.9 ·2026-10-12**, P1Linux/IQ7.00.9 / System9.00.9. New **24MP** JPEG uses one whole-frame native low-scale request, targeting **5660×4245** from14204×10652 RAW. It preserves factory4K and the existing sixteen-ROI8K route. Builds and host checks pass. After this delivery, the user reported **a working 24MP capture and 9.781 seconds total**.[Device feedback](verification_7.0.9/DEVICE_TIMING_USER_REPORT.json) has not independently confirmed file dimensions, image quality, installed version/hash or repeated saving.

[Release](RELEASE_7.0.9.md) · [Installation and recovery](../deploy/iq4_7.0.9/README.md) · [Build](../BUILD.md) · [Contributor entry](AGENT_START_HERE.md) · [Known limits](KNOWN_ISSUES.md)

## Features

- Ratio Mask:LV toolbar toggle/blue enabled dot; long press for ratio and opacity. Saved settings, zoom and adapted guides; display only.
- JPEG:4K /8K /24MP, quality100; XQD IIQ Only/JPEG Only/IIQ+JPEG, native SD primary/archive/overflow coupling. Paired deletion and standalone JPEG replay registration.
- Dual EXP:up to+5EV through the original two-capture/fusion path and shutter limits. Effective JPEG Only requests an IIQ-containing output.
- Two-shot overlay:first shot becomes a reference, second ends a pair; optional **4K** composite JPEG, originals follow ordinary output. RAW Only forces composite saving off.
- Video:LV toolbar arms video, shutter starts/stops, red recording border. XQD default, H.264/MP4,764p/480p, no audio or camera movie playback.
- Chinese/English menus, titles, status and remaining-photo estimates; separate size observations for4K/8K/24MP.

## New native24MP path

Storage Setup→JPEG Size→24MP. The float32 scale is approximately0.39848, entering the native≤0.5 processing graph rather than rendering151MP at full scale and resizing. Source long edge must be≥11320;150MP Sensor+ does not qualify. Fresh ordinary captures require accurately retained RAW/mono caches; historical IIQ file loading remains unsupported. Independent RGB/mono buffers, exact geometry, native OOM interception and the complete consumer fence remain required.

Native completion rewrites its ROI extent from output/scale:14204×10653 differs from the input14204×10652. Submission and completion are checked separately; malformed/failed private results cannot bypass the fence. Capacity preflight is conservative, not measured peak memory. Failure cannot publish a small image as24MP or authorize deleting RAW.

JPEG Only retires only the exact ordinary RAW after every required JPEG closes and publishes. Black Ref, calibration and unknown identity are excluded. Native RAW algorithms, bit depth, compression and thermal protection remain unchanged; current dynamic range and Black Ref need device tests.

JPEG Size→**JPEG Timing** shows the last8K/24MP task and its frozen source size. Data clears at restart;4K does not replace it. Render contains RAW decode/cache/processing; do not add parent and child timings. The new24MP feedback reports9781ms total; mapping unlabeled values in page order gives6467ms render and3843ms RAW processing. Labels and tile count were not supplied.[Recorded feedback](verification_7.0.9/DEVICE_TIMING_USER_REPORT.json) The prior7.0.8 readout was43936ms for a different8K output size, so this is not a same-size speed comparison.[Measurement guide](JPEG_8K_TIMING.md)

## Verification and development

Two complete source builds each compile170objects/86hooks, pass seven build checks and produce identical objects/User/FWP.23formal host groups include new native low-scale ABI, rotation, OOM, completion/writeback, timeout, config compatibility and11card worker scenarios;57tool tests pass.61new native instruction checks cover15windows/1704bytes. Host fixtures do not execute the proprietary RAW renderer. Both builds are fresh output directories in one macOS arm64 source root, not independent clones or Linux validation.[Receipts](verification_7.0.9/README.md)

FWP14327620bytes, SHA-256 `369bb5be8935c3efcff6363b5e84c173ec2392898a15da1bda67660fcfdb5954`. A legally obtained stock package matching BUILD.md is required for `tools/repro/bootstrap.py` and `tools/repro/build.py`. Current identity is in release.json; use the integration/resource/release guides for new work.

Full-size JPEG, LUT, Capture One dual-file/cardless JPEG delivery,1080p60 internal recording, dedicated hardware encoding, video replay and complete XF physical-shutter validation remain unavailable or unverified. Working-menu rollback does not establish recovery when User cannot boot. Stock binaries,SDK,device backups,private photos and security records are excluded from public source.

Third-party license texts remain intact. Project-owned source has no separate open-source license grant. This software is based in part on the work of the Independent JPEG Group.
