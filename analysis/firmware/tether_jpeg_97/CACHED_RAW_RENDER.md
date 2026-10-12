# Cached RAW to tether JPEG bridge

This is an offline implementation and host-test record. It does not establish that Capture One accepts a JPEG or that any physical connection has been tested.

## Why card output cannot be relabelled as tether output

The existing card JPEG owner in `capture_capacity_70/storage_runtime.cpp` requires a real source card, source/output power leases, a card storage plan, and the exact ordinary-photo receipt. The card flags are XQD=2 and SD=4; the native host group uses flag1. `jpeg_only_retire_75/receipt.cpp` deliberately seals the card mask and only retires an exact ordinary RAW file after all required card JPEGs have been published. Treating host flag1 as a card, fabricating a filesystem path, or issuing the card success callback after a network queue operation would defeat those contracts.

`iq4_new_raw_refs_55` delegates native0x8c5cdc, which updates catalog flags using IFM0x496668 and node+0xd8. It is not a retain operation on node+0x88. Tether transport success and RAW/card retirement remain separate decisions.

## Original binary evidence

All addresses below apply only to stock `P1Linux_6.03.21.bin`, SHA256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. They are not portable ABI definitions.

| Original location | Evidence used |
| --- | --- |
|0x4979d0..0x497a3c|Try-lock IFM+0xfb8 through0x71208c. On success increment IFM+0x7f4cc40 and return its RGB descriptor; contention returns0.|
|0x497a9c|Decrement the same reference count and unlock the same mutex. No card request is involved.|
|0x496ab0..0x496b58|Read catalog manager from IFM+0xfa8; invoke0x48c394 with the IFM RGB/mono descriptors. Existing render80 hook replaces only the current private producer's descriptors.|
|0x48c394|Acquire catalog lock, select/retain the indexed node, acquire existing node+0x88 cached RAW when present; file loader and cached RAW are alternate admitted sources.|
|0x48c65c..0x48c674|Continue when either the file loader or cached RAW source is nonnull. Cached source therefore does not require a card file.|
|0x48c948|Submit a128-byte request; the existing private bridge checks node, retained RAW wrapper, photo ID, original rectangle and orientation before making its owned cached-only copy.|
|0x98cf48..0x98cf90|Factory allocates0x480 bytes then constructs a fresh JPEG encoder with0x98d0d8; it does not return the card worker's shared encoder.|
|0x98d0d8..0x98d1d8|Constructor installs vtable0xdce100, initializes compression/error state and error owner's encoder pointer.|
|0x98d8a8..0x98d94c|Seven-argument RGB24 encoder: encoder, packed RGB byte pointer, width, height, quality, destination, capacity. Its own setjmp/longjmp landing invokes0x98d62c and returns0 on codec error.|
|0x98d680..0x98d8a4|Sets RGB stride to width*3; calls memdest at0x98d700; writes scanlines; finish/destroy compression; returns encoded byte count.|
|0x98de78..0x98dea4|Non-deleting encoder destructor. Adjacent deleting destructor passes exact0x480 extent to operator delete.|

`generate_render_pins.py` regenerates `render_pins.h` and `render_ranges.json` from the hash-checked original ELF. Shared render80 independently checks its existing request, cache, pixel, workspace, consumer and destination contracts. No additional native callsite patch is needed for this source bridge.

## Implemented ownership

`tether_jpeg_97/render.cpp` allocates its own native JPEG encoder and bounded100MiB compressed output. It invokes the additive `iq4_jpeg_cached_begin_80` with a real IFM/catalog index and existing live node, never a synthetic card task. The entry reuses render80's independently retained node, RAW wrapper and metadata wrapper, validates both populated packages and RAW blob size, and copies only its own native request to select the cached source.

The caller must own the IQP node and catalog membership throughout the synchronous call and must execute it on a native worker outside capture/catalog/transfer locks. The native catalog renderer uses the current thread's observer. Do not run this bridge recursively from an ICE consumer or while holding the catalog lock.

Modes are the existing user settings:0=4K and2=24MP. They use native small-scale processing with independent correctly sized RGB/mono outputs. For the151MP sensor, 4K requests long edge3840 and24MP requests5660. A smaller RAW that cannot reach3840 below the original low-scale limit uses a native-size output capped by0.49; the returned dimensions are authoritative.24MP remains unsupported when source long edge is below11320. There is no upscaling, thumbnail use, or altered RAW compression.

The original card `iq4_jpeg8k_begin_mode_80` still only admits mode2 and requires its real card task. Its existing resource, source and bounded output behavior is retained. New dedicated encoder/buffer identity is admitted only by the separate cached entry. The bounded destination hook prevents native libjpeg from reallocating a borrowed100MiB buffer; overflow follows the encoder's proven error landing.

After the consumer's full completion fence, the RGB result is orientation-applied. An optional caller transform may return a same-sized private RGB24 replacement; the original result stays immutable. The replacement must remain valid until this synchronous function returns. JPEG output therefore needs EXIF Orientation1, not the source RAW's rotation.

On success, only the independent compressed JPEG allocation is transferred to the caller. The caller retains it through final network ACK or a proven cancellation completion before calling `iq4_tether_jpeg_free_97`. A queued network request is not success. The renderer itself does not remove RAW, publish a card image, modify a capture mode, or send any transport message.

On contention, no render request is submitted and the bridge returns retryable BUSY. On source rejection, encoding/transform failure, or a caught exception, its IFM lease, encoder and untransferred JPEG buffer are released. On native consumer timeout, render80 keeps its own node/RAW/metadata/tile/gray resources until the exact consumer generation finishes; the caller's encoder/JPEG and IFM lease can still be released. A late result cannot publish into a subsequent request. Unknown native cleanup failure quarantines the relevant ownership instead of allowing reuse.

## Host validation

- Existing `jpeg_24mp_render` suite still passes all original cases. New cases execute the actual shared renderer at both cached sizes, all four orientations, cache-only source, private destination identity/overflow, IFM contention, late consumer after caller encoder destruction, and successful subsequent card rendering.
- `tether_jpeg_render` executes the new production bridge with explicit native/model ports. It checks separate encoder allocation, quality/dimensions, transform replacement without input mutation, busy retry, exact release order, constructor/codec exceptions, invalid JPEG/header/bounds rejection, timeout cleanup, and successful output ownership until explicit free.
- These tests do not execute the original RAW algorithm, physical USB/network transport, or Capture One. Device acceptance and memory-pressure behavior remain unverified.
