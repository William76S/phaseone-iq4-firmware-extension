# Manual White Balance native UI adapter

7.6.4修正K长按快捷弹窗参数：原厂PopupMenu第四形参为750像素宽度，标题由手动白平衡子菜单提供。两处长按共享此修复；host和原厂字节检查通过，实际触屏仍待本版验收。


This module adds a Manual page to the original White Balance settings. The LV
shortcut and IQ Settings paths instantiate separate native menu trees with the
same WhiteBalance property. Each path receives its own resident submenu. A third
independent resident tree serves the K long-hold popup. All three share their
Temperature/Tint draft, increment choices and Apply backend.

The two exact append replacements preserve the native append operation once:

| Stock BL | Original bytes | Original target | Public wrapper ABI |
| --- | --- | --- | --- |
| `0x4ee924` | `e5dbff97` | `0x4e58b8` | `iq4_manual_wb_append_lv_84(parent, original)` |
| `0x4f0e74` | `91d2ff97` | `0x4e58b8` | `iq4_manual_wb_append_iq_84(parent, original)` |
| `0x4b81f4` | `93000094` | `0x4b8440` | `iq4_manual_wb_icon_init_84(control)` |
| `0x508640` | `8afdff97` | `0x507c68` | `iq4_manual_wb_grid_ctor_84(cell, DTO, index, style, icon_map, secondary)` |
| `0x64f964` | `2921fd97` | `0x597e08` | `iq4_manual_wb_autosave_ctor_86(property, raw, id, metadata, count, flag)` |
| `0x5026dc` | `23040094` | `0x503768` | `iq4_manual_wb_picker_target_86(property)` (replay picker) |
| `0x51ceb0` | `2e9aff97` | `0x503768` | `iq4_manual_wb_picker_target_86(property)` (LV picker) |

The first two wrappers contain their source PC as a fixed constant. They do
not interpret an incoming third argument. Admission checks native parent title
107, its first PropertyEnum child, WhiteBalance DTO vtable `0xbbb8c8`, metadata
`0xf51fb8`, count 9, and the original configurator thread/manager identities.
The native list occupies `parent+0x18`: its two base vtable headers are
`0xb8faa0` and `0xc22908`, followed by the sentinel at `+0x28`. Its next link
at `+0x30` points to the first node, whose leaf payload is at `node+0x18`.
These offsets are verified from the actual constructors. Both native paths
append three original rows; this module adds the fourth Manual row.

The page uses native `SubMenu`/static menu leaves. Temperature and Tint open
native `UiIQ4NumericParameterDialog` (`0x545600`, 288 bytes) with its original
Back/close and physical tap/hold handling. Its constructor does not add touchscreen arrows. The adapter interface's `VT+0x60`
changes only a draft. A native arrow stepper (`0x4d277c`, 232 bytes) at
(10,140), size 780×100, supplies the existing left/right images, touch observers
and hold timer. Only its increment/decrement slots are overridden. Its centre
panel owns the draft label with fill flags 15. Font ID 5 is explicitly set:
the default ID 0 returns NULL from the stock font lookup, causing the entire
label to be skipped. The title clears its old localization ID before setting
the translated Temperature or Tint text. A native text control displays the draft through
`0x457b10`; its character buffer lives as long as its resident dialog. Native
hold repeats use one unit per callback, without accelerated jumps. Kelvin steps are selectable 10 / 50 / 100 K in 2500–10000 K; tint steps are
selectable 0.1 / 0.5 / 1 in -30–30. Manual → Step owns separate native
Temperature and Tint choice submenus in each WB tree (titles1262–1264).
The two trees share only the choice indices and draft, not UI objects. Choices
default to100 K / 1 on each application start. Changing a step never applies or
snaps the draft. Tint is fixed-point tenths end to end and always displays one decimal.

The initial draft is decoded from the saved original Custom3 slot. If that
slot contains an undecodable factory value but `available_84()` verifies the
camera's conversion source, the page starts with an **unapplied** 5000 K / 0
draft and “Edit values.” Unsupported sources display “Unavailable.” Opening,
painting and editing never invoke a setter. Each Apply activation issues one
backend request. Accepted queue result `2` displays “Applying...” and disables
editing and duplicate Apply. The native SettingsHandlers queue performs the
transaction; only its final status `1` displays “Applied.” This confirms RAM
readback, without claiming a storage acknowledgement or reboot persistence.
The backend owns backup, rate limiting, conversion and rollback. Completion
is posted back to the original UI configurator, invoking
`iq4_manual_wb_refresh_ui_84()` there. This polls final status and publishes the
original `SubMenu` event (`0x70f2f8`, `menu+0x60`) separately for each tree. The
value callbacks also poll as a fallback. No worker thread invokes a UI control.

