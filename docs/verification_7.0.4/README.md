# Host verification for IQ4 7.0.4

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

8K correction evidence: [JPEG_8K_STATIC_HOST.json](JPEG_8K_STATIC_HOST.json)
records the prior reported SOURCE rejection and the RAW-package/decoded-view ABI
correction. [NATIVE_8K_CALL_CHECK.json](NATIVE_8K_CALL_CHECK.json) covers12 exact
calls/71 ABI windows/9944 bytes and simulates the exact linked runtime pins.
[NATIVE_8K_RESOURCES.json](NATIVE_8K_RESOURCES.json) binds114 resource instruction
checks. The poison fixture now separates the package from the initialized reader
and decoded pixel view; it reproduces the old admission bug and passes the corrected
source. This does not prove that the reported hardware failure or native8K export
has been resolved. Colour, seams, memory, card publication and shutdown remain pending.
