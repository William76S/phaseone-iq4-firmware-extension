# Coordinating in-camera card formatting

This module keeps the original IQ4 XQD and SD format commands, while coordinating them with this project's JPEG replay scanner and Always On capture preparation. Users keep using the camera's existing Format menu. They do not need to switch from Always On to Original before formatting.

The implementation is an offline-validated firmware candidate. A successful format on a physical camera, cancellation behavior and subsequent capture/replay still require device acceptance. The reported failure is not evidence that the user's card is faulty.

## Why formatting needs coordination

The original formatter first unmounts the card's filesystem. Only after that succeeds does it run the original partition/format operations and remount the card. An open photo, directory or search handle can prevent unmounting. In that case the original formatter returns its cannot-unmount result before erasing or creating a filesystem.

The extension's JPEG replay scanner previously had no shared exclusion with that operation. It could request a card and open JPEGs while the formatter was trying to unmount it. Checking card power after acquiring the request was too late. Always On adds another independent owner: it can keep an ordinary external-shutter capture prepared even though the user has opened the Format menu.

The repair introduces an explicit maintenance interval. It does not replace the filesystem formatter, force an unmount, clear someone else's card client, or discard pending photographs. Native call-chain evidence and original result meanings are in [the format audit](../../../analysis/firmware/xqd_format_100/README.md).

## The operation from the user's perspective

1. Opening an eligible original Format dialog temporarily prevents new extension JPEG replay scans and pauses Always On preparation. The selected standby mode is retained. Merely constructing the reusable dialogs during boot starts no maintenance operation.
2. The original dialog continues to reject formatting while its `UnsavedImages` count is nonzero. Opening that warning must not stop those photographs from finishing their normal save.
3. Confirmation transfers the maintenance interval to the actual storage worker. That worker waits for the existing capture owner, JPEG/DE publication, JPEG Only retirement and gallery leases to finish. This wait is bounded to 30 seconds and runs on the storage worker; the UI queue does not perform the waiting loop.
4. An atomic final commit freezes new JPEG actor acquisition. The worker then calls the original formatter and returns its original result unchanged.
5. Completion releases the interval. Original stays Original; Always On becomes eligible to prepare again through its usual capture readiness checks. If the filesystem was recreated, the actual JPEG worker discards old copied replay candidates and reschedules a scan of the current card directory.

The XQD and SD paths use the same protocol, with separate card identities. A second format owner cannot take or release the first owner's interval. Unknown ownership or work that cannot finish causes a normal format refusal, rather than forced cleanup. Recording and other native owners are not forcibly stopped; an active file can still make the original unmount refuse.

## What is coordinated, and where

| Component | Responsibility |
| --- | --- |
| [runtime.cpp](runtime.cpp) | Preserves the original dialog and format command, tracks confirmation versus actual worker ownership, and delegates the original formatter only after both maintenance fences are satisfied. |
| [storage_runtime.cpp](../capture_capacity_70/storage_runtime.cpp) | Owns the per-card gallery exclusion and atomic JPEG commit. Existing admitted JPEG/DE work may drain before commit. New attempts after commit return original retry result 7 without clearing pending256, ending their receipt or deleting RAW. |
| [gallery_lease.h](../stock_storage_router_55/gallery_lease.h) | Defines begin, readiness, commit, end and the exact JPEG-worker reset fence. These APIs do not release native clients or file descriptors themselves. |
| [cold_scan.inc](../stock_jpeg_gallery_55/cold_scan.inc) | Resets copied candidates and the formatted card's extension registry only on the registered JPEG worker, after its write/gallery owner is idle. It stores no retained native search handle. |
| [standby runtime](../low_latency_preparation_96/runtime.cpp) | Pauses new prepared captures, finishes or cancels only the owned preparation through original capture events, and acknowledges the real capture owner becoming idle. It does not change the user's mode to Original. |

The storage event group has two distinct original Bool DTOs: `IsAvailable` at `+0x468` and `IsPresent` at `+0x540`. Their names and identities are verified against the exact original firmware. The native format worker sets the latter false before invoking the formatter. New cold/replay card admission now checks both, the power-disable byte and the extension's maintenance interval before requesting a card, and checks them again while using a scoped lease. This does not establish a separate hardware write-protection detector.

