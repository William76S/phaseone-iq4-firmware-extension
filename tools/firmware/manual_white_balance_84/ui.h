#ifndef IQ4_MANUAL_WHITE_BALANCE_UI84_H
#define IQ4_MANUAL_WHITE_BALANCE_UI84_H
#include <stdint.h>
#include <stdbool.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Exact two-argument BL replacements. Each passes through the stock append
 * once, then adds this module's distinct resident subtree to that parent. */
void iq4_manual_wb_append_lv_84(void *parent, void *original);
void iq4_manual_wb_append_iq_84(void *parent, void *original);
/* Exact one-argument BL replacement at the enum-icon constructor's update.
 * Native property subscriptions/resources survive; WB's child paint and native long-hold dispatch are
 * derived. Enum 7 is represented with a K glyph through native clipped fill. */
void iq4_manual_wb_icon_init_84(void *control);
/* Exact six-argument BL replacement at 0x508640. Preserves the original grid
 * cell constructor once, then derives WB presentation index 8's icon and long-hold dispatch. */
void iq4_manual_wb_grid_ctor_84(void *cell, void *property, uint32_t index,
                               void *style, void *icon_map, bool secondary);
void iq4_manual_wb_autosave_ctor_86(void*,void*,uint32_t,const void*,uint32_t,bool);
uint32_t iq4_manual_wb_picker_target_86(void*);
/* Backend queues this on the original UI configurator after transaction
 * completion. Publishes the result through each native SubMenu's event. */
void iq4_manual_wb_refresh_ui_84(void);
#ifdef __cplusplus
}
#endif
#endif
