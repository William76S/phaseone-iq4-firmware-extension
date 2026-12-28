#ifndef IQ4_DELAY_CAPTURE_CANCEL_105_H
#define IQ4_DELAY_CAPTURE_CANCEL_105_H
#include <stdint.h>
#ifndef __cplusplus
#include <stdbool.h>
#endif
#ifdef __cplusplus
extern "C" {
#endif
/* Native TechCam timer Start call only. Preserves the native timer ABI. */
void iq4_delay_timer_arm_105(void *timer,uint32_t milliseconds);
/* Human RemoteCapture press only. Atomic request; no native object is read
 * or written on the input thread. 1 means consume the paired human edge. */
int iq4_delay_cancel_request_105(uintptr_t remote_capture);
/* UI-safe, read-only view of this exact native pre-commit countdown. The
 * returned milliseconds are the interface's real remaining counter. */
int iq4_delay_countdown_107(uintptr_t remote_capture,uint32_t *remaining_ms);
/* Presence for the native timer draw, independent of a numeric sample. */
int iq4_delay_precommit_157(uintptr_t remote_capture);
/* Original FA Stop/Abort actions: pre-commit first-frame waiting cancels the
 * exact native delay; after commit the original action remains untouched. */
void iq4_delay_fa_control_107(void *property,bool value);
/* Called on the owning XfCameraInterface after dequeuing its exact timer
 * observer. 1 means skip this native timer event after cancellation. */
int iq4_delay_tick_gate_105(void *interface_object);
void iq4_delay_tick_wrapper_105(void);
/* Exact initial RemoteCapture UInt-getter call, before the native branch. */
uint32_t iq4_delay_capture_start_105(void *raw_delay,void *interface_object);
void iq4_delay_start_wrapper_105(void);
/* Initial TechCam delay comparison only: 1000ms now arms the native timer. */
void iq4_delay_threshold_wrapper_121(void);
#ifdef __cplusplus
}
#endif
#endif
