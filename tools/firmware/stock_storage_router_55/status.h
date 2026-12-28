#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum Iq4JpegFailure55 {IQ4_JPEG_FAILURE_NONE55=0,IQ4_JPEG_FAILURE_HALF_BIND55=1,
 IQ4_JPEG_FAILURE_HALF_MATCH55=2,IQ4_JPEG_FAILURE_HALF_RENDER55=3,
 IQ4_JPEG_FAILURE_HALF_CODEC55=4,IQ4_JPEG_FAILURE_CARD55=5,
 IQ4_JPEG_FAILURE_HOLD55=6,IQ4_JPEG_FAILURE_PENDING55=7,IQ4_JPEG_FAILURE_ARCHIVE55=8,
 IQ4_JPEG_FAILURE_8K_SOURCE55=9,IQ4_JPEG_FAILURE_8K_RESOURCE55=10,
 IQ4_JPEG_FAILURE_8K_RENDER55=11,IQ4_JPEG_FAILURE_PERSPECTIVE91=12,IQ4_JPEG_FAILURE_CROP112=13,
 IQ4_JPEG_FAILURE_LUT157=14,IQ4_JPEG_FAILURE_ENCODE157=15};
/* Last operation's first finite job failure or explicit rejected Archive choice, independent of backend HOLD. A normal
 * successful new job supplies 0/0; no success is inferred from UI selection. */
int iq4_stock_jpeg_last_failure_55(uint32_t *stage,uint32_t *detail);
/* One atomic snapshot, including the failed job's frozen extended choice.
 * Mode is 2=24MP for the extended-image stages, otherwise zero. */
int iq4_stock_jpeg_last_failure_mode_80(uint32_t *stage,uint32_t *detail,uint32_t *mode);
uintptr_t iq4_stock_jpeg_pending_clear_guard_55(uintptr_t catalog,uint32_t index,uint32_t mask);
#ifdef __cplusplus
}
#endif
