# Host verification for IQ4 7.0.5

These records validate two fresh complete source builds under one macOS arm64 source root, 170 objects each, with byte-identical objects, User and FWP. They do not prove an independent clone, Linux, camera installation, native rendering or recovery. All seven checks passed in each build, including 82 linked hooks; all 23 current host groups and 57 tooling tests passed. CURRENT_HOST_TESTS.json binds its recorded source/test inputs.

[JPEG_8K_STATIC_HOST.json](JPEG_8K_STATIC_HOST.json) records the prior “8K request mismatch” failure and three proven ABI mistakes: photo ID vs catalog slot, inclusive endpoint transformation of the stock full rectangle, and Request X,Y vs Settings Y,X. [NATIVE_8K_CALL_CHECK.json](NATIVE_8K_CALL_CHECK.json) verifies 12 exact bridge calls, 96 finite windows/13,324 bytes and 29 request-contract checks against the exact linked User. [NATIVE_8K_RESOURCES.json](NATIVE_8K_RESOURCES.json) verifies 114 resource instructions.

[OLD_7.0.4_REQUEST_REGRESSION.json](OLD_7.0.4_REQUEST_REGRESSION.json) binds the same corrected host fixture to an exact old source commit: it compiles but fails the first successful-render assertion. The new source passes photo IDs4242 and0, real zero-angle stock extents, coordinate swapping, half-pixel/clipped bounds, orientation ports and retained lifecycle/error cases. Native image services and rotated geometry remain host ports; production uses the exact pinned native geometry helper.

The camera was not accessed. Request acceptance, actual RAW render, colour/seams, memory, timing, card saving, replay, continuous captures, shutdown and Black Ref remain pending. Prior release evidence retains its original meaning.
