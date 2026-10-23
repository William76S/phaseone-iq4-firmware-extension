# Host verification for IQ4 7.5.13

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## CUBE LUT verification

- 206 objects and final User/FWP match across two complete source builds.
- 178 native branches, 1618 original pin windows; no additional stock hooks.
- 72 formal host groups / 303 invocations and61 build-tool tests pass.
- Core/import AddressSanitizer and UndefinedBehaviorSanitizer checks pass.
- Actual display callback tests prove LCD bounds/alpha and unchanged source pixels. Actual card/IQP transform tests prove graded private pixels before encoding, frozen capture choice and model release.
- Card tests include4K/24MP, composite output, unavailable buffer and invalid model key; failures retain RAW and retire known clients.
- Seven existing objects changed, two were added, and197 previous objects match7.5.12. No implicit init/fini arrays remain.

No camera was accessed. Import timing, actual frame rate, image appearance and restart playback remain unverified. Grouped IIQ+JPEG still may select its ungraded RAW preview.

[Source/ownership evidence](../../analysis/firmware/cube_lut_133/EVIDENCE.json) · [Extra checks](ADDITIONAL_HOST_CHECKS.json)
