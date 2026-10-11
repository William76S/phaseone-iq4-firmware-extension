# Host verification for IQ4 7.0.3

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

8K-specific evidence: [JPEG_8K_STATIC_HOST.json](JPEG_8K_STATIC_HOST.json) binds
12 exact calls / 54 ABI windows / 6408 bytes, 86 resource instruction checks,
and the source identities. [NATIVE_8K_RESOURCES.json](NATIVE_8K_RESOURCES.json)
is a read-only stock analysis; [JPEG_8K_REPLAY_DECODE_HOST.json](JPEG_8K_REPLAY_DECODE_HOST.json)
uses the actual production decoder on host-generated 7680 JPEGs. Neither is
proof of successful native camera RAW rendering. Current hardware acceptance,
ROI seam/colour quality, peak memory, storage, replay and shutdown remain pending.
