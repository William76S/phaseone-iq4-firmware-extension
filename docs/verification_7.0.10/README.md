# Host verification for IQ4 7.0.10

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## Supplemental JPEG checks

- `NATIVE_JPEG_CHECKS.json`: exact18stock/linked JPEG hooks,131ABI windows/16732bytes; unknown modified instructions refused.
- `RESOURCE_CHECKS.json`:114stock resource/ownership/metadata instruction checks.
- `NATIVE_24MP_CHECKS.json`:61instructions in the low-scale native branch,15windows/1704bytes.
- `NATIVE_PACKING_CHECKS.json`:69stock instructions,9windows/1092bytes for channel order, region/stride and producer descriptor reads.
- `PACKING_LINKED.json`: actual2packing BLs and linked NEON ld4(v0..v3)/st3(v1..v3), bound to finalUser andrenderobject.
- `PROFILE_ABI.json`:3actual production AArch64 timing wrappers and linked forwarding checks, including96-byte indirect result/80-byte stack.
- `TOOLS_TESTS.json`:57actual maintenance-tool tests, current sources identified.

`CURRENT_HOST_TESTS.json` contains25groups, including SIMD and scalar copies checked independently, 24MP rotation/fence/failure tests and readonly4K request attribution. Factory pixel processing is supplied by explicit fixtures, not executed on the host. No7.0.10 device timings or image-quality measurements exist yet.

The previous7.0.9 user report is retained in `../verification_7.0.9/DEVICE_TIMING_USER_REPORT.json`; it is not reused as current-device acceptance. See [release notes](../RELEASE_7.0.10.md) and [installation/recovery](../../deploy/iq4_7.0.10/README.md).
