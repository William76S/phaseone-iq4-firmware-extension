#ifndef IQ4_STANDBY96_RUNTIME_H
#define IQ4_STANDBY96_RUNTIME_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
unsigned iq4_standby_mode_96(void);
/* Effective preparation excludes the verified LV pause. The selected-mode
 * getter above still guards ordinary LV photos/tool entry during that pause;
 * the existing video controller separately owns recording start/stop. */
unsigned iq4_standby_active_103(void);
/* Coherent UI sample: 0 Original, 1 Always On, 2 paused in Live View. */
unsigned iq4_standby_status_157(void);
/* Atomic software phase only: this generation owns an ordinary capture body
 * whose matching DoneFlushing has not returned. Includes native preparation;
 * does not assert sensor readiness or observe the electrical shutter edge. */
unsigned iq4_standby_waiting_96(void);
/* Presentation ownership, separate from the DoneFlushing wait receipt. The
 * native UI keeps CaptureExposing (1) after that receipt, until integration
 * finishes or LongExposing (2) is published. Never use this as sensor state or
 * to extend a wait. UI callers must also check the exact native state/variant. */
unsigned iq4_standby_display_body_102(void);
/* Read-only UI policy for the exact live ordinary request. Bit0 permits
 * hiding CaptureExposing elapsed text; bit1 permits hiding pre-sync text
 * shown as LongExposing. After the real DoneFlushing receipt, bit1 clears so
 * actual long-exposure progress remains native. Not a readiness predicate. */
unsigned iq4_standby_display_policy_105(void);
void iq4_standby_set_mode_96(unsigned);
/* A card-maintenance owner pauses automatic preparation without changing the
 * user's selected mode. Zero refuses admission. Readiness is acknowledged only
 * by the native interface owner after the real capture/Done cleanup has drained.
 * End releases only that token; cancellation already in flight still drains. */
