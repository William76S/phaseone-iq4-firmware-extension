#ifndef IQ4_STANDBY96_TIMER_UI_H
#define IQ4_STANDBY96_TIMER_UI_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Exact UiBoolButton draw layer: preserve base circle, skip foreground icon
 * and both numeric/elapsed overlays for the effective Always On mode. */
int iq4_standby_button_overlay_106(void *);
void iq4_standby_button_draw_wrapper_106(void);
#ifdef __cplusplus
}
#endif
#endif
