# External Frame Averaging and the Sensor+ Dual EXP guard

**Interpretation correction, 2026-10-24:** the old emulation labels call Settings+0x828 “BlackControl”; its constructor and RTTI prove it is **ShutterMode**. The saved-value test remains valid, but is not a test of saving BlackControl. Native FA sends one sequence-start GlobalRemote, then CaptureManager runs the acquisition loop; the InProgress passthrough guard must not be read as proof that the UI sends RemoteCapture for every frame. See [the verified sequence and accumulation study](../frame_averaging_144/README.md). Historical JSON records are retained without rewriting.

The user reported that Capture One CMD+K and a **remote-release cable on the back's 12pin connector** took an ordinary single frame while the native Frame Averaging tool was open and configured. This cable is not a mechanical PC-sync input. Separately, entering native Dual EXP from IIQ14 Sensor+ produced a full-resolution image; the requested behavior is to refuse that combination.

## Original behavior and implementation

The input is the exact P1Linux 6.03.21 application, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. This repository does not contain the manufacturer's source code.

The original Dual EXP `OnShow` saves the selected CaptureFormat, then sets it to enum2 and sensor operation3. The original format table at `0xc05630` maps enum5 to the binned Sensor+ operation2. Consequently, guarding only the exposure phase is too late: the selected Sensor+ format has already been replaced. The extension now rejects known Sensor+ **before** delegating the page show, with an English/Chinese warning. It also refuses a new ordinary RemoteCapture if the Dual tool is active and a subsequent external format change selected Sensor+. It does not rewrite the format or sensor operation.

Frame Averaging has a separate native sequence-start command. The original page sets `FrameAveragingIsActive` on open and clears it on close. Its handler sets `InProgress` before issuing individual global RemoteCapture requests. A shared ordinary request does not, by itself, constitute a request to start the averaging sequence.

The added BL at `0x8f7d88` replaces only the original RemoteCapture getter before the `XfCameraInterface` model-specific dispatch. It first executes the original getter. For a validated, active, non-running native FA tool, it consumes that ordinary request with the original bool setter, then publishes the original `StartFromIqp` command. The manufacturer's existing helper performs its wake/ready checks and sends native FA Start. Native FA still owns frame count, accumulation, ES preparation, BlackControl, stop/abort and restoration. Internal requests with InProgress set pass through the original getter. The native maintenance command and electrical PC-sync path are not hooked.

The retained pointer is the process-lifetime native FrameAveragingEventGroup, obtained from a type-checked native dialog; no borrowed UI list iterator/control is retained. Binding, property vtables/names and Active/InProgress are checked before routing. An unrecognised binding retains native behavior. Once a request has been consumed, a subsequent notification failure cannot fall back to an ordinary single-frame exposure; the UI receives an unconfirmed-request warning.

The ordinary main page is deliberately checked separately. Original FA Close aborts the sequence and clears Active. A remembered frame-count setting alone does not arm FA for all later ordinary shots. This change applies while the native tool is active, including its settings page, rather than introducing an implicit persistent shooting mode.

## Verification and limits

`STATIC.json` binds the new hook, enum mapping and 20 finite runtime windows. `route_pins_123.h` is generated from these original windows; registered hook instructions are excluded from its new windows and verified separately. Existing standby and delay runtime checks accept only this build's exact additional BL, while preserving all surrounding original bytes.

Run static verification with:

```sh
python3 analysis/firmware/capture_input_123/check_native.py --check
```

With Unicorn installed, `--check --emulate` executes the original native helper in 16 active/ready/model combinations and the original FA setup. OS services, getters, settings setters and notifications are explicit doubles. `NATIVE_EXECUTION.json` records that execution, including preservation of saved BlackControl, shutter and ES values. It does **not** emulate physical input delivery, sensor frames, RAW accumulation, final dynamic range or card saving. The existing `delay_tools_cancel_107/check_native.py --check` independently rechecks the original abort/restore sequence.

The formal `capture_mode_output` host case covers shared input routing, stale requests, internal-frame passthrough, closed/main state, output guards, unknown bindings, notification failures, Sensor+ entry and late-format refusal, bilingual warnings and unchanged maintenance dispatch. The source names for C1 and 12pin represent delivery to the same boundary; they are not hardware transport simulations.

Actual Capture One and 12pin triggering, configured frame-count completion and final averaged RAW still require device acceptance. The feature must not be declared fixed on hardware solely because this offline test passes.