uint32_t iq4_standby_maintenance_begin_100(void);
int iq4_standby_maintenance_ready_100(uint32_t);
void iq4_standby_maintenance_end_100(uint32_t);
void *iq4_standby_interface_wait_96(void *, unsigned);
void iq4_standby_request_rejected_96(void *);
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
enum iq4_standby_reject96 {
    IQ4_STANDBY_REJECT_NONE96=0, IQ4_STANDBY_REJECT_INVALID96=1,
    IQ4_STANDBY_REJECT_PINS96=2, IQ4_STANDBY_REJECT_CAMERA_TYPE96=3,
    IQ4_STANDBY_REJECT_ES96=4, IQ4_STANDBY_REJECT_RAW_MODE96=5,
    IQ4_STANDBY_REJECT_PRODUCTION96=6, IQ4_STANDBY_REJECT_TOOLS96=7,
    IQ4_STANDBY_REJECT_LV96=8, IQ4_STANDBY_REJECT_DELAY96=9,
    IQ4_STANDBY_REJECT_DB_BLOCKED96=10, IQ4_STANDBY_REJECT_SEQUENCE96=11,
    IQ4_STANDBY_REJECT_DUAL96=12, IQ4_STANDBY_REJECT_UNREADY96=13,
    IQ4_STANDBY_REJECT_BUSY96=14, IQ4_STANDBY_REJECT_ABORT96=15,
    IQ4_STANDBY_REJECT_REMOTE_PENDING96=16
};
enum iq4_standby_field96 {
    IQ4_STANDBY_FIELD_NONE96=0, IQ4_STANDBY_FIELD_INTERFACE96,
    IQ4_STANDBY_FIELD_CM96, IQ4_STANDBY_FIELD_CAMERA96,
    IQ4_STANDBY_FIELD_ES96, IQ4_STANDBY_FIELD_SETTINGS96,
    IQ4_STANDBY_FIELD_PRODUCTION96, IQ4_STANDBY_FIELD_SENSOR_MODE96,
    IQ4_STANDBY_FIELD_FRAME_AVERAGING_MODE96, IQ4_STANDBY_FIELD_PRODUCTION_ACTIVE96,
    IQ4_STANDBY_FIELD_PRODUCTION_FRAME_AVERAGE96, IQ4_STANDBY_FIELD_PRODUCTION_COMPARE_IMAGE96,
    IQ4_STANDBY_FIELD_TOOL96, IQ4_STANDBY_FIELD_LV_GROUP96,
    IQ4_STANDBY_FIELD_DO_LIVE_VIEW96, IQ4_STANDBY_FIELD_LV_ACTIVE96,
    IQ4_STANDBY_FIELD_CAMERA_LV_REQUEST96, IQ4_STANDBY_FIELD_LV_FULLY_OPEN96,
    IQ4_STANDBY_FIELD_CM_LV96, IQ4_STANDBY_FIELD_CM_PAUSE96,
    IQ4_STANDBY_FIELD_CM_RUNNING96, IQ4_STANDBY_FIELD_CM_LV_PENDING96,
    IQ4_STANDBY_FIELD_DELAY96, IQ4_STANDBY_FIELD_DB_BLOCKED96,
    IQ4_STANDBY_FIELD_SEQUENCE_FIRST96, IQ4_STANDBY_FIELD_SEQUENCE_SECOND96,
    IQ4_STANDBY_FIELD_XT_GROUP96, IQ4_STANDBY_FIELD_XT_SEQUENCE96,
    IQ4_STANDBY_FIELD_FRAME_AVERAGING_GROUP96, IQ4_STANDBY_FIELD_FRAME_AVERAGING_PROGRESS96,
    IQ4_STANDBY_FIELD_FRAME_AVERAGING_ACTIVE96, IQ4_STANDBY_FIELD_INTERFACE_BUSY96,
    IQ4_STANDBY_FIELD_CM_READY96, IQ4_STANDBY_FIELD_CM_START96,
    IQ4_STANDBY_FIELD_DB_DO_CAPTURE96, IQ4_STANDBY_FIELD_REMOTE_CAPTURE96,
    IQ4_STANDBY_FIELD_DB_READY96
};
enum iq4_standby_stop96 {
    IQ4_STANDBY_STOP_NONE96=0, IQ4_STANDBY_STOP_NATIVE_ABORT96,
    IQ4_STANDBY_STOP_ENVIRONMENT96, IQ4_STANDBY_STOP_RECEIPT96,
    IQ4_STANDBY_STOP_GENERATION96, IQ4_STANDBY_STOP_PLAN96,
    IQ4_STANDBY_STOP_PLAN_EXCEPTION96, IQ4_STANDBY_STOP_BODY_EXCEPTION96,
    IQ4_STANDBY_STOP_NO_SYNC96, IQ4_STANDBY_STOP_BODY_CANCELED96,
    IQ4_STANDBY_STOP_WAIT_EVENT96, IQ4_STANDBY_STOP_POWER96,
    IQ4_STANDBY_STOP_THERMAL96
};
/* Counts include owned standby transactions only and persist across Off/On.
 * Times describe software request/arm calls and the real flush observer,
 * never sensor readiness or the electrical sync edge. timing_valid bits:
 * 1=request, 2=arm, 4=flush, 8=request_to_arm, 16=arm_to_flush.
 * Zero clock readings/unordered timestamps leave the corresponding bit clear.
 * reserved is the cumulative number of dropped producer records (contention).
 * Counters can therefore be lower bounds. Any missing lifecycle record clears
 * all published timing until the next successfully recorded request. A missing
 * rejection update publishes INVALID/NONE until the next successful update.
 * Rejection is the first failed check in the latest admission/idle evaluation;
 * mode/phase/epoch/halt are current atomic samples, not a hardware state.
 * Diagnostic mode is 0 Original, 1 active, 2 LV pause; the public mode getter
 * instead reports the user's selected option (1 for both active and paused). */
typedef struct iq4_standby_diagnostics96 {
    uint32_t size,version,mode,phase,reject_reason,reject_field,halt,epoch;
    uint32_t timing_valid,reserved;
    uint64_t request_count,arm_count,flush_count,raw_queued_count,done_count;
    uint64_t request_ns,arm_ns,flush_ns,request_to_arm_ns,arm_to_flush_ns;
    /* First automatic stop since the last explicit enable. Kept independently
     * of the latest admission check so native cleanup cannot erase it.
     * Detail is a source-specific numeric value, never a pointer. */
    uint32_t stop_reason,stop_phase,stop_detail,stop_field;
} iq4_standby_diagnostics96;
/* One nonblocking attempt. Returns 0 for NULL or busy, leaving output untouched. */
int iq4_standby_diagnostics_96(iq4_standby_diagnostics96 *out);
#ifdef __cplusplus
}
#endif
#endif
