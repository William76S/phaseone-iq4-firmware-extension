# 8K JPEG timing: measured stages and remaining work

This review combines a user's camera-page readings with read-only analysis
of the stock `P1Linux_6.03.21.bin`. The candidate version is inferred as 7.0.8
from the conversation; neither the camera's version nor installed image hash
was independently read for this measurement. The stock input SHA-256 is
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
This review does not introduce a new hook, build or camera operation.

## What the readings establish

| Displayed stage | User-reported milliseconds |
| --- | ---: |
| Total | 43,936 |
| Render | 37,767 |
| Decode | 1,486 |
| Cache | 103 |
| Process | 25,992 |
| Assembly | 2,123 |
| Encode | 3,777 |
| Write | 259 |
| Completed tiles | 16 |

`Render − Decode − Cache − Process = 10,186 ms`. This is an arithmetic
remainder, **not a measurement of the RGB copy, memory bandwidth or any other
individual function**. Render covers the synchronous `0x496ab0` request,
including its queue/consumer/completion work. Its three inner timers measure
only their selected calls. Render + Assembly + Encode + Write is 43,926 ms;
the remaining 10 ms also shows that Total has a slightly wider boundary.
The selected RAW processor call is the largest measured stage, about 59% of
the reported total. Writing the final JPEG is about 0.6%.

The timer boundaries are implemented in
[render.cpp](../../../tools/firmware/jpeg_8k_80/render.cpp):
`iq4_jpeg8k_dispatch_80`, `iq4_jpeg8k_decode_profile_80`,
`iq4_jpeg8k_process_profile_80` and `iq4_jpeg8k_cache_profile_80`.

## Confirmed copies outside the three inner timers

The consumer performs two synchronous copies after RAW processing:

| Call site / target | Confirmed operation |
| --- | --- |
| `0x7b8250 → 0x7b982c` | Read the RGBA view, skip its first byte per pixel, and pack the three color bytes into the private RGB24 tile. |
| `0x7b8298 → 0x7b976c` | Copy one byte per pixel from the mono view into the private packed mono tile. |

Both receive the source pointer, destination pointer, tile width/height and
source row stride. Destination dimensions come from the private tile
descriptors; source row stride comes from `0x904468`. The targets walk rows
using that stride and pack destination pixels continuously. These are scalar
loops with repeated stack loads/stores for pointers and loop counters; they
do not use a vectorized copy in the examined stock code. The RGB loop is at
`0x7b9878..0x7b9918`; the mono loop is at `0x7b97b8..0x7b97fc`.

For a 14,204 × 10,652 RAW, the 16 tile descriptors cover 151,301,008 pixels
before the extension downsamples to 7,680 × 5,760 (44,236,800 pixels).
Consequently these stock copies process approximately 151 MP each, rather
than the final 44 MP. Counting useful channel loads and stores, RGB requires
three bytes read and three written per pixel; mono requires one read and one
written. Their combined minimum useful traffic is about 1.21 GB. This excludes
cache-line effects, padding and the loops' stack traffic. It is a work-volume
estimate, not a measured throughput or duration.

The extension uses the RGB tile for final sampling. The private mono plane
still participates in the stock render/completion contract; this review does
not prove that its copy can safely be omitted.

## Other work included in the remainder

* `0x963d50 → 0x966000` restores/fills RAW rows from the row cache. The current
  Cache timer covers `0x963c40 → 0x966350` lookup, not this separate operation.
* RAW processor construction/destruction around `0x919988` / `0x9198c0` is
  outside the timer around `0x964860 → 0x919d58`.
* Source acquisition, metadata/reader initialization, geometry derivation,
  queue and completion handling, retained-reference release and consumer
  destruction are inside Render but outside the three selected calls.
* The extension's reader/view checks and derived-ROI preflight are also inside
  Render. Its checked reads use the self-read service, which invokes getpid
  and process_vm_readv. Their cost has not been separately measured.

Sixteen render initializations are confirmed. Sixteen complete RAW
decompressions are **not** established: the native decoder receives a list of
missing rows and the row cache may reuse previously decoded rows. The
reported Decode value alone does not reveal cache hit rate or row count.

## Safest next measurement and optimization

First time the two copy call sites separately, with the same active private
job / consumer thread / generation restriction as the existing timers. Both
are simple synchronous six-argument calls, so this can distinguish expensive
stock repacking from other unassigned work without changing pixels. If the
remaining unexplained time is large, time `0x963d50 → 0x966000` next.

If the copies prove expensive, an 8K-only replacement can preserve the exact
source region, source stride and packed destination layout while using an
efficient RGBA-to-RGB row loop and a mono row copy. The original path must be
used for unrelated renders, with identical bounds and lifetime checks.
Bit-identical fixtures are needed before camera comparison. This avoids
altering RAW processing, black reference, calibration or native cache keys.
It does not imply that these changes will remove all 10,186 ms or the much
larger measured RAW-processing time.

There is also a small, independent assembly optimization: precompute the
global X and Y sampling maps using the existing `iq4_jpeg8k_sample_80`
formula, then reuse them across tiles. Two uint32 maps for 7,680 + 5,760
coordinates require 53,760 bytes (52.5 KiB, approximately 54 KB). This can
avoid repeating the same integer sampling calculation for each output pixel
while retaining exact global rounding, tile membership and rotation. It
requires bounds and equivalence checks. The whole Assembly stage measured
only 2,123 ms, so eliminating it completely would save at most that amount
for this reading; precomputed maps cannot explain or remove the Render
remainder or the 25,992 ms processor cost.

