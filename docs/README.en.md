# Phase One IQ4 firmware extensions

This project adds display-only composition masks, JPEG storage, adjustable native Dual EXP, two-shot overlay/compositing, and internal video recording to the Phase One IQ4 digital back.

Current repair candidate: **7.0.7 · 2026-10-11**, identity **P1Linux/IQ 7.00.7 / System 9.00.7**. The user's original 7.0.6 JPEG strictly decodes to 7680×5760, but approximately 79.86% of its pixels are black. That is a failed image, not accepted 8K output. The new candidate uses **4×4 RAW regions**, a conservative workspace check and an exact native out-of-memory hook to reject stale pixels even when the outer renderer reports success. **Both complete builds and all static/formal host checks passed; every object, User and FWP matches. 7.0.7 still has no accepted hardware image result.** See the [release guide](RELEASE_7.0.7.md), [installation and checksums](../deploy/iq4_7.0.7/README.md), [build guide](../BUILD.md), and [known issues](KNOWN_ISSUES.md).

New contributors and agents should start with [AGENT_START_HERE](AGENT_START_HERE.md), then the [worked integration example](ADDING_A_FEATURE.md), [resource lifecycles](RESOURCE_LIFECYCLES.md), and [release workflow](RELEASE_WORKFLOW.md). `python3 tools/repro/navigate.py --list` and `--feature ID --json` resolve current production objects, hooks and host cases directly from the manifests. The guides are in Chinese; paths, contracts and commands are explicit and require no prior chat history.

## How it works

The repository contains source-built extensions, not the complete proprietary camera source. It links them into the exact **User application from XFSystem 8.02.0 / P1Linux 6.03.21**, checking its hash, original instruction windows, ABI, ELF and unwind information. The FWP package replaces User only, retaining the stock kernel, FPGA and XF/XT body components.

## Features

- Ratio Mask: LV toolbar toggle with the native blue enabled dot; long press selects ratio and opacity. Saved settings, zoom and adapted grids; no RAW/JPEG/video cropping.
- JPEG: retained factory 4K rendering and a new 8K candidate, quality 100; XQD IIQ Only/JPEG Only/IIQ+JPEG with SD primary/archive/overflow routing and paired deletion. JPEG Only removes only the exact ordinary capture's temporary RAW after all required JPEG files close and publish successfully. Failures preserve RAW.
- Native Dual EXP: exposure difference up to +5 EV with the original two capture/fusion flow and shutter limits.
- Two-shot overlay: the first shot becomes a live reference; the second ends the pair. Optional 4K composite JPEG with replay; originals follow the ordinary output format. This differs from native Dual EXP.
- Video: LV toolbar enables video mode, shutter starts/stops, red border while recording. XQD by default, H.264/MP4, 764p or 480p; no audio or camera video playback.
- New menus, statuses and settings-page titles follow Chinese/English selection; remaining-shot estimates consider JPEG storage, with separate 4K/8K size observations.

## 8K JPEG scope in 7.0.7

Storage Setup → JPEG Size offers **4K / 8K**. 8K means a 7680-pixel long edge at the original aspect ratio, with integer rounding of the short edge. A typical landscape 150MP source targets 7680×5760; portrait swaps the dimensions. It is neither full resolution nor fixed 16:9, and it does not enlarge a thumbnail or 4K JPEG.

The candidate uses **complete RAW input with sixteen native ROI renders**, assembling samples with one global coordinate phase. It retains native RAW format, bit depth and processing settings. Admission requires a fresh ordinary capture with exact preexisting RAW and mono slots, matching retained pool wrappers, nonempty RAW/mono packages and a usable RAW blob with a nonzero native byte count. File-only and historical IIQ loading remain unsupported. Sources smaller than the target are never enlarged; the 150MP Sensor+ long edge is about 7102 pixels and does not qualify.

The 7.0.6 source-selection repair reached file creation, but the original JPEG from an **IIQ 16 Large EX / 8K** capture contains color strips and large black areas. Strict decoding confirms 7680×5760; approximately 79.86% is black. The address pattern closely matches an old 1600×1200 cache interpreted using a larger image stride. This strongly supports stale workspace data, but does not by itself prove that the camera emitted a particular allocation error.

Static analysis found that the previous two-by-two workspace check omitted two six-byte-per-pixel intermediate images used by the native multistage processor. Even their minimum combined requirement can exceed its arena. The inner processor logs allocation failure and returns void; the outer render function can still return success. Valid dimensions and addresses alone therefore do not establish that fresh pixels were produced.

7.0.7 divides the complete RAW into a four-by-four grid with even boundaries and retains global-coordinate sampling. Its conservative per-tile admission estimate is `32 × (width+128) × (height+128) + decoded RAW storage + 64 MiB`; this is not an exact native allocation formula. A hook at the verified native allocation-error call marks only the active private consumer as failed while forwarding the unchanged native log call. After that error, the wrapper rejects the views even if the outer renderer returns success. It also corrects the Y/X order in view-boundary validation; that independent check correction does not by itself explain the corruption.

The prior source and request repairs remain: retained complete RAW/mono caches, original producer loader cleanup, distinct photo ID and catalog index, native endpoint-based full rectangle, and Request X/Y to consumer Settings Y/X transfer. File-only and historical IIQ loading remain unsupported. **These changes still require real native rendering and image acceptance on an IQ4.**

Encoding remains native, quality 100, with the exact 8K destination bounded to **100 MiB**. Its full-buffer callback uses the verified native error landing to destroy the compressor and return failure, preventing unreturned destination growth. Unsupported input, insufficient resources, rendering failure or overflow cannot publish a smaller image as 8K or authorize RAW deletion.

