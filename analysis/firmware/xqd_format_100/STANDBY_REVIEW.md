# Capture preparation during card formatting

The Always On extension holds an ordinary native capture while waiting for a
mechanical sync. It owns no card descriptor or storage token. This capture wait
can nevertheless overlap a format command; that is a compatibility issue, not
proof that it caused the reported XQD failure in Original mode.

The exact original `P1Linux_6.03.21.bin` has SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
Its XQD format dialog constructor at `0x524060` installs primary vtable
`0xb9bf98`, keeps its request group at dialog `+0x238`, and its confirmation
routine at `0x524a30` sets the native format-request Boolean at group `+0x7d8`
(`0x524a7c`, original setter `0x4149b0`). Completion at `0x524aa4` reads the
native done/result Boolean at group `+0x8b0`. Actual formatting remains the
original worker call at `0x901f68` to `0x900e18`; its mounted-card unmount
failure returns 2, rather than permission to force formatting.

## Maintenance contract

`iq4_standby_maintenance_begin_100()` allocates one token, pauses automatic
preparation and invalidates the old preparation generation. It does not change
the user's Original / Always On selection and performs no hardware operation
from the caller. A second outstanding owner is refused with token zero.

The ordinary CM-owned wait cancels through its original abort DTO. Only the
generation explicitly interrupted for maintenance may preserve the selected
mode across this expected cancellation. Unrelated exceptions, missing RAW
receipts, shutdown and thermal stops retain their original safety behavior.
An already-returned matching sync observer still wins a cancellation race and
the resulting photograph follows ordinary RAW queue and Done processing.

`iq4_standby_maintenance_ready_100(token)` becomes true only after the original
interface thread has observed an empty native event queue and actual capture
cleanup. For an admitted capture, the real matching Done is mandatory. A
pre-sync maintenance cancellation may have no RAW queue receipt; only that
specific generation is exempt from the RAW receipt, never from Done or cleanup.
For an explicitly rejected request, the existing manager rejection and drained
request state remain the retirement evidence.

This has native instruction support: the original CM event routine
`0x79cb08` converges after normal/aborted plan completion at `0x79cfc4`, sets
`cm+0xa70` Done and notifies at `0x79cfd0..0x79cff4`, then clears
`cm+0x8c0` RemoteCapture at `0x79d01c..0x79d038`. The extension does not call
those setters to imitate completion.

The cleanup acknowledgment checks the validated interface, CM and LV object
identities, interface capture bytes, CM readiness, real request Booleans, and
absence of an owned body. It excludes combined `DbReadyForCapture` only during
this maintenance drain: formatting itself makes storage unavailable, so
requiring combined readiness would deadlock a legitimate format. Ordinary
Always On admission still requires the original final readiness check.

`iq4_standby_maintenance_end_100(token)` releases only that token. The selected
mode is neither saved separately nor force-restored. Explicit Original and
safety stops therefore win. A cancellation still in flight retains its exact
generation until the original owner truly retires it; an early End cannot
reuse it as a new preparation request.

The caller must preserve one format owner from UI confirmation through worker
completion, share the same token with the worker, and release an unconfirmed
dialog token on exit. This handshake is only the capture part of maintenance;
JPEG/replay workers and card descriptors need their own real resource drain.

## Validation boundary

The current host fixture covers both selected modes, storage-unready cleanup,
all capture barriers, owner mismatch, absent Done, cancellation before plan and
during the real sync wait, sync/cancel races, early End, stale tokens, re-arm,
explicit Original, missing ordinary RAW receipts, exceptions, power and thermal
stops. The existing full standby host fixture also passes. This is host protocol
validation with substituted native services, not a physical format test.
