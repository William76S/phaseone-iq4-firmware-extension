#ifndef IQ4_JPEG8K80_RENDER_H
#define IQ4_JPEG8K80_RENDER_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Called only by the ordinary JPEG storage owner for a selected 24MP job.
 * Success is 0. A busy shared slot returns 7 before any render is admitted.
 * Failures are SOURCE55(9), RESOURCE55(10), RENDER55(11).
 * RAW/index/node identity must already belong to the current receipt. */

/* Only mode2 is admitted: an independent native
 * small-scale full-frame request, nominal long edge5660 (~24MP on150MP).
 * No mode silently falls back to a different image size or processing path. */
uint32_t iq4_jpeg8k_begin_mode_80(uintptr_t task, uintptr_t ifm,
                               uint32_t index, uintptr_t node,uint32_t mode);
/* Independent cached-RAW producer for tether JPEG. Does not invent a card
 * task or take a card lease. mode0=4K (native <=0.49 for small RAW), mode2=24MP.
 * encoder/output are private to the caller and remain alive through end_80.
 * The IFM borrow/dispatch/end and late-consumer fence are shared with24MP.
 * A 7 return is retryable. A 10 return denotes resource failure. */
uint32_t iq4_jpeg_cached_begin_80(uintptr_t ifm,uint32_t index,uintptr_t node,
    uint32_t mode,uintptr_t encoder,uintptr_t output,uint32_t capacity);
/* Latest admitted large-JPEG mode; retained after completion or source
 * rejection. Initial0, 2=24MP; no getter modifies selection or jobs. */
uint32_t iq4_jpeg8k_mode_80(void);
/* Observe the unmodified ordinary 4K job; exact source/target/request
 * ownership is tracked separately from the private24MP render resources. */
void iq4_jpeg_timing_81_begin(uint32_t mode,uintptr_t ifm,uint32_t index,uintptr_t node);
void iq4_jpeg_timing_81_end(int native_result);
/* Must run on the same owner after native 8e17c8 returns or throws.
 * Returns the recorded private-render failure, or the supplied native result.
 * A late writer may retain one bounded tile allocation until its exact
 * completion fence, but holds no card request, IFM lock, or JPEG pending bit. */
uint32_t iq4_jpeg8k_end_80(uint32_t native_result);
uint32_t iq4_jpeg8k_failure_80(void);
enum Iq4Jpeg8kDetail80 {
    IQ4_JPEG8K_DETAIL_INTERFACE80=1,
    IQ4_JPEG8K_DETAIL_SIZE80=2,
    IQ4_JPEG8K_DETAIL_CACHE80=3,
    IQ4_JPEG8K_DETAIL_ORIENTATION80=4,
    IQ4_JPEG8K_DETAIL_METADATA80=5,
    IQ4_JPEG8K_DETAIL_REQUEST80=6,
    IQ4_JPEG8K_DETAIL_FILE_SOURCE80=7,
    IQ4_JPEG8K_DETAIL_IDENTITY80=8
};
/* Read after begin/end on the serial ordinary JPEG owner. First failure
 * is recorded as one atomic stage/detail pair, never as a stale global tag. */
uint32_t iq4_jpeg8k_detail_80(void);
/* Last admitted ordinary 4K or24MP job; volatile diagnostic data, never a camera setting.
 * render_ns includes cache/decode/process. Wall durations are not CPU time.
 * Total begins at ordinary JPEG admission and ends when its native JPEG save returns. */
struct Iq4Jpeg8kTiming80 {
    uint64_t serial,total_ns,render_ns,decode_ns,process_ns,assemble_ns,encode_ns,write_ns,cache_ns;
    uint32_t tiles,decode_calls,process_calls,active,valid,clock_error,result;
    uint32_t mode;
    uint64_t pack_ns; /* RGB/mono packing inside render_ns, not additive. */
};
int iq4_jpeg8k_timing_80(struct Iq4Jpeg8kTiming80 *out);
uint64_t iq4_jpeg8k_clock_80(void);
enum Iq4Jpeg8kTimingPhase80 { IQ4_JPEG8K_ENCODE80=1, IQ4_JPEG8K_WRITE80=2 };
/* Existing synchronous JPEG/card adapters: current measured JPEG producer only. */
void iq4_jpeg8k_timing_add_80(uint32_t phase,uint64_t elapsed_ns);
/* 9227b0 returns a native CImageBuffer through AArch64 x8. Its caller reserves
 * 96 bytes and passes eighteen integer/pointer parameters (80 stack bytes). */
struct Iq4Jpeg8kDecodedView80 { uint64_t opaque[12]; };
struct Iq4Jpeg8kDecodedView80 iq4_jpeg8k_decode_profile_80(
    uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,
    uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,
    uintptr_t,uintptr_t);
void iq4_jpeg8k_process_profile_80(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,
                                 uintptr_t,uintptr_t,uintptr_t,uintptr_t);
void iq4_jpeg8k_cache_profile_80(uintptr_t,uint32_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
/* Normalize ONLY exact installed BLs owned by this module, for existing
 * original-byte runtime pins. Unknown modifications fail closed. */
int iq4_jpeg8k_normalize_pins_80(uintptr_t va, void *bytes, size_t size);
uintptr_t iq4_jpeg8k_borrow_80(uintptr_t ifm);
void iq4_jpeg8k_dispatch_80(uintptr_t property, int32_t index);
void iq4_jpeg8k_load_80(uintptr_t manager, int32_t index,
                      uintptr_t rgb, uint32_t capacity, uintptr_t mono);
const float *iq4_jpeg8k_scale_80(const float *value,
                               const float *minimum, const float *maximum);
void iq4_jpeg8k_submit_80(uintptr_t property, uintptr_t request);
struct Iq4Jpeg8kRequest80 { uint64_t words[16]; };
/* Native 490098 uses AArch64 x8 for this 128-byte return value. */
struct Iq4Jpeg8kRequest80 iq4_jpeg8k_request_80(uintptr_t property);
int iq4_jpeg8k_pixels_80(uintptr_t renderer, uintptr_t metadata,
                       uintptr_t rgba, uintptr_t mono, uintptr_t settings,
                       uintptr_t color, uintptr_t abort_flag);
/* Native CRawProcessor reports allocation failure through this void logger
 * call; its outer pixel-rendering function can still return success. */
void iq4_jpeg8k_workspace_error_80(uint32_t kind, uintptr_t source,
                                  uint32_t line, uintptr_t message);
void iq4_jpeg8k_publish_80(uintptr_t property, uintptr_t request);
void iq4_jpeg8k_consume_80(uintptr_t thread);
/* Exact native six-argument void copy ABI. 4K delegates; owned24MP uses
 * bounded vector RGB packing and row copies after native view validation. */
void iq4_jpeg24_rgb_pack_82(uintptr_t thread,uintptr_t src,uintptr_t dst,uint32_t width,uint32_t height,uint32_t stride);
void iq4_jpeg24_mono_pack_82(uintptr_t thread,uintptr_t src,uintptr_t dst,uint32_t width,uint32_t height,uint32_t stride);
void iq4_jpeg8k_memdest_80(uintptr_t compress, uintptr_t buffer_pointer,
                         uintptr_t capacity_pointer);
uintptr_t iq4_jpeg8k_wait_80(uintptr_t thread, uint32_t milliseconds,
                          uintptr_t observer);
#ifdef __cplusplus
}
#endif
#endif
