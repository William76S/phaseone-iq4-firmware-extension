# Film Settings and Manual WB popup correction

7.6.4 / 2026-10-26. This revision moves Film Grain and JPEG Glow into one LV Settings submenu, persists the complete glow selection, and corrects the popup used by both K long-press shortcuts.

## Menu ownership and startup

`localization_70/jpeg_menu.c` still provides the established checked native constructor and append ports. It now builds a detached Film Settings tree through `film_settings_151/menu.inc`. Its own UI queue/manager, native vtables, construction state and failure latch are independent of the JPEG Size/Crop tree. Only the existing LV Settings hook in `ratio_menu.c` attaches the completed group. Storage Setup no longer receives either effect menu. Construction/append failure does not publish a partial group and does not disable JPEG Size/Crop.

One resident group contains separate Film Grain and JPEG Glow submenus, preserving existing strength/size and mode/strength/radius/highlight choices. Private title1287 is appended to the enum and actual ARM64 language wrapper range; existing title IDs stay fixed. All effect selection callbacks validate the captured original UI queue and manager before writing settings.

Both effect choices restore during the existing extension startup; opening Film Settings retries transient reads. Moving the controls does not introduce Live View rendering of these JPEG effects. Pixel algorithms and per-capture immutable snapshots are unchanged.

## Glow storage

The existing checked grain store is parameterized by immutable per-feature specifications. Grain retains its exact `IQ4GR143`20-byte v1 record and filenames. Glow uses a separate `IQ4GL151`20-byte v1 record, `iq4-jpeg-glow151.cfg` plus `.bak`, in the same validated UBIFS root. It stores all four two-bit fields, validates all81 legal combinations, and rejects unknown versions, invalid values, symlinks, hardlinks and uncertain identity. Backup and current publication retain exclusive temporaries, exact inode checks, bounded I/O retries, fsync and rename. Unknown records are preserved.

A successful glow setter saves the complete word before atomically publishing it. Failure leaves the active word/checkmark unchanged. Off only changes the mode bits, retaining strength/radius/highlight choices for the next enable. Default is0x50 (Off, weak, normal radius, start220). The first missing-record load is read-only; invalid records remain Off. Transient read failure is retryable and prevents a setter from silently combining a new field with unverified defaults. Capture and pixel callbacks only read the atomic word, with no file I/O.

## K long-press native ABI

Both shortcuts share `ui.cpp::popup_ctor`. Its fourth C argument is native `w3`, a pixel width. The former code passed the private Manual WB title ID1260 and true; the stock WB popup call at0x4ee838..0x4ee84c supplies width750 and false. Native constructor0x4fad38 passes the width to its list at0x4faefc..0x4faf0c and computes unsigned centering at0x4faf38..0x4faf58. A title ID used as width can underflow that geometry. The corrected call matches the stock WB arguments; title localization comes from the existing Manual WB submenu.

The former host shim mislabeled this width as a title and asserted1260, hiding the mismatch. Its signature now mirrors all five native arguments and verifies750/false. `WB_NEGATIVE.json` tests the former production argument values with this corrected host ABI and records the failure. `NATIVE_WB_SHORTCUT.json` and `check_shortcuts.py` bind the unmodified original instruction windows. Short tap, cold main-screen hold, preset-grid hold, repeated holds, allocation refusal and draft-only reset remain covered. No WB setter is called merely by opening the popup.

## Verification boundary

Formal tests cover the complete storage failure matrix for the retained grain namespace, all81 glow combinations, backup/current bytes, namespace isolation, bad records/links, write/fsync/rename failures, new-process restore, Off parameter memory, immutable capture snapshots, both K entry points and27 distinct film-tree allocation failures. Targeted ASan/UBSan uses modeled native objects; its read fixture also fixes an intermediate out-of-bounds pointer expression (`actual + (p-base)`).

Full source builds, native byte checks and host tests cannot prove physical UI/restart behavior. No camera connection or deployment was performed. Device acceptance: locate LV Settings / Film Settings, select both effects, restart without opening the menu and take a JPEG; verify both K long presses open and close safely, then numeric edit/back/apply. The actual LUT, RAW/Black Ref, video and JPEG algorithms are unchanged.
