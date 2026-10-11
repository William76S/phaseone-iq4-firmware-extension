#ifndef IQ4_JPEG_4K_SIZE_61_H
#define IQ4_JPEG_4K_SIZE_61_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Choice0 is stock4K; choice2 is native low-scale24MP (long edge5660),
 * original aspect, no upscaling. Retired8K choice1 must not be admitted.
 * The original JPEG Size property always remains enum 1.
 * Legacy exported names preserve the frozen Storage Setup wrapper ABI.
 * Size uses its own checked settings record. Retired Half settings are never
 * loaded or written. A rejected save must not change the selected choice. */
int iq4_stock_jpeg_extended_size_get_02(uint32_t *choice);
int iq4_stock_jpeg_extended_size_set_02(uint32_t choice);
#ifdef __cplusplus
}
#endif
#endif
