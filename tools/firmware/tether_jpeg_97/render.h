#ifndef IQ4_TETHER_JPEG_RENDER97_H
#define IQ4_TETHER_JPEG_RENDER97_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum Iq4TetherRenderResult97 {
    IQ4_TETHER_RENDER_OK97=0, IQ4_TETHER_RENDER_BUSY97=1,
    IQ4_TETHER_RENDER_SOURCE97=2, IQ4_TETHER_RENDER_FAILED97=3,
    IQ4_TETHER_RENDER_ENCODE97=4, IQ4_TETHER_RENDER_MEMORY97=5,
    IQ4_TETHER_RENDER_CONTRACT97=6, IQ4_TETHER_RENDER_TRANSFORM97=7
};
struct Iq4TetherJpeg97 {
    uint8_t *data;
    uint32_t bytes,width,height,capacity;
};
/* Packed, orientation-applied RGB24. A transform may return the input
 * unchanged or a same-sized private replacement. It must not modify input.
 * Its replacement remains owned by ctx, valid until render_97 returns. */
typedef int (*Iq4TetherTransform97)(void *ctx,const uint8_t *rgb,uint32_t width,
                                  uint32_t height,const uint8_t **out);
/* Called outside the capture/catalog/IQP transfer locks on a native worker
 * (48c394 uses the current native thread's observer). The caller owns node
 * and catalog membership for the entire synchronous call. size_mode0=4K,
 * size_mode2=24MP. No card, filesystem source, RAW removal or transport ACK.
 * On OK, out owns a separate bounded JPEG allocation until free_97. The
 * caller must keep it through the transfer's final ACK/cancellation fence.
 * BUSY is retryable, with no caller resources retained. A timed-out render
 * retains its OWN RAW/node/tile references until the native consumer fence;
 * it holds no IFM lock or caller JPEG allocation after returning. */
uint32_t iq4_tether_jpeg_render_97(uintptr_t ifm,uintptr_t node,uint32_t index,
    uint32_t size_mode,uint32_t quality,struct Iq4TetherJpeg97 *out,
    Iq4TetherTransform97 transform,void *ctx);
void iq4_tether_jpeg_free_97(struct Iq4TetherJpeg97 *jpeg);
#ifdef __cplusplus
}
#endif
#endif
