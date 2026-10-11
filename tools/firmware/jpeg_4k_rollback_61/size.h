#ifndef IQ4_JPEG_4K_SIZE_61_H
#define IQ4_JPEG_4K_SIZE_61_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Choice 0 is stock 4K; choice 1 is 8K (long edge 7680); choice 2 is the
 * native low-scale 24MP trial (long edge 5660), original aspect, no upscaling.
 * The original JPEG Size property always remains enum 1.
 * Legacy exported names preserve the frozen Storage Setup wrapper ABI.
 * 8K uses its own checked settings record. Retired Half settings are never
 * loaded or written. A rejected save must not change the selected choice. */
int iq4_stock_jpeg_extended_size_get_02(uint32_t *choice);
int iq4_stock_jpeg_extended_size_set_02(uint32_t choice);
#ifdef __cplusplus
}
#endif
#endif
