# Phase One IQ4 firmware extensions

This project adds composition masks, 4K JPEG storage, adjustable Dual EXP, two-shot image overlay/compositing, and internal video recording to the Phase One IQ4 digital back. It reuses the camera's native menus, rendering and storage services.

Current revision: **7.0.1, 2026-10-11**. The camera reports P1Linux/IQ **7.00.1** and System **9.00.1**. These are project/package version numbers, not an official Phase One release. See the [7.0.1 release notes](RELEASE_7.0.1.md), [installation guide](../deploy/iq4_7.0.1/README.md), and [checksums](../deploy/iq4_7.0.1/SHA256SUMS).

## Architecture

The project does not contain the proprietary camera application's complete source. It builds extension modules and links them into the exact Linux **User application** from stock **XFSystem 8.02.0 / P1Linux 6.03.21**, after checking hashes and original instructions.

The `.fwp` update package replaces this User application only. It does not replace the kernel, FPGA or XF/XT body firmware. A smaller package therefore does not mean missing components must be invented or copied from another camera.

## Features and limits

- Ratio Mask: native-style LV toolbar toggle with a blue enabled dot; long press opens ratio/opacity settings. Display only, with grid adaptation, saved configuration and zoom support.
- JPEG: factory 4K rendering, quality 100; XQD IIQ/JPEG/both settings with SD routing and paired deletion. JPEG Only still uses the normal RAW capture pipeline and removes the temporary RAW only after successful JPEG publication.
- Dual EXP: adjustable exposure difference up to +5 EV using the factory capture/fusion flow and existing shutter constraints.
- Double Exposure: separate two-shot overlay/compositing feature; optional 4K composite JPEG with replay, originals retained.
- Video: LV toolbar enables video mode, shutter starts/stops, red recording border. XQD by default, H.264/MP4, 764p or 480p, no audio or in-camera video playback.
- New menu labels/statuses and setting-page titles follow Chinese/English language selection. Remaining-shot estimates account for JPEG mode and storage routing.

Larger JPEG experiments were withdrawn. 1080p source frames were obtained, but CPU encoding was too slow for reliable 30/60fps internal recording. No usable dedicated hardware encoder interface has been verified. LUT and cardless Capture One JPEG transfer are not implemented.

The user confirmed that standalone JPEG and `DExxxxxx.JPG` composite files remain on the card when they disappear from replay after reboot. Static analysis found that the factory JPEG scanner only attaches JPEGs to matching IIQ files, while the extension's previous one-time startup scan missed registration if a card was busy or a directory was not ready. Once replay interfaces are bound, revision 7.0.1 uses idle time in the factory JPEG worker to scan each card's current DCIM photo directory. Busy cards or missing directories retain a retry; an absent card yields until a later native event. A factory storage-route rescan also clears JPEG replay flags, so the revision requests registration again after that step.

The scan collects at most 1024 JPEG candidates and performs at most four actual JPEG probes per batch. These file-count limits do not guarantee a batch duration. It does not scan every historical directory or promise that a large library appears immediately. A persistently busy XQD card can delay SD scanning; fair scheduling across both cards is not guaranteed. Cold-boot, slow-card, card-swap, dual-card, first-capture and storage-route-change acceptance on the camera remain pending.

The 7.0 capacity and localization changes have historical static/host evidence. Full 7.0.1 device regression, RAW dynamic-range measurement and Black Ref testing remain pending. Earlier user confirmations do not prove every current card/body/format combination. XF physical-shutter integration requires separate testing.

## Build and develop

Prepare a legally obtained matching stock package; original firmware, SDKs, camera backups and private photos are not included in Git.

```sh
git clone https://github.com/William76S/phaseone-iq4-firmware-extension.git
cd phaseone-iq4-firmware-extension
python3 tools/repro/bootstrap.py --firmware /path/to/XFSystem8.02.0.fwp
python3 tools/repro/build.py --jobs 4
```

