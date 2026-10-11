# Approximately 24 MP JPEG through the stock low-scale renderer

This directory records offline evidence for trying a **single stock low-scale
request**, rather than sixteen full-scale RAW tiles. It is not a camera
acceptance record. The stock input is `P1Linux_6.03.21.bin`, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
No RAW package, native processing parameter, calibration or black-reference
data was changed by this inspection.

## Geometry and request contract

For 14,204 × 10,652 active RAW pixels, use a 5,660-pixel long edge. The
float32 scale is `0.39847931265830994`, bits `0x3ecc057b`. The nominal native
output is **5,660 × 4,245**, or 24,026,700 pixels. In particular, the short
edge is not 4,246: native float32 multiplication followed by upward integer
conversion produces 4,245.

The private Request uses X/Y coordinates at `+10/+14`, RAW ROI width/height
at `+18/+1c`, scale at `+20`, and angle at `+24`. Its output caps at
`+68/+6c` should describe the smaller output, not the RAW ROI. This remains a
private, identity-checked Request with its exact source references and
independent cancellation byte; it must not edit the shared original
descriptor or source package.

The consumer changes the coordinate order to Settings Y/X. With ordinary
Request `+71 = 0`, the leading origin is not moved. The trailing increment
is `int(1 / scale) * 6 - 1`, calculated at `0x7b7d48..0x7b7d84`. For this
scale it is **11**, not the full-scale path's 5. Thus a private full-width,
full-height ROI produces public Settings `{0,0,14215,10663}`. The original
transform and active-image clamp produce a derived full ROI
`{0,0,14204,10652}`. Existing node/photo ID, source identity, orientation,
geometry and completion checks must still apply.

The low-scale graph at `0x9171e4..0x9171fc` multiplies ROI origins by scale
and rounds down, and multiplies extents by scale and rounds up. For full
origin zero this gives the dimensions above. A later split into 2×2 RAW
ROIs cannot simply join four locally rounded smaller images: it must keep
the global scaled origins and clipping contract to avoid seams or missing
pixels.

## Real low-scale processing, with the existing profiling ABI

`0x917020..0x91702c` chooses a dedicated stage for scale ≤0.5. Its construction
calls `0x90ac10`; the >0.5 alternative constructs a different stage through
`0x91c448`. `0x919e08 → 0x916fa8` builds the graph and
`0x919e10 → 0x916ef8` gets its output geometry before allocating planes.
This is evidence for smaller processing outputs, not proof that all RAW
decompression or every internal operation happens at only 24 MP.

The direct low-scale path uses **`0x964860 → 0x919d58`**, the same call already
covered by the existing Process profiling hook. It is a void call with eight
integer/pointer register arguments and a ninth stack argument. No new
profiling call site is required merely to cover this branch. The separate
`0x963f44` call belongs to the >0.5 full-scale-then-resize path, which this
proposal does not use.

The 5,660 edge stays at scale ≤0.5 only when the RAW long edge is at least
11,320. A roughly 7,102-pixel Sensor+ input would instead request scale around
0.797, so it is outside this low-scale evidence and must not silently pass
the same branch-specific admission checks.

## Output views and packed buffers

The original consumer obtains region pointers with `0x9043c8` and source
row strides with `0x904468`. Its RGB copier `0x7b982c` packs three bytes out
of each four-byte pixel; its mono copier `0x7b976c` packs one byte per pixel.
The consumer caps their widths/heights with Request `+68/+6c` and writes RGB
stride as `3 * width`, mono stride as `width`. These views must still pass
actual format, pointer, stride, byte-count and region checks before copying.
Reading the raw BASE pointer would include padding and is incorrect.

The full packed RGB target requires **72,080,100 bytes**, exceeding the
original IFM 66,739,712-byte RGB capacity. Use an independently owned target
and matching capacity; do not enlarge the original IFM descriptor's claim.
The mono target requires 24,026,700 bytes. Source retention and private output
ownership must continue through the complete native consumer and delayed
publication fence, including timeout and late completion.

### Completion geometry differs from the input ROI

The consumer rewrites Request `+18/+1c` before publishing a rendered result.
At `0x7b807c..0x7b8084` and `0x7b8098..0x7b80a0` it divides the copied
output width/height by scale using float32 arithmetic, converts toward zero,
and stores the resulting RAW-coordinate dimensions. For the proposed
5,660 × 4,245 output, the completed fields are **14,204 × 10,653**, rather
than the original input ROI's 14,204 × 10,652. The small host analogue
32 × 24 → 5 × 4 at scale 5/32 completes as 32 × 25. A single matcher that
requires the original input height at both dequeue and completion is wrong.

