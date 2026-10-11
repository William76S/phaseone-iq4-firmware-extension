#ifndef IQ4_MANUAL_WHITE_BALANCE_UI84_H
#define IQ4_MANUAL_WHITE_BALANCE_UI84_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Exact two-argument BL replacements. Each passes through the stock append
 * once, then adds this module's distinct resident subtree to that parent. */
void iq4_manual_wb_append_lv_84(void *parent, void *original);
void iq4_manual_wb_append_iq_84(void *parent, void *original);
/* Exact one-argument BL replacement at the enum-icon constructor's update.
 * Native property subscriptions/resources survive; only WB's child paint is
 * derived. Enum 7 is represented with a K glyph through native clipped fill. */
void iq4_manual_wb_icon_init_84(void *control);
/* Backend queues this on the original UI configurator after transaction
 * completion. Publishes the result through each native SubMenu's event. */
void iq4_manual_wb_refresh_ui_84(void);
#ifdef __cplusplus
}
#endif
#endif
