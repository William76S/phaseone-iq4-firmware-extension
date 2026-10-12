#ifndef IQ4_STANDBY96_RUNTIME_H
#define IQ4_STANDBY96_RUNTIME_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
unsigned iq4_standby_mode_96(void);
void iq4_standby_set_mode_96(unsigned);
void *iq4_standby_interface_wait_96(void *, unsigned);
void iq4_standby_capture_plan_96(void *);
unsigned iq4_standby_capture_body_96(void *, unsigned);
void *iq4_standby_snapshot_wait_96(void *,unsigned,void *,void *,unsigned,void *,unsigned);
void iq4_standby_arm_96(void *,unsigned,uint64_t,uint64_t,unsigned);
void iq4_standby_raw_queued_96(uintptr_t,uint32_t);
void iq4_standby_cm_event_96(void *,void *,uintptr_t);
void iq4_standby_resume_lv_96(void *);
unsigned iq4_standby_power_request_96(unsigned);
unsigned iq4_standby_power_gate_96(void);
void iq4_standby_emergency_96(void);
void *iq4_standby_manager_wait_96(void *,unsigned);
void iq4_standby_signal_ack_96(void *,unsigned,uintptr_t);
#ifdef __cplusplus
}
#endif
#endif
