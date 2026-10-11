# Host verification for IQ4 7.0.7

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## Additional checks

- [JPEG_8K_STATIC_HOST.json](JPEG_8K_STATIC_HOST.json): scope, inputs and limits of the 16-ROI correction.
- [NATIVE_8K_CHECKS.json](NATIVE_8K_CHECKS.json): 13 hooks, 116 original byte windows and 31 workspace checks, bound to this User.
- [NATIVE_8K_RESOURCES.json](NATIVE_8K_RESOURCES.json): 114 static resource instruction checks.
- [WORKSPACE_GUARD_HOST.json](WORKSPACE_GUARD_HOST.json): the host fixture rejects false success after native OOM; removing the guard fails the same test.
- [Pixel evidence](../../analysis/firmware/jpeg_7680_80/PIXEL_CORRUPTION.md): the prior corrupt JPEG is not published; its dimensions, digest and bounded raster model are recorded.

The current candidate was not run on a camera. Two complete source builds and the 23 formal host groups passed; 57 build-tool and 7 diagnostic tests also passed. None proves real RAW rendering, image seams, timing, Black Ref behavior or recovery on hardware.
