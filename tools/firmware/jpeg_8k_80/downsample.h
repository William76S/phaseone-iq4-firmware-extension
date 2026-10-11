#ifndef IQ4_JPEG8K80_DOWNSAMPLE_H
#define IQ4_JPEG8K80_DOWNSAMPLE_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* A separate 4K input for the existing two-shot composite. Ordinary 8K
 * output and RAW data are never modified. Odd last rows/columns remain in
 * the image; the edge sample is repeated only within that final 2x2 cell. */
int iq4_jpeg8k80_half_shape_80(uint32_t width, uint32_t height,
                             uint32_t *out_width, uint32_t *out_height,
                             size_t *out_bytes);
int iq4_jpeg8k80_half_rgb_80(const uint8_t *src, size_t src_bytes,
                           uint32_t width, uint32_t height,
                           uint8_t *dst, size_t dst_bytes);
#ifdef __cplusplus
}
#endif
#endif
