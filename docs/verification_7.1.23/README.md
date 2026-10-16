# IQ4 7.1.23 verification

Two complete source builds from one macOS arm64 source root produced identical 203 objects, User and FWP. This does not establish an independent clone, Linux or camera acceptance. Original pins pass 1591 windows across 161 hooks. CURRENT_HOST_TESTS.json binds 68 passing formal groups; TOOL_TESTS.json records 61 passing tooling cases.

SANITIZER_TESTS.json binds backend/runtime AddressSanitizer and UndefinedBehaviorSanitizer runs plus runtime ThreadSanitizer. All passed. The cases cover descending runtime levels, level-to-level transitions, readback disambiguation, partial/failed/delayed writes, restore failure, external changes, load thresholds, mixed samples, sampling gaps, shutdown and real concurrent work admission at each tier. The source identities were rechecked when collecting this evidence.

Existing formal fixtures also cover native resource admission, capture plans, RAW/Black Ref/FA/Dual delegation and extension JPEG/card/tether/composite/gallery/video performance scopes. They do not execute the proprietary RAW pixel pipeline or prove actual sensor timing, image quality or Black Ref correctness on hardware.

No camera was accessed, written or flashed. The prior 7.1.22 user report of 533 MHz at the first low tier is retained under that version; it does not validate the new lower tiers. Frequency readback uses a conservative proportional admission model that may reject a legitimate nonlinear tier. Watts, temperatures, sustained lowest-tier residency and full device compatibility remain unmeasured.

Firmware SHA-256: `b77cb20f5b025dfe4a1be4a42a5be5b025146a7f3abe9c70ae6c7412006ace17`.

[User procedure](../RELEASE_7.1.23.md) · [Backend contract](../../tools/firmware/power_policy_117/README_BACKEND.md) · [Current source-build identities](SOURCE_BUILD.json).
