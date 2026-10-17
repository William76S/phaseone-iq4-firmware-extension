# SD-only JPEG completion

An ordinary IIQ+JPEG shot with only SD available saved its IIQ but never started JPEG generation. JPEG Status stayed Ready; the admitted photo receipt kept format/size settings busy. This was reported with 4K on the preceding release.

The exact original `496784` publishes card-presence bits. XQD bit2 branches at `496820` to the JPEG-pending setter `498994` (when enabled); SD bit4 branches at `49684c` straight to the return path. Destination selection inside a JPEG job therefore cannot fix a job which was never scheduled. Existing runtime tests called the job directly and missed this native admission difference.

7.5.1 uses the existing JPEG worker's bounded wait loop to check admitted ordinary SD-only receipts. It requires sealed RAW destination4, original catalog presence4, matching photo identity/index/base, and (for JPEG Only) the exact closed RAW file owner. It calls the original pending256 setter once per receipt. Contention is retried; no card is opened by this check, no XQD flags are fabricated and no RAW pixel/Black Ref processing is changed. XQD and dual-RAW receipts retain their original scheduling.

`verify_native.py` checks exact original AArch64 branches with Capstone. `NATIVE_RESULT.json` is static evidence. An attempted Unicorn execution exited132 on this host and is not counted as verification. The formal receipt tests cover both sizes/formats, delayed publication, lock contention, wrong catalog/identity, repeated polling, RAW-only exclusion and settings unlocked after completion. Existing SD routing tests check JPEG publication/lease cleanup; native SD Primary policy tests cover all five alternative intents returning to Primary with SD only. These are host tests, not an installed-camera result.
