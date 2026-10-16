#ifndef IQ4_POWER_TELEMETRY_116_H
#define IQ4_POWER_TELEMETRY_116_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Zero values are data only when the corresponding status is OK. A nonzero
 * os_error is the original Linux errno. This module never changes any policy. */
enum Iq4TelemetryStatus116 {
    IQ4_TELEM_OK_116 = 0,
    IQ4_TELEM_UNAVAILABLE_116 = 1,
    IQ4_TELEM_IO_ERROR_116 = 2,
    IQ4_TELEM_MALFORMED_116 = 3,
    IQ4_TELEM_TRUNCATED_116 = 4,
    IQ4_TELEM_OVERFLOW_116 = 5,
    IQ4_TELEM_BASELINE_116 = 6,
    IQ4_TELEM_COUNTER_RESET_116 = 7,
    IQ4_TELEM_NO_INTERVAL_116 = 8
};

typedef struct Iq4TelemetryResult116 {
    uint32_t status;
    int32_t os_error;
} Iq4TelemetryResult116;

typedef struct Iq4PowerTelemetry116 {
    Iq4TelemetryResult116 cpu_read,cpu_interval;
    uint32_t online_cpus,cpu_busy_permille,cpu_iowait_permille;
    uint64_t total_tick_delta;
} Iq4PowerTelemetry116;
typedef struct Iq4PowerTelemetryState116 {
    uint64_t cpu_ticks[8];
    uint32_t cpu_valid,online_cpus;
} Iq4PowerTelemetryState116;
/* Caller owns state and cadence. Single /proc/stat bounded read only; no
 * process, thermal, policy, allocation, thread or timer work in this sampler. */
void iq4_power_telemetry_reset_116(Iq4PowerTelemetryState116 *state);
void iq4_power_cpu_sample_116(Iq4PowerTelemetryState116 *state,
                             Iq4PowerTelemetry116 *result);
#ifdef __cplusplus
}
#endif
#endif
