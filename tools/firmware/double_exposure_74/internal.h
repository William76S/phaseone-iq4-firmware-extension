#ifndef IQ4_DE_INTERNAL74_H
#define IQ4_DE_INTERNAL74_H
#include "core.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Visitor may use the reference only during this synchronous UI call. It
 * holds the core's short reference lock; never retain the RGB pointer. */
int iq4_de_preview_visit_on_ui_74(int (*)(void *,const uint8_t *,uint32_t,
                                        uint32_t,uint32_t,uint32_t),void *);
/* Snapshot from the same ordinary classifier and existing receipt admission,
 * before enqueue. Thumbnail/RAW-only cannot produce the extra 4K JPEG. */
void iq4_de_capture_policy_native_74(uintptr_t,uint32_t,unsigned jpeg_expected);
/* Exact native retirement is independent of composite publication. Refusal
 * keeps both originals; it must never be replaced with name-only unlink. */
int iq4_de_retention_available_74(void);
int iq4_de_retire_pair_on_ui_74(const Iq4DeCapture74 *,const Iq4DeCapture74 *,
                              unsigned keep_first,unsigned keep_second);
#ifdef __cplusplus
}
#endif
#endif