## Finite original-code identity

The following windows were read through the ELF PT_LOAD mapping; sizes are
bytes, not virtual-address offsets into the file. The existing
[verifier](native_reviewer/verify_native.py) exposes `elf_bytes` for reproducing
the hashes with the locally supplied stock input. These rows are this review's
read-only identity record, not additions to the production pins manifest.

| Start VA | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x7b8208` | 148 | `3649ec2181356c0982a4e733f3f0064c504b5aac9fc99f5a9b4f8ccfed99439d` |
| `0x7b976c` | 192 | `1fa0af195b951627efe414862ad539ed27d2559bce3cbc71ec3eaf1b8691efa4` |
| `0x7b982c` | 284 | `bc206d465837cbfb345b2f714227dfbda92c4b8aee97a237a4eb3096c4dc16c5` |
| `0x963d28` | 80 | `ea0ea0f8e8ac6a5a2972027d2a2f17b32777494aa61972539ecbb29a3c5048f0` |

## Appendix: whether a smaller native scale avoids RAW processing

This is static evidence bound to the same stock input above, not a new
camera measurement. The renderer has a real scale parameter at Settings
`+0`. For this sensor, the requested 8K scale is
`7680 / 14204 ≈ 0.5407`. In the stock branch for scale between 0.5 and
approximately 1:

* `0x963ed0` temporarily writes scale 1 to Settings.
* `0x963f44 → 0x919d58` processes the RAW ROI at that full scale.
* `0x963f50` restores the requested scale; `0x963f84..0x963f90` computes the
  smaller output dimensions.
* `0x964468 → 0x92b228` and `0x964484 → 0x92b120` resize the processed planes.

Thus changing the current scale from 1 to 0.5407 does not establish that the
expensive RAW processing will operate on only the final 44 MP. It would also
introduce native resizing and additional plane/workspace requirements.
The existing Process timer hooks the scale-1 call at `0x964860`; it does not
hook this alternative `0x963f44` call, so its current reading cannot be used
to compare that alternative without adapting the measurement boundary.

At scale ≤0.5, `0x963dd0..0x963e58` takes a different input-view path.
The existence of that branch does not prove a direct, correctly processed
7680 output. Half of the native 14,204-pixel long edge is 7,102; enlarging
that result to 7,680 would not meet the current requirement of generating
8K from sufficient native resolution. No already-connected early
downsampling interface that performs all required processing directly at
the desired 8K resolution has been established.

The 16 full-scale ROIs were selected to fit the working-memory guard and
avoid the earlier allocation failure. They are not a proven fastest
configuration or a fixed hardware requirement. Fewer ROIs may reduce
initialization and border overhead, but still cover approximately 151 MP
at scale 1; reducing tile count alone does not imply a proportional speed
increase. Any change to processing scale, processor reuse or tile size
needs new capacity, ownership and actual image-quality validation.

## Appendix: why stock 4K and current 8K differ

Further read-only inspection of the same stock input identifies a real
processing-graph distinction. In `0x916fa8`, `0x917020..0x91702c` tests
Settings scale against 0.5. The small-scale branch selects the stage using
the table at `0xdc6020` and constructor `0x90ac10` (`0x917030..0x917068`);
the larger-scale branch selects `0xdc60c8` / `0x91c448`
(`0x917308..0x917334`). In the small-scale branch,
`0x917188..0x9171fc` derives the processing-output rectangle by multiplying
the original ROI coordinates and dimensions by scale, with floor/ceil
rounding. `0x919e08 -> 0x916fa8`, `0x919e10 -> 0x916ef8` and
`0x919e54 -> 0x903f70` build this graph, obtain its output dimensions and
allocate the corresponding output image.

For a 14,204-pixel long edge, stock 4K is about 0.2703 scale and chooses
that small-scale graph; 8K is about 0.5407 and reaches the full-scale-then-
resize branch described above. This establishes different stage selection
and output allocation. It does not establish that every RAW-decoding or
pixel-processing stage operates only on the small final output, or that
simply raising the 0.5 threshold produces correct 8K pixels. Whether the
small-scale stage can be extended to the desired scale needs algorithm,
sampling phase, neighborhood and actual image-quality verification.

The arena is also a concrete software layout, not a demonstrated hardware
limit. `0x7b53c8..0x7b53e0` initializes the renderer at `0x962058` with an
ICE-inline base and capacity `0x3b600000` (996,147,200 bytes).
`0x9621e4..0x962200` reserves 80 MiB for cache and records the remaining
912,261,120 bytes. Under the known multistage full-scale path, a single
full image requires at least 302,602,016 bytes of decoded RAW plus
17 bytes per 151,301,008 ROI pixels, or 2,874,719,152 bytes before borders,
auxiliary planes and external output/JPEG buffers. See
[workspace evidence](WORKSPACE_FAILURE.md).

Replacing or enlarging this arena has not been ruled out. It requires an
actual owned allocation with consistent pointer/capacity accounting,
shared renderer/cache/reader lifetimes and complete failure cleanup;
available device memory has not been measured. Changing only the capacity
number cannot make the backing allocation larger. Sixteen ROIs were a
working-memory workaround, not a proof that underlying rendering cannot
be changed. Each ROI covers a different part of the image: total processing
is approximately 151 MP plus neighborhoods, not sixteen full 151 MP images.

A substantial speed investigation should therefore prioritize the native
processing-scale branch and allocator layout, while retaining the working
16-ROI path as a fallback. Copy and sampling optimizations can be evaluated
independently but cannot alone establish fast native-scale 8K processing.
