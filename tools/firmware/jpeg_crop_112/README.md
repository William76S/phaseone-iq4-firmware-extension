# JPEG crop

This module adds a persistent center-crop choice for newly captured JPEG output. Fixed crop choices are independent of the Live View Ratio Mask; an explicit Follow Ratio Mask choice resolves its active mode at capture admission. RAW pixels, native sensor geometry, and recording input remain unchanged. The user entry is **Storage Setup → JPEG Size → JPEG Crop** (中文：**存储设置 → JPEG尺寸 → JPEG裁切**).

The current release is 7.1.19, P1Linux/IQ 7.01.19, System 9.01.19, dated 2026-10-16. Fixed cropping was introduced in 7.1.18; 7.1.19 adds Follow. Device validation is pending. [User guide](../../../docs/features/jpeg-crop.md)

## Stable choices and geometry

| Value | Choice |
| --- | --- |
| 0 | Off; preserve the full JPEG |
| 1 | XPan 65:24 |
| 2 | 16:9 |
| 3 | 3:2 |
| 4 | 1:1 |
| 5 | 5:4 |
| 6 | 7:6 |
| 7 | 21:9 |
| 8 | 17:6 |
| 9 | Follow Ratio Mask; configuration intent only |

The default remains Off; users must select Follow once. The runtime stores choice9 but never passes it to geometry. `capture_capacity_70/storage_runtime.cpp::receipt_policy` reads `iq4_f1_mode_get_01()` through `src/display/ratio_mask_menu.h`. Its implementation in `localization_70/ratio_menu.c` reads the single active mode atomically with Acquire, paired with Release publication by the UI: 0 is disabled, 1..8 are enabled ratio IDs. Opacity and `remembered_mode` are excluded. An active ratio remains applicable even if its persistence attempt failed; it is not a guarantee of restart persistence.

`crop.h` accepts only concrete0..8 and is the shared geometry and RGB24 copy helper. Its input must already have the actual pixel orientation. A portrait input transposes the selected landscape ratio; it is not rotated again using metadata. A square input uses the landscape ratio. The largest centered rectangle is retained without resampling or enlargement. Fractional dimensions round down to whole pixels. Any unmatched discarded pixel falls on the right or bottom.

4K and 24MP describe the rendered image before cropping. For example, a 5660×4245 input produces 5660×3183 at 16:9, or 4245×4245 at 1:1. The helper validates dimensions, capacities, integer/address overflow and overlap before copying. It never allocates, writes source pixels, retains a borrowed pointer, or mutates RAW metadata. The caller owns destination allocation, lifetime, publication and failure handling.

## Configuration and menu

`settings.h` declares the stable values and these APIs:

- `iq4_jpeg_crop_get_112(uint32_t *)` and `iq4_jpeg_crop_set_112(uint32_t)` are implemented by `capture_capacity_70/storage_runtime.cpp`. They return 1 on success. The runtime owns capture/worker admission, the active value and policy generation; the menu does not bypass those gates.
- `iq4_jpeg_crop_settings_load_112(uint32_t *)` and `iq4_jpeg_crop_settings_save_112(uint32_t)` return 0=OK, 1=ABSENT, 2=INVALID, 3=IO. A failed load outputs Off. Absence is the first-use default and does not create a file.

`settings.c` follows the checked UBIFS publication pattern used by `jpeg_8k_80/size_settings.c`. The dedicated files are `/mnt/qspi/iq4-jpeg-crop112.cfg` and `.cfg.bak`; the 20-byte record contains magic `IQ4JC112`, version 1, choice and checksum. The v1 record shape and old values0..8 remain unchanged;9 is now accepted and values10+ are rejected. The persistence module does not read or change existing size/output/mask records.

Before a changed current record is published, its exact preceding bytes are saved as the backup. Unknown current or backup records, wrong filesystem, symlinks, hardlinks and unexpected identities are rejected. Publication uses a uniquely created temporary file, file sync, identity checks, atomic rename and directory sync. A rename followed by a sync error reports failure; retrying the same value completes the directory sync. A failed save must not update the active choice. Only the caller's own verified temporary inode may be cleaned up.

Before downgrading to7.1.18, successfully save two **different** old choices (for example Off, then16:9) to rotate both current and backup away from9; then select any desired older choice. A same-value save only completes sync and does not rotate backup. Older firmware refuses to overwrite an unknown current or backup record. Restore a Follow-capable version and use the menu migration instead of deleting those records.