Current WB mode icons use the native `UiEnumDataObjectIconControl`. Its
constructor performs its original property update once before this module
clones only the child icon's drawing slot. The enum presentation index 8 maps
to mode enum 7. In that case native clipped Rectangle fill draws a K; all
other modes retain native drawing. Resources, subscriptions, hit testing,
remaining vtable slots and native lifetime remain intact. The child's parent
at `+8` is proven by `0x4ab898` → parent `VT+0x50` (`0x70c6c8`) → store at
`0x70c770`. No image resource number is guessed.

The graphical preset grid uses a separate `UiDataObjectIconDialog` path. Its
cell constructor is `0x507c68`, called at `0x508640` with six arguments. The
cell vtable is `0xb96820`; DTO, presentation index, panel and image child are
at `+0x80`, `+0x88`, `+0x90` and `+0xa0`. The child belongs to panel
`0xb84aa0`, whose parent is the cell. After the stock constructor completes,
the new wrapper clones only the image child's draw slot when the DTO is the
WhiteBalance setting and this cell's index is 8. The immutable icon mapping
maps localization ID 116 to image `0x2a7` (679); the wrapper verifies this
existing image. This K is drawn even when another WB mode is selected. The
native name label and secondary selection indicator remain intact. Both icon
paths preserve the native visibility flags and foreground/background fills.

Stock preset selector rows are separate 40-byte enum leaves (`0x4e6504`,
vtable `0xb8fde8`). Their original icon method `0x4e6c8c` supplies only a
selected checkmark (`0xe1`) or no icon. Their label uses original localization
ID 116; the central localization adapter renames that label Manual / 手动.

The central catalog supplies Manual, Manual White Balance (title 1260),
Temperature, Tint, Apply, Edit values, Applied, Could not apply white balance,
Applying..., and Unavailable. No paths or diagnostic numbers appear on the camera UI.

## Ownership and failure

Menus/dialogs allocated here are process-resident, matching the original
settings UI lifetime. No submenu object is appended to both parents. Borrowed
native controls/properties are not destroyed. Failed partial builds are held
without publishing a partial subtree; ambiguous native allocation ownership
is retained rather than freed. Native append exceptions pass through unchanged.
Extension dialog exceptions are contained and display Unavailable. A partially
constructed numeric axis is held after its first failed attempt, bounding
resident allocations rather than retrying ambiguous native ownership. Reentry,
foreign menu identity, wrong thread, installation stage and byte pin mismatch
prevent extension operations.

## Offline validation

`check_ui.py` binds seven hook instructions and 53 native ABI spans to immutable
P1Linux 6.03.21, 11,874,544 bytes, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
The 7.0.12 device feedback exposed an all-UI rejection: its old contiguous
`0x4e12c8` pin included `0x4e12f8`, which was already patched by the registered
`iq4_capture_mode_show_79` hook. A raw stock comparison therefore rejected
append and icon operations. The revised contract strictly pins the stock
neighbours and separately decodes that instruction as BL, requiring its target
to equal the linked `iq4_capture_mode_show_79` symbol. Original BLR, a different
BL target, wrong branch kind or changed stock neighbours all fail admission.

The checker compares every revised runtime window to the **actual final**
7.0.12 User image and audits every registered hook for overlap. Its small
show-window host fixture includes the actual patched bytes `4af3f994` and
exact linked target `0x435e020`. This fixes the earlier tests' stock-only
assumption. New evidence lives in
`analysis/firmware/manual_white_balance/ui/runtime_pin_grid_fix/`;
the old `UI_CONTRACT.json` and frozen 7.0.12 evidence remain unchanged.
The default checker uses the checked-in small fixture and its frozen
`LEGACY_RUNTIME_AUDIT.json`; it does not require the old complete User or old
build directory. To independently re-read the old ELF, pass `--legacy-user`
and `--legacy-link-report`. This verifies the previously recorded audit and
file hashes without presenting the frozen record as a new full-image read.

`STAGE_TIMING.json` records the startup ordering. The executable entry supplies
CSU callback `0x9ef0b0` to libc startup, which completes its init array before
main `0x40b4e8`. The added initializer synchronously publishes stage 100 after
the sealed-link/RTTI checks pass. Main then reaches application startup
`0x40b994`, native startup constructor `0x418e00`, and the UI configurator
constructor at call `0x4270dc`. The UI manager is initialized at `0x4edc44`
before the WB append sites. Failed extension admission intentionally retains
its earlier stage and skips these additions. The stage guard is unchanged.

