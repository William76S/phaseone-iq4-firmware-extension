# Ordinary JPEG tether transfer over native IQP

This module adds a fresh-capture JPEG path to the factory IQP storage worker. It is included in **7.0.28 test firmware**. One real 4K IIQ+JPEG capture passed automatic naming, import and JPEG preview in Capture One 16.7.7.19 after clearing Next Capture Naming Format. Normal nonempty naming templates still force the JPEG suffix to `.iiq` and fail import; the temporary empty-template workaround uses `EmptyName` as its basename. See the [host naming analysis](../../../analysis/firmware/jpeg_host_transfer/CAPTURE_ONE_EXTENSION_OVERRIDE.md) and [limited device observation](../../../docs/verification_7.0.28/TETHER_DEVICE_OBSERVATION.json). Card storage, card-reader import, camera-USB enumeration of historical files, and fresh IQP transfer are distinct paths.

## Routing and capture identity

`router.cpp` receives the ordinary capture observation from `jpeg_only_retire_75/receipt.cpp` before the factory queue takes ownership. Card and tether use the same immutable format/size snapshot; the observation also freezes the exact ImageNode, RAW and metadata identities, capture number, photograph timestamp, and perspective settings. It is not a retained RAW reference or a card-success receipt.

| Frozen format | IQP worker behavior |
| --- | --- |
| IIQ Only | Original RAW serializer. |
| JPEG Only | Render and send JPG; failure never falls back to sending IIQ. |
| IIQ+JPEG | Prepare JPG, then send IIQ and JPG with separate confirmation tracking. A retry to the same target does not resend an acknowledged IIQ. |

Only positively classified fresh ordinary photographs enter this policy. Factory maintenance and other capture types retain their native path. An ordinary photograph with missing or invalid policy stays blocked; it must not silently become an IIQ transfer. Failure keeps the native unsaved ownership rather than reporting storage success. Card RAW retirement remains governed by all required card JPEG publications, independently of host transfer.

The JPEG Size transfer status row was removed in7.5.10. Transfer routing and internal status remain available to the backend. Native ACK means the transfer was queued for application delivery; it is not proof that Capture One decoded, wrote or displayed the file.

## Source, rendering and encoding

`render.cpp` accepts the exact node/catalog identity while the IQP worker owns it. It uses the factory image-interface exclusive lock, retained RAW/mono cache, and a private request in `jpeg_8k_80/render.cpp`. No card path or prior on-card IIQ is required. The same interface serializes card and tether renderers; card contention remains retryable before resource borrowing.

The output is 4K (long edge up to 3840) or 24MP (long edge 5660), at quality 100, with original aspect ratio and final rotation. 24MP requires a source long edge of at least 11320; it does not enlarge a thumbnail or Sensor+ result. For smaller RAW input, 4K stays within the validated low-scale graph rather than enlarging it. A dedicated native encoder and bounded 100 MiB destination avoid borrowing the card worker's codec. A synchronous optional perspective transform uses private pixels and the capture-time settings; it does not modify RAW or shared source pixels.

Exact source references survive the full native consumer, including a late result after caller timeout. The caller's codec/output can be freed after unwinding without allowing a late consumer to use them. In7.6, `share146.inc` lets a waiting IQP render request consume an owned copy of the exact card encoder result. A nonzero shared capture token, node, render policy/pose and timestamp must match. From7.6.1 the physical jpeg_mask/raw_mask fields are excluded from this comparison: they are zero at ordinary admission and may change during routing/retries. Neither zero nor nonzero masks establish a storage success receipt. Copying occurs outside its short lock; the request epoch is rechecked before publication. Request exit or consumption drops the candidate, including late/duplicate copies. No idle cache, RAW borrow, forced wait for card completion, or shared save ACK is added. If no matching offer arrives or allocation fails, card and tether still render separately. Camera throughput remains unmeasured.

`jpeg_metadata_97` adds capture date, actual dimensions and orientation to ordinary new card and tether JPEGs. Time comes from that photograph's native metadata, not the encode clock; no timezone is inferred. Existing Exif is not overwritten, JPEG entropy is preserved, and metadata failure leaves the original JPEG intact. Existing DE-composite APP1/thumbnail behavior is unchanged.

## Transport ownership and failure

`transport.cpp` sends an encoded JPEG synchronously from the native storage worker. `iq4_tether_send_jpeg_97(fs,name,bytes,count)` accepts the selected IQP FileSystem (`handler+0x6c0`), a `.JPG` basename up to 64 bytes, and a caller-owned complete JPEG. It returns 1 only when every native Write consumes all requested bytes and native Close receives the matching completion. A false result does not authorize RAW fallback or storage success.

The caller can free its encoded JPEG after every return: native zero-copy writes use an adapter-owned 131070-byte copy. A short or throwing Write retains one bounded transfer context and changes `iq4_tether_transport_state_97()` to 2, refusing later sends until restart. State 1 means active, state 0 idle. Native Open arbitrates with stock transfers. Partial files are aborted rather than closed with a successful End. Native timeouts remain unchanged; router retry gating prevents a failed photo from spinning through the original immediate-retry loop.

An untransferred no-card photograph may have only its RAM copy. Restart is not a photo-preserving recovery; confirm outstanding work has been saved before power cycling. Standalone DE composite tether and camera-USB enumeration of historical standalone JPEGs are not implemented.

## Evidence and validation

Read the [fresh-transfer contracts](../../../analysis/firmware/jpeg_host_transfer/IQ4_FRESH_TRANSFER.md), [cached RAW bridge](../../../analysis/firmware/tether_jpeg_97/CACHED_RAW_RENDER.md), and [7.0.28 release](../../../docs/RELEASE_7.0.28.md). Generated pins are tied to the exact original input and expected native calls; generation does not modify the original firmware.

Run `python3 tests/run_current.py`; registered cases include router policy/identity/retry, shared renderer completion and contention, independent codec/transform failures, transport partial writes/ACK, and metadata preservation. Direct transport scenarios are `ok recursive path pins vt not_jpeg open_reject open_throw short write_throw abort_throw close_reject close_throw` under `IQ4_TETHER_HOST97`. Host services are test substitutes, not execution of the camera's RAW processor or Capture One's live-save path.

Hardware acceptance must independently verify actual usable JPEG files in Capture One, exact IIQ+JPEG pairing, 4K/24MP, no-card capture, concurrent card saving, disconnect/reconnect, rejection, and shutdown with unsaved work. The observed 19 JPEGs in Capture One's card-reader import UI prove that interface can list those files; they do not validate this IQP path.