Readiness alone is a snapshot. `iq4_stock_card_maintenance_commit_100` reserves the shared JPEG actor atomically and rechecks quiescence, closing the window in which a new JPEG job could start between a readiness read and unmount. If new work is detected, it releases only its own reservation and lets the pending photograph finish; the maintenance interval remains held. The original result-7 retry/timer contract is verified by [the retry checker](../jpeg_replay_retry_79/verify_native.py).

## Cancellation and failure

Canceling or leaving the dialog before confirmation releases the unconfirmed interval. After confirmation, hiding or destroying that dialog, or observing an old `FormatDone` value, is not proof that the storage worker has finished. The confirmed interval therefore remains owned by that worker until it returns or unwinds.

A setter may enqueue its native request and then throw. The interval is released on that exception only when a validated false request proves it was not retained; a still-true request remains assigned to the worker. This deliberately avoids treating UI state as a queue cancellation receipt. If the native worker never receives the confirmed request, this module has no independently verified operation for forcibly canceling that queue item.

Failures in native identity checks, ownership, the bounded wait or the final commit return the original cannot-unmount code. Native unmount, partition, format and remount failures retain their original result handling. Native result 3 means the filesystem was recreated but remount failed; it is preserved as that partial outcome. It triggers replay identity invalidation because the old filesystem no longer exists, while the original worker retains its remount failure behavior. No result is converted into fabricated success.

The implementation leaves original RAW processing, Black Ref, calibration and successful JPEG Only retirement contracts intact. See [resource lifecycles](../../../docs/RESOURCE_LIFECYCLES.md) for those independent owners and their failure boundaries.

## Validation and reproduction

The exact original User input is `P1Linux_6.03.21.bin`, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. Obtain and prepare the matching original package using [BUILD.md](../../../BUILD.md); do not substitute addresses or hashes from another firmware.

| Level | What is checked | What remains unproved |
| --- | --- | --- |
| Original-code and linked-ABI verification | Exact input hash, original instructions, DTO/constructor relationships, format call sites, vtable slots and retry/timer control flow. Isolated CPU emulation replaces every filesystem and device operation. | Physical unmounting, writing or erasing a card, capture timing, and real hardware scheduling. |
| Host lifecycle and reproducible build | Explicit native-port fixtures cover boot/dialog entry, unsaved photos, confirmation/hide, Original/Always On, XQD/SD, competing owners, bounded wait, exception cleanup, JPEG Only pending work, atomic commit races and replay reset. Source build checks bind the linked User/FWP to the tested inputs. | Actual camera acceptance, continuous operation and real concurrent card/capture behavior. |
| Device acceptance | Must separately check original Format on backed-up expendable XQD/SD media in both standby selections, cancel before confirmation, preserve queued-photo saving, and capture/replay after completion and restart. | This level has not yet been established by the module's offline results. |

Run from the repository root:

```sh
python3 tools/firmware/xqd_format_100/generate_pins.py --check
python3 tools/firmware/jpeg_replay_retry_79/verify_native.py
python3 tests/run_current.py
```

Relevant formal host groups are `card_format_maintenance`, `jpeg_worker_replay`, `jpeg_cold_gallery` and `standby_runtime`. The nine maintenance scenarios are registered in [current_host_cases.json](../../../tests/current_host_cases.json). Results identify the actual tested sources and are saved under `build/current-host-tests/`; those fixtures never format a camera card.

For the original formatter's isolated CPU audit, prepare an analysis environment with the versions used by the checker:

```sh
python3 -m venv build/format-audit-env
build/format-audit-env/bin/python -m pip install capstone==5.0.3 unicorn==2.1.4
build/format-audit-env/bin/python analysis/firmware/xqd_format_100/native_check.py
```

Complete firmware construction uses the current recipes and [release workflow](../../../docs/RELEASE_WORKFLOW.md). A developer build, frozen-source rebuild and physical-camera acceptance are separate steps. The build and audit commands do not connect to a camera, deploy firmware or execute a real format.
