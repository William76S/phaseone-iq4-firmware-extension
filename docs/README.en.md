# Phase One IQ4 firmware extensions

This project adds display-only composition masks, JPEG storage, adjustable native Dual EXP, two-shot overlay/compositing, and internal video recording to the Phase One IQ4 digital back.

Current repair candidate: **7.0.5 · 2026-10-11**, camera identity **P1Linux/IQ 7.00.5 / System 9.00.5**. These are project version numbers. This revision corrects photo identity, the native full rectangle and ROI coordinate transfer for the **8K JPEG candidate with a 7680-pixel long edge and the source aspect ratio**, retaining 4K. **Full source reproduction, static checks and host tests passed; all 7.0.5 device acceptance is pending.** These results do not establish actual 8K export on an IQ4. See the [release guide](RELEASE_7.0.5.md), [installation and checksums](../deploy/iq4_7.0.5/README.md), [build guide](../BUILD.md), and [known issues](KNOWN_ISSUES.md).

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

## 8K JPEG scope in 7.0.5

Storage Setup → JPEG Size offers **4K / 8K**. 8K means a 7680-pixel long edge at the original aspect ratio, with integer rounding of the short edge. A typical landscape 150MP source targets 7680×5760; portrait swaps the dimensions. It is neither full resolution nor fixed 16:9, and it does not enlarge a thumbnail or 4K JPEG.

The candidate uses **complete RAW input with four native ROI renders**, assembling their samples with one global coordinate phase. It retains the native RAW format, bit depth and processing settings. Current admission requires an ordinary fresh capture with a verified RAW cache slot and matching pool reference. Reloading an older IIQ file has not been established and is rejected when the cache contract is absent. A source smaller than the target is never enlarged: the 150MP Sensor+ long edge is about 7102 pixels and does not qualify for this 8K path.

The user reported **“8K source unsupported” on 7.0.3**, followed by **“8K render request mismatch” on 7.0.4** after that revision corrected the RAW-package/decoded-view confusion and exposed readable details. The newer report did not specify the RAW format or whether the source was fresh or historical; neither is assumed.

Offline review confirmed three further interface mistakes. The native photo ID is distinct from the catalog index. The stock endpoint-transformed full rectangle has W−1/H−1 extents at zero rotation, so validation must use the native rectangle construction and transform rather than assume W/H. Private Request coordinates are X/Y, while the consumer's Settings use Y/X; the old private request reversed them, rejecting the second and third ROIs. 7.0.5 corrects these contracts while retaining the initialized-reader decoded budget and first-error stage/detail handling. **These confirmed code errors and their correction do not prove the cause of every device failure or establish successful 8K rendering and saving.**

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

The 7.0.5 development and default builds recompiled all **170 objects / 82 hooks** in two fresh output directories under one macOS arm64 source root, with matching objects and byte-identical User/FWP. All build checks, **23 formal host groups** and **57 tooling tests** passed. The 8K native proof covers **12 hook sites, 96 windows / 13,324 bytes and 29 request-semantic checks**; **114 resource checks** passed. The revised fixture separates catalog index42 from photo ID4242, permits valid ID0, models stock endpoint extents, half-pixel +6 rounding/clamping and Request X/Y to Settings Y/X conversion. The same new fixture deterministically aborts on old 7.0.4 commit aa21e18 and passes on the new implementation. See [verification_7.0.5](verification_7.0.5/README.md). Two output directories are not independent source clones; fresh-clone and Linux validation need separate evidence. The previous entropy-decoder test used a host-generated 7680 JPEG with the production decoder; it does not establish RAW rendering or camera replay. No current device acceptance is claimed.

The final `IQ4_7.0.5.fwp` is **14,324,100 bytes**, SHA-256 `7220a72aea10cbeb73694d3cf6c0f77fffdd7bc15b93cc0248891170434ba72e`. Use the matching [installation guide and checksums](../deploy/iq4_7.0.5/README.md).

Historical 7.0.2 recompiled all 167 objects in two fresh output directories under one macOS arm64 source root, producing matching objects and byte-identical User/FWP; its [18 host groups](verification_7.0.2/CURRENT_HOST_TESTS.json) passed. The three-source-directory reproduction in verification_7.0 belongs to 7.0. Neither result proves the current 8K candidate works on hardware. The 7.0.3 source-unsupported and 7.0.4 request-mismatch reports remain failure observations for their respective older revisions.

Full-resolution JPEG, the withdrawn 50%/Sensor+/24MP export modes, LUT, Capture One simultaneous IIQ+JPEG transfer (including cardless JPEG), 1080p60 recording and a dedicated hardware video encoder are not provided. 8K is the current unaccepted candidate. IIQ+JPEG controls card storage; card JPEGs are not wired into host notification/download/acknowledgment. Current RAW dynamic-range measurement, Black Ref capture regression, dual-card failure handling, XF physical-shutter integration and independent boot-failure recovery require separate device evidence. Normal-menu rollback does not prove recovery when User cannot boot.

Host-only promotion and release-bundle tools support development → validated freeze → default rebuild → evidence collection. Both preview by default, require `--apply` for local writes, and never control a camera or publish to GitHub. The preceding tooling-only maintenance retained the 7.0.2 identity; the 8K firmware change is a separate revision.

Read AGENTS.md, HANDOFF.md and DEVELOPMENT.md before extending the project. Firmware/SDK originals, backups, security records and private photos are excluded from Git. Earlier privacy cleanup rewrote history; save personal changes and re-clone rather than merging old history back. Third-party license texts remain unchanged; no separate open-source license is granted for the project's own code.