The rewrite happens before the cancellation check at `0x7b80a4..0x7b80b8`.
Clearing failed output-view descriptors to zero dimensions therefore makes
these completed fields zero, even when the cancellation byte subsequently
skips pixel copying. `0x7b82c4..0x7b82d8` sets the result's success byte from
the cancellation state, and `0x7b82f8` copies this mutated Request before
the final publication at `0x7b8308`. The earlier failure publication at
`0x7b78c4` instead retains the initial Request geometry. The original
consumer does not branch on the renderer's boolean return immediately
after `0x7b7ed0`, so the extension's failure/cancellation guard remains
necessary.

Dequeue validation and successful completion validation must use their
respective exact geometry contracts. Once the consumer TID, generation and
result property identify an owned job, **every** result must remain behind
the complete-consumer fence, including failure, zero-view output and
malformed geometry. A geometry mismatch must mark failure; delegating that
owned result to the stock publisher immediately could wake the producer
before the consumer's final cleanup. Successful completion must match the
exact float32 division result, not a relaxed `≤` size condition. These are
static ABI and lifetime findings, not an observed device failure.

## Working memory: ordinary JPEG does not request the auxiliary plane

When full dimensions equal the stated active dimensions and crop origins
are zero, the predicted 16-bit decoded RAW view has an aligned stride of
28,416 bytes, giving **302,687,232 bytes** for 10,652 rows. Actual admission
must use the initialized reader's full/crop/active metadata and the existing
`align32(2 * max(full_width, crop_x + active_width)) *
max(full_height, crop_y + active_height)` formula. This is the temporary
decoded view, not a compressed RAW package field.

`0x7b7e84` sets ordinary JPEG **Settings `+30` to zero**. At
`0x963e6c..0x963e80` the renderer supplies an auxiliary descriptor only when
this field is positive. `0x919e80` skips the optional format-13 allocation
when the descriptor is null. Therefore the normal path does **not** require
that plane. If the field were positive, this scale would reserve an
input-width × half-input-height two-byte plane, about 151,343,616 bytes; it
must not be mistakenly budgeted as a 24 MP plane. The extension should verify
the normal field value rather than change it to hide an unknown path.

For a multistage graph, the known ordinary planes are final RGBA (4 bytes),
mono (1 byte) and two alternating intermediates (6 bytes each). Each plane
uses its native border and 32-byte aligned row stride:

```
plane_bytes = align32((output_width + 2 * border) * bytes_per_pixel)
              * (output_height + 2 * border)
```

For illustration, decoded RAW plus those four planes totals:

| Assumed border | Bytes | Including an additional 64 MiB margin |
| --- | ---: | ---: |
| 0 | 711,429,792 | 778,538,656 |
| 40 | 725,084,032 | 792,192,896 |
| 128 | 755,667,872 | 822,776,736 |

The original usable arena is 912,261,120 bytes. These examples provide a
credible capacity basis for first trying one low-scale request. **They do not
establish the actual graph border or measured memory peak.** The old 32-byte
estimate per full RAW-ROI pixel is unsuitable for this smaller-output branch
and would reject it before testing its real allocation path.

Keep the original capacity checks, the exact stock out-of-memory diagnostic
hook and actual output-view validation. `0x919d58` returns void; allocation
failure cannot be detected by reading a boolean return. If a full request
fails its actual native allocation, a separately bounded 2×2 low-scale
attempt is the next option, after the previous request's completion and
resources are settled. It must not fall back to full-scale sixteen-tile
rendering while presenting itself as the new branch.

## Reproduce the finite static checks

With Capstone 5.x already available:

```sh
python3 analysis/firmware/jpeg_24_native_81/inspect_native.py \
  --output analysis/firmware/jpeg_24_native_81/NATIVE_SEMANTICS.json
```

[NATIVE_SEMANTICS.json](NATIVE_SEMANTICS.json) records 61 exact instruction
checks and 15 finite windows, totaling 1,704 bytes. The checker binds the
entire stock input hash and models float32 geometry and aligned allocation
formulas. It is read-only unless an output path is explicitly supplied and
never opens a camera. Passing it does not prove 24 MP image quality, native
render success, performance, cold-start replay or hardware recovery.
