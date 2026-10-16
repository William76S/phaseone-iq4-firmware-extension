#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

enum Iq4PowerBackendStatus117 {
 IQ4_POWER_BACKEND_EMPTY117=0, IQ4_POWER_BACKEND_READY117=1,
 IQ4_POWER_BACKEND_LOW117=2, IQ4_POWER_BACKEND_DISABLED117=3,
 IQ4_POWER_BACKEND_EXTERNAL117=4, IQ4_POWER_BACKEND_RESTORE_FAILED117=5
};
enum Iq4PowerBackendError117 {
 IQ4_POWER_BACKEND_OK117=0, IQ4_POWER_BACKEND_IO117=1,
 IQ4_POWER_BACKEND_PARSE117=2, IQ4_POWER_BACKEND_UNSUPPORTED117=3,
 IQ4_POWER_BACKEND_CHANGED117=4, IQ4_POWER_BACKEND_WRITE117=5,
 IQ4_POWER_BACKEND_VERIFY117=6, IQ4_POWER_BACKEND_RESTORE117=7
};
enum { IQ4_POWER_BACKEND_MAX_FREQUENCIES117=64 };
#define IQ4_POWER_BACKEND_WORK_LEVEL117 UINT32_MAX
typedef struct Iq4PowerPolicySnapshot117 {
 uint32_t path; /* 1: policy0, 2: cpu0/cpufreq; never switched after capture. */
 uint32_t frequency_count, frequencies_khz[IQ4_POWER_BACKEND_MAX_FREQUENCIES117];
 uint32_t policy_min_khz,policy_max_khz,cpuinfo_min_khz,cpuinfo_max_khz;
 /* This stock 4.19 userspace show_speed returns policy->cur, NOT its hidden
  * saved userspace request. visible_khz is scaling_setspeed's read value. */
 uint32_t visible_khz,policy_khz,hardware_khz,transition_latency_ns;
 uint64_t related_cpus;
 char governor[32],driver[48];
} Iq4PowerPolicySnapshot117;
typedef struct Iq4PowerBackend117 {
 uint32_t status,error; int32_t os_error;
 uint32_t snapshot_valid,disabled,restore_needed,restore_attempted;
 uint32_t low_request_khz,expected_request_khz,last_policy_khz,last_hardware_khz;
 uint32_t low_policy_khz,low_hardware_khz,writes;
 uint32_t restore_opp_khz,last_visible_khz,observed_valid;
 /* Descending lower requests; index 0 is the previous conservative candidate.
  * Actual per-level reports are retained only after successful verification. */
 uint32_t level_count,level_request_khz[IQ4_POWER_BACKEND_MAX_FREQUENCIES117];
 uint32_t level_policy_khz[IQ4_POWER_BACKEND_MAX_FREQUENCIES117];
 uint32_t level_hardware_khz[IQ4_POWER_BACKEND_MAX_FREQUENCIES117];
 uint32_t active_level,previous_level,transition_pending;
 /* Complete readable data survives unsupported admission; it never authorizes
  * writing and does not establish the original restoration snapshot. */
 Iq4PowerPolicySnapshot117 observed;
 Iq4PowerPolicySnapshot117 original;
} Iq4PowerBackend117;

/* Caller serializes ALL calls, including state reads. init is only for a new
 * object or after restore_needed==0. Never reset an outstanding RAM snapshot.
 * The backend owns no worker/timer and performs no capture/idle decisions. */
void iq4_power_backend_init_117(Iq4PowerBackend117 *);
/* Two matching complete reads, conservative low candidate, then only the
 * original visible value is written once and verified. No low write at admission.
 * The hidden original userspace request cannot be read or exactly restored. */
int iq4_power_backend_prepare_117(Iq4PowerBackend117 *);
/* Read-only ownership/policy/actual-frequency verification. Faults latch. */
int iq4_power_backend_check_117(Iq4PowerBackend117 *);
/* Selects index 0; compatibility entry for the conservative lower tier. */
int iq4_power_backend_set_low_117(Iq4PowerBackend117 *);
/* READY or LOW only. Index must be < level_count. Caller serializes this with
 * every other backend call. On any failed transition, at most one guarded
 * restoration is to the original work frequency, never the previous low tier. */
int iq4_power_backend_set_level_117(Iq4PowerBackend117 *,uint32_t level);
/* Writes the original visible value, restoring verified hardware performance;
 * this does not recover the unreadable original userspace request. A
 * detected external change yields without overwriting it. Restoration failures
 * remain explicit and are not retried by subsequent calls. Return 1 means the
 * original hardware report and a known policy report are verified; otherwise 0. */
int iq4_power_backend_restore_117(Iq4PowerBackend117 *);

#ifdef __cplusplus
}
#endif
