#ifndef IQ4_DOUBLE_EXPOSURE_MIX_74_H
#define IQ4_DOUBLE_EXPOSURE_MIX_74_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define IQ4_DOUBLE_MIX_MAX_EDGE_74 5660u
#define IQ4_DOUBLE_MIX_MAX_PIXELS_74 (5660u * 4245u)
#define IQ4_DOUBLE_MIX_MAX_BYTES_74 ((size_t)IQ4_DOUBLE_MIX_MAX_PIXELS_74 * 3u)
#define IQ4_DOUBLE_MIX_DEFAULT_OPACITY_74 50u

struct Iq4DoubleRgb24Input74 {
    const uint8_t *pixels;
    size_t capacity;
    size_t stride;
    uint32_t width;
    uint32_t height;
};

struct Iq4DoubleRgb24Output74 {
    uint8_t *pixels;
    size_t capacity;
    size_t stride;
    uint32_t width;
    uint32_t height;
};

/* All three images are interleaved R,G,B bytes in sRGB and must have equal
 * nonzero dimensions, each edge <=5660 and area <=5660*4245. No crop, resize, rotation, allocation,
 * retained pointer, target pixel-packing assumption, or external import.
 *
 * first_opacity_percent is the cached FIRST shot's weight (0..100):
 * 0 copies the second shot exactly; 100 copies the first exactly. Otherwise:
 * L = round(((100-opacity)*decode(second) + opacity*decode(first))/100),
 * where decode is rounded 16-bit linear-light sRGB. L is encoded to the
 * nearest 8-bit sRGB code using transfer-function half-code thresholds.
 *
 * Capacity must include (height-1)*stride + 3*width bytes; stride >=3*width.
 * Padding is not read/written. Address/span overflow is rejected. The used
 * image envelopes, including between-row padding, must be disjoint, except
 * exact data/stride aliases are allowed between either source and output, or
 * between the two sources (equal dimensions are already required). Partial
 * overlap and overlap with descriptors are rejected. In-place output destroys
 * that source's pixels; the caller must finish independent-shot preservation
 * first. Trailing unused capacity is not part of the overlap envelope.
 * Metadata must describe actual live buffers;
 * their lifetime and memory access rights remain the caller's responsibility.
 *
 * Returns 1 on success, 0 on invalid input. Rejection writes no pixel bytes.
 * Caller must establish the same source framing/orientation and genuine 4K/24MP
 * source provenance before using this as a JPEG compositor: this function
 * accepts dimensions, and cannot tell a thumbnail from a full-detail image.
 */
int iq4_double_mix_rgb24_74(const struct Iq4DoubleRgb24Input74 *first,
                          const struct Iq4DoubleRgb24Input74 *second,
                          const struct Iq4DoubleRgb24Output74 *output,
                          uint32_t first_opacity_percent);

#ifdef __cplusplus
}
#endif
#endif
