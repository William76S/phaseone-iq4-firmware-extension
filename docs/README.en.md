# Phase One IQ4 firmware extensions

This project adds composition masks, 4K JPEG storage, adjustable Dual EXP, two-shot image overlay/compositing, and internal video recording to the Phase One IQ4 digital back. It reuses the camera's native menus, rendering and storage services.

Current release: **7.0, 2026-10-11**. The camera reports P1Linux/IQ **7.00.0** and System **9.00.0**. These are project/package version numbers, not an official Phase One release.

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

The new 7.0 changes have static/host evidence; full device regression, RAW dynamic-range measurement and Black Ref testing remain pending. Earlier user confirmations do not prove every current card/body/format combination. XF physical-shutter integration requires separate testing.

## Build and develop

Prepare a legally obtained matching stock package; original firmware, SDKs, camera backups and private photos are not included in Git.

```sh
git clone https://github.com/William76S/phaseone-iq4-firmware-extension.git
cd phaseone-iq4-firmware-extension
python3 tools/repro/bootstrap.py --firmware /path/to/XFSystem8.02.0.fwp
python3 tools/repro/build.py --jobs 4
```

The independent source build has been verified on macOS arm64 in three different source directories. Python 3.12 or newer is required. All three directories compiled all 166 objects without preloading old object files, historical receipts or a modified User. Every object matched the new baseline; the User and FWP files were byte-identical across directories. Linux has not been verified.

Old OpenH264 objects contained personal absolute paths in debug information. The source-build revision maps these paths to relative paths and establishes a new baseline, rather than claiming the old firmware hashes. The new User differs from the original 7.0 by exactly 59 bytes, entirely within the project-owned read-only contract/seal area; outside that area the files are byte-identical. The camera version remains 7.00.0, so distinguish packages by their checksums.

The new FWP SHA-256 is `ee4c77b8c6ed48c4b8514a02656b238e1f8b936906a142ade6b718f8e1fbbf94`. See [BUILD.md](../BUILD.md) for exact stock input hashes, verification records and development-mode arguments.


Run `python3 tests/run_current.py` for the current-module host regressions. They cover settings, Dual EXP, capacity/storage rules, language and geometry; mocked camera/card/UI ports do not prove device acceptance. Core 83 and display 50 host checks also passed in the independent directory.

Privacy cleanup has rewritten the Git history and retains only the current 7.0 Release. Existing users should save their own changes and re-clone; do not merge the old history or republish old private paths/logs.

Read [AGENTS.md](../AGENTS.md), [HANDOFF.md](../HANDOFF.md), [DEVELOPMENT.md](DEVELOPMENT.md) and [RESEARCH_HISTORY.md](RESEARCH_HISTORY.md) before changing code. The latter documents explain active modules, previous failures and why the current implementation uses these interfaces.

## Camera access and recovery

Offline research and compilation can run in parallel. Camera control and deployment must use one authorized executor, with backups of the actual files/configuration being changed and a clear recovery route. Do not read/guess/reset security codes or modify keys/calibration as routine feature work.

Successful packaging or normal-menu rollback does not prove recovery from an application that cannot boot. That independent recovery is not verified. Keep factory RAW/Black Ref processing and thermal protections intact, and label results as static, host, temporary-device or persistent-device evidence.

Third-party copyright and license texts are retained. No separate open-source license has been granted for the project's own code. See the release's third-party notices.
