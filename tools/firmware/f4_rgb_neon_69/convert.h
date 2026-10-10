#ifndef IQ4_RGB_TO_I420_69_H
#define IQ4_RGB_TO_I420_69_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Caller already validates non-null/nonoverlapping buffers, positive even
 * width/height <=1920x1080, packed RGB24 input and w*h*3/2 output capacity.
 * Exact 67/68 BT.709 limited-range integer conversion, same 2x2 box chroma.
 * No allocation, imports, retained input or padding reads/writes. */
void iq4_rgb_to_i420_69(const uint8_t *rgb,uint8_t *yuv,uint32_t w,uint32_t h);
#ifdef __cplusplus
}
#endif
#endif
