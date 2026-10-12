# Fresh-capture IQP transfer: original 6.03.21 evidence

Offline static analysis, 2026-10-12. Input `P1Linux_6.03.21.bin`, size 11874544, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. Addresses are AArch64 ELF virtual addresses. No camera, SDK session, host receiver, or device installation was exercised by this review.

## Why card JPEG settings do not change tether output

`IqpStorageDevice::StoreImage` at `0x8de400` stores the current ImageNode at `device+0x1d0`, selects an IQP FileSystem with virtual slot `+0x30` (`0x8de084`), and calls generic native RAW serialization `0x8dcf98` at `0x8de4b8`. The filename format is `P%07u.IIQ` at `0xdbb8d0`. This serializes RAW directly from the ImageNode, independently of card files or the extension's POSIX JPEG publication. Changing the card destination or deleting a temporary card RAW cannot change these bytes.

The proposed narrow hook is only `BL 0x8dcf98` at `0x8de4b8`, original bytes `b8faff97`. It receives:

| Register | Value |
| --- | --- |
| x0 | IqpStorageDevice (`VT 0xdbb8f0`) |
| x1 | current ImageNode |
| x2 | selected IQP FileSystem |
| x3/x4/x5 | product constants / identity / firmware manager |
| x6 | filename format |
| w0 result | native bool, true only after native writer close succeeds |

The outer method turns true into storage success enum 0 and clears `device+0x1d0`. False sleeps 10 ms and becomes failure enum 1. Linger returns enum 2 without invoking serialization. SD's separate call at `0x8e0618` is outside this proposed hook.

## Worker and ownership

StorageDevice constructor `0x8dcbc0` calls the native thread constructor `0x7131d8`. Its run method `0x8dcc7c` creates event observers, waits with `0x71384c`, reads the ImageNode event at group `+0x988`, and invokes StoreImage at `0x8dcd60`. This is the storage-device worker, not UI/capture or the storage manager's event callback. No IFM/catalog mutex is held by this caller or by `0x8de400` before the proposed hook. This establishes a suitable synchronous worker boundary; it does not establish that an arbitrary render job cannot itself depend on storage completion.

The manager `0x8dc478` peeks pool storage queue `+0x1b8` and retains its current ImageNode at manager `+0x48`. Device group flags `+0x13f0` (pending) and `+0x13f1` (busy) and node event `+0x988` govern destination completion. Success `0x8dbf58` records destination flags through `0x8c5d98`, clears pending, then calls `0x8dc13c`. Only when all destinations have no pending work does `0x8dc13c` remove the storage queue entry, call `0x8c5990`, clear current node, and decrement the native unsaved count. `0x8c5990` performs IFM/refcount work and forwards the node to pool queue `+0x248`.

Therefore a synchronous JPEG serializer inside this boundary can use the still-owned node even without a card, provided it acquires any additional native source references required by the renderer. It must not publish storage success before JPEG ACK, or retain an unreferenced node beyond this boundary.

Identity sources:

- Selected FileSystem is `handler+0x6c0`, with vtable `0xda3988`; handler vtable is `0xda37c0`.
- IFM is `*(*(handler+0x710)+0x328)`, demonstrated by request handler `0x85f538..544` calling getter `0x42f9ec`.
- ImageNode native IFM index is `node+0xd8`. Existing capture receipt freezes raw `node+0x88`, metadata `node+0x90`, metadata payload `*(meta+0x40)`, capture number `payload+0xb8`, and classification `payload+0x484` before queue transfer. Revalidate those identities, not just a recycled node address.
- Original serializer acquires its frame with `0x4950e8 / 0x4951ec / 0x495094`; `0x8dd150..154` reads `frame+0x2d88c` for its filename number.

## Exact native File contract

Native File constructor `0x825770` initializes a 0x18-byte object: vtable `0xd90410`, filesystem `+8`, 32-bit handle `+0x10`, open byte `+0x14`, written byte `+0x15`. Deleting destructor explicitly passes size 0x18 at `0x8257f8`.

| API | ABI and native implementation |
| --- | --- |
| Open | `(fs, File&, const char *name, bool createAlways=1, bool readWrite=1, bool direct=0)`, FS slot `+0x28` thunk `0x860358` -> handler `0x85fd44` |
| Write | `0x8258b8(File*, data, uint32_t bytes)` -> FS slot `+0xf8` thunk `0x860da8` -> handler `0x860360`, returns consumed bytes |
| Close | `0x82580c(File*)` clears open flag then dispatches FS slot `+0xe8` thunk `0x86116c` -> `0x861098 / 0x8611ac`, returns bool |
| Abort | `0x8611a4(fs, File&)` -> `0x861174 / 0x8611ac(..., false)`; its result is not a successful End receipt |

Native card-to-IQP copy `0x6a1ba4..0x6a1dd0` demonstrates constructor, Open `(1,1,0)`, repeated File Write, and File Close. Its chunk size is 131070 bytes (`0x6a1c4c`).

Open checks link and receiver enable (`handler+0x718`), native busy state, and allowed file state under native mutex `+0x8f8`; it rejects another active native file. Name pointer is borrowed at handler `+0x8e8`. Write stores borrowed outgoing pointer `+0x968` and count `+0x95c`; callback `0x85fbb4` moves them to the data sender and clears the local fields. **Cleared pointer is not proof of released memory.** Exact successful Write waits for the native zero-copy completion observer and checks its bool at `+0x810`. Failure/exception requires retaining any uncertain borrow.

Close uses a 180000 ms original timeout (or original debug override), link-drop checks and the native event queue; this review does not shorten or bypass that timeout. File-state `+0x8f4` must be 2 before close; it becomes 3 while waiting. At `0x861534..568`, Close saves the final state, increments handle generation `+0x958`, resets state to 0, and returns true **only** for saved state 4.

