#ifndef IQ4_F4_CONTROL62_H
#define IQ4_F4_CONTROL62_H
#include <stdint.h>
int iq4_f4_lv_guard_on_ui_62(void*);
int iq4_f4_shutter_admissible_on_ui_62(void);
int iq4_f4_shutter_request_62(uint32_t);
void iq4_f4_control_tick_on_ui_62(void);
void iq4_f4_lv_leaving_on_ui_62(void);
int iq4_f4_session_released_on_ui_62(void*);
/* A reattached Live View source may be active after a completed error.
 * This checks recording ownership only; setters still stop/fence the source. */
int iq4_f4_session_error_idle_157(void*);
#endif
