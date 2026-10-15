# Card-receipt retirement at storage-route completion

This is an offline review of the exact original `P1Linux_6.03.21.bin` (SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`). No device
session, filesystem publication, or camera acceptance is claimed.

## Why the first destination mask is insufficient

`jpeg_only_retire_75/receipt.cpp` admits a card receipt for ordinary JPEG Only
and IIQ+JPEG captures before native routing. Its `refs` callback sets
`expected = flags & 6` and leaves a zero-card entry active and unsealed.
Settings writes reject any active card receipt. Tether admission has its own
snapshot and ownership, independently of this card-only receipt.

The mask at original callsite `0x8dc634 -> 0x8c5cdc` describes destinations
initially dispatched, not final destination membership:

- `0x8dc478` dispatches an available destination and adds group `+0x13f3` to
  the initial mask. A required destination (RAW mode 1) which is not available
  still becomes pending at `0x8dc5fc`, but contributes no bit to that mask.
- An availability/configuration notification reaches `0x8db860`. Once ready,
  `0x8db914 / 0x8db938` mark that destination pending/busy and `0x8db968`
  dispatches the current node. It does not repeat the initial `refs` call.
- Successful late storage reaches `0x8c5d98 -> 0x496784`; instructions
  `0x4967e8..0x4967f8` OR the new destination bit into the IFM record at `+0xe`.
- If no destination is initially available and at least one optional mode is
  enabled, `0x8dc6d0` clears the current pointer without removing the queue
  entry. A later route may call `refs` again for the same node with card bits.

Consequently neither `flags & 6 == 0` nor an entry having no open files/scopes
proves that a card receipt can be discarded at initial routing.

## Narrow final-completion boundary

Two original calls have the required completion predicate and exact arguments:

| Callsite | Original bytes | Target | Prerequisite |
| --- | --- | --- | --- |
| `0x8dc1a4` | `fba5ff97` | `0x8c5990` | All destination pending bytes are zero; current node is non-null |
| `0x8dc6a4` | `bba4ff97` | `0x8c5990` | No pending destination; every destination RAW mode is Off |

Both pass `x0 = ImagePool` (`manager+0x38`) and `x1 = ImageNode`
(`manager+0x48`), after removing its storage queue entry. The original
`0x8c5990` updates IFM/ref state and forwards the node into the pool completion
queue at `+0x248`. Its final call `0x8c5a08 -> 0x8c709c` leaves a queue-push
result in `w0`; both callers immediately overwrite `x0` and ignore that result.
A wrapper can nevertheless return the original result for ABI fidelity.

A minimal repair can notify the card receipt **before** calling the original
completion routine and retire only the same pool/node's unclaimed state-1
entry with no file, directory, or scope ownership. The original completion
must always execute. Do not invalidate the separate tether snapshot or erase
native pending bits, RAW, JPEG, Black Ref, or card jobs. A busy extension lock
must defer exact-identity retirement, not lose the notification or use a
pointer-only signal that might hit a recycled capture. Claimed/owned entries
remain under their worker's existing cleanup.

## Executed proof and limits

`check_native_routes.py` executes the unmodified original ARM branches with
explicit service doubles for DTO access, queue primitives, dispatch, and IFM
record lookup. It proves four cases:

1. Host ready, required XQD late: initial mask 8; XQD later dispatches without
   another `refs`; native IFM flags become 10; completion waits for both.
2. Optional XQD initially absent: masks 0 then 2 on the same queued node.
3. Host-only route: final completion follows host success at `0x8dc1a4`.
4. All destinations Off: completion takes `0x8dc6a4`.

Exact input, checker hash, instruction-window hashes, and service-double limits
are recorded in `NATIVE_ROUTE_FINALITY.json`. This identifies a safe card
receipt lifetime boundary; it is not proof that the currently running device's
menu failure has this cause until the repaired firmware is tested.

## Final IFM card mask must also be checked

An IIQ+JPEG receipt does not need to own a temporary RAW file descriptor. If an
initially unavailable card is later written, a state-1 entry can still have
`expected == 0` and empty files. The final completion predicate alone must not
retire that capture's frozen card-JPEG policy. Query the final native card mask
before accepting the narrow cardless case:

- `0x496df4(IFM*, int32_t index)` locks `catalog+0x1c0` and returns the byte at
  record `+0xe` via `0x4879d8`. It is independent of physical card readiness.
- `0x48f4f0` indexes the catalog's record vector at `40 * index`. The emulator
  executes this lookup and the original getter, not a replacement flags query.
- The checker proves the query returns 8 for the host-only record and 10 for
  the late-XQD record. Its negative/out-of-range cases return zero too, so
  validate the IFM/catalog identities, back-pointer, nonnegative index and
  index bound before treating zero as a valid no-card answer. Unknown means
  retain the receipt, not success.
- Freeze the route-completion notification only if the validated final mask has
  neither XQD bit 2 nor SD bit 4; keep file/scope/claimed-entry checks as well.

The helper must not retain a borrowed ImageNode pointer for an unchecked later
query. If the card-receipt lock is busy, copy the exact capture identity and
store a deferred completion signal with that identity before the native node
completion can recycle it. Match all identity fields when draining it.
