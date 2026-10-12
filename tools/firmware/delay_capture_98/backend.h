#ifndef IQ4_DELAY_BACKEND_98_H
#define IQ4_DELAY_BACKEND_98_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Bind the original named UInt DTO, not the enum UI adapter. No value change.
 * Call again when opening either leaf, before reading its draft. */
int iq4_delay_bind_98(void *raw);
/* UI owner only. Values are seconds: 0=Off, 1..30 in one-second increments.
 * Return 1 on success, 0 for unavailable/invalid/native failure. get never
 * rounds an unknown native value. apply is synchronous RAM setter+readback;
 * original observer/save notifications remain native and are not a disk ACK.
 * Cancel/exit must not call apply. On a failed apply, refresh from get because
 * the native setter may have changed RAM before a notification threw. */
int iq4_delay_get_98(uint32_t *seconds);
int iq4_delay_apply_98(uint32_t seconds);
#ifdef __cplusplus
}
#endif
#endif
