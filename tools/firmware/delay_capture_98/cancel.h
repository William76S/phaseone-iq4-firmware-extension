#ifndef IQ4_DELAY_CAPTURE_CANCEL_105_H
#define IQ4_DELAY_CAPTURE_CANCEL_105_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Native TechCam timer Start call only. Preserves the native timer ABI. */
void iq4_delay_timer_arm_105(void *timer,uint32_t milliseconds);
/* Human RemoteCapture press only. Atomic request; no native object is read
 * or written on the input thread. 1 means consume the paired human edge. */
int iq4_delay_cancel_request_105(uintptr_t remote_capture);
/* Called on the owning XfCameraInterface after dequeuing its exact timer
 * observer. 1 means skip this native timer event after cancellation. */
int iq4_delay_tick_gate_105(void *interface_object);
void iq4_delay_tick_wrapper_105(void);
/* Exact initial RemoteCapture UInt-getter call, before the native branch. */
uint32_t iq4_delay_capture_start_105(void *raw_delay,void *interface_object);
void iq4_delay_start_wrapper_105(void);
#ifdef __cplusplus
}
#endif
#endif
