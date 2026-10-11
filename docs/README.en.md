# Phase One IQ4 firmware extensions

Source-built extensions add composition masks, JPEG card storage, native Dual EXP adjustment, two-shot overlay/compositing and internal H.264/MP4 recording. This repository does not contain the proprietary camera source. Extensions link into the exact User binary from XFSystem 8.02.0 / P1Linux 6.03.21; the package replaces User only.

**Current development candidate: 7.0.10 · 2026-10-12**, P1Linux/IQ 7.00.10 / System 9.00.10. Production JPEG sizes are **4K and 24MP**, quality 100. The 24MP target remains **5660×4245** from 14204×10652 RAW. This revision reduces pixel packing/copying in the working 24MP path and adds ordinary 4K timing. Two full source builds and host checks pass; final identity comes from [release.json](../tools/repro/release.json) and [current receipts](verification_7.0.10/README.md). **There is no 7.0.10 device speed result or complete acceptance yet.**

[Release](RELEASE_7.0.10.md) · [Installation and recovery](../deploy/iq4_7.0.10/README.md) · [Build](../BUILD.md) · [Contributor entry](AGENT_START_HERE.md) · [JPEG guide](features/jpeg-8k.md) · [Timing guide](JPEG_8K_TIMING.md) · [Known limits](KNOWN_ISSUES.md)

## Features

- Ratio Mask: LV toolbar toggle and blue enabled dot; long press for ratio/opacity. Saved settings, zoom and adapted guides; display only.
- JPEG: 4K / 24MP, quality 100; XQD IIQ Only / JPEG Only / IIQ+JPEG and native SD primary/archive/overflow coupling. Paired deletion and standalone JPEG replay registration.
- Dual EXP: up to +5EV through the original two-capture/fusion path and shutter limits. Effective JPEG Only requests an IIQ-containing output.
- Two-shot overlay: first shot becomes a reference, second ends a pair; optional **4K** composite JPEG, originals follow ordinary output. RAW Only forces composite saving off.
- Video: LV toolbar arms video, shutter starts/stops, red recording border. XQD default, H.264/MP4, 764p/480p, no audio or camera movie playback.
- Chinese/English menus, titles, status and remaining-photo estimates with separate 4K/24MP observations.

## 24MP processing and optimization

Storage Setup → JPEG Size → 24MP uses one whole-frame native ≤0.5 processing request. The float32 scale is approximately 0.39848. Source long edge must be ≥11320; 150MP Sensor+ does not qualify. Fresh ordinary captures require accurately retained RAW/mono caches; historical IIQ file loading remains unsupported. Exact geometry, native OOM checks, independent buffers and the complete consumer fence remain required.

Native completion rewrites its ROI extent to 14204×10653, differing from input 14204×10652. Submission and completion are checked separately. Failed or malformed results cannot bypass the consumer fence. Capacity preflight is conservative, not a measured memory peak.

The 7.0.10 optimizations apply to 24MP only: bounded NEON packing copies bytes 1/2/3 from each four-byte pixel, mono copies valid rows, and a nonrotated result exchanges independent pixel descriptors after the full consumer fence to avoid a final RGB copy. Rotated images keep bounded orientation conversion. Factory 4K packing, RAW decoding, calibration, Black Ref, native processing and JPEG quality remain unchanged.

JPEG Only retires the exact ordinary RAW only after every required JPEG closes and publishes. Failure, Black Ref, calibration and unknown identity are excluded. DE composites remain 4K and use an independent reduced copy. Device image quality, dynamic range, Black Ref and speed need current-version tests.

A fully validated legacy v1 configuration value 1 loads as 4K without rewriting the record. A later successful save of 4K or 24MP uses the existing atomic save and backup procedure. 8K is retired from the current menu, ordinary production routing and capacity accounting; historical source and frozen evidence remain available.

## Timing and historical feedback

JPEG Size → **JPEG Timing** has 13 rows, including RGB/mono packing. It shows the most recent ordinary 4K or 24MP task with a frozen source mode. Changing the current selection does not rename the result; restarting clears it. 4K tracking observes an exact fresh ordinary receipt and native job without modifying the native request or pixel packer. Render includes decode/cache/processing/packing; do not add parent and child timings. Unobserved native 4K packing must not be inferred from a zero packing value.

After the 7.0.9 delivery, the user reported a working 24MP shot with 9781ms total, 6467ms render, 934ms decode, 216ms cache, 3843ms processing, 1058ms assembly, 2091ms encoding and 156ms write. These values were mapped in the old page order; installed identity, original image and repeated saving were not independently checked. [The 7.0.9 feedback](verification_7.0.9/DEVICE_TIMING_USER_REPORT.json) is not a 7.0.10 result. The historical [7.0.8 8K readout](verification_7.0.8/DEVICE_TIMING_USER_REPORT.json) uses a different output size and is not a same-size speed comparison.

## Verification and development

The two 7.0.10 builds each recompile 170 objects / 88 hooks, pass seven checks and produce identical objects/User/FWP. All 25 formal host groups and 57 tool tests pass. Native checks cover 18 connection points / 131 windows / 16732 bytes, 61 low-scale instructions, 69 packing checks and 114 resource checks; linked output confirms two packing calls and emitted NEON. Both builds use fresh output directories in one macOS source root. Host fixtures do not execute the proprietary RAW pixel algorithm. macOS builds do not establish Linux, independent-clone or device acceptance.

[IQ4_7.0.10.fwp](../deploy/iq4_7.0.10/IQ4_7.0.10.fwp) is 14,393,579 bytes, SHA-256 `f7be85f7d3443acc133bab38180def0e3bc2543327c1f2cd59194da60c6f1940`; User is 14,392,504 bytes, SHA-256 `b6c095f2dc759ac2d4c0bca6f4bf568789efe20e5702e191524c949b417e1696`.

Device acceptance must check actual dimensions/content, all orientations, repeated 24MP saves and timings, fresh 4K timing identity, JPEG Only success/failure RAW retention, dual-card failures, replay/restart, Black Ref and shutdown. A legally obtained matching stock package is required for `tools/repro/bootstrap.py` and `tools/repro/build.py`.

Full-size JPEG, LUT, Capture One dual-file/cardless JPEG delivery, 1080p60 internal recording, dedicated hardware encoding, video replay and complete XF physical-shutter validation remain unavailable or unverified. Working-menu rollback does not establish recovery when User cannot boot. Stock binaries, SDK, device backups, private photos and security records are excluded from public source.

Third-party license texts remain intact. Project-owned source has no separate open-source license grant. This software is based in part on the work of the Independent JPEG Group.
