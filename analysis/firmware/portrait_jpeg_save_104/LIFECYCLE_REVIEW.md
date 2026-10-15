# Portrait 24MP JPEG: lifecycle review

This is an offline review of the current production sources. The user reports
that portrait Perspective Control with 24MP still leaves the red activity LED
lit and never publishes its JPEG. It does not establish the camera's actual
failure stage.

## Current failure boundary

`capture_capacity_70/storage_runtime.cpp` invokes the exact stock 4K producer
`0x8e17c8` within an owned 24MP render job. The private renderer runs before
`iq4_stock_jpeg_encode_write_01`. Only that encoder callback marks
`job_rgb_seen=1`. Therefore a portrait source/request/consumer failure can happen
before the Perspective Control resampler is entered.

The existing portrait storage tests inject an already upright 4245×5660 RGB
buffer directly into that callback. They stub both `iq4_jpeg8k_begin_mode_80` and
`iq4_jpeg8k_end_80`; they do not exercise the actual private Request or consumer
fence. The renderer's separate rotation tests do not exercise the storage
receipt or Perspective Control callback. These are useful isolated tests, but
their combination has not proved the actual portrait 24MP chain.

## Native result 7 is not one failure reason

The unchanged, hash-bound 6.03.21 User has four ways to return result 7 from
`0x8e17c8`:

| Native instruction | Cause | Render/encode state |
| --- | --- | --- |
| `0x8e1954` | IFM buffer try-lock returned null | Before dispatch; legitimate temporary busy |
| `0x8e1a58` | `0x4643f0` returned no photo after rendering | Buffer had been borrowed and render notification received; no RGB callback |
| `0x8e1ce0` | Outer producer's 10-second observer wait returned null | Buffer borrowed; no RGB callback |
| default result at `0x8e1918`, retained through `0x8e1c24` | RGB encoder callback rejected output | RGB callback occurred; native source/output clients explicitly released |

The original dispatcher retries 7 with a bounded pass and then a later 600ms
timer visit. The pending-256 bit survives; this permits indefinite revisits.
`jpeg8k_end_80` converts a recorded private-render error to its specific 9–11
result. With no recorded error it currently returns native result 7 unchanged,
including when a complete private render preceded a later native failure.

The current storage retry gate distinguishes pre- and post-RGB, and requires
same receipt, catalog identity and cleared task leases. It does not distinguish
the null-buffer branch from the two other pre-RGB 7 branches. A complete
private render followed by such a native failure can therefore be retried
without changing the source that failed.

## Ownership and cleanup that must remain

- Private renderer source RAW, mono and node references may be released only
  before submission or after the complete consumer returns. A timeout marks
  abort and detaches late input/output ownership; it must not free a consumer's
  pixels or wake an unrelated producer.
- Card cleanup checks only the four clients belonging to the JPEG task. It
  must not release another replay, backup or format owner's client.
- `iq4_new_raw_end_55(...,0)` retires the owned receipt/descriptors while keeping
  the exact RAW file. JPEG Only failure returns `KEPT`, not deletion success.
- Exact pending retirement verifies selected catalog, index, node, current TID
  and mask 256 before invoking the original operation. An unknown cleanup
  remains Hold; it cannot be made Ready by force-clearing pending.
- The existing post-RGB fix returns terminal 5 after proven pending retirement.
  It does not cover the two native pre-RGB result-7 exits above.

## Meaningful additional regressions

1. Execute real render80 plus storage70 for portrait 90°/270°, with a frozen
   Perspective Control receipt, actual private Request mutation, native-like
   consumer and producer notification ordering, and final encoder callback.
   Check 4K/24MP geometry, publication mask, input immutability, exact source
   reference restoration and pending completion.
2. After successful private render/fence, simulate each stock pre-RGB 7 exit.
   It must not reuse the Replay-busy retry contract indefinitely. A genuinely
   null IFM try-lock before dispatch must still preserve and retry its receipt.
3. Reject a portrait private Request before enqueue, reject a consumer result,
   and inject a late timeout. Proven terminal failures preserve RAW and clear
   only the owned pending item; late/unknown references remain quarantined.
4. Keep existing post-RGB failure and busy-token negative controls. Improving
   visible recovery must not broaden permission to delete a RAW file.

The exact stock file used for instruction inspection is 11,874,544 bytes,
SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
No SDK, camera connection, card or device state was accessed in this review.

## Implemented bounded terminal classification

`jpeg8k_end_80` now changes native 7 to recorded render failure 11 only for an
owned card 24MP job whose buffer was borrowed, request was submitted, consumer
fence is complete, result was published/rendered, abort is false and every
output pixel was covered. It does not change cached-network rendering, actual
null-buffer busy returns, source references, card clients or pending flags.
The existing storage failure owner remains responsible for the exact receipt
and pending retirement.

`RENDER_RETIRE_HOST.json` records a targeted run of the actual renderer plus
its native-service fixtures. New completed-render 7 cases cover 0°/90°/270°;
twenty null-IFM attempts retain 7 with balanced references and allocations;
timeout plus native 7 retains late consumer source/tile ownership until the
exact consumer ends. The complete renderer suite passes. Compiling those new
tests against the previous production renderer fails at the expected
`iq4_jpeg8k_end_80(7)==11` assertion.

This proves the new phase classification on the host. It does not establish
the user's actual portrait failure cause or prove camera JPEG publication.
