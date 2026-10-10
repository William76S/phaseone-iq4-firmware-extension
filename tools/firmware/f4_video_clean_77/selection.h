#ifndef IQ4_F4_SELECTION77_H
#define IQ4_F4_SELECTION77_H
#ifdef __cplusplus
extern "C" {
#endif
/* UI-only:0=640x480,1=request1024x768; completed source may be1024x764.
 * Change only while idle with no source transition, card or activity owner. */
unsigned iq4_f4_size_choice_on_ui_77(void);
int iq4_f4_size_set_on_ui_77(unsigned high);
#ifdef __cplusplus
}
#endif
#endif