The ordinary JPEG may be 8K, but the optional `DExxxxxx.JPG` two-shot composite **remains 4K** through a separate reduced RGB copy. Do not change JPEG size between the two shots of one pair. To disable 8K, wait for saving to finish and select 4K. [Module contracts and evidence](../tools/firmware/jpeg_8k_80/README.md) describe the implementation and validation boundaries. Actual ROI seams, color, lens correction, memory pressure, repeated captures, rotation, card handling, boot and replay require device acceptance.

A request that never leaves the native queue retains bounded input/tile resources rather than freeing memory a late writer could access. 8K remains busy until the request actually completes or the application restarts; the 4K native path remains. Shutdown in that extreme state still requires hardware testing.

## Output-format coupling retained from 7.0.2

| Effective output | Native Frame Averaging / Dual EXP | Two-shot LV reference | Composite JPEG |
| --- | --- | --- | --- |
| IIQ Only | Available | Available | Forced off |
| JPEG Only | Requests IIQ or IIQ+JPEG | Available | Optional |
| IIQ+JPEG | Available | Available | Optional |

The decision uses a stable snapshot of the native storage bindings, card presence and SD routing. Close an active RAW capture mode before switching to JPEG Only. Black Ref and ordinary maintenance dialogs retain their original paths. Unknown/no-card state does not invent an effective output policy.

Opening replay immediately after shooting can occupy the native rendering resource. The previous wrapper treated a temporary pre-RGB return 7 as permanent failure and cleared pending JPEG work. 7.0.2 keeps the same unpublished capture ticket and native pending item when identity and cleanup checks succeed, letting the existing worker timer retry. It does not retry arbitrary codec, publication or identity failures. Composite processing begins only once valid RGB reaches the encoder.

The 7.0.1 cold-boot recovery remains: idle native JPEG-worker time registers standalone JPG and DExxxxxx.JPG from the current DCIM photo directory. At most 1024 candidates and four JPEG probes per batch; no all-history scan or guaranteed batch duration. A persistently busy XQD card may delay SD scanning.

## Build and validation

Supply a legally obtained stock package with the hashes in BUILD.md:

```sh
git clone https://github.com/William76S/phaseone-iq4-firmware-extension.git
cd phaseone-iq4-firmware-extension
python3 tools/repro/bootstrap.py --firmware /path/to/XFSystem8.02.0.fwp
python3 tools/repro/build.py --jobs 4
python3 tests/run_current.py
```

Use Python 3.12+ and a host C/C++ compiler for tests. Default builds follow the exact identity in release.json; development requires explicitly newer versions and the actual ISO date. See BUILD.md and the release workflow for complete commands.

Both complete 7.0.7 builds recompiled **170 objects / 83 hooks** and passed all seven build checks. Every object, User and FWP matches between development and default outputs, with `exact_release_reproduced=true`. The formal 23 host groups, 57 build-tool tests and seven diagnostic-tool tests passed. Native checks cover 13 hook sites, 116 windows / 15,264 bytes, 29 request-semantic, 35 source-semantic and 31 workspace checks; 114 separate resource checks also passed. The isolated fixture covers sixteen regions, all four output rotations, padded native RGBA/gray conversion, stale-view rejection after a logged allocation error, cleanup and unchanged foreign logging. A negative control without the workspace-error guard fails. See [verification_7.0.7](verification_7.0.7/README.md). These are two fresh output directories under one macOS arm64 source root, not independent clones; synthetic ports do not execute the camera's RAW processor. The [7.0.6 receipts](verification_7.0.6/README.md) retain their historical artifact identities and do not supersede the subsequent failed image.

The final `IQ4_7.0.7.fwp` is **14,324,676 bytes**, SHA-256 `4156b8369eb5b37c4950d46a38551b1282318d9fd62641b4f5c7d40091e979c9`; use the matching [installation guide](../deploy/iq4_7.0.7/README.md).

Historical 7.0.2 recompiled all 167 objects in two fresh output directories under one macOS arm64 source root, producing matching objects and byte-identical User/FWP; its [18 host groups](verification_7.0.2/CURRENT_HOST_TESTS.json) passed. The three-source-directory reproduction in verification_7.0 belongs to 7.0. Neither result proves the current 8K candidate works on hardware. The 7.0.3 source-unsupported and 7.0.4 request-mismatch reports remain failure observations for their respective older revisions.

Full-resolution JPEG, the withdrawn 50%/Sensor+/24MP export modes, LUT, Capture One simultaneous IIQ+JPEG transfer (including cardless JPEG), 1080p60 recording and a dedicated hardware video encoder are not provided. 8K is the current unaccepted candidate. IIQ+JPEG controls card storage; card JPEGs are not wired into host notification/download/acknowledgment. Current RAW dynamic-range measurement, Black Ref capture regression, dual-card failure handling, XF physical-shutter integration and independent boot-failure recovery require separate device evidence. Normal-menu rollback does not prove recovery when User cannot boot.

Host-only promotion and release-bundle tools support development → validated freeze → default rebuild → evidence collection. Both preview by default, require `--apply` for local writes, and never control a camera or publish to GitHub. The preceding tooling-only maintenance retained the 7.0.2 identity; the 8K firmware change is a separate revision.

Read AGENTS.md, HANDOFF.md and DEVELOPMENT.md before extending the project. Firmware/SDK originals, backups, security records and private photos are excluded from Git. Earlier privacy cleanup rewrote history; save personal changes and re-clone rather than merging old history back. Third-party license texts remain unchanged; no separate open-source license is granted for the project's own code.