The existing menu builder in `localization_70/jpeg_menu.c` constructs a native submenu and ten native rows. It uses the same navigator and Back behavior as other submenus. Readout and selection callbacks delegate to the runtime; rejected saves keep the existing checkmark. Labels, Off, Selected, Unavailable and crop-failure status use the existing language catalog. The new title is 1270; older IDs, including the retired empty slot 1268, remain stable. `language_wrapper.S` admits the new title through 1270.

## Capture and publication boundary

The capture policy stores the **resolved concrete crop0..8** with the existing per-photo format, size and generation. Choice9 is resolved once to the active mask mode during admission; it is never stored in a card/tether capture receipt or used as geometry. An invalid active mode rejects the policy rather than inventing a ratio. Ordinary card and tether paths consume that frozen choice rather than sampling the current menu during encoding. Effective card routing remains separate from the crop setting.

Perspective correction runs first. Its ordinary-image fallback for an out-of-range pose still goes through crop. The final RGB pointer, dimensions, stride and byte count must describe the actual cropped pixels before JPEG encoding, metadata and preview generation. Off allows callers to retain the original full-image buffer and processing path.

Cropping happens on owned output memory. Original RAW and borrowed renderer buffers remain unchanged. The output must survive synchronous encoding/publication and be released only after its consumer returns, including failure/exception paths. A failed crop cannot publish an uncropped success or authorize RAW removal. Black Ref, calibration and unknown capture identities keep their existing exclusions. See [resource lifecycle rules](../../../docs/RESOURCE_LIFECYCLES.md).

## Two-shot overlay composite

The overlay reference and mix continue to use full native RGB images. JPEG cropping does not shrink the first-shot reference or feed a cropped image back into the blend. The `derived_prepare74` boundary applies crop to the finished composite immediately before its JPEG encoding, using the second shot's frozen `job_policy.crop`.

Each ordinary photograph retains its own crop snapshot. Changing the crop setting or followed active mask between shots therefore does not guarantee that the first ordinary JPEG, the second ordinary JPEG and the final composite have the same output geometry; the composite follows the second shot. The ordinary cropped output buffer is released before derived processing starts, so it is not unnecessarily retained alongside the composite crop allocation. Existing source and mix ownership remain unchanged.

Focused host checks cover this integration. They do not establish actual composite JPEG saving, display or reboot replay on the camera.

## Host checks

`test_settings.c` covers all ten choices, first-use default without writes, identical-value retries, exact previous backups, unknown/version/checksum failures, filesystem and link checks, bounded interrupted I/O, failed publication and unrelated temporary files. Compile with `-DIQ4_JPEG_CROP_SETTINGS_HOST112` and link `settings.c`.

The existing `jpeg_8k_80/test_menu.c` now exercises the actual JPEG-menu callbacks against the pinned original ELF. It covers the crop title, English/Chinese labels and selections, unavailable reads, rejected writes, UI-queue admission and independence from JPEG Size. Its build remains `localization_70/jpeg_menu.c`, `localization_70/localization.c`, and `test_menu.c` with `-DIQ4_L10N_HOST`.

`localization_70/test_catalog.c` and`test_language.c` cover private titles, bounded UTF-8 text and the real self-read language-owner chain. The AArch64 language wrapper was assembled and its upper comparison checked as `cmp w1,#1270` (`0x7113d83f`). The Follow menu/settings result is [MENU_SETTINGS_CHECKS.json](../../../analysis/firmware/jpeg_crop_follow_113/MENU_SETTINGS_CHECKS.json); the original7.1.18 result remains separately preserved.

`tests/display/test_ratio_mask_snapshot.c` exercises actual active-mode publication, mask enable/disable, opacity/remembered exclusion and persistence failure. The storage-worker integration checks Follow against the active mask, including disabled/opacity/remembered-state boundaries and per-shot freezing. `test_crop.cpp` covers the shared concrete geometry and RGB-copy contract; integration and final build results are recorded with the release. Host substitutes do not execute the original camera image pipeline, actual UBIFS, card services or Capture One reception. This module has no device acceptance claim.

## Missing admission and busy receipt

The existing policy query returns1 for the frozen snapshot,0 for no match, and-1 for receipt lock contention. `Job` returns the native retry7 on contention without acquiring cards or changing pending/RAW. A fallback policy may retain independent fixed cropping, but never resolve Follow9: absent admission fails with crop failure detail2 and the existing exact pending cleanup preserves RAW. The live mask is read only by ordinary capture admission, never by a fallback render or retry worker.
