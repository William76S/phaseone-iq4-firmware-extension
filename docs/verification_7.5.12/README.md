# Host verification for IQ4 7.5.12

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## 7.5.12 Digital-format LV

- 204 objects, User and FWP match between two complete source builds.
- 178 linked branches and 1618 original pin windows pass.
- 70 formal host groups / 297 invocations and 61 build-tool tests pass.
- Five existing UI/display objects changed (0, 1, 64, 162, 163), plus new object207; the other 198 previous objects are identical to7.5.11.
- Host display tests cover mask Off, zero opacity, independent physical-format crop, grid clipping and unchanged source pixels. Runtime tests cover ownership, refusal, video pan reset and rollback. Both native menu navigators and Chinese/English labels are covered.
- Selected original ARM64 coordinate and ROI-selection instructions executed with explicitly mocked hardware ports. See [native mapping evidence](../../analysis/firmware/digital_zoom_132/NATIVE_MAPPING.json).

These results do not prove camera behavior, crop RAW/JPEG output, persistence of the new RAM-only choice, or an independent recovery path. No camera was accessed.
