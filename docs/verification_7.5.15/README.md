# Host verification for IQ4 7.5.15

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## Anti-flicker status verification

- 207 source objects and final User/FWP match across two complete builds.
- All206 previous objects match7.5.14; object210 adds the status indicator.
- 179 registered hooks and1651 original-byte windows pass.
- 73 host groups /308 invocations and61 build-tool tests pass.
- New host cases cover50/60/Off, actual-route colour, same-frequency colour
  changes, queued notifications, original notifications/layout, wrong thread,
  allocation and identity refusal, native destruction and byte mismatch.
- The final User passes all33 additional status/property/UI contract windows
  and the exact linked status-layout call replacement.

No camera was accessed. Device rendering and setting/body transitions remain
unverified. [Additional checks](ADDITIONAL_HOST_CHECKS.json).
