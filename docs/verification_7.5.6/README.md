# IQ4 7.5.6 offline verification

Two complete builds from the same source root produced 205 identical objects and byte-identical User/FWP. There are 173 registered hooks and 1611 checked original-byte windows; the only added hook site versus 7.5.5 is 0x8f7d88. These are separate output directories, not an independent clone or Linux-host build.

- P1Linux/IQ7.05.6, System9.05.6, date 2026-10-19.
- FWP 14975436 bytes; SHA-256 `d93689f8e2c4b8fba5c2b187c2792567d791976f41720ae76e19accac6a6c335`.
- `CURRENT_HOST_TESTS.json`: 70 formal groups, 269 scenario invocations passed; 61 build-tool tests also passed.
- `NATIVE_CAPTURE_INPUT_STATIC.json`: exact original hash, format mapping, source/target and finite runtime windows.
- `NATIVE_CAPTURE_INPUT_EXECUTION.json`: original AArch64 helper in 16 active/ready/model combinations and FA setup; native service calls are explicit doubles.
- `ADDITIONAL_CHECKS.json`: source identities, unchanged existing hook bindings, original FA restore recheck and host ASan/UBSan.

No camera was connected, controlled or flashed in this work. Physical C1/back 12pin delivery, configured frame-count completion, actual RAW averaging/Black Ref and current-version stability remain pending. The host transport labels describe the same input boundary; they do not emulate USB or an electrical cable. Sensor+ is refused before native Dual changes the RAW format. Ordinary main-page behavior, maintenance inputs and RAW processing retain their native paths.

[User steps](../RELEASE7.5.6.md) · [Original analysis](../../analysis/firmware/capture_input_123/README.md).
