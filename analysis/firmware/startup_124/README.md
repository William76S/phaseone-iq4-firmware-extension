# Separating the slow XQD mount stage

The user supplied Startup Timing readings on 2026-10-19: User entry 13.5s, menu construction 23.4s, power 0.0s/1, PCIe rescan 0.0s/1, device probe 0.1s/1, filesystem check 3.7s/1, whole mount 36.4s/1, first successful mount timestamp 60.2s, filesystem result 256. The exact installed version/hash and measurement-status row were not supplied. The report is preserved in `DEVICE_USER_READOUT_20261019.json`.

The whole mount measurement **includes** probe and fsck. Subtracting the displayed child times leaves approximately 32.6s elsewhere in the mount function; this is not a measured duration of any one remaining operation. User-to-menu construction is separately about 9.9s. Absolute timestamps use kernel monotonic uptime, not a timer started by the physical power button. Displayed tenths are truncated. Menu construction does not prove the main screen has finished drawing.

## Original code evidence

`check_native.py` validates the original User hash, the four added BL call sites and their ABI, and resolves the actual ELF relocations of the libc PLT entries. It confirms:

- The mount routine first waits for the partition device, with a 1500ms timeout, via `0x90129c` at `0x9009b4`.
- The actual `mount` import is called at `0x900c78`, with source, destination, filesystem type, flags and data. Neither its signed result nor arguments are changed by the measurement wrapper.
- Modes 0 and 3 subsequently synchronously call `system("df %s")` through the original command formatter at `0x900d60` / `0x900da8`. The command's result is ignored before native media-state publication. This is a capacity-reporting command after mount, not the fsck operation.
- The original code accepts raw fsck wait-status `0x100` in a separate repaired-error branch. Its original log says the card might have been removed improperly but is fixed. This does not establish why the filesystem required correction or that the physical card is faulty.

The `df` command is therefore a concrete timing candidate. Its filesystem statistics may involve native filesystem work; the current readings do not establish whether it, the kernel mount or another operation consumes the missing time. No command, filesystem check, mount option, timeout, state publication or card read/write policy has been removed or modified.

## New measurement

7.5.7 adds three rows after the original status row: **Partition node wait / 等待分区设备**, **Mount system call / 内核挂载**, and **Capacity report / 容量统计命令**. They measure only calls on the thread already owning the observed XQD mount. Other media/thread calls execute normally without being attributed. First successful mount still freezes the record. The fsck result remains independent of the `df` result.

The host tests preserve all five mount arguments, signed `-1`, command return values, exceptions, first-success freeze, nested timings and unowned-call passthrough. The UI tests cover both languages and the three added rows. These are observational tests, not measurements of the camera's kernel or card.

Reproduce the static check with:

```sh
python3 analysis/firmware/startup_124/check_native.py
```

The next device reading should identify which child stage dominates. Only then should a performance change be selected and validated against actual free-space reporting, clean/unclean filesystems, successful storage and removal/error behavior.
