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

typedef struct Iq4TelemetryNumber116 {
    Iq4TelemetryResult116 result;
    uint64_t value;
} Iq4TelemetryNumber116;

typedef struct Iq4TelemetryText116 {
    Iq4TelemetryResult116 result;
    char value[48];
} Iq4TelemetryText116;

typedef struct Iq4TelemetryTemperature116 {
    Iq4TelemetryText116 type;
    Iq4TelemetryResult116 result;
    int32_t millidegrees_c;
} Iq4TelemetryTemperature116;

typedef struct Iq4PowerTelemetry116 {
    Iq4TelemetryResult116 cpu_read;
    Iq4TelemetryResult116 process_read;
    Iq4TelemetryResult116 cpu_interval;
    Iq4TelemetryResult116 process_interval;
    uint32_t online_cpus;
    uint32_t cpu_busy_permille;       /* 1000 = entire machine fully busy. */
    uint32_t cpu_iowait_permille;     /* Kept separate from active execution. */
    uint32_t process_machine_permille;
    uint32_t process_core_permille;  /* 1000 = one CPU, 4000 = four CPUs. */
    uint64_t total_tick_delta;
    uint64_t process_tick_delta;
    /* 0 = neither path readable; 1 = policy0; 2 = cpu0/cpufreq fallback.
     * scaling_cur_freq is a kernel policy report, not proof of physical rate. */
    uint32_t cpufreq_path;
    uint32_t reserved;
    Iq4TelemetryNumber116 scaling_khz;
    Iq4TelemetryNumber116 cpuinfo_khz;
    Iq4TelemetryText116 governor;
    Iq4TelemetryText116 driver;
    /* Fixed thermal_zone0..3 only. Type is displayed alongside the value;
     * a card/board sensor must never be silently labelled as CPU temperature. */
    Iq4TelemetryTemperature116 thermal[4];
} Iq4PowerTelemetry116;

typedef struct Iq4PowerTelemetryState116 {
    uint64_t cpu_ticks[8];
    uint64_t process_ticks;
    uint64_t process_cpu_total;
    uint32_t cpu_valid;
    uint32_t process_valid;
    uint32_t online_cpus;
    uint32_t reserved;
} Iq4PowerTelemetryState116;

/* Caller owns state, serializes calls, and chooses sampling cadence. No thread,
 * timer, device operation, allocation or write is performed by these APIs. */
void iq4_power_telemetry_reset_116(Iq4PowerTelemetryState116 *state);
void iq4_power_telemetry_sample_116(Iq4PowerTelemetryState116 *state,
                                    Iq4PowerTelemetry116 *result);

#ifdef __cplusplus
}
#endif
#endif
