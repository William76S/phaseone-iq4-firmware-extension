#ifndef IQ4_F4_SHUTTER_CONTROL_62_H
#define IQ4_F4_SHUTTER_CONTROL_62_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Root controller owns mode/admission atomics and asynchronous dispatch.
 * 0 permits the original still edge; 1 consumes an admitted recording edge,
 * including a finite recorder-start failure. Physical calls must not read UI. */
int iq4_f4_shutter_request_62(uint32_t source);
/* UI-thread only. Validates the actual current LV and factory capture gates.
 * Root publishes this result into its own atomic admission snapshot. */
int iq4_f4_shutter_admissible_on_ui_62(void);
void iq4_f4_shutter_ui_cleanup_62(void *lv);
int iq4_f4_touch_edge_62(uintptr_t property,uint32_t edge,uintptr_t button,uintptr_t setter);
int iq4_f4_xt_forward_62(uintptr_t property,uint32_t edge,uintptr_t native_self);
#ifdef __cplusplus
}
#endif
#endif
