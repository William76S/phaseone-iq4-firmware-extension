#ifndef IQ4_H264_ENCODER_67_H
#define IQ4_H264_ENCODER_67_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
enum {IQ4_H264_OK_67=0,IQ4_H264_ARGUMENT_67=1,IQ4_H264_STATE_67=2,
      IQ4_H264_CODEC_67=3,IQ4_H264_CAPACITY_67=4,IQ4_H264_CLEANUP_UNKNOWN_67=5};
typedef struct {uint32_t bytes,idr;} Iq4H264Packet67;
/* One synchronous encoder owner, fixed 24Mbps, baseline, two threads/slices.
 * Returns avcC, not AnnexB. No B frames, resize or deliberate frame skip.
 * No caller RGB pointer is retained after encode returns, including errors. */
int iq4_h264_open_67(void *owner,uint32_t width,uint32_t height,
                    uint8_t *avcc,uint32_t capacity,uint32_t *bytes);
int iq4_h264_encode_67(void *owner,const uint8_t *rgb,uint64_t bytes,
                      uint32_t stride,uint64_t observed_ns,
                      uint8_t *packet,uint32_t capacity,Iq4H264Packet67 *result);
/* Idempotent when no encoder exists. Unknown destruction remains poisoned;
 * it never reports known cleanup or permits another encoder. */
int iq4_h264_close_67(void *owner);
int iq4_h264_live_67(void);
#ifdef __cplusplus
}
#endif
#endif
