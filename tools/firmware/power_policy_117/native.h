#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Read-only global native resource guard. Only 1 authorizes the native part of
 * an idle decision: all three exact resources are bound, stable and off.
 * Extension workers, admission/boost serialization and dwell belong to the
 * controller. Call this while holding its frequency-I/O gate. */
int iq4_dvfs_native_idle_117(void);
unsigned iq4_dvfs_native_bound_117(void); /* bit0 Working, bit1 PL, bit2 GTH */
/* Original BLR callsites already supply callback in x3/x4. No argument shuffle,
 * function-entry patch or additional native stack frame is necessary. */
uint64_t iq4_dvfs_native_request_117(uintptr_t api, uint64_t first,
                                  uint64_t client, uintptr_t callback);
uint64_t iq4_dvfs_native_request_wait_117(uintptr_t api, uint64_t first,
                                       uint64_t client, uint64_t timeout,
                                       uintptr_t callback);
/* Original-byte compatibility for callers whose pins cover the two new BLs.
 * Accepts only unchanged bytes or the exact linked target at a reviewed site;
 * arbitrary branch targets, wrong old bytes and unrelated edits are rejected. */
int iq4_dvfs_native_pin_117(uintptr_t va,const void *got,const void *original,size_t);
#ifdef IQ4_DVFS_NATIVE_HOST117
void iq4_dvfs_native_reset_host_117(void);
#endif
#ifdef __cplusplus
}
#endif
