# Unified LUT library, JPEG replay and ratio menu

7.6.3 / 2026-10-26. The user reported that JPEG Only photos play immediately on 7.6.2 but show warning thumbnails after restarting. This revision also merges the SD/XQD LUT list and removes the redundant Off / Native ratio-menu row.

## Changes

- `cube_lut_133/import.cpp` publishes both card scans together and builds a 64-entry merged view. Each card still contributes at most 32 candidates. Equal filenames (ASCII case-insensitive) select XQD; within one card LUT/ wins over the legacy root file. Rows retain the actual card, folder and file identity. Generation tokens refuse stale clicks after Refresh; import still validates the exact file and uses the existing worker/card lease/cache transaction.
- `cube_lut_133/menu.inc` attaches the merged entries directly below LUT Library, with one empty-list message and no card submenus.
- `double_exposure_gallery_78/gallery.cpp::snapshot` used to reject a registered JPEG when its catalog record acquired a different native cache node. Native node acquisition at 0x48ea60..0x48eabc writes the currently borrowed node into record+0x20; extension registration must not permanently identify a photo by the former cache address. The fix resolves the exact catalog/name and rebinds only after checking the current node index, record pointer, JPEG presence and absence of RAW/prune flags. Existing decode guards continue checking current node, record, path, card lease and cancellation; the former token is never dereferenced. No file bytes or RAW retirement decisions change.
- Ratio selection creates rows 1..8 only. Mode IDs and persisted disabled mode 0 retain their meaning; the existing LV short-press toggle controls enable/disable and remembers the selected ratio. Digital Zoom remains independent.

## Evidence

`inspect_native.py` verifies the immutable stock hash and exact instruction windows for catalog/pool assignment. `NEGATIVE_CONTROL.json` records the new cold-registration test failing with the previous production implementation. `REAL_REPLAY.json` runs the actual file loader and JPEG decoder on a generated 4000x3000 JPEG: metadata, fit and zoom pass in both versions; node replacement fails before and passes after. Native pools and card services are modeled, so these results do not prove the physical camera symptom is resolved.

The formal runner includes merged-library XQD precedence, differing case, both one-card variants, no cards, 64 distinct files, stale tokens and changed-file identity. Cold scanning and full thumbnail/preview paths test replacement without a new directory event, with wrong-node and RAW rejection. `SANITIZERS.json` covers the cold and merged-list suites under ASan/UBSan.

No new native hook or thread, sensor processing, card write, camera connection, deployment or public release is included. Device acceptance still requires: reboot with existing JPEG Only files, open thumbnails and fit/zoom playback without taking a new photo; verify both card layouts and the merged LUT list; verify ratio selection and LV short-press toggle. The existing current-DCIM and 1024-photo scan bound remains.