```sh
python3 tools/firmware/manual_white_balance_84/check_ui.py
clang++ -std=c++17 -fexceptions -Wall -Wextra -Werror \
  tools/firmware/manual_white_balance_84/test_ui.cpp -o /tmp/iq4_test_manual_wb_ui84
/tmp/iq4_test_manual_wb_ui84
/tmp/iq4_test_manual_wb_ui84 pins
/tmp/iq4_test_manual_wb_ui84 bridge-stock
/tmp/iq4_test_manual_wb_ui84 bridge-wrong
/tmp/iq4_test_manual_wb_ui84 bridge-kind
/tmp/iq4_test_manual_wb_ui84 show-neighbor
/tmp/iq4_test_manual_wb_ui84 allocation
/tmp/iq4_test_manual_wb_ui84 numeric-allocation
/tmp/iq4_test_manual_wb_ui84 foreign
/tmp/iq4_test_manual_wb_ui84 legacy-list-layout
/tmp/iq4_test_manual_wb_ui84 dto-old-id-offset
/tmp/iq4_test_manual_wb_ui84 manager-uninitialized
/tmp/iq4_test_manual_wb_ui84 manager-wrong-back
/tmp/iq4_test_manual_wb_ui84 thread
/tmp/iq4_test_manual_wb_ui84 stage
```

If the macOS toolchain does not find libc++ headers, add its selected SDK's
`usr/include/c++/v1` directory with `-isystem`; no dependency installation is
required. The production recipe requires C++17 and exceptions.

After linking a new User, additionally run `check_ui.py --user <User path>
--link-report <LINK_REPORT path>`. This requires all four UI hooks to point
at the exact linked wrapper symbols and checks all runtime windows against
that final image.

The host fixture models the three native rows and exact list/DTO headers,
both separate icon paths and the graphical grid's nested parent chain. It
also exercises shared draft, native numeric
adapter callback and retained text, limit saturation, stack reentry, Apply
result semantics, pending input freeze, UI completion notifications, fallback
drafts, invalid numeric rejection, exact enum/icon
mapping, preserved icon slots/clip/color/background/visibility and failure admission. It does not
validate native firmware execution or screen layout. Font rendering, dialog
layout, gesture behavior and device persistence remain device acceptance work.

## Eyedropper isolation

Only the Auto-save target property (ID 125, metadata `0xf54490`, count 3) is
constructed with count 2. The main WB property retains all nine entries and
Manual remains selectable. Both the LV and replay eyedropper read the target
through a narrow getter wrapper: a previously stored target 7 (Custom3) is
returned as unsupported 0 to that picker switch. Its original default branch
skips saving a preset. C1/C2 and other values pass through. This neither rewrites
the persistent target on boot nor silently overwrites C1/C2. Users with an old
C3 target must select C1 or C2 once to resume automatic preset saving.

7.0.13 camera photographs show the Manual parent page but blank numerical
pages. The regression and correction are documented in
[the numeric UI and key report](../../../analysis/firmware/manual_white_balance_ui_fix_86/README.md).


## Last eyedropper readout page (7.0.17)

Both existing WB menu trees append a distinct `Pick: Get current values` submenu,
localized as `选择时：当前值获取`. Title ID1261 is handled by the native language
bridge. Four native rows display Temperature, Tint, Last pick source and Status;
their activation callback is inert. They share the UI-owner backend observation,
not the Manual draft. The result is approximate; before a pick the rows show
`--` and `No sample yet`. Restart clears the RAM record. No additional dialog,
worker, Apply button or persistent configuration is created.

## K long-press shortcuts and draft reset (7.5.14)

`shortcut_136.inc` derives the existing current-WB control and only the Manual
cell in the preset grid, through the already registered constructors. The
primary vtable preserves RTTI, destructors, property subscriptions and native
observers. Only gesture dispatch (+0x108) and mask setup (+0x120) change.
The original mask is preserved with Hold added; Tap and other presets are
forwarded to the original dispatcher. Main-screen Hold is intercepted only
when the current WB icon is K. The grid K cell also works from Auto or another
preset. A gesture session/start tuple prevents repeated Hold notifications
from opening the popup more than once.

The shortcut lazily creates a separate native 0x4b8 property-menu dialog and
menu tree, so it works without an earlier visit to WB Settings and does not
attach existing menu nodes to a new parent. Numeric dialogs and drafts are
shared. Unknown UI ownership, byte mismatch or construction failure leaves
native gestures available; ambiguous allocation is not repeatedly retried.

Restore to default resets only the draft to5000 K / zero tint. Existing
increment choices remain. No settings request occurs until Apply; pending
Apply blocks reset. Opening, holding and resetting never write RAW, Black Ref,
calibration or backup files. `check_shortcuts.py` binds nine additional native
windows and can verify them in the final linked User. These checks plus the
host UI regressions are offline evidence, not camera gesture acceptance.
