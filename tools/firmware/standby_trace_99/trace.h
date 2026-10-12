#ifndef IQ4_STANDBY_TRACE_99_H
#define IQ4_STANDBY_TRACE_99_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum {
    IQ4_TRACE99_DONE_FLUSHING=0,
    IQ4_TRACE99_XTRIG_START=1,
    IQ4_TRACE99_XTRIG_END=2,
    IQ4_TRACE99_MULTI_XTRIG=3,
    IQ4_TRACE99_ARM_CALL=4,
    IQ4_TRACE99_KIND_COUNT=5
};
typedef struct {
    uint64_t count, first_ns, last_ns;
    uint32_t value, clock_error, dropped;
} Iq4StandbyTrace99;
/* Process-local CLOCK_MONOTONIC time, not electrical-edge timestamps. */
uint64_t iq4_standby_trace_clock_99(void);
/* UI/main-thread preparation only: validates original code windows before any
 * IRQ is observed. Failure leaves native capture untouched. */
int iq4_standby_trace_prepare_99(void);
int iq4_standby_trace_available_99(void);
/* Called only after the existing arm wrapper's cancellation guard, just
 * before its original external arm call. This never arms the sensor itself.
 * value records whether the caller belongs to the Always On transaction. */
void iq4_standby_trace_arm_99(unsigned owned);
/* 1: coherent snapshot (count zero means not observed); 0: bad args/contention.
 * Counters live for this application run. Compare a caller-owned baseline;
 * resetting IRQ-owned state from the UI is deliberately not supported. */
int iq4_standby_trace_snapshot_99(unsigned kind,Iq4StandbyTrace99 *out);
uintptr_t iq4_standby_trace_pl_99(void *event,uintptr_t handler,unsigned index);
uintptr_t iq4_standby_trace_igloo_99(void *property,unsigned value,
                                  uintptr_t handler,unsigned index);
#ifdef __cplusplus
}
#endif
#endif
