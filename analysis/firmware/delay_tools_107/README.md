# Delay Capture display in the original capture tools

This change presents the existing Delay Capture countdown in the original Dual Exposure and Frame Averaging interfaces. It does not introduce a second timer or change either tool's RAW capture sequence. “Dual Exposure” here means the original two-exposure RAW tool, not the extension's JPEG double-exposure overlay.

## Why the countdown was missing

Both tools already reach the original TechCam delayed capture request. Dual Exposure's capture button is bound to the shared `RemoteCapture` property. Frame Averaging first prepares its sequence, then sends that same property through its handler. The original tool buttons instead bind their numeric display to actual exposure time; they do not display or subscribe to the Delay Capture remaining-time property.

Frame Averaging also hides its Start panel as soon as the sequence becomes active. Its visible progress panel therefore needs the countdown; drawing only on the hidden Start button cannot solve the problem.

## Implementation

The new `tool_ui_107` module records the two original capture controls after their original constructors return. It validates the original dialog, child control, UI thread, root properties and current dialog before using the record. The constructors already read the published root and Settings objects before these registration points.

The module subscribes the controls' existing native UI clients to `TimeToCapture` (`Settings + 0x28e0`). Each native property notification reaches the existing UI event callback. A small callback-tail bridge invalidates the current tool display and its dialog through the original UI dirty/wake path. No new timer, new thread, capture setter or XI-thread drawing is introduced.

When the shared cancellation module reports a currently waiting ticket for the same `RemoteCapture` owner, drawing substitutes the remaining whole seconds. Dual Exposure uses its original capture button, font, box and colors. Frame Averaging uses the visible progress label with that label's original font and foreground/background colors. On commit, cancellation, a foreign ticket, a hidden or changed page, or failed validation, the original drawing continues. The exposure properties and numeric bindings remain untouched.

The input helpers only identify the original tool properties and return their validated shared capture/Frame Averaging Abort aliases. The shared cancellation module owns the cancellation race and capture lifecycle. Waiting Frame Averaging must use the original Abort path rather than only Stop, because Stop alone does not retire the pre-capture sequence. Original Stop behavior remains applicable after capture has committed.

The control's original timer destructor clears its registry entry and then invokes the original destructor. The native UI client retains responsibility for unsubscribing its events.

## Exact build contract

`NATIVE_UI_CONTRACT.json` records the original ELF SHA-256, six replacement sites, six continuation/native aliases, and 29 unchanged instruction windows. The generated production header uses the same windows. Hook words are excluded from those unchanged windows and must separately match the exact registered replacement in the final build.

The three constructor/draw details that are easy to get wrong are covered by the execution check:

- The original capture-control constructor has five arguments passed on the caller's stack. Its wrapper copies those arguments before calling the original constructor.
- The draw bridges preserve all caller-saved integer and vector registers and condition flags, then either restore the overwritten native instruction or enter the original draw return path.
- The label bridge is before temporary rectangle construction; skipping its original text body does not abandon an object or cleanup operation.

## Verification and limits

`HOST_UI_RESULT.json` exercises identity failures, current-page changes, actual-ticket conditions, input mappings, colors, destruction and exception fallbacks with host services.

`check_production_ui.py` freshly compiles the production C++ and assembly. It executes the unchanged original AArch64 constructor, property setter, UI callback and drawing instructions with the compiled bridges. It checks 3 → 2 → 1 second updates and restoration of the original display, verifies native dirty flags and manager wake propagation, and deliberately clobbers caller-saved registers in bridge ABI tests.

`PRODUCTION_UI_EVIDENCE.json` records the stock and compiled-object hashes, execution outcomes and the explicit doubles. OS queued delivery, ticket ownership services, current-dialog/thread services and graphics backends are represented by ports; this is not a camera test or a visual hardware acceptance result. The firmware package must still be linked and its complete pin set checked by the main build.

Run from the repository root:

```sh
build/native-audit-env/bin/python tools/firmware/delay_capture_98/generate_tool_ui_pins_107.py --write
build/native-audit-env/bin/python analysis/firmware/delay_tools_107/check_production_ui.py
```

The host test compiles `tool_ui_107.cpp` with `test_tool_ui_107.cpp` and `IQ4_DELAY_TOOLS_HOST107`. On macOS, use the active Xcode SDK and its C++ headers, as recorded in the build command used for `HOST_UI_RESULT.json`.
