# IQ4 7.5.9 offline verification

Two complete source builds from one source root produced 205 byte-identical objects and matching User/FWP. P1Linux/IQ7.05.9, System9.05.9, date2026-10-19. FWP14978732 bytes; SHA-256 `5f527980b5a8e03c3c52bd92bbaef3d916585dc49dc98b1901fe306cd6bf2843`.

All177 hook sites and symbol bindings are unchanged from7.5.8;1611 original-byte windows pass. Only localisation object162, startup runtime205 and startup UI206 changed. Other image-processing objects match7.5.8. All72 formal host groups /271 invocations and61 build-tool tests passed.

`NATIVE_ABI.json` pins the actual Boot/kernel, eight syscall-table slots and four selected open/stat instructions. The production target compile additionally checks ARM64 open flags, stat size/mode offset, capacity ioctl, mmap flags and file/memory syscall numbers against its target headers. The corrected open flags are0x88080; the old0xa0080 did not set the ARM64 no-follow bit. This is a proven defect, not a proven cause of the user's fallback.

`ADDITIONAL_CHECKS.json` records tested source identities,21 FAT cases,16 production syscall-port cases, runtime/UI results, ASan/UBSan and changed objects. The runtime sanitizer exposed an out-of-bounds intermediate pointer in the synthetic device-path reader; parentheses were corrected in the test fixture, sanitizer and the complete formal suite then passed. The firmware path reader did not contain that expression. Device operations are mocked in host tests; real I/O and mount latency are not simulated.

`DEVICE_USER_READOUT_20261019.json` preserves the user's prior Original /32.6s capacity /0.0s verification feedback. It establishes that the fast path did not activate in that reported boot. Exact installed hash was not independently read. 7.5.9 now records the actual rejection reason, errno and completed-read bytes, but the new hardware result is pending.

No camera was connected, controlled or flashed in this work. Current-device admission, actual free-space correctness, storage behavior and startup improvement remain unverified. Native FAT proof, original fsck/df, capacity publication, full-card behavior, RAW/Black Ref and cleanup contracts remain in place. No new hooks or workers were added.

[Readout steps](../RELEASE7.5.9.md) · [Implementation and limits](../../analysis/firmware/startup_126/README.md).
