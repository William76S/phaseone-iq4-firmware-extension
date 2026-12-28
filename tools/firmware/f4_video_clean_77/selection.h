#ifndef IQ4_F4_SELECTION77_H
#define IQ4_F4_SELECTION77_H
#ifdef __cplusplus
extern "C" {
#endif
/* UI-only:0=640x480,1=request1024x768; completed source may be1024x764.
 * Change only while idle with no source transition, card or activity owner. */
unsigned iq4_f4_size_choice_on_ui_77(void);
int iq4_f4_size_set_on_ui_77(unsigned high);
/* The high request has two genuine source geometries. A delayed low frame
 * must not silently start a low-resolution movie, or vice versa. */
static inline int iq4_f4_size_matches_157(unsigned high,unsigned w,unsigned h){
 return high==1?(w==1024&&(h==764||h==768)):(high==0&&w==640&&h==480);
}
#ifdef __cplusplus
}
#endif
#endif
