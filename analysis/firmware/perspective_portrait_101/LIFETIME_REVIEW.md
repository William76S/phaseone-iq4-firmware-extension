# Perspective JPEG failure and pending work

This is an offline source and original-binary review for portrait Perspective Control. No camera, photograph, card or device connection was accessed. The original User input is `P1Linux_6.03.21.bin`, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.

## Definite source defect

Before this repair, `PerspectivePixels91::prepare` in `capture_capacity_70/storage_runtime.cpp` rejects every nonzero photo-node rotation. The photo-node source check accepts only unrotated 14204 × 10652 sources. The renderer already supports rotated outputs, but the Perspective correction adapter does not. This prevents ordinary JPEG publication whenever Perspective Control is enabled on a portrait capture. The saved capture pose also contains pitch only; rotating the image geometry alone does not change which physical tilt is its vertical perspective component.

This check is a normal return with no native exception. It must not be reclassified as a successful JPEG operation, and it must not delete a JPEG-Only fallback RAW.

## Exact original result after an encoder refusal

`0x8e17c8` is the original 4K producer. It initializes its local result to **7** at `0x8e1918` / `0x8e191c`. The RGB encode/publish operation occurs at `0x8e1b78` (target `0x8e1d70`). A false result branches at `0x8e1b84` to `0x8e1c24`. That branch:

- Releases the producer's output consumer at `0x8e1c40` through `0x8ca708`.
- Releases its source consumer at `0x8e1c60` through `0x8ca708`.
- Does **not** overwrite the initialized result 7.
- Releases IFM render-buffer ownership at `0x8e1cf0` through `0x497a9c`.
- Loads result 7 at `0x8e1cf4` and returns it at `0x8e1d08` / `0x8e1d6c`.

The producer does not return 1 for this failure. Its result-1 path is the early already-present JPEG case (`0x8e18fc`, `0x8e190c`, `0x8e1910`), which already clears native pending work before returning.

The original dispatcher compares result 7 at `0x8e0fbc` / `0x8e0fc0` and retries. Its native 600 ms timer and pending-256 lookup can rediscover a photo after the cursor wraps to zero. The independently checked source-buffer-busy case also returns 7, but does so **before** the RGB callback. These two occurrences of result 7 must be distinguished by the extension's observed phase, not the result number alone.

## Current extension cleanup contract

The adapter sets `job_rgb_seen` before any Perspective validation. Thus an encoder-stage Perspective refusal cannot enter the legitimate pre-RGB `iq4_new_raw_retry_55` path. A healthy failed job then:

1. Reports its actual publication mask, without inventing a JPEG success.
2. Ends its exact RAW receipt with `jobOk == 0`, retaining the RAW.
3. Calls `failed_pending_retire` only when its source/output leases are proven clear, native node/index/base still match, and no unknown `held` condition exists.
4. Clears **only** this exact node's pending-256 through original `0x8e25b0` and the identity-checked pending guard.

JPEG Only maps a `KEPT` receipt outcome to result 5. Before this repair, IIQ+JPEG kept the producer's result 7 even after terminal cleanup. This repair maps a known post-RGB result 7 to terminal result 5 **only after exact pending retirement succeeds**. It never converts an uncertain pending clear into success, and never labels the failed JPEG operation as a successful publication.

The old host fixture used `result ? 0 : 5` for general encoder failures. That does not model the original post-RGB result 7. Its explicit `replay_after_rgb_fail7` case does cover a write-stage result 7, but it does not cover Perspective validation or both capture formats. This gap should be closed with a post-RGB refusal test for both IIQ+JPEG and JPEG Only.

## Unknown ownership is separate from an ordinary refusal

`0x8ca708` normally clears its consumer bit synchronously at `0x8ca828`. However, when `power + 0x178` is disabled, it returns at `0x8ca784` without clearing that bit. `leases_clear` cannot then prove cleanup. Pending retirement must refuse this state; do not clear a bit manually, release another owner, or erase the RAW to make shutdown look complete.

Likewise receipt-lock refusal, catalog identity change, a publication exception, or uncertain render/consumer ownership must retain their owners and report Hold. A photo with valid, quiet terminal failure must not remain scheduled as an endless retry. A photo whose native ownership is unknown must not be force-completed.

The reported shutdown hang is consistent with failed Perspective publication leaving scheduled work, but this source review does not prove which resource state occurred on that camera. Correct portrait geometry removes the definite encoder rejection; terminal-result and exact-retirement tests cover safe failure behavior independently.

## Host verification added for this repair

The production storage wrapper was compiled with the existing explicit native/card/codec fixture. The complete JPEG-worker fixture passed 86 cases, including ten added cases:

- `pitch_portrait90`, `pitch_portrait270`, `pitch_inverted180`, `pitch_portrait90_zero`: accepted native orientation with preserved source RGB and successful ordinary publication.
- `pitch_portrait90_both`: IIQ+JPEG retained RAW; the other portrait success cases use JPEG Only.
- `pitch_portrait90_4k`, `pitch_portrait90_24mp`: actual owned host RGB dimensions 2880 × 3840 and 4245 × 5660, with independent Perspective output and unchanged input pixels. The native renderer and codec remain explicit doubles; their real camera pixel algorithms are not claimed executed.
- `pitch_native7_both`, `pitch_native7_only`: an encoder-stage metadata refusal returns original result 7, ends the receipt while preserving RAW, exactly retires pending work, and reports terminal result 5 instead of a retry.
- `pitch_native7_cleanup_busy`: the same refusal with an unresolved source/output consumer preserves its native client bit and pending work. No bit, owner or RAW is force-cleared.

The existing pre-RGB Replay test still retains the same receipt and pending work through twenty busy attempts and publishes on attempt twenty-one. Existing 24MP, JPEG Only, Archive, mirror, maintenance and derived-JPEG tests remain included. Unsupported 45-degree metadata is still refused by `pitch_rotated`; this case no longer treats a valid 90-degree capture as unsupported.

`native_failure_check.py` validates sixteen exact original instructions and writes `NATIVE_FAILURE_EVIDENCE.json`. The host executable and full outcomes are under the ignored `build/perspective-portrait101-lifetime/` directory. These are static and host results, not real camera acceptance.

The actual host-inode receipt fixture also passed 103 focused groups. Its Perspective section now covers both output formats at rotations 0, 90, 180, 270 and -90; capture admission canonicalizes -90 to 270. Captured pitch, lens and orientation remain frozen across changes to live CM values and current node rotation, including repeated receipt retry/reacquisition. Card and independent tether admission receive the same pose. The transform, separately from the receipt accessor, must reject a current node orientation that no longer matches the frozen capture. Unknown 45-degree orientation is recorded as a source error and retains the RAW. Photo identity, wrong ticket and wrong index checks continue to reject stale reads.

The production tether router fixture passed portrait 12 × 16 and inverted 16 × 12 transforms for nonzero and zero tilt, without modifying borrowed RGB. Late UI pose changes do not rewrite admitted values. A frozen/current node orientation mismatch or unsupported rotation refuses JPEG transfer. Native rendering, IQP transfer and Capture One acceptance are represented by explicit host doubles in this fixture; the test does not establish an actual host application's received image.
