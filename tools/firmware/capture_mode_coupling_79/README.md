# RAW capture modes, output format and standby selection

From 7.5.6, this module also refuses native Dual EXP when the selected RAW CaptureFormat is Sensor+ (enum5), **before** native OnShow forces the full-size enum2. A late tethered change to Sensor+ is refused at the shared RemoteCapture input while the Dual tool is active. The original format is read, not overwritten; the separate two-shot JPEG overlay is unaffected. Both warnings follow the camera's language.

The additional exact getter hook at `0x8f7d88` routes an ordinary RemoteCapture on an active, idle native Frame Averaging tool through its existing `StartFromIqp` helper. That preserves native wake/ready checks, frame count, accumulation, BlackControl and restore. InProgress internal per-frame requests stay on the original path. Native Close clears Active, so ordinary main-page capture is not implicitly armed from remembered frame-count settings. This addresses the shared input used for the reported C1 CMD+K and back 12pin remote, not the mechanical PC-sync signal. See [original evidence and limits](../../../analysis/firmware/capture_input_123/README.md). Physical input delivery and final accumulated RAW require device acceptance.

This adapter guards entry to the original Frame Averaging and Dual EXP tools. From 7.1.16, selecting **Always On** rejects entry to either tool before its native show path changes capture configuration, including when standby is temporarily paused for LV. The explanation asks the user to select **Original** first; it does not change the standby selection itself. It reuses the bilingual native warning and its short-press confirmation/back behavior. Ordinary capture, Black Ref and unrelated original dialogs keep their native dispatch.

This adapter also couples the output policy to those RAW tools. These tools depend on the original RAW capture sequence. When the current final output is JPEG Only, opening either tool displays a translated explanation instead of changing the capture configuration. A native message dialog provides the explanation and its original close button returns to the previous screen. A short press of the upper-left physical key also dismisses this warning, without a hold.

The explanation reuses the original MessageDialog and its 800 × 480 logical canvas. The original dialog reserves a left icon column and bottom-anchors its right-hand text; simply hiding its icon leaves the explanation off-centre. The adapter now repositions the existing 612 × 440 text panel and 128 × 128 confirmation target around the logical horizontal centre. The original text label receives explicit line breaks in both languages, because its renderer does not automatically wrap a long line. The default error number is cleared and its footer hidden. No child is attached twice, and the original text alignment, display projection and confirmation observer remain in use.

The adapter also refuses a switch to JPEG Only while either RAW tool remains open, including when a settings popup covers that tool. IIQ Only and IIQ+JPEG remain available. Ordinary capture, Black Ref, calibration and unrecognised original dialogs keep their original dispatch. The extension does not change RAW pixels, compression or bit depth.

`policy.h` exposes `iq4_stock_storage_effective_output_79`. It validates the current storage binding, reads the shared output format, card presence and original SD mode twice, and evaluates the existing storage plan. SD-only, XQD-only, primary storage, archive and overflow therefore use the same policy as the capture owner. An unknown or changing snapshot returns no decision. The query does not acquire a catalog lease, scan files, allocate memory or perform card I/O. The two-shot overlay uses this query separately: its live guide is allowed for RAW output, while saving its JPEG composite requires a JPEG output policy.

Three instruction hooks cover both opening the tools and starting capture after a slow card has become ready. The show bridge at `0x4e12f8` receives the original manager, dialog and delegate. The Frame Averaging start at `0x79f8a4` rejects JPEG Only before the original idle handler changes sequence state. The capture-manager event bridge at `0x792d4c` clears only a pending native Dual EXP start when the original tool is active, sensor mode is Dual EXP and the output is known JPEG Only; it then delegates every original event. It deliberately does not require an already-true Ready flag: the original manager can receive a node-ready event, become ready and start capture within the same callback.

A rejected worker-side start posts an owned original `OsEvent` to a verified original UI queue. The observer constructs and shows the explanation only on that queue's recorded UI thread. No recording or live-view initialization is needed. A worker never constructs or shows a dialog. The event and observer remain resident for the process lifetime so native queued references cannot outlive their storage.

`pins.h` checks the original ABI windows and excludes its three patched instructions and the existing RAW-receipt enqueue hook at `0x79d300`. The complete input application is bound to P1Linux 6.03.21 by the production build. Do not transplant these addresses to another version.

For verification:

- Run the repository's `python3 tests/run_current.py`; the `capture_mode_output` case exercises 54 output/card/SD-mode combinations, changing snapshots, active dialogs beneath popups, late card readiness, the Dual pending-start/node-ready case, native warning reuse and closing, worker and wrong-queue refusal, bilingual explanations, and unchanged Black Ref dispatch and exceptions.
- Run `python3 tools/firmware/capture_mode_coupling_79/check_original.py path/to/P1Linux_6.03.21.bin` to verify the original dispatches, tool launch/start boundaries, node-ready behavior, typed Dual sensor mode, bool setter ordering, intrusive lists and message/event sizes against the exact original hash.
- Build with the current source recipe. The adapter is compiled as a new AArch64 object; a historical object is not an input.

The selected-standby entry checks must cover both effective and LV-paused states, every output format, a repeated tap while the warning is open, return to Original, and unrelated native dialogs. This UI guard does not expand standby capture admission or change the JPEG Only worker-side safeguards.

These are static and host checks. Current firmware still needs camera acceptance for the warning, repeated mode changes, card insertion and removal, late card readiness, and ordinary/Black Ref capture. The bridges cover the original on-camera model paths; they do not claim to intercept unknown external SDK or service commands. From 7.1.17 the format guard reads the stable, type-validated selected output mode, including cardless tethering. A missing card does not make a known JPEG Only selection unknown. Uninitialised, inconsistent or invalid settings still return unknown; physical-card routing remains a separate check.

The warning owns a copy of its secondary key vtable at `dialog+0x80`.
Only its first, short-key handler changes: key 0 closes the warning if it is
still the topmost dialog. A foreign receiver, other key, stale callback or an
overlaid dialog causes no close. The original hold/repeat and destructor slots
are copied unchanged. Other MessageDialog instances and all capture gates are
untouched. The stock CommonDialog handler `0x4fa70c` independently identifies
key 0 as Back; the stock MessageDialog instead inherits the inert handler
`0x4c1248`. Tests exercise both short-key close and touchscreen confirmation.
