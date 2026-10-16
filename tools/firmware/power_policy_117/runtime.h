#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Opt-in RAM-only userspace policy. No voltage/governor/limit writes. */
int iq4_dvfs_enable_117(void);
void iq4_dvfs_disable_117(void);
void iq4_dvfs_shutdown_117(void);
unsigned iq4_dvfs_enabled_117(void);
char *iq4_dvfs_value_117(unsigned field,char *,int32_t);
/* Value field 9 is the current low-tier step / available low tiers; step zero
 * denotes original performance. Requests and hardware reports remain separate.
 * Field 5 counts successful requested downward / upward transitions, including
 * verified restoration; admission's same-visible-value write is not a step. */
/* Balanced lifetime spanning native request or image work. Atomic counters
 * stay active while disabled so enabling cannot miss an existing owner. */
void iq4_dvfs_enter_117(void);
void iq4_dvfs_leave_117(void);
void iq4_dvfs_boost_117(void);
#ifdef __cplusplus
}
struct Iq4DvfsWork117 {
    Iq4DvfsWork117(){iq4_dvfs_enter_117();}
    ~Iq4DvfsWork117(){iq4_dvfs_leave_117();}
    Iq4DvfsWork117(const Iq4DvfsWork117&)=delete;
    Iq4DvfsWork117& operator=(const Iq4DvfsWork117&)=delete;
};
#endif
