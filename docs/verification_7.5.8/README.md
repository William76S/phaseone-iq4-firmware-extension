# IQ4 7.5.8 offline verification

Two complete source builds from one source root produced 205 byte-identical objects and matching User/FWP. P1Linux/IQ 7.05.8, System 9.05.8, date 2026-10-19. FWP 14978020 bytes; SHA-256 `943529bee514671eeab35cf455bdc79990ff6b8517468ee8dd1378062dedbc21`.

All 177 hook sites and symbol bindings are unchanged from 7.5.7; 1611 original-byte windows pass. Only object 162 (localisation), 205 (startup/mount runtime) and 206 (startup UI) changed. Other image-processing objects match7.5.7. There are 72 formal host groups / 271 invocations and 61 build-tool tests passed.

`NATIVE_FAT_POLICY.json` binds the original User/Boot/Kernel identities and actual cache branches. `NATIVE_FAT_EXECUTION.json` executes original kernel statfs/FSINFO-import instructions with memory fixtures: valid free/full counts avoid the recount; unknown/invalid counts call an explicit stub. It does not emulate disk I/O or timing. `ADDITIONAL_CHECKS.json` records source identities, 21 pure-FAT cases, 14 production-syscall-port cases and ASan/UBSan checks. The runtime cases separately cover exact gate/fallback, signed errors, fresh-attempt lifetime and DVFS balance.

`DEVICE_USER_READOUT_20261019.json` is earlier user evidence localising 32.6s to capacity reporting. Exact installed hash/state and its last call count were not read directly. This is not acceptance of 7.5.8. No camera was connected, controlled or flashed in this work. Native cache admission, actual startup benefit, free-space correctness and real storage/removal behavior await device validation.

[User steps](../RELEASE7.5.8.md) · [Implementation and resource contract](../../analysis/firmware/startup_125/README.md).
