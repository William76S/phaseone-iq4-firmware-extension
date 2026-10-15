# Native XQD formatting path

The current task is a reported in-camera XQD format failure. This directory
records the stock path and its refusal points; it does not record a successful
camera format or establish the reported device's exact errno.

`native_check.py` pins the stock User SHA-256 and instruction windows. Its
isolated AArch64 emulation replaces all filesystem, block-device, command,
logging and sleep boundaries. It never issues an unmount, erase or mkfs.
Run it with `build/native-audit-env/bin/python` and compare its JSON with
`native_evidence.json`.

## UI to storage worker

* `0x4f0538..0x4f05c0` constructs the XQD `UiIQ4FormatDialog` (size `0x2b8`,
  constructor `0x524060`) from `UiQueue -> manager -> viewmodel+0xe8`, the XQD
  storage event group. The SD instance uses `viewmodel+0xf0`.
* The confirmed original command `0x524a30` sets the dialog state to 1 and
  sets `*(dialog+0x238)+0x7d8` true at `0x524a7c`.
* The dialog observes the `FormatDone` Bool DTO at that group plus `0x8b0`.
* `XqdManager`'s original worker `0x901bc0` handles the format DTO at the full
  manager's `+0x208`. Its `0x901f68` BL calls `0x900e18` with
  `x0 = full XqdManager + 0x48`, the embedded removable-media manager.
  The embedded vtable is `0xdc4188`; the full manager vtable is `0xdc4128`.
* The other `0x46bb1c` BL is the base removable-media/SD worker. It passes its
  original removable-media object directly. Both calls return the original
  32-bit format result in `w0`; a wrapper must preserve that ABI and not
  change the native result handling.

## Native format results

`0x900e18` first checks the mount table with `0x901938`; if mounted it calls
`0x9015ec(this, this+0x30a)` to unmount the exact original mount point. The
unmount implementation calls the original `umount` PLT entry `0x40b1f0`.
Failure returns 2 **before any erase, partition, or mkfs operation**. For EBUSY
it emits the native 'Device is busy' log; other errno is logged separately.

| Result | Meaning |
|---|---|
| 1 | Format and remount succeeded |
| 2 | The mounted filesystem could not be unmounted |
| 3 | Format succeeded but the subsequent remount failed |
| 4 | Partition creation failed and mkfs also failed |
| 5 | mkfs failed |
| 6 | Block-device path or size unavailable |

`0x901f74..0x901fc4` treats results 1 and 3 as FormatDone true. Result 2 raises
native warning `0xd6`; other failures raise `0xd3`. Thus generic visible
'format failed' cannot establish which syscall failed without a native result
or log. The audit emulates all seven representative paths, including a native
NVMe format branch and XQD branch. A partition failure followed by successful
mkfs returns 1 in the original implementation; this record does not endorse
that native fallback.

## Power and availability are different gates

Formatting does **not** directly call `0x8ca9f8` to disable new card-power
clients. That helper is the function which writes `power+0x178 = 1`; its stock
references are principally PowerManager shutdown and debug paths.

The XQD worker's initial no-card setup at `0x901db0..0x901dcc` calls
`0x8cb66c(power, 0)` through its `+0x1f8`/`+0x200` owners. This updates the
readiness DTO at `power+0x260`, not the `+0x178` disable byte. Immediately
before format the worker only sets its `+0x230` storage IsPresent Bool DTO
to false, then calls the native formatter.

Accordingly, an extension must respect both native unavailable/disabled state
and a maintenance admission gate for its own borrowers. Correcting only a
missing disabled-byte precheck cannot close the race between a JPEG replay
scan taking a new lease and the native formatter unmounting the card. It is
appropriate to deny new extension leases and let existing extension file/
directory handles finish and close before the native format call. It is not
appropriate to clear other clients, bypass native refusal, or lazy-unmount an
active filesystem.

## Private dialog lifecycle ABI

`ui_check.py` and `ui_evidence.json` record the exact five-argument constructor
calls, primary vtable, display/hide methods, and private destructor call. The
constructor is called at startup for each reusable dialog. It must not begin a
card-maintenance interval merely because a dialog was constructed.

The original primary vtable starts at `0xb9bf98`; its ABI header is at
`0xb9bf88`. A faithful clone comprises 67 words: two ABI-header words followed
by 65 function slots. Slot `+0x158` is the private display initializer
`void(this)` at `0x5245d8`; slot `+0x160` is the private hide callback at
`0x524840`, also `void(this)`. The original UI manager invokes those virtual
slots when showing/hiding dialogs. The header, RTTI, all other slots and
secondary vtables must remain consistent.

The private destructor's `0x524fbc` BL to `0x4f8f60` receives the complete
FormatDialog pointer after its owned event/action objects have been destroyed,
before the base dialog is destroyed. All primary and adjusted secondary
destructor paths converge there. This offers a narrow cleanup point without
altering the shared application close method.

A user opening and canceling the dialog can end its maintenance token at hide.
After confirmation, hide alone must not reopen admission while the asynchronous
native worker is pending. Its real formatter wrapper must end that operation
after original success/failure/exception. Neither a stale `FormatDone` true nor
the dialog UI state `+0x2b0` alone proves the absence of card I/O.

The field names are pinned by the original event-group constructor:
`+0x388` is UnsavedImages (U32, specialized vtable `0xc22df8`, getter
`0x414b28`), `+0x468` is IsAvailable and `+0x540` is IsPresent. Some older
extension source used the word presence for `+0x468`; this audit uses the
original names. Show with UnsavedImages nonzero is the native no-format
warning path. It must not stop the queued JPEG work needed to reduce that
count. For a maintenance preflight, original JPEG result 7 permits retry
without clearing pending work; see the exact dispatch windows in
`ui_evidence.json`.
