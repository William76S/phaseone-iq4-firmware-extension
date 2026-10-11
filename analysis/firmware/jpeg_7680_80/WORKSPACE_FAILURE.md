# Native RAW processor workspace failure: 8K investigation

This is static analysis of the stock `P1Linux_6.03.21.bin`, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
The checked call sites and byte windows are in
[native_reviewer/hooks.json](native_reviewer/hooks.json); reproduce their
verification with `python3 analysis/firmware/jpeg_7680_80/native_reviewer/verify_native.py`.
It adds evidence to the investigation of the corrupt 7.0.6 8K output; it does
not record a camera-side out-of-memory diagnostic or a successful corrected
8K capture.

## Finding

The earlier workspace estimate, approximately five bytes per padded ROI
pixel plus the decoded RAW, does not cover the stock processor's intermediate
images. With more than one processing stage, the stock allocator reserves two
additional six-byte images. A half-width, half-height ROI can therefore exceed
the 912,261,120-byte render workspace even though the earlier estimate passes.

The failure is particularly easy to miss: `0x919d58` is a **void** processing
function. It assigns the output image descriptors before checking the combined
workspace requirement. If allocation cannot fit, it logs an error and returns
without producing those pixels. The enclosing `0x963a28` full-scale path calls
it at `0x964860`, destroys the processor, and continues normal completion;
there is no boolean processor result to test. An output descriptor whose shape
and address fit the arena is therefore insufficient proof that the pixels
were rendered.

The private 8K bridge can detect the exact allocation failure by observing the
stock diagnostic call at `0x91af0c`, while still forwarding that call to its
original target `0x74654c`. The fixed call has four arguments:

| Argument | Stock value |
| --- | --- |
| `w0` | `4` |
| `x1` | `0xdc64b0`, the stock `RawProcessor.cpp` source string |
| `w2` | `104` |
| `x3` | `0xdc6560`, `P1::IC::CRawProcessor::Run:: Out of memory\n` |

The message contains no formatting placeholders. This observation must be
restricted to the active private render operation; unrelated stock renders
must keep their original behavior. There is no basis for reading arbitrary
`w0` after the void function as a success/failure result.

## Exact allocator evidence

`CImageBuffer` initializer `0x903f70` computes:

```
physical_width  = width  + 2 * border
physical_height = height + 2 * border
stride          = align_up(physical_width * bytes_per_pixel, alignment)
bytes           = stride * physical_height
```

The byte counts come from the stock table at `0xdc4628`:

| Format ID | Bytes per pixel | Use here |
| --- | ---: | --- |
| 3 | 6 | Each of the two alternating intermediate images |
| 5 | 4 | Final RGBA output |
| 12 | 1 | Mono output |
| 13 | 2 | Optional auxiliary input-sized image |

The final output initialization is at `0x919e2c..0x919e64`. Mono initialization
is at `0x91af44..0x91af80` when the supplied mono descriptor is empty. Both use
32-byte row alignment. The optional format-13 allocation is
`0x919e7c..0x919ee4`; its dimensions derive from the **input** image and scale,
so it must not automatically be budgeted as a tile-sized image.

The stage count is returned by `0x916dd0`, the number of entries in the native
processing-stage vector. `0x919eec..0x919ef4` branches when this exceeds one.
`0x91ae6c..0x91aedc` then appends two format-3 images to the workspace, each with
the same output extent, border and 32-byte alignment. The final comparison at
`0x91aee0..0x91aef0` tests the summed image byte count against the remaining
capacity. The single-stage comparison is at `0x919ef8..0x919f08`.

The remaining capacity is already reduced by the decoded RAW: `0x963d58`
passes the temporary decoded view to `0x9222d0`; `0x963d64` advances the arena
base, and `0x963d7c` subtracts that size. This is not the packed RAW package
length. The renderer's arena partition is recorded at `0x9621e4..0x962200`.

## Size calculation

For a 14204 × 10652 active image, even the lower bound for a 16-bit decoded
view is `14204 * 10652 * 2 = 302,602,016` bytes. The actual native view may be
larger because of physical dimensions and row alignment.

If the stage count is greater than one, the final RGBA, mono and two six-byte
intermediates require at least `4 + 1 + 6 + 6 = 17` bytes per ROI pixel.
Ignoring **all** borders and alignment, a 7102 × 5326 quadrant therefore gives:

```
302,602,016 + 17 * 7102 * 5326 = 945,631,300 bytes
render arena                         912,261,120 bytes
minimum excess                        33,370,180 bytes
```

This lower bound already exceeds the arena. It excludes the optional format-13
image and every other allocation. It is conditional on the multistage path,
not proof that the camera logged this failure on the reported capture.

The shape inferred from the corrupt output is also consistent with the stock
alignment: for a 7108-wide region and a 40-pixel border, RGBA stride is
`align32((7108 + 80) * 4) = 28,768` bytes, or 7192 RGBA pixels. With a 5332-high
region, this illustrative allocation becomes:

| Image | Bytes |
| --- | ---: |
| RGBA | 155,692,416 |
| Mono | 38,966,400 |
| Intermediate 1 | 233,452,032 |
| Intermediate 2 | 233,452,032 |
| These images plus minimum decoded RAW | 964,164,896 |

The private image analysis independently matched that stride and the boundary
of an existing 1600 × 1200 image. That is strong evidence for stale workspace
pixels being interpreted with a larger descriptor. It does not independently
prove which processing failure left those pixels intact; the exact diagnostic
observation is needed to connect the cause.

A smaller 4 × 4 partition reduces these allocations substantially. For the
illustrative padded output extent 3558 × 2670 and the same border, the four
images use 170,280,000 bytes; adding the minimum decoded RAW gives 472,882,016
bytes. The optional input-sized auxiliary image and other overhead must still
be included. A conservative budget, the native allocator's own guard, and
explicit rejection after its allocation error all remain necessary. Smaller
ROIs are not a substitute for checking whether native rendering actually ran.

## Bounded conclusion

Confirmed statically:

- The old five-byte estimate omits mandatory multistage intermediates.
- The half-size ROI exceeds the native workspace on that path.
- Output descriptors are populated before the allocation failure is reported.
- The processing call returns void and the outer render routine continues.

Not yet established by this evidence:

- That the camera's reported 7.0.6 capture took this precise allocation-error path.
- That reducing ROI size alone fixes all pixel corruption, seams or rotations.
- That full-image processing, cache removal or a larger arena is universally safe.
- A hardware memory limit; the 912,261,120-byte value is this stock software
  arena's capacity, not a measurement of all free camera RAM.

The current source pins add the diagnostic call and allocation evidence without
replacing the older windows. Previous release receipts remain historical and
must not be rewritten to claim that this later analysis was already verified.
