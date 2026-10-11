# Packing and final-copy optimisation for native 24 MP JPEG

This is finite, hash-bound stock analysis for optimising the successful
single-request 24 MP path. It does not change sensor data, RAW decoding,
calibration, Black Ref, native processing settings, JPEG quality or colour.
The original input is `P1Linux_6.03.21.bin`; its complete SHA-256 is recorded
in [NATIVE_PACKING.json](NATIVE_PACKING.json).

## Measured basis and scope

The user's 7.0.9 camera report was 9,781 ms total, 6,467 ms render request,
934 ms RAW decode, 216 ms RAW cache, 3,843 ms RAW processing, 1,058 ms final
copy/orientation, 2,091 ms JPEG encoding and 156 ms card write. The child
render measurements are included in the render request, so they must not
be added to it. These values establish a useful baseline, not a promised
speedup for a later build.

The final-copy loop copied each three-byte pixel individually. For a
nonrotated image, after the native consumer's complete lifetime fence,
the extension can instead exchange its two independently owned packed-RGB
pixel pointers. The stock producer saves the RGB descriptor address before
dispatch (`8e1944`) and reads its pixel pointer and dimensions only afterward
(`8e1b40..8e1b58`). The descriptor address and format remain unchanged; both
allocations are still separately released. A rotated image still requires
orientation work.

The stock RGB packer at `7b982c` is a scalar byte loop with repeated stack
loads/stores. It **skips byte 0 and copies bytes 1, 2 and 3** from each
four-byte pixel. The mono packer at `7b976c` also copies one byte at a time.
Those loops run after native RAW processing; replacing only these copies
does not remove or approximate that processing.

## Exact caller and view contract

Two BL sites supply six arguments and ignore the return value:

| Caller | Original function | Arguments |
| --- | --- | --- |
| `7b8250` | `7b982c` | thread, source, destination, width, height, source stride |
| `7b8298` | `7b976c` | thread, source, destination, width, height, source stride |

The source points at the **view region**, as returned by `9043c8`, rather
than the allocation base. Its fields are base `+28`, byte extent `+30`,
region Y `+0c`, X `+10`, width `+14`, height `+18`, format `+1c`, and row
stride `+24`. Format 5 is four bytes per pixel; format 12 is one. The region
pointer is `base + Y*stride + X*bytes_per_pixel`.

RGB additionally uses the native leading offset at stack `+608`. Ordinary
JPEG clears the two leading-edge flags (`7b7b40/44`), making that offset
zero; the private 24 MP request uses this ordinary path. Unknown flag or
pointer changes must not be accepted as an equivalent source. Mono has
no added leading offset.

The optimized caller must first bind the exact private job's consumer TID
and generation, successful native render, saved source-region pointer and
stride, independently owned destination, and exact width/height. Accessible
source bytes are `allocation_bytes - (region_pointer - allocation_base)`.
RGB needs `(height-1)*source_stride + 4*width` bytes, mono needs
`(height-1)*source_stride + width`. Destination pixels are tightly packed.
Unowned calls delegate unchanged to stock. A malformed owned call fails the
private job; it must not copy stale or unproven pixels.

[pack.h](../../../tools/firmware/jpeg_24_opt_82/pack.h) validates lengths,
address overflow and overlap before any write. AArch64 RGB uses 16-pixel
NEON `ld4`/`st3` groups with the same channel order and a scalar width tail;
mono uses row `memcpy`. The host scalar implementation is an independent
portable fallback. The standalone tests cover nonaligned region pointers,
padded rows, width tails, source preservation, exact output bytes, address
overflow, overlap and refusal without writes. Neither helper allocates or
changes native state.

## Repeat the static check

With Capstone 5.x available:

```sh
python3 analysis/firmware/jpeg_24_opt_82/inspect_native.py \
  --output analysis/firmware/jpeg_24_opt_82/NATIVE_PACKING.json
```

The record checks the original whole-file hash, both original BL opcodes,
finite caller/packer/view/producer windows and exact channel-order
instructions. Source-level host tests and original instruction checks do
not establish performance or image quality on an IQ4. The candidate must
retain quality 100 and be measured and visually checked on the camera.

## Check the actual compiled candidate

After a complete source build, [check_linked.py](check_linked.py) binds the
compiled render object to its `COMPILE.json` entry, the linked User ELF to
`BUILD.json` and `LINK_REPORT.json`, and the original stock hash. It then
checks both installed BLs against the actual bridge addresses and scans the
linked RGB bridge for the emitted channel selection:
`ld4 {v0.16b, v1.16b, v2.16b, v3.16b}` followed by
`st3 {v1.16b, v2.16b, v3.16b}`. This confirms that the target build contains
the SIMD path and skips source byte 0; a source-only macro assertion would
not establish that.

```sh
python3 analysis/firmware/jpeg_24_opt_82/check_linked.py \
  --build build/repro7.0.10 \
  --output build/repro7.0.10/PACKING_LINKED.json
```

The 7.0.10 check passed for User SHA-256
`b6c095f2dc759ac2d4c0bca6f4bf568789efe20e5702e191524c949b417e1696`.
Its scope is **static linked AArch64 code**, not target execution, pixel
quality, timing, peak memory, cold-start replay or recovery acceptance.
Boundary refusal, pixel bytes, fallback and resource lifetime are covered
by separate host tests. Actual improvement over the user's 7.0.9 baseline
must be measured on the IQ4 for both 4K and 24 MP.
