# XQD capacity reporting: reuse an independently verified free count

The user read the three added startup rows as 0.0s partition wait, 0.0s kernel mount and 32.6s capacity reporting. This localises the reported delay to the original synchronous `df` command. The trailing call-count character was a backtick, so the exact raw report is retained rather than silently assigning that count. The installed image hash and complete measurement status were not independently read.

## Why not simply remove df

The shipped `/bin/df` is a link to BusyBox 1.29.2. Upstream df calls `statvfs` on its resolved mount point. The IQ4 application's own `LinuxFileSystem` capacity methods also call the actual `statvfs` import, at 0x826bbc and0x826c74. Removing df could therefore move the first expensive query to the normal capacity/readiness path.

The exact Boot kernel has real FAT capacity-cache logic. Its `fat_statfs` calls `fat_count_free_clusters` when the free count is unknown or not marked valid. Its FAT32 FSINFO import marks a signed/range-checked cached count valid when the existing `usefree` mount option is selected. `probe.py` verifies the exact original Boot/Kernel hashes and machine instructions; it does not infer compatibility solely from upstream source.

The delay inside df has not been decomposed into individual kernel operations on the camera. A first free-cluster scan is the supported working hypothesis. The new release addresses that path without removing either the filesystem check or df itself.

## Admission and resources

For the first observed XQD mount attempt only, and only initial modes 0/3:

1. Run the original `fsck.fat -a` unchanged. Require this attempt's accepted return 0/256 and the exact same bounded device path at the subsequent mount call.
2. Open that partition **readonly, exclusively, without following a symlink**. Require an actual block-device inode and a successful `BLKGETSIZE64` capacity query.
3. Validate FAT32 geometry against the device bounds: sector/cluster sizes, reserved area, FAT size, ordinary mirrored-FAT layout, root cluster, FSINFO position/signatures and declared free count. Unsupported layouts retain native options.
4. In a temporary 64KiB anonymous buffer, count the actual free entries in FAT0 using the same 28-bit mask as the native driver. Skip the two reserved entries. Count zero is valid for a full card. Require exact agreement with FSINFO and unchanged boot/FSINFO sectors when reread.
5. Limit the scan to 128MiB of FAT entries and a 2-second software budget checked between read syscalls, with bounded partial-read/EINTR handling. A blocked kernel I/O call cannot be preempted by that budget.
6. Release the mapping and exclusive block-device claim **before** mount. An uncertain close/unmap disables further fast attempts for this process. Hold the existing DVFS work guard during verification.
7. Only after all checks succeed, pass `usefree` to the original vfat mount. Preserve source, target, type and flags. The original kernel validates FSINFO again and continues its normal allocation/free-count updates. Retain df, native capacity publication and full-card handling.

Mismatches, unknown data, I/O/allocation errors, budget exhaustion, changed source/options, nested mount work, other threads/media or unaccepted fsck results retain the original mount parameters. EINVAL from a usefree attempt retries once with the original options; other failures remain failures. No synthetic capacity, Ready or success is published.

This independent FAT comparison matters: accepting an fsck exit status alone is not enough reason to trust an arbitrary cached summary. Upstream dosfstools 2.11 includes auto-summary updates, but its historical close/flush status is not a complete write-success proof. The implementation does not depend on that implication or claim every vendor modification matches the archived source.

## Verification

- `NATIVE_POLICY.json`: original User/Boot/Kernel identities, actual capacity calls and cache validity branches. Boot/FPGA/driver bytes are not modified.
- `NATIVE_EXECUTION.json`: actual kernel statfs/FSINFO-import instructions with memory fixtures. Verified full/normal counts skip the recount; unknown/invalid counts take an explicit recount stub. This does not simulate a disk, sensor or measure throughput.
- Host tests independently cover FAT counting, stale summaries, full cards, malformed geometry, changed sectors, budgets and read errors. The production raw-syscall adapter is tested with explicit ports for readonly/exclusive flags, block identity, mmap, partial reads, EOF, interruption and exact cleanup. Mount integration covers proof gating, original fallback, signed failures and balanced DVFS scope.
- `UPSTREAM_REFERENCES.json` lists public source references and their fetched hashes. They are reference material, not firmware build inputs; source copies and extracted binaries remain outside the public project.

Run the original-code check, optionally including Unicorn execution, with:

```sh
build/native-audit-env/bin/python analysis/firmware/startup_125/probe.py --emulate
```

7.5.8 is an offline-verified optimisation test build. Current-device admission, real free-space accuracy, storage behavior and startup improvement remain to be measured. Native RAW/Black Ref processing is unchanged. Rollback to 7.5.7 restores the original mount parameters on reboot; there is no new persistent setting or modified card cache owned by this extension.