Python 3.12 or newer is required. Default builds follow the current 7.0.1 baseline in `tools/repro/release.json`. On macOS arm64, development and default builds used two fresh output directories under the same source root, `build/repro7.00.1` and `build/repro7.0.1`. Both recompiled all 166 objects, with matching object hashes and byte-identical User/FWP files. See [SOURCE_BUILD.json](verification_7.0.1/SOURCE_BUILD.json) and [REPRODUCIBILITY.json](verification_7.0.1/REPRODUCIBILITY.json). These were not two independent source clones; a fresh-clone reproduction of 7.0.1 and Linux builds remain unverified. Use explicit newer versions for development, for example `--development --app-version 7.00.2 --system-version 9.00.2 --date YYYY-MM-DD`.

The historical 7.0 source-build revision was verified on macOS arm64 in three different source directories. All three compiled all 166 objects without preloading old object files, historical receipts or a modified User. Every object matched that revision's baseline; User and FWP files were byte-identical across directories. These results belong to 7.0 and do not establish fresh-clone reproducibility for 7.0.1.

Old OpenH264 objects contained personal absolute paths in debug information. The 7.0 source-build revision mapped these paths to relative paths and established a separate baseline. Its User differed from the original 7.0 by exactly 59 bytes, entirely within the project-owned read-only contract/seal area; outside that area the files were byte-identical. That historical FWP SHA-256 is `ee4c77b8c6ed48c4b8514a02656b238e1f8b936906a142ade6b718f8e1fbbf94`, with camera version 7.00.0. Keep those records separate from the [7.0.1 checksums](../deploy/iq4_7.0.1/SHA256SUMS). See [BUILD.md](../BUILD.md) for exact stock input hashes, verification records and development-mode arguments.


The 7.0.1 User is 14,237,032 bytes and the FWP is 14,238,100 bytes. Current package checksums and the validation summary are in [SHA256SUMS](../deploy/iq4_7.0.1/SHA256SUMS) and [FINAL_VERIFICATION.json](../deploy/iq4_7.0.1/FINAL_VERIFICATION.json).

Run `python3 tests/run_current.py` for the current-module host regressions. All [13 groups passed](verification_7.0.1/CURRENT_HOST_TESTS.json), including 30 cold-gallery scenarios, 20 deletion-identity cases, 15 same-boot replay scenarios, 20 worker wait/publication scenarios (including ten new cold-start cases), and 768 Black Ref classification cases. Settings, Dual EXP, capacity/storage rules, language and geometry are also covered. [Sixteen factory JPEG instructions](verification_7.0.1/NATIVE_JPEG_SCAN.json) and [original instruction pins](verification_7.0.1/ORIGINAL_PIN_CHECK.json) were checked. No camera was accessed; mocked camera/card/UI ports do not establish cold-boot or device acceptance. The 83 core and 50 display host checks in an independent source directory belong to the historical 7.0 validation.

Privacy cleanup previously rewrote the Git history. The 7.0 release and its verification records remain as historical evidence alongside the current 7.0.1 revision. Users with the history from before cleanup should save their own changes and re-clone; do not merge that old history or republish old private paths/logs.

Read [AGENTS.md](../AGENTS.md), [HANDOFF.md](../HANDOFF.md), [DEVELOPMENT.md](DEVELOPMENT.md) and [RESEARCH_HISTORY.md](RESEARCH_HISTORY.md) before changing code. The latter documents explain active modules, previous failures and why the current implementation uses these interfaces.

## Camera access and recovery

Offline research and compilation can run in parallel. Camera control and deployment must use one authorized executor, with backups of the actual files/configuration being changed and a clear recovery route. Do not read/guess/reset security codes or modify keys/calibration as routine feature work.

Successful packaging or normal-menu rollback does not prove recovery from an application that cannot boot. That independent recovery is not verified. Keep factory RAW/Black Ref processing and thermal protections intact, and label results as static, host, temporary-device or persistent-device evidence.

Third-party copyright and license texts are retained. No separate open-source license has been granted for the project's own code. See the release's third-party notices.
