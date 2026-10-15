# XQD format: extension gallery and media-owner audit

Scope: production sources frozen in the 7.1.6 recipes, offline only. No camera connection, format request, media modification or persistent setting changes were made. This review does not establish the cause of the user's formatting failure without the stock format call-chain evidence.

## Confirmed admission gap

`capture_capacity_70/storage_runtime.cpp`, `iq4_stock_jpeg_gallery_card_enter_55` (lines 365–391), grants a gallery lease after checking capture idle, ordinary receipt count, native pending-256 count and the selected client bit. It calls stock `0x8ca888(power, client, 6000)` before proving the card is not disabled or undergoing format/eject. `identities()` calls `power_shape(..., required=0)`; that helper reads `power+0x178` but intentionally ignores disabled when `required` is false. Only the post-request guard calls `power_shape(..., required=1)`, at which point it rejects disabled.

`iq4_de_replay_wait_77` (lines 826–863) tries deferred DE registration or cold JPEG scanning whenever storage is idle and Video is off, with a maximum 600 ms native event wait. There is no format/eject/maintenance predicate in this admission. `iq4_stock_jpeg_gallery_card_refresh_55` marks both cards dirty after the stock card notification. A pending cold scan can therefore request the XQD output client after format has started unless stock card-power admission itself blocks it. This is a specific missing exclusion, not yet proof that it caused the observed failure.

The minimal correction should reject new gallery lease requests before `0x8ca888` while the exact stock formatting/card-disable state is active. That exclusion must also be checked by `iq4_stock_jpeg_gallery_card_guard_55` before file read/stat/search operations, so an in-flight scoped scan can finish closing and release its own request. It must not release another owner's card token or manufacture Ready after uncertain cleanup. Resume/dirty on the real stock completion boundary, not a guessed timeout.

## Normal gallery lifetime is scoped

- `double_exposure_gallery_78/gallery.cpp` stores catalog/node identity, JPEG metadata, names and paths only. No process-lifetime file or directory descriptor is stored in its 1024-entry registry.
- `stock_jpeg_gallery_55/cold_scan.inc` `cold_discover55` creates a native FileInfo/search, enumerates copied names/timestamps, then executes `FindClose 0x826388` and FileInfo destructor `0x48f36c` before returning. Its catch attempts the same cleanup. ColdWork stores only identities and copied candidate names, not a search handle.
- Cold draining processes up to four JPEG candidates per scoped `Lease55`. Each normal return (including refusal) runs the lease destructor. A scan may retain the card lease while loading several compressed JPEGs, but does not intentionally retain it across the 600 ms worker wait.
- `stock_jpeg_decode_55_memory/file.c` opens a JPEG read descriptor, loads bounded compressed bytes, and closes the descriptor before entropy decode starts. It quarantines an uncertain close (`SYS_close` nonzero) and retains that descriptor identity; this is an explicit exceptional Hold path, not evidence of normal descriptor leakage.
- Deferred DE gallery registration likewise scopes its lease and native search to one `register_published77` call. Pending77 stores copied publication identities only.

## Other media owners

- `jpeg_only_retire_75/receipt.cpp` only duplicates the RAW writer descriptor and opens the containing directory for positively owned JPEG Only (`beginScope` requires `policy.format == 1`). IIQ+JPEG does not enter that FD holding branch. JPEG Only may legitimately retain descriptors while its JPEG job is pending or retrying; format admission must wait for that work or reject the operation without deleting pending photos. Root is auditing this receipt boundary separately.
- `f4_video_clean_77/control.c` is lazy. Camera mode enable alone does not request the recording card; `lazy_action(Start)` starts that ownership. `session.c` normal stop requires source fence, worker codec cleanup, file finalization/closing, then `movie.release_on_ui` before owners_released is set. A failed uncertain cleanup intentionally remains Hold. No evidence was found that an untouched or normally completed recorder owns XQD forever.
- DE pair/full/preview data are memory copies. The ordinary JPEG publication path borrows the active JPEG lease for derived output; it does not register an independent persistent XQD request.

## Related failure and reset boundaries

`prepare_route` has a catch path that sets held after exceptions but does not unconditionally retire a request possibly acquired before the exception. This is an existing unknown-owner/Hold branch; it cannot be called the normal cause of format failure without matching device evidence. It must not be fixed by blindly releasing a token.

`catalog_epoch` in storage_runtime is currently a card ID (10 or 11), not a mount/media generation. After successful format, the route fast path should be invalidated so subsequent JPEG work does not skip the exact remount/rescan checks merely because the same slot ID is selected. ColdWork's copied directory/candidates should also restart after format completion, while leaving pending ordinary RAW/JPEG receipts untouched unless they were proven already completed.

