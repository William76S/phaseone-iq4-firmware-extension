#ifndef IQ4_STANDBY96_TIMER_UI_H
#define IQ4_STANDBY96_TIMER_UI_H
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* One UiIQ4CaptureButtonControl elapsed-text call site, not Delay Capture. */
int iq4_standby_timer_text_96(char *,size_t,const char *,const char *,unsigned);
/* UiBoolButton numeric-value overlay, a different %ds formatter call. */
int iq4_standby_timer_button_value_105(char *,size_t,const char *,int);
#ifdef __cplusplus
}
#endif
#endif
