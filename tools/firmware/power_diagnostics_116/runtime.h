#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Diagnostic only: no frequency, power, native setting or media writes. */
int iq4_power_start_116(void);
void iq4_power_stop_116(void);
void iq4_power_quiesce_116(void);
unsigned iq4_power_state_116(void);
char *iq4_power_value_116(unsigned field,char *,int32_t);
/* Scalar markers only. Scope includes native preparation, capture and its
 * synchronous cleanup, not every asynchronous RAW/Black Ref consumer. */
void iq4_power_capture_enter_116(void);
void iq4_power_capture_leave_116(void);
/* Validated native LV display callback. Counts draws, never sensor frames. */
void iq4_power_lv_draw_116(void);
#ifdef __cplusplus
}
struct Iq4PowerCaptureScope116 {
    Iq4PowerCaptureScope116(){iq4_power_capture_enter_116();}
    ~Iq4PowerCaptureScope116(){iq4_power_capture_leave_116();}
};
#endif