## Suggested host coverage

1. Maintenance/disabled becomes active before a pending cold scan: no card request, stat, FindFirst or JPEG read.
2. Maintenance begins during a scoped scan: guard refusal closes search/file and releases exactly its owned client; stock format begins only after quiescence.
3. Maintenance ends successfully: restart cold scan on the new directory and invalidate route epoch; stale candidate identities are not used.
4. Format refusal/failure: clear only the maintenance exclusion at the real completion boundary; preserve ordinary pending work and normal gallery retry.
5. An in-progress normal JPEG Only job, DE publication or recording refuses format until safely released; no forced FD close, token release or RAW removal.

Offline finding: a definite gallery-vs-format admission gap; no demonstrated permanent leak on the normal gallery or recording paths. Causal assignment requires stock format/disable evidence and remains separate from device acceptance.

## Implemented bounded maintenance admission

The formatter integration now has explicit `iq4_stock_card_maintenance_begin_100`, `ready_100` and `end_100` entry points in `storage_runtime.cpp`/`gallery_lease.h`. The exclusion is per card, but readiness conservatively waits for the shared JPEG actor, all ordinary receipt FDs and native pending-256 work to retire. It checks this card's own source/output client bits, never clears another client.

Cold/replay entry checks the pinned BoolDTO identities and reads native IsAvailable (`group+0x468`) and IsPresent (`group+0x540`) twice, together with the disabled byte and maintenance exclusion. Native evidence for `+0x540` is the App argument, XqdManager constructor and embedded removable-media constructor chain reported in the native audit. Gallery borrower state is published before its second admission test, so a format that begins during admission sees that borrower and cannot pass `ready` until it leaves. A guard refusal closes normal scoped search/file I/O before leaving.

Existing ordinary JPEG/DE publication and JPEG Only retirement keep their ownership contracts even after the native worker has made the card unavailable before formatting. Their active/receipt/pending state makes `ready` wait. This preserves queued photos instead of clearing them to make format proceed. The native formatter integration must prevent fresh capture admission while the operation is in progress.

Successful `end` only records an atomic rescan request. The real JPEG task records its own worker TID at the checked wait hook; only that exact worker, with no active JPEG write or gallery lease, invokes `iq4_stock_jpeg_gallery_cold_reset_100`. The reset acquires ColdRun, discards copied candidates and the formatted card's extension registry identities, then marks that card dirty. It performs no native resource release or filesystem I/O. The wait hook invalidates `catalog_epoch` after reset succeeds. Failed `end` does not claim a new filesystem or discard queued photos.

Selected host validation: the current `jpeg_cold_gallery`, `jpeg_gallery_identity`, `jpeg_replay_paths` and `jpeg_worker_replay` sources compiled with strict warning/error flags and passed (76 worker runs, 15 replay runs, and the cold-gallery/identity drivers). Nine additional runtime cases exercise maintenance idle/readiness, unavailable/disabled/absent preflight, an active lease, gate acquisition inside the request boundary, an already running write, an already queued IIQ+JPEG or JPEG Only photo, frozen retry and a commit injected between Job identity checks and its actor CAS. The cold-scan driver additionally verifies exact-worker/busy reset refusal, no search/lease during reset, and a new-file scan after simulated successful native media replacement. These are explicit host/native-call fixtures, not camera formatting acceptance.

### Final atomic commit boundary

The formatter must call `iq4_stock_card_maintenance_commit_100(card)` after readiness. It atomically reserves the shared JPEG actor (`active == 3`), then rechecks receipt/pending and gallery-client quiescence. A failed recheck releases only this reservation and retains the admission gate, allowing prior pending JPEG work to drain. A successful commit excludes new actor acquisition until the exact formatter's `end`.

The JPEG wrapper returns original retry result **7** both when it sees the committed actor at entry and when its actor CAS loses to commit after identity validation. It does not enter Job ownership, claim a receipt/node/RGB, clear pending256, call failed_pending_retire, or delete RAW. The 27 stock instruction checks in `jpeg_replay_retry_79/verify_native.py` passed again: native 8e0fbc/8e0fc0 sends result 7 to the bounded same-index retry path, retains pending256 across cursor wrap, and uses the existing 600 ms timer. The host frozen test holds a pending receipt unchanged across 20 retries for both native JPEG entry routes, then proves saving resumes after `end`; a separate CAS-race test reaches the late-defer branch.

The formatter integration must use commit's result, not treat a prior `ready == 1` read as exclusivity. This fence protects extension JPEG/gallery actors; raw capture admission and recording ownership remain separate formatter-integration requirements.