Data message class 2/type 0x82 maps to event 7 (`0x865070..84`). State table `0xda45b8` maps event 7/state 4 to action 4; thunk `0x8640e4` calls `0x8658fc`. This compares the packet transfer ID at `+0x10` with handler `+0x698`; only matching ID calls virtual `+0x70`, `0x85fa84`, setting file-state 4. Mismatch calls abort. Thus a true native Close is a real matching transfer completion receipt.

`0x866360` builds Begin with byte size and a bounded filename (64 bytes plus NUL). It has no visible IIQ/JPEG parser. This proves generic named-byte transport, **not Capture One JPEG acceptance**. Capture One may route this channel through RAW-specific initialization. Real usable JPEG acceptance remains a separate host/device acceptance requirement.

## Failure and retry are policy work

On false StoreImage, `0x8dbf58` clears busy and calls `0x8dbbac` at `0x8dbfa8`:

- result 2: usable destination; republishes exactly the same node immediately;
- result 0: required destination unavailable/full; leaves pending and unsaved;
- result 1: disabled or optional-unavailable/full; no immediate retry.

An always-failing extension can therefore retry every 10 ms. A narrowly scoped retry hook at `0x8dbfa8` could change only result 2 to 0 for an exact retained JPEG failure receipt. That stops the immediate loop while leaving unsaved/pending and worker availability intact. Real later availability/config events still have separate native rescheduling paths. This proposed retry hook is not implemented by the transport helper.

Do not fake unplug/unavailable to preserve a no-card RAW. Configuration event `0x8db554` -> `0x8db6ec` -> `0x8db860` can clear pending for disabled/optional devices and call `0x8dc13c`, releasing the last node. Availability event `0x8db5a8` -> `0x8db71c` can also clear optional pending; a later completion/config path can then release it. No-card failed images held only in RAM are not durable across shutdown. The original unsaved shutdown prompt remains meaningful.

IIQ+JPEG additionally requires a per-capture, per-destination phase receipt: once native IIQ Close succeeds, a later JPEG retry must not serialize IIQ again. JPEG Only must never fall back silently to native IIQ. Classification, format freeze, render jobs, retries and receipt retirement belong above the transport API.

## Implemented isolated adapter

`tools/firmware/tether_jpeg_97/transport.cpp` implements the native File contract for an already encoded JPEG. It owns one bounded chunk/name/File context, admits only one extension sender, uses native Open to arbitrate stock senders, aborts incomplete output, and returns true only after exact writes plus Close ACK. A short/throwing Write retains that bounded context and disables further adapter sends until restart; the caller can always release its encoded JPEG after return. It makes no ACK or storage-manager state writes.

`generate_transport_pins.py` validates the exact original image through the existing hash-bound loader and produces `transport_pins.h` plus `transport_ranges.json`. Thirteen host stub scenarios cover a multi-chunk transfer, competing sender, invalid input/pins/VT, rejected Open/Close, Open/Write/Close exceptions, short Write and Abort exception. These are ABI/control-flow host tests, not protocol or Capture One acceptance.

## Snapshot capacity and node invalidation review

Additional static review, 2026-10-13, on the same hash-bound original input:

- Startup `41e040..41e044` stores **64** into ImagePool config `+4`. That
  config is copied to the argument passed at `41e0e8 -> 8c51e0`.
- ImagePool constructor `8c5370..8c5384` passes config `+4` to the node-pool
  constructor `8c62c0`. Its loop `8c631c..8c635c` allocates exactly that many
  `0xe0`-byte ImageNodes and calls their constructor `8c21ac`.
- The mapped AArch64 direct-call scan found only `41e0e8` calling `8c51e0`,
  `8c5384` calling `8c62c0`, and `8c633c` calling `8c21ac`. ImagePool also
  asserts singleton identity through global `41fc268` at `8c5314..8c5358`.
- Checkout `8c6d3c` uses the free/reclaim lists. It does not grow the pool;
  exhaustion returns null. Thus a per-node snapshot table of 128 entries
  exceeds the stock pool's total 64 distinct node objects, even if entries
  were retained until each node's next admission. This bound is specific to
  the pinned startup and constructors, not a general firmware guarantee.

The two existing `iq4_new_raw_node_event_55` hooks are lifecycle invalidation
points, not ordinary card-completion notifications:

- `8c5844 -> 8c32d8`: checkout in `8c57f0`, before RAW/metadata getters
  `8c584c`, `8c5898`, and before capture admission.
- `8c5c54 -> 8c32d8`: end of `8c5a18` after RAW/metadata cleanup and return of
  the node reference. Its direct callers `7983b0` and `798820` dequeue from
  ImagePool `+248` and verify the expected node identity before cleanup.
- Normal storage completion reaches that queue through
  `8dc13c -> 8c5990 -> 8c5a08`. The manager first verifies no pending
  destinations; `8c5990` then performs IFM/reference work and pushes the
  node to `pool+248`. The no-destination branch at `8dc6a4` also forwards
  there after its own no-pending decision. A separate diagnostic command
  path calls `8c5990` at `6eed5c`; it is not part of ordinary capture flow.

Therefore a card completing while an IQP destination remains pending does not
normally invoke either snapshot invalidation hook. Neither hook itself changes
RAW/JPEG acknowledgment semantics.

Router state lookup and phase commits must not use a lossy try-lock: losing a
lookup can misclassify JPEG Only as native-only, and losing a phase commit can
forget a real RAW ACK. The router was changed to completion locking during this
review. The upstream receipt55 enqueue admission also needs guaranteed snapshot
publication before native enqueue; its pre-existing card-receipt try-lock must
not silently skip tether admission. This is a synchronization requirement,
independent of the 64-node capacity proof.
