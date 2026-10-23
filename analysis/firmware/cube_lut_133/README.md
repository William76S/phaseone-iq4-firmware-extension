# LUT integration evidence

The implementation reuses already checked extension entry points. No new
stock binary hook or register address is added.

1. `localization_70/ratio_menu.c` adds a native submenu while populating the
   original Live View Settings parent(title604). Existing constructor,
   list, callback and localized title contracts are retained.
2. `capture_capacity_70/storage_runtime.cpp::iq4_de_replay_wait_77` drains
   a request in the same idle worker that handles JPEG gallery work. Import
   uses `gallery_card_enter/guard/leave_55`, already bound to the native
   requester and actual mount. Only `LUT.cube` at the selected card root is
   read; regular-file/no-follow and before/after identity checks apply.
3. `double_exposure_quick_74/display_wrapper.S` already orders reference
   overlay before Ratio Mask, then recording UI. LUT processing is inside
   the existing validated Ratio Mask callback, before its mask drawing.
   LCD byte order A,R,G,B is the established contract used by
   `double_exposure_display_74`; source RGB and alpha are unchanged.
4. `jpeg_only_retire_75/receipt.cpp` freezes an owned LUT reference at
   ordinary capture admission. RAW/Black Ref classification is unchanged.
   The field is in the extension's private policy, never native metadata.
5. Card RGB and IQP RGB are graded immediately before the already checked
   JPEG encoding path. Private buffers and snapshot lifetimes continue to
   hold on cancellation, queued retries and native node invalidation.

Saved JPEGs contain the LUT result. There is no playback-time dependence
on an imported LUT, so restart cannot remove the effect from file pixels.
This is distinct from grouped IIQ+JPEG replay selecting a RAW preview;
this version does not replace or grade RAW previews.

Exact source/object/build identities are recorded with the7.5.13 release.
`SANITIZERS.json` records extra host checks, not camera acceptance.
