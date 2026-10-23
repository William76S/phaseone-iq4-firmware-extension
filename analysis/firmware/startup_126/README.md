# Diagnosing XQD verification admission

7.5.8 did **not** enable its fast mount path in the user's reported boot. The user read `Original`, capacity reporting `32.6 / 1`, and verification `0.0 / 1`. The verifier ran once, but elapsed time rounded to one decimal place does not identify which requirement failed. The old version did not record that requirement. The exact installed hash was not independently read. See [the original replies](DEVICE_USER_READOUT_20261019.json).

## Proven offline defect

The raw device-open flags were `0xa0080`. On this IQ4 ARM64 kernel, the no-follow bit is `0x8000`; `0x20000` is the large-file bit that the kernel already supplies. The previous flags therefore did not enforce the intended refusal to follow a symlink. The corrected combination is `0x88080`: readonly, exclusive, no-follow and close-on-exec. This tightens the intended check; it does not make an unsuccessful exclusive open succeed or relax FAT validation.

[probe.py](probe.py) binds the exact Boot and kernel hashes, reconstructs the actual syscall-table slots, and checks the original open flag branch and stat copy instructions. [NATIVE_ABI.json](NATIVE_ABI.json) records the result. The target build now independently checks flags, stat layout, capacity ioctl, mapping flags and syscall numbers against its ARM64 headers. Host fixtures alone previously repeated the incorrect flag literal and did not catch it.

**The flag error alone does not explain the user's rejection.** It is not evidence that 7.5.9 speeds up this card.

## Capturing the actual rejection

The first mount's verification result, positive Linux errno and completed-read byte count are now frozen alongside timing. Results distinguish open/stat/block identity/capacity/mapping/read/EOF/budget failures, unsupported FAT sectors/layout/geometry, unknown or invalid FSINFO, changed metadata, count mismatch and cleanup failure. Cleanup errors override a successful proof and keep the original mount options. Exceptions and failed admission are explicit. No paths, image data or card contents are exposed by the menu or written to a new log file.

System Settings → Startup Timing adds **Verification result / 校验结果**, **Verification error / 校验错误码**, and **Verification bytes / 校验已读字节**. After one normal restart, read the result and error; byte count is supporting information. No photograph is required. No new sampling worker or persistent setting is added.

The existing proof requirements and original fsck, df, capacity publication, mount error behavior, full-card handling, RAW and Black Ref processing are preserved. No new hook, device session, card write or kernel modification is introduced. Read [the proof contract](../startup_125/README.md) for the unchanged bounds and cleanup policy.

## Verification and remaining work

The host tests exercise all reported failure stages, exact errno preservation including EBUSY and ELOOP, zero device size, full/ordinary FAT counts, EOF/partial reads/EINTR, stale metadata, time budgets, uncertain cleanup, frozen snapshots and every bilingual result. The ARM64 target compile checks the real target headers. Complete source build receipts are in [7.5.9 verification](../../../docs/verification_7.5.9/README.md).

These are offline results. The next required hardware evidence is the actual rejection reason or successful fast-path admission, followed by capacity reporting duration and correct storage. Do not remove O_EXCL, trust FSINFO without counting, increase budgets blindly, delete df or claim a speedup merely to get past `Original`.
