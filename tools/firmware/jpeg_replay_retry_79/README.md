# JPEG retry while Replay owns the render buffer

The 7.0.1 storage wrapper treated every native JPEG result `>= 2` as a
terminal failure: it ended the acquired RAW receipt and cleared pending flag
256. This breaks the stock retry contract when entering Replay competes with
JPEG generation for the IFM render buffer. JPEG Only then correctly keeps its
failure RAW, but its JPEG task has already been discarded.

`verify_native.py` checks the stock User SHA256 and the AArch64 instructions
supporting this path. Stock `0x4979d0` tries the mutex at IFM `+0xfb8`; a busy
mutex returns null. The 4K worker calls it at `0x8e1940` and produces result 7
at `0x8e1954`, before the RGB encoder. The dispatcher explicitly retries
result 7. Its retry counter limit is 15, after which it advances the cursor
to the next index. Pending lookup selects flag 256 and, when no later entry
is found, searches again from index zero. The existing task timer is armed
for 600 ms at `0x8e10ec`/`0x8e10f0` and arrives as the registered timer event.
Keeping pending 256 therefore lets the original scheduler revisit the same
photo beyond one retry pass; no new thread, event or queue is introduced.

The fix lives in `../capture_capacity_70/storage_runtime.cpp`, with receipt
support in `../jpeg_only_retire_75/receipt.cpp` and its existing public header
`../stock_new_raw_receipt_55/receipt.h`. Only an original 4K result 7 can take
the retry branch, and only when all these checks succeed:

- No RGB callback has occurred and no ordinary or derived JPEG was published.
- JPEG-task native source/output consumers have released their tokens; no held or
  uncertain extension state remains.
- The current catalog index still resolves to the same node and basename.
- `iq4_new_raw_retry_55` finds an unpublished state-2 receipt in the current
  epoch, with no retirement started. It verifies the original capture
  identity, node index, catalog basename and expected RAW flags, then checks
  identity and state again under the receipt lock.

Successful rollback returns that same receipt serial to admitted state 1.
Its exact RAW inode descriptors, policy snapshot, sealing and backup state
remain owned; no RAW file or pending bit is removed. The next native attempt
acquires the same ticket. Partial publication, changed identity, invalidated
receipts, busy receipt locks and incomplete cleanup refuse rollback and use
the existing failure path, which preserves RAW. Result 8 is not broadened
into this extension retry path.

The optional two-shot observer now begins at the first encoder entry, before
RGB observation, rather than before native rendering. A pre-RGB busy attempt
therefore neither begins nor ends/cancels a pair. Ordinary JPEG publication
and exact successful JPEG-Only RAW retirement retain their existing order.
The legacy JPEG-mode setter also refuses Off while the shared capture format
includes JPEG, and refuses mode changes while capture/receipts/pending work
or JPEG-task native consumers are busy; the shared format setter still coordinates its
own legitimate Off transition.

Host regression in `../double_exposure_replay_native_77/test_runtime.cpp`
models Replay holding IFM `+0xfb8` for 20 worker attempts, then releasing it.
JPEG generation succeeds on attempt 21 for Both, JPEG Only, SD-only and
Archive routes; the busy attempts do not clear pending work or finish the
receipt, and the DE observer begins/ends only once. Building this fixture
against the unmodified 7.0.1 runtime fails on the first busy attempt; the
fixed runtime passes. The host drives worker attempts explicitly; native
timer/control flow is verified statically rather than executed on the host.
Negative cases cover post-RGB failure, publication, identity changes,
unreleased tokens and refused rollback. The receipt tests use real temporary
host files to verify same-ticket/same-inode retention and exact final RAW
retirement. BlackRef classification and native enqueue/backup preservation
remain covered by `../raw_safety_70/test_black_ref.cpp`.

Run the static check from the repository root with
`python3 tools/firmware/jpeg_replay_retry_79/verify_native.py`; the default
stock input is produced by the documented bootstrap workflow. These checks
and host fixtures are offline evidence. No camera was accessed, and hardware
reproduction/acceptance is still required; this path does not establish that
every reported Replay failure has the same cause.

## 7.5.3 correction

The original host fixture incorrectly cleared all native card consumers on
null-buffer result7. Native jobs can retain their source/output consumers when
more work is pending. The current wrapper releases only its identity-checked
JPEG clients before unpublished receipt rollback; unknown ownership is still
rejected. The two Replay UI cancellation calls are also isolated during an
admitted JPEG render. See [current analysis](../../../analysis/firmware/jpeg_replay_save_120/README.md).
The original descriptions above are historical evidence, not a device result.
