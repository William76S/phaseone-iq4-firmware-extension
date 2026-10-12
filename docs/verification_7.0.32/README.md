# Host verification for IQ4 7.0.32

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## Current result

- 184 objects rebuilt twice; per-object bytes, User and FWP match. 121 registered branches and 1242 original instruction windows pass.
- 45 current host groups pass, including standby lifecycle, cancellation/shutdown, receipt-lock contention, observed event failure isolation and localized read-only UI.
- 61 reproduction-tool tests pass. Six AArch64 wrapper emulation cases preserve original arguments, stack, callee-saved registers and return address. These are host/static results.
- Current release hardware acceptance is pending. This revision only read an already-connected **7.00.31** camera through Capture One; no camera settings, captures or firmware installation were performed. The operator has no mechanical lens/shutter available. See `PREVIOUS_FIRMWARE_READ_ONLY_OBSERVATION.json`.
- The diagnostic counters are native software notification attempts, not electrical edges or a hardware Ready signal. Concurrent updating LV/full-RAW exposure remains unimplemented; indefinite idle and repeated sync need actual hardware tests.

[Feature and friend-test procedure](../RELEASE_7.0.32.md) · [Installation](../../deploy/iq4_7.0.32/README.md)
