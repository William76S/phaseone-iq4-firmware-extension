#ifndef IQ4_PERSPECTIVE90_H
#define IQ4_PERSPECTIVE90_H
/* Pitch guide + automatic ordinary JPEG correction. Settings are RAM-only
 * and default to disabled/unset on boot. RAW/Black Ref are never transformed. */
#include <stdint.h>
enum { PC90_OFF, PC90_WAIT, PC90_LENS, PC90_POSE, PC90_ZOOM,
       PC90_SENSOR, PC90_ANGLE, PC90_READY };
typedef struct {unsigned status;int roll_tenths,pitch_tenths;unsigned retained_percent;} Pc90View;
#ifdef __cplusplus
extern "C" {
#endif
unsigned iq4_pc_enabled_90(void);
unsigned iq4_pc_focal_90(void);
void iq4_pc_enable_90(unsigned);
void iq4_pc_set_focal_90(unsigned);
Pc90View iq4_pc_view_90(void);
void *iq4_pc_menu_root_90(void);
#ifdef __cplusplus
}
#endif
#endif
