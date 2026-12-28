#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Opt-in userspace policy. Only the user's boolean preference is persisted;
 * the work-frequency snapshot is always admitted fresh in this boot. No
 * voltage/governor/limit writes. Runtime-only enable/disable do not change
 * the user's choice (especially during shutdown/thermal shutdown). */
/* Existing validated native-thread ready/wait hook calls startup repeatedly;
 * the preference load and admission happen at most once. Missing or invalid
 * config defaults Off without changing its bytes. */
void iq4_dvfs_startup_117(void);
unsigned iq4_dvfs_desired_117(void);
/* Distinguish a confirmed choice from the runtime Off fallback. */
unsigned iq4_dvfs_preference_known_157(void);
/* 1 = saved and applied; 0 = rejected/I/O/admission failure. A failed boot
 * admission never lowers frequency or erases the saved user's preference. */
int iq4_dvfs_set_desired_117(unsigned enabled);
int iq4_dvfs_enable_117(void);
void iq4_dvfs_disable_117(void);
void iq4_dvfs_shutdown_117(void);
unsigned iq4_dvfs_enabled_117(void);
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
