# IQ4 7.5.7 verification

Two complete source builds produced205 matching objects and identical User/FWP. P1Linux/IQ7.05.7, System9.05.7, date2026-10-19. FWP14976500 bytes, SHA-256 `cc98a46a815abdda22138b76fb9879f0d9ba2ea29f231e3b2803033d20346175`.

177 registered hooks and1611 original-byte windows match. Compared with7.5.6, only four observational BL sites were added: partition wait, mount, and two native df call sites. No previous hook target was removed or retargeted. All70 formal host groups (269 invocations) and61 build-tool tests passed. The host report's current source identities were checked by release_bundle after promotion; sources did not change between that host run and the final matching build.

New host cases check complete arguments, signed mount failure, command status isolation, exceptions, nested XQD-owner attribution, first-success freeze and unrelated-call passthrough. New UI rows are checked in both languages. `STARTUP_MOUNT_STATIC.json` binds exact original calls and real mount/system ELF imports.

`DEVICE_USER_READOUT_20261019.json` is the user's earlier whole-mount measurement; the exact installed image and measurement-status row were not verified. It is not acceptance of this release. The new three child timings have not been read on a camera; no camera was connected/flashed in this work and no startup speedup has been implemented.

[User steps](../RELEASE7.5.7.md) · [Analysis](../../analysis/firmware/startup_124/README.md).
