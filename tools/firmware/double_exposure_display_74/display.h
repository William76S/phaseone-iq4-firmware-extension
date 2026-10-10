#ifndef IQ4_DOUBLE_EXPOSURE_DISPLAY_74_H
#define IQ4_DOUBLE_EXPOSURE_DISPLAY_74_H
#include "../../../src/display/ratio_mask_display.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    F1Rect16 written;
    uint32_t skip_x,skip_y,samples_w,samples_h;
} Iq4DeDisplayMap74;
/* Reuses the actual linked F1 validation with a fixed valid mode, even when
 * Ratio Mask is Off. Only static rotation0 LCD facts are accepted. */
int iq4_de_display_map_74(const F1Facts16 *,Iq4DeDisplayMap74 *);
/* Borrowed full-frame canonical RGB24 reference; same sensor aspect and
 * orientation, packed stride=3*w, each edge <=3840. Preserves LCD alpha byte0,
 * both RGB sources, LCD padding and every pixel outside stock-written extent.
 * Blends RGB code values for an opacity reference overlay (display only). */
int iq4_de_display_apply_74(const F1Facts16 *,const uint8_t *rgb,
                          uint32_t w,uint32_t h,uint32_t stride,uint32_t opacity);
void iq4_de_after_stock_draw_74(const F1Call16 *);
/* Core lock protects this borrowed reference only for the synchronous visit;
 * the display implementation retains neither pointer nor context. */
int iq4_de_preview_visit_on_ui_74(int (*)(void *,const uint8_t *,uint32_t,
                                        uint32_t,uint32_t,uint32_t),void *);
#ifdef __cplusplus
}
#endif
#endif
