# Original Custom 3 backup

`backup.c` preserves the first pre-Manual white-balance snapshot before any typed
property setter runs. The private record contains the selected mode, active RGB
gains and Custom 3 RGB gains. It is not a factory-settings or firmware backup.

The 44-byte versioned record uses a checksum and an exclusive atomic rename to
`/mnt/qspi/iq4-manual-wb-c3.bak`. A valid existing record is never replaced.
The parent chain must be real directories on the expected UBIFS filesystem;
symlinks, hard links, special files, invalid records and uncertain I/O are refused.
Both the file and containing directory must be synchronized before success is
reported. Cleanup removes only a temporary inode owned by this transaction.
Original finite gain values are preserved exactly, including zero. Validation
of newly calculated positive gains belongs to the conversion/backend modules.

The host fixture exercises real temporary directories and injected syscall
failures. It does not verify the camera's filesystem or persistence. Installing
an older firmware does not restore saved WB settings. Save the original factory
`XFSystem.set` before installation and use factory Save/Restore System Setup for
settings recovery. Keep this private snapshot on the device for any later exact
Custom 3 recovery; do not upload it to the public repository.

Run the registered `manual_wb_backup` group with `python3 tests/run_current.py`.
