#include "runtime.h"
#include "../native_runtime_01/self_read.h"
#include "../power_policy_117/runtime.h"
#include <stddef.h>
#include <string.h>
extern "C" uint64_t iq4_standby_trace_clock_99(void);
extern "C" void iq4_standby_trace_arm_99(unsigned owned);
#ifndef IQ4_STANDBY_HOST96
#include "../melody_99/runtime.h"
#include "../melody_99/ui.h"
#endif

/* Native event owners retain every DTO/snapshot. No camera pointer is retained
 * by the UI, and the capture thread never follows a borrowed UI/interface. */
namespace {
static unsigned mode,epoch=1,halt,dispatch_state,touched; // 0 Original, 1 active, 2 LV pause
// The first Always On selection and accepted power-off compete on this
// single word. Untouched Original keeps its native dispatch/ack behavior.
static constexpr unsigned Selected157=1u,SelectionClosed157=2u;
static unsigned transaction; // 0 idle, 1 requested, 2 native plan, 3 completed, 4 rejected
static uintptr_t requested_cm,requested_interface,requested_db;
static unsigned requested_epoch,queued_epoch,done_epoch;
static uintptr_t body_cm; // accessed on CM thread; identity read atomically
static unsigned body_epoch,body_waited,body_canceled;
static unsigned waiting_epoch; // Published phase only; never sensor readiness.
static unsigned lv_generation,lv_cancel_epoch;
static uint32_t maintenance_serial,maintenance_token,maintenance_ack;
/* Only a specifically canceled, pre-sync owned generation may retire without
 * a RAW receipt. It still requires the original Done notification and actual
 * native idle cleanup. Retain this identity after End if cancellation is late. */
static unsigned maintenance_generation,maintenance_cancel_epoch;
[[maybe_unused]] static unsigned checked;
static unsigned power_request, power_deferred, signal_deferred;
static uint64_t stop_record,scope_failure;
template<class T> static T get(const T *p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
template<class T> static void put(T *p,T v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
/* Every producer and reader makes one attempt only. Diagnostics must never
 * wait for another native/UI owner. No native getter, clock or callback runs
 * while copying POD; missing lifecycle records invalidate the timing group. */
static unsigned diagnostic_lock;
static unsigned diagnostic_dropped,diagnostic_lifecycle_loss,diagnostic_rejection_loss;
static unsigned diagnostic_timing_generation,diagnostic_rejection_generation;
static iq4_standby_diagnostics96 diagnostic;
struct DiagnosticGuard {
    bool acquired;
    DiagnosticGuard():acquired(!__atomic_exchange_n(&diagnostic_lock,1u,__ATOMIC_ACQUIRE)){}
    explicit operator bool()const{return acquired;}
    ~DiagnosticGuard(){if(acquired)put(&diagnostic_lock,0u);}
};
static void diagnostic_lost(bool lifecycle){
    __atomic_add_fetch(lifecycle?&diagnostic_lifecycle_loss:&diagnostic_rejection_loss,1u,__ATOMIC_RELEASE);
    __atomic_add_fetch(&diagnostic_dropped,1u,__ATOMIC_RELAXED);
}
static bool reject(unsigned reason,unsigned field,bool observe=true){
    if(observe){
        DiagnosticGuard lock;
        if(!lock){diagnostic_lost(false);return false;}
        diagnostic.reject_reason=reason;diagnostic.reject_field=field;
        diagnostic_rejection_generation=get(&diagnostic_rejection_loss);
    }
    return false;
}
static bool require(bool accepted,unsigned reason,unsigned field,bool observe=true){
    return accepted||reject(reason,field,observe);
}
static void diagnostic_request(){
    const uint64_t now=iq4_standby_trace_clock_99();DiagnosticGuard lock;
    if(!lock){diagnostic_lost(true);return;}
    diagnostic_timing_generation=get(&diagnostic_lifecycle_loss);
    ++diagnostic.request_count;diagnostic.request_ns=now;
    diagnostic.arm_ns=diagnostic.flush_ns=diagnostic.request_to_arm_ns=diagnostic.arm_to_flush_ns=0;
    diagnostic.timing_valid=now?1u:0u;
}
static void diagnostic_arm(){
    const uint64_t now=iq4_standby_trace_clock_99();DiagnosticGuard lock;
    if(!lock){diagnostic_lost(true);return;}
    ++diagnostic.arm_count;diagnostic.arm_ns=now;
    diagnostic.flush_ns=diagnostic.request_to_arm_ns=diagnostic.arm_to_flush_ns=0;
    diagnostic.timing_valid=(diagnostic.timing_valid&1u)|(now?2u:0u);
    if(now&&(diagnostic.timing_valid&1u)&&now>=diagnostic.request_ns){
        diagnostic.request_to_arm_ns=now-diagnostic.request_ns;diagnostic.timing_valid|=8u;
    }
}
static void diagnostic_flush(){
    const uint64_t now=iq4_standby_trace_clock_99();DiagnosticGuard lock;
    if(!lock){diagnostic_lost(true);return;}
    ++diagnostic.flush_count;diagnostic.flush_ns=now;diagnostic.arm_to_flush_ns=0;
    diagnostic.timing_valid=(diagnostic.timing_valid&~20u)|(now?4u:0u);
    if(now&&(diagnostic.timing_valid&2u)&&now>=diagnostic.arm_ns){
        diagnostic.arm_to_flush_ns=now-diagnostic.arm_ns;diagnostic.timing_valid|=16u;
    }
}
static void diagnostic_count(uint64_t *counter){
    DiagnosticGuard lock;
    if(!lock){diagnostic_lost(true);return;}
    ++*counter;
}
#ifdef IQ4_STANDBY_HOST96
extern "C" uintptr_t standby96_host_call(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t);
extern "C" int standby96_host_pins(void);
static uintptr_t call(uintptr_t f,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0){return standby96_host_call(f,a,b,c,d,e);}
static bool pins(){return standby96_host_pins()!=0;}
#else
#include "pins.h"
#include "delay_pin_compat_105.h"
#include "../delay_capture_98/cancel.h"
#include "../capture_mode_coupling_79/policy.h"
static uintptr_t call(uintptr_t f,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0,uintptr_t d=0,uintptr_t e=0){
    return ((uintptr_t(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t))f)(a,b,c,d,e);
}
static bool pins(){
    if(get(&checked))return true;
    unsigned char b[64];
    for(const auto &p:standby_pins96)for(size_t i=0;i<p.size;i+=sizeof b){
        size_t n=p.size-i;if(n>sizeof b)n=sizeof b;
        if(iq4_native_self_read_01(nullptr,p.va+i,b,n)!=1||
           !iq4_standby_delay_pin_105(p.va+i,b,p.bytes+i,n,
               (uintptr_t)&iq4_delay_start_wrapper_105,(uintptr_t)&iq4_delay_timer_arm_105,
               (uintptr_t)&iq4_delay_threshold_wrapper_121,
               (uintptr_t)&iq4_capture_remote_value_123))return false;
    }
    put(&checked,1u);return true;
}
#endif
static bool read(uintptr_t p,void *out,size_t n){
    unsigned char b[16];return p>=4096&&n&&n<=sizeof b&&p<=UINTPTR_MAX-n&&
        iq4_native_self_read_01(nullptr,p,out,n)==1&&
        iq4_native_self_read_01(nullptr,p,b,n)==1&&!memcmp(out,b,n);
}
static uintptr_t word(uintptr_t p){uintptr_t v=0;return read(p,&v,8)?v:0;}
static uint32_t number(uintptr_t p){uint32_t v=0;return read(p,&v,4)?v:UINT32_MAX;}
static unsigned byte(uintptr_t p){unsigned char v=0;return read(p,&v,1)?v:255u;}
static bool object(uintptr_t p,uintptr_t vt){return word(p)==vt;}
static int boolean(uintptr_t p){
    if(!object(p,0x9f18e0))return -1;
    const uintptr_t v=call(0x41497c,p);return v<=1?(int)v:-1;
}
static void setbool(uintptr_t p,bool v){call(0x4149b0,p,v);}
static bool require_bool(uintptr_t p,int wanted,unsigned reason,unsigned field,bool observe){
    const int value=boolean(p);
    return require(value==wanted,value<0?IQ4_STANDBY_REJECT_INVALID96:reason,field,observe);
}
static bool require_number(uintptr_t p,uint32_t maximum,unsigned reason,unsigned field,bool observe){
    uint32_t value=~0u;const bool valid=read(p,&value,sizeof value);
    return require(valid&&value<=maximum,valid?reason:IQ4_STANDBY_REJECT_INVALID96,field,observe);
}
static bool require_zero_byte(uintptr_t p,unsigned reason,unsigned field,bool observe=true){
    unsigned char value=255;const bool valid=read(p,&value,sizeof value);
    return require(valid&&value==0,valid?reason:IQ4_STANDBY_REJECT_INVALID96,field,observe);
}
static bool capture_request_off(uintptr_t dto,unsigned field){
    // ExtendedCaptureSettings and XtCaptureSettings share this native DTO.
    // Its initialized current payload starts at +0xc0. I+0x6ac is only a
    // notification cache, left untouched by the interface constructor.
    return require(object(dto,0xbc3b60),IQ4_STANDBY_REJECT_INVALID96,field)&&
        require_zero_byte(dto+0xc0,IQ4_STANDBY_REJECT_SEQUENCE96,field);
}
static bool ordinary_sensor(uintptr_t settings,bool observe){
    // Native CaptureFormatEventHandler maps ordinary saved RAW formats to
    // Normal (0), Low Noise / IIQ16 Extended (1), or Binning / Sensor+ (2).
    // This is a typed sensor-operation DTO, not a RAW bit-depth selector.
    uint32_t value=~0u;
    const bool valid=object(settings+0xe48,0xbb33f8)&&read(settings+0xf08,&value,sizeof value);
    const unsigned reason=!valid?IQ4_STANDBY_REJECT_INVALID96:
        value==3?IQ4_STANDBY_REJECT_DUAL96:IQ4_STANDBY_REJECT_RAW_MODE96;
    return require(valid&&value<=2,reason,IQ4_STANDBY_FIELD_SENSOR_MODE96,observe);
}
static bool live(unsigned generation){return get(&mode)==1&&!get(&halt)&&
    !get(&maintenance_token)&&get(&epoch)==generation;}
static void cancel(unsigned reason,unsigned field=0,unsigned detail=0,bool retain_pause=true){
    put(&waiting_epoch,0u);
    const unsigned paused=get(&maintenance_generation);
    const unsigned lv_paused=get(&lv_generation);
    const bool cancellation=reason==IQ4_STANDBY_STOP_NATIVE_ABORT96||
        reason==IQ4_STANDBY_STOP_GENERATION96||reason==IQ4_STANDBY_STOP_NO_SYNC96||
        reason==IQ4_STANDBY_STOP_BODY_CANCELED96;
    const bool expected=(paused&&paused==get(&requested_epoch)&&
        (cancellation||reason==IQ4_STANDBY_STOP_ENVIRONMENT96))||
        (get(&mode)==2&&lv_paused&&lv_paused==get(&requested_epoch)&&cancellation);
    if(expected&&retain_pause)return; // Owned maintenance/LV cancellation retains selection.
    if(get(&mode)||get(&transaction)){
        if(!field&&!detail&&(reason==IQ4_STANDBY_STOP_NATIVE_ABORT96||reason==IQ4_STANDBY_STOP_NO_SYNC96||
                reason==IQ4_STANDBY_STOP_BODY_CANCELED96)){
            const uint64_t scope=get(&scope_failure);field=(unsigned)scope;detail=(unsigned)(scope>>32);
        }
        const uint64_t record=(uint64_t)(reason&255u)|((uint64_t)(get(&transaction)&255u)<<8)|
            ((uint64_t)(field&65535u)<<16)|((uint64_t)detail<<32);
        uint64_t expected=0;
        __atomic_compare_exchange_n(&stop_record,&expected,record,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    }
    put(&mode,0u);put(&lv_generation,0u);__atomic_add_fetch(&epoch,1u,__ATOMIC_ACQ_REL);
}
static void note_scope_failure(unsigned field,unsigned detail=0){
    uint64_t expected=0,record=(uint64_t)field|((uint64_t)detail<<32);
    __atomic_compare_exchange_n(&scope_failure,&expected,record,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
static void cancel_environment(){
    unsigned field=0,reason=IQ4_STANDBY_REJECT_INVALID96;
    { DiagnosticGuard lock;
      if(lock&&diagnostic_rejection_generation==get(&diagnostic_rejection_loss)){
          field=diagnostic.reject_field;reason=diagnostic.reject_reason;
      }
    }
    cancel(IQ4_STANDBY_STOP_ENVIRONMENT96,field,reason);
}
/* Only native ordinary sensor mode and production-disabled configuration.
 * All checks are repeated at native plan entry, before extending any wait. */
static bool ordinary_config(uintptr_t settings,uintptr_t production,bool observe=false){
    return require(settings>=4096,IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_SETTINGS96,observe)&&
        require(production>=4096,IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_PRODUCTION96,observe)&&
        ordinary_sensor(settings,observe)&&
        require_number(settings+0x3798,0,IQ4_STANDBY_REJECT_TOOLS96,IQ4_STANDBY_FIELD_FRAME_AVERAGING_MODE96,observe)&&
        require_bool(production+0xe0,0,IQ4_STANDBY_REJECT_PRODUCTION96,IQ4_STANDBY_FIELD_PRODUCTION_ACTIVE96,observe)&&
        require_number(production+0x13a8,0,IQ4_STANDBY_REJECT_PRODUCTION96,IQ4_STANDBY_FIELD_PRODUCTION_FRAME_AVERAGE96,observe)&&
        require_number(production+0x1488,0,IQ4_STANDBY_REJECT_PRODUCTION96,IQ4_STANDBY_FIELD_PRODUCTION_COMPARE_IMAGE96,observe);
}
static bool live_view_off(uintptr_t i,uintptr_t cm,bool observe=false){
    const uintptr_t lv=word(i+0x618);
    return require(object(lv,0xbd5758),IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_LV_GROUP96,observe)&&
        require_bool(lv+0x11c0,0,IQ4_STANDBY_REJECT_LV96,IQ4_STANDBY_FIELD_DO_LIVE_VIEW96,observe)&&
        require_bool(lv+0x1520,0,IQ4_STANDBY_REJECT_LV96,IQ4_STANDBY_FIELD_LV_ACTIVE96,observe)&&
        require_bool(lv+0x15f8,0,IQ4_STANDBY_REJECT_LV96,IQ4_STANDBY_FIELD_CAMERA_LV_REQUEST96,observe)&&
        require_bool(lv+0x16d0,0,IQ4_STANDBY_REJECT_LV96,IQ4_STANDBY_FIELD_LV_FULLY_OPEN96,observe)&&
        require_bool(cm+0x488,0,IQ4_STANDBY_REJECT_LV96,IQ4_STANDBY_FIELD_CM_LV96,observe)&&
        require_bool(cm+0x560,0,IQ4_STANDBY_REJECT_LV96,IQ4_STANDBY_FIELD_CM_PAUSE96,observe)&&
        require_bool(cm+0x710,0,IQ4_STANDBY_REJECT_LV96,IQ4_STANDBY_FIELD_CM_RUNNING96,observe)&&
        require_zero_byte(cm+0x8113,IQ4_STANDBY_REJECT_LV96,IQ4_STANDBY_FIELD_CM_LV_PENDING96,observe);
}
/* Positive request/active fields only. A pause-history flag, an unavailable
 * read or a generic admission failure must not manufacture auto-resume intent.
 * The interface owner follows its current native group; the CM owner only
 * inspects its own Enable/pending fields, never a retained interface object. */
static bool cm_lv_requested(uintptr_t cm){
    if(!object(cm,0xd73008))return false;
    return boolean(cm+0x488)==1||byte(cm+0x8113)==1;
}
static bool lv_requested(uintptr_t i){
    const uintptr_t cm=word(i+0x670),lv=word(i+0x618);
    if(!object(cm,0xd73008)||!object(lv,0xbd5758))return false;
    return boolean(lv+0x11c0)==1||boolean(lv+0x1520)==1||
        boolean(lv+0x15f8)==1||boolean(lv+0x16d0)==1||cm_lv_requested(cm);
}
static void pause_lv(uintptr_t cm){
    if(get(&mode)!=1||get(&halt)||get(&maintenance_token))return;
    const unsigned phase=get(&transaction),generation=get(&requested_epoch);
    const bool owns=generation&&get(&requested_cm)==cm&&phase>=1&&phase<=3;
    if(owns){
        /* Publish intent identity before exposing state 2 to CM. No-RAW
         * retirement is authorized only at a real pre-body/pre-flush cancel
         * on the capture owner, never from this concurrent phase sample. */
        put(&lv_generation,generation);
    }
    unsigned active=1;
    (void)__atomic_compare_exchange_n(&mode,&active,2u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
static bool environment(uintptr_t i,bool check_lv=true){
    const uintptr_t cm=word(i+0x670),s=word(i+0x608),p=word(i+0x600),xt=word(i+0x648);
    const uintptr_t camera=word(i+0x398),db=word(i+0x3a8),tool=word(i+0x388);
    const bool accepted=require(object(i,0xdc2400),IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_INTERFACE96)&&
        require(object(cm,0xd73008),IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_CM96)&&
        require(camera==s+0x748,IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_CAMERA96)&&
        require(call(0x495448,camera)==3,IQ4_STANDBY_REJECT_CAMERA_TYPE96,IQ4_STANDBY_FIELD_CAMERA96)&&
        require_bool(s+0x670,0,IQ4_STANDBY_REJECT_ES96,IQ4_STANDBY_FIELD_ES96,true)&&
        ordinary_config(s,p,true)&&require_bool(tool,0,IQ4_STANDBY_REJECT_TOOLS96,IQ4_STANDBY_FIELD_TOOL96,true)&&
        require(object(word(i+0x618),0xbd5758),IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_LV_GROUP96)&&
        (!check_lv||live_view_off(i,cm,true))&&require_number(s+0x28c0,1000,IQ4_STANDBY_REJECT_DELAY96,IQ4_STANDBY_FIELD_DELAY96,true)&&
        require_bool(db+0xa30,0,IQ4_STANDBY_REJECT_DB_BLOCKED96,IQ4_STANDBY_FIELD_DB_BLOCKED96,true)&&
        require_zero_byte(i+0x698,IQ4_STANDBY_REJECT_SEQUENCE96,IQ4_STANDBY_FIELD_SEQUENCE_FIRST96)&&
        capture_request_off(word(i+0x618)+0x7a8,IQ4_STANDBY_FIELD_SEQUENCE_SECOND96)&&
        require(xt>=4096,IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_XT_GROUP96)&&
        capture_request_off(xt+0xd58,IQ4_STANDBY_FIELD_XT_SEQUENCE96)&&
        require(word(i+0x3e0)>=0xe0+4096,IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_FRAME_AVERAGING_GROUP96)&&
        require_bool(word(i+0x3e0),0,IQ4_STANDBY_REJECT_TOOLS96,IQ4_STANDBY_FIELD_FRAME_AVERAGING_PROGRESS96,true)&&
        require_bool(word(i+0x3e0)-0xe0+8,0,IQ4_STANDBY_REJECT_TOOLS96,IQ4_STANDBY_FIELD_FRAME_AVERAGING_ACTIVE96,true);
    if(accepted)reject(IQ4_STANDBY_REJECT_NONE96,IQ4_STANDBY_FIELD_NONE96);
    return accepted;
}
static bool idle(uintptr_t i){
    const uintptr_t cm=word(i+0x670),db=word(i+0x3a8),lv=word(i+0x618);
    const bool accepted=require_zero_byte(i+0x390,IQ4_STANDBY_REJECT_BUSY96,IQ4_STANDBY_FIELD_INTERFACE_BUSY96)&&
        require_bool(cm+0x7e8,1,IQ4_STANDBY_REJECT_UNREADY96,IQ4_STANDBY_FIELD_CM_READY96,true)&&
        require_bool(db+0xd8,1,IQ4_STANDBY_REJECT_UNREADY96,IQ4_STANDBY_FIELD_DB_READY96,true)&&
        require_bool(cm+0x8c0,0,IQ4_STANDBY_REJECT_REMOTE_PENDING96,IQ4_STANDBY_FIELD_CM_START96,true)&&
        require_bool(db,0,IQ4_STANDBY_REJECT_REMOTE_PENDING96,IQ4_STANDBY_FIELD_DB_DO_CAPTURE96,true)&&
        require_bool(lv+0xe0,0,IQ4_STANDBY_REJECT_REMOTE_PENDING96,IQ4_STANDBY_FIELD_REMOTE_CAPTURE96,true);
    if(accepted)reject(IQ4_STANDBY_REJECT_NONE96,IQ4_STANDBY_FIELD_NONE96);
    return accepted;
}
static bool maintenance_idle(uintptr_t i){
    const uintptr_t cm=word(i+0x670),db=word(i+0x3a8),lv=word(i+0x618);
    /* Formatting itself can make DbReady false. That combined storage/camera
     * readiness is retained for ordinary admission, but must not deadlock the
     * maintenance cleanup acknowledgment. These are real capture-owner states. */
    return object(i,0xdc2400)&&object(cm,0xd73008)&&object(lv,0xbd5758)&&
        !get(&body_cm)&&byte(i+0x390)==0&&byte(i+0x698)==0&&
        boolean(cm+0x7e8)==1&&boolean(cm+0x8c0)==0&&boolean(db)==0&&boolean(lv+0xe0)==0;
}
static bool retire_maintenance(uintptr_t i,unsigned completed){
    if((completed!=3&&completed!=4)||call(0x710b0c)!=i||
       get(&requested_interface)!=i||get(&requested_cm)!=word(i+0x670)||
       get(&requested_db)!=word(i+0x3a8)||!maintenance_idle(i))return false;
    const unsigned generation=get(&requested_epoch);
    if(completed==3){
        /* Native CM publishes Done even when the explicitly canceled pre-sync
         * plan exits without an image. Never manufacture that notification. */
        if(get(&done_epoch)!=generation)return false;
        if(get(&queued_epoch)!=generation&&get(&maintenance_cancel_epoch)!=generation&&
           get(&lv_cancel_epoch)!=generation)
            cancel(IQ4_STANDBY_STOP_RECEIPT96,0,1u);
    }
    unsigned expected=completed;
    if(!__atomic_compare_exchange_n(&transaction,&expected,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return false;
    unsigned canceled_generation=generation;
    (void)__atomic_compare_exchange_n(&maintenance_cancel_epoch,&canceled_generation,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    canceled_generation=generation;
    (void)__atomic_compare_exchange_n(&maintenance_generation,&canceled_generation,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    canceled_generation=generation;
    (void)__atomic_compare_exchange_n(&lv_generation,&canceled_generation,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    canceled_generation=generation;
    (void)__atomic_compare_exchange_n(&lv_cancel_epoch,&canceled_generation,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    return true;
}
static bool retire_lv(uintptr_t i,unsigned completed){
    if((completed!=3&&completed!=4)||call(0x710b0c)!=i||
       get(&requested_interface)!=i||get(&requested_cm)!=word(i+0x670)||
       get(&requested_db)!=word(i+0x3a8)||!maintenance_idle(i))return false;
    const unsigned generation=get(&requested_epoch);
    if(completed==3){
        if(get(&done_epoch)!=generation)return false;
        if(get(&queued_epoch)!=generation&&get(&lv_cancel_epoch)!=generation)
            cancel(IQ4_STANDBY_STOP_RECEIPT96,0,1u);
    }
    unsigned expected=completed;
    if(!__atomic_compare_exchange_n(&transaction,&expected,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return false;
    unsigned old=generation;
    (void)__atomic_compare_exchange_n(&lv_cancel_epoch,&old,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    old=generation;
    (void)__atomic_compare_exchange_n(&lv_generation,&old,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    return true;
}
static bool retire_completed(uintptr_t i,unsigned completed){
    /* Use the caller's one phase snapshot throughout. CM may publish 2->3,
     * or the manager 1->4, after that sample. A late completion must reach a
     * later checked idle probe, not bypass these barriers on a second read. */
    if(completed!=3&&completed!=4)return false;
    if(get(&requested_interface)!=i||get(&requested_cm)!=word(i+0x670)||
       get(&requested_db)!=word(i+0x3a8)||!object(word(i+0x670),0xd73008)||
       !object(word(i+0x618),0xbd5758)||!idle(i))return false;
    if(completed==3){
        const unsigned generation=get(&requested_epoch);
        if(get(&queued_epoch)!=generation||get(&done_epoch)!=generation)
            cancel(IQ4_STANDBY_STOP_RECEIPT96,0,(get(&queued_epoch)!=generation?1u:0u)|(get(&done_epoch)!=generation?2u:0u));
        put(&transaction,0u);return true;
    }
    /* Rejected requests have no RAW/Done receipt. Their native false/timer
     * notifications still have to drain on the original interface owner. */
    if(call(0x710b0c)!=i)return false;
    const bool retry=live(get(&requested_epoch));
    unsigned expected=4;
    return __atomic_compare_exchange_n(&transaction,&expected,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)&&retry;
}
static bool ordinary_plan(uintptr_t cm,unsigned *field=nullptr,unsigned *detail=nullptr,unsigned *outer_stage=nullptr){
    const auto failed=[&](unsigned f,unsigned value){
        if(field)*field=f;if(detail)*detail=value;return false;
    };
    if(!object(cm,0xd73008))return failed(1,0);
    // Native BlackControl 4 selects ordinary stage 6, not a black-only
    // transaction. Pair the complete plan with its captured class; class 5
    // ([8,3,9,0]) and production/calibration plans remain native-only.
    const unsigned black_class=number(cm+0x26fc);
    uint32_t plan[4];const uint32_t wanted[4]={black_class==4?6u:1u,9,0,0};
    if(!read(cm+0x2718,plan,sizeof plan))return failed(2,~0u);
    for(unsigned n=0;n<4;++n)if(plan[n]!=wanted[n])return failed(2+n,plan[n]);
    const unsigned values[]={byte(cm+0x26aa),black_class,byte(cm+0x2708),
        byte(cm+0x270b),byte(cm+0x270c)};
    const bool accepted[]={values[0]==0,values[1]<=4,values[2]==0,values[3]==0,values[4]==1};
    for(unsigned n=0;n<5;++n)if(!accepted[n])return failed(6+n,values[n]);
    if(!ordinary_config(word(cm+0x80f0),word(cm+0x80f8)))return failed(11,0);
    if(outer_stage)*outer_stage=wanted[0];
    return true;
}
static bool scoped(uintptr_t thread){return thread&&get(&body_cm)==thread;}
static bool canceled(uintptr_t cm){
    if(scoped(cm)&&!body_waited&&cm_lv_requested(cm))pause_lv(cm);
    if(!live(body_epoch)){note_scope_failure(51);return true;}
    const uintptr_t offsets[]={0xb48,0x560,0x488};
    for(unsigned n=0;n<3;++n){
        const int value=boolean(cm+offsets[n]);
        if(value!=0){note_scope_failure(52+n,(unsigned)value);return true;}
    }
    return false;
}
static void abort_owned(uintptr_t cm){
    // An already-arrived synchronization can still win a maintenance race.
    // Only this confirmed pre-sync abort can waive the RAW queue receipt.
    if(!body_waited&&get(&maintenance_generation)==body_epoch&&
       get(&waiting_epoch)==body_epoch)put(&maintenance_cancel_epoch,body_epoch);
    if(get(&mode)==2&&!body_waited&&get(&lv_generation)==body_epoch&&
       get(&waiting_epoch)==body_epoch)put(&lv_cancel_epoch,body_epoch);
    body_canceled=1;setbool(cm+0xb48,true);
}
/* CM (1), interface Done (4) and RemoteCapture publication (8) can overlap.
 * Closing (2) excludes new work atomically and defers normal power-off until
 * all callbacks and any in-flight publication have left. */
static bool dispatch_enter(unsigned bit){
    unsigned state=get(&dispatch_state);
    do{
        if(state&(2u|bit))return false;
    }while(!__atomic_compare_exchange_n(&dispatch_state,&state,state|bit,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE));
    return true;
}
static void dispatch_leave(unsigned bit){__atomic_fetch_and(&dispatch_state,~bit,__ATOMIC_RELEASE);}
}

extern "C" unsigned iq4_standby_mode_96(){return get(&mode)?1u:0u;}
extern "C" unsigned iq4_standby_active_103(){return get(&mode)==1;}
extern "C" unsigned iq4_standby_status_157(){return get(&mode);}
extern "C" uint32_t iq4_standby_maintenance_begin_100(){
    if(get(&halt)||!pins())return 0;
    uint32_t token=__atomic_add_fetch(&maintenance_serial,1u,__ATOMIC_ACQ_REL);
    if(!token)token=__atomic_add_fetch(&maintenance_serial,1u,__ATOMIC_ACQ_REL);
    uint32_t empty=0;
    if(!__atomic_compare_exchange_n(&maintenance_token,&empty,token,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return 0;
    put(&maintenance_ack,0u);
    const unsigned phase=get(&transaction),generation=get(&requested_epoch);
    if(generation&&(phase==1||phase==2))put(&maintenance_generation,generation);
    __atomic_add_fetch(&epoch,1u,__ATOMIC_ACQ_REL);
    return token;
}
extern "C" int iq4_standby_maintenance_ready_100(uint32_t token){
    return token&&get(&maintenance_token)==token&&get(&maintenance_ack)==token&&
        !get(&halt)&&!get(&transaction)&&!get(&body_cm)&&!get(&dispatch_state)&&
        get(&maintenance_token)==token;
}
extern "C" void iq4_standby_maintenance_end_100(uint32_t token){
    if(!token)return;
    uint32_t expected=token;
    (void)__atomic_compare_exchange_n(&maintenance_token,&expected,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
extern "C" unsigned iq4_standby_waiting_96(){
    const unsigned generation=get(&waiting_epoch);
    const uintptr_t cm=get(&body_cm);
    return generation&&cm&&live(generation)&&get(&transaction)==2&&
        get(&requested_epoch)==generation&&get(&requested_cm)==cm;
}
extern "C" unsigned iq4_standby_display_body_102(){
    /* DoneFlushing is an acquisition receipt, not a UI state transition. Keep
     * display ownership for the exact ordinary body until it returns; actual
     * long exposure/Black Ref remain separate native UI states. No DTO access,
     * callback, wait, timer or capture-side write is performed by this query. */
    const uintptr_t cm=get(&body_cm);
    const unsigned generation=get(&requested_epoch);
    if(!cm||!generation||get(&transaction)!=2||get(&requested_cm)!=cm||!live(generation))return 0;
    return get(&body_cm)==cm&&get(&requested_epoch)==generation&&
        get(&transaction)==2&&get(&requested_cm)==cm&&live(generation);
}
extern "C" unsigned iq4_standby_display_policy_105(){
    const uintptr_t cm=get(&requested_cm);
    const unsigned generation=get(&requested_epoch),phase=get(&transaction);
    if(!cm||!generation||!live(generation)||(phase!=1&&phase!=2))return 0;
    unsigned policy=0;
    if(phase==1)policy=3; // Exact auto-request, before native body preparation.
    else if(get(&body_cm)==cm)policy=1u|(get(&waiting_epoch)==generation?2u:0u);
    // Concurrent Off, retirement or a newer request cannot lend its policy
    // to a stale UI formatter. This query never follows or changes native DTOs.
    if(get(&requested_cm)!=cm||get(&requested_epoch)!=generation||
       get(&transaction)!=phase||!live(generation))return 0;
    if(phase==2){
        if(get(&body_cm)!=cm)return 0;
        if(get(&waiting_epoch)!=generation)policy&=~2u;
    }
    return policy;
}
extern "C" int iq4_standby_diagnostics_96(iq4_standby_diagnostics96 *out){
    if(!out)return 0;
    {
        DiagnosticGuard lock;if(!lock)return 0;
        *out=diagnostic;out->reserved=get(&diagnostic_dropped);
        if(diagnostic_timing_generation!=get(&diagnostic_lifecycle_loss)){
            out->timing_valid=0;out->request_ns=out->arm_ns=out->flush_ns=0;
            out->request_to_arm_ns=out->arm_to_flush_ns=0;
        }
        if(diagnostic_rejection_generation!=get(&diagnostic_rejection_loss)){
            out->reject_reason=IQ4_STANDBY_REJECT_INVALID96;out->reject_field=IQ4_STANDBY_FIELD_NONE96;
        }
    }
    const uint64_t stop=get(&stop_record);
    out->stop_reason=stop&255u;out->stop_phase=(stop>>8)&255u;
    out->stop_field=(stop>>16)&65535u;out->stop_detail=(uint32_t)(stop>>32);
    out->size=sizeof *out;out->version=2;
    out->mode=get(&mode);out->phase=get(&transaction);out->halt=get(&halt);out->epoch=get(&epoch);
    return 1;
}
extern "C" void iq4_standby_set_mode_96(unsigned wanted){
    if(wanted>1||get(&halt)||(get(&touched)&SelectionClosed157))return;
    if(!pins()){reject(IQ4_STANDBY_REJECT_PINS96,IQ4_STANDBY_FIELD_NONE96);return;}
    if(wanted==(get(&mode)?1u:0u))return;
    /* An old canceled native transaction must finish before a new selection
     * is accepted. Otherwise its abort cleanup can clear the newer mode. */
    if(wanted&&(get(&transaction)||get(&body_cm)))return;
    if(wanted){
        unsigned old=0;
        if(!__atomic_compare_exchange_n(&touched,&old,Selected157,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)
           &&old!=Selected157)return;
        put(&stop_record,UINT64_C(0));put(&scope_failure,UINT64_C(0));
    }
    else {put(&waiting_epoch,0u);put(&lv_generation,0u);}
    __atomic_add_fetch(&epoch,1u,__ATOMIC_ACQ_REL);put(&mode,wanted);
    if(wanted&&(get(&touched)&SelectionClosed157))put(&mode,0u);
}

extern "C" void *iq4_standby_interface_wait_96(void *owner,unsigned timeout){
    const uintptr_t i=(uintptr_t)owner;
    if(!pins()){
        reject(IQ4_STANDBY_REJECT_PINS96,IQ4_STANDBY_FIELD_NONE96);
        return (void*)call(0x71384c,i,timeout);
    }
    if(!object(i,0xdc2400)){
        reject(IQ4_STANDBY_REJECT_INVALID96,IQ4_STANDBY_FIELD_INTERFACE96);
        return (void*)call(0x71384c,i,timeout);
    }
    for(;;){
        if(get(&mode)&&!get(&maintenance_token)&&lv_requested(i))pause_lv(word(i+0x670));
        /* Consume no native observer here: non-NULL returns to the original
         * dispatcher, including Done and the RemoteCapture=false it enqueues. */
        const unsigned phase=get(&transaction);
        const uint32_t maintenance=get(&maintenance_token);
        const bool cleanup=(phase==3||phase==4)&&get(&requested_interface)==i;
        const unsigned paused_generation=get(&maintenance_generation);
        const bool maintenance_cleanup=maintenance||
            (paused_generation&&paused_generation==get(&requested_epoch));
        const bool candidate=!get(&halt)&&
            (((get(&mode)==1||get(&mode)==2)&&!maintenance&&phase==0&&environment(i))||cleanup||maintenance);
        const bool may_request=candidate&&(maintenance_cleanup?maintenance_idle(i):idle(i));
        /* Periodic native events can prevent a 500-ms quiet interval forever.
         * Probe briefly only for an otherwise-ready request; NULL below still
         * requires fresh environment, idle, receipt and generation checks.
         * Completed or explicitly rejected work also drains in Original. */
        void *event=(void*)call(0x71384c,i,may_request?1:500);
        /* A native LV request can arrive during this wait, before its CM
         * Enable notification. Classify it before any environment rejection. */
        if(get(&mode)&&!get(&maintenance_token)&&lv_requested(i))pause_lv(word(i+0x670));
        if(event){
            if(!get(&mode)&&!get(&transaction))return event;
            const uintptr_t cm=word(i+0x670);
            if(get(&transaction)==3&&get(&requested_interface)==i&&get(&requested_cm)==cm&&
               (uintptr_t)event==word(i+0x728)&&boolean(cm+0xa70)==1){
                put(&done_epoch,get(&requested_epoch));
                diagnostic_count(&diagnostic.done_count);
            }
            if((uintptr_t)event==word(i+0x790)&&get(&mode))
                cancel(IQ4_STANDBY_STOP_NATIVE_ABORT96,0,0,false); // Explicit UI AbortCapture.
            if(!get(&maintenance_token)&&get(&mode)&&(get(&transaction)||get(&mode)==2)&&
               !environment(i,get(&mode)!=2))cancel_environment();
            return event;
        }
        if(get(&halt))continue;
        if(!get(&maintenance_token)&&get(&mode)&&!environment(i,get(&mode)!=2)){
            if((get(&transaction)||get(&mode)==2)&&get(&mode))cancel_environment();
        }
        const unsigned completed=get(&transaction);
        if(completed==3||completed==4){
            /* Retirement belongs to the old native request, not admission of
             * a new one. ES/LV/delay/format changes after Off must not retain
             * that token and misattribute later factory captures to it. Keep
             * native Ready/false cleanup and the drained-queue requirement. */
            const unsigned paused=get(&maintenance_generation);
            if(get(&maintenance_token)||(paused&&paused==get(&requested_epoch))){
                if(!retire_maintenance(i,completed))continue;
            }else if(get(&lv_generation)||get(&lv_cancel_epoch)){
                if(!retire_lv(i,completed))continue;
            }else if(!retire_completed(i,completed))continue;
        }
        const uint32_t token=get(&maintenance_token);
        if(token){
            if(get(&maintenance_ack)!=token&&!get(&transaction)&&maintenance_idle(i)&&
               call(0x710b0c)==i&&get(&maintenance_token)==token)
                put(&maintenance_ack,token);
            continue;
        }
        if(get(&mode)==2&&!get(&transaction)&&!get(&body_cm)&&
           call(0x710b0c)==i&&environment(i)&&idle(i)){
            /* We just drained the native queue and verified all current LV
             * fields off. Explicit Original atomically defeats this CAS. */
            unsigned paused=2;
            if(__atomic_compare_exchange_n(&mode,&paused,1u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
                __atomic_add_fetch(&epoch,1u,__ATOMIC_ACQ_REL);
                put(&lv_generation,0u);
            }
        }
        if(get(&mode)!=1||get(&transaction)||!environment(i)||!idle(i))continue;
        const unsigned generation=get(&epoch);
        put(&scope_failure,UINT64_C(0));
        put(&lv_generation,0u);put(&lv_cancel_epoch,0u);
        put(&queued_epoch,0u);put(&done_epoch,0u);
        put(&requested_cm,word(i+0x670));put(&requested_interface,i);
        put(&requested_db,word(i+0x3a8));put(&requested_epoch,generation);
        if(!dispatch_enter(8u))continue;
        try{
            put(&transaction,1u);
            const uintptr_t group=word(i+0x618);
            if(live(generation))diagnostic_request();
            // The LV group and the user's selection may change during
            // diagnostics. Until the setter is called no native work owns
            // this request, so only that unpublished transaction may unwind.
            if(group&&word(i+0x618)==group&&object(group,0xbd5758)&&
               object(group+0xe0,0x9f18e0)&&get(&transaction)==1&&
               get(&requested_epoch)==generation&&live(generation)){
                setbool(group+0xe0,true);
            }else if(get(&requested_epoch)==generation){
                unsigned pending=1;
                if(__atomic_compare_exchange_n(&transaction,&pending,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
                    /* Only retract the pause attached to this unpublished
                     * generation. A subsequent operation owns its own mark. */
                    unsigned stale=generation;
                    (void)__atomic_compare_exchange_n(&maintenance_generation,&stale,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
                }
            }
        }catch(...){dispatch_leave(8u);throw;}
        dispatch_leave(8u);
    }
}

/* Exact native Not-ready log callsite only (6b2604). The manager owns these
 * DTOs; retained interface/CM addresses are never followed on this thread.
 * Mark before the original logger/common false setter, so a later unrelated
 * native plan cannot claim this rejected request. Off still permits retirement
 * of the old request, but never re-enables it or changes its generation. */
extern "C" void iq4_standby_request_rejected_96(void *owner){
    if(get(&transaction)!=1)return; // Acquire request publication before identity.
    const uintptr_t manager=(uintptr_t)owner,db=get(&requested_db);
    if(call(0x710b0c)!=manager||!object(manager,0xc07738)||
       db<4096||word(manager+0x1a8)!=db||word(manager+0x1b0)!=db+0xd8||
       !object(db,0x9f18e0)||byte(db+0xc0)!=1)return;
    unsigned expected=1;
    __atomic_compare_exchange_n(&transaction,&expected,4u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}

/* Positive native queue admission, delivered after the original enqueue.
 * The producer freezes the ordinary-photo identity before ownership transfer;
 * this callback stores no image node and never touches its pixels or RAW. */
extern "C" void iq4_standby_raw_queued_96(uintptr_t cm,uint32_t){
    const unsigned phase=get(&transaction);
    if((phase==2||phase==3)&&get(&requested_cm)==cm){
        put(&queued_epoch,get(&requested_epoch));
        diagnostic_count(&diagnostic.raw_queued_count);
    }
}

extern "C" void iq4_standby_capture_plan_96(void *owner){
    /* Native Working/PL admission already restores before early preparation.
     * Retain full performance across this entire real capture plan, including
     * Original/unowned, FA, independent and appended Black Ref. This is below
     * the native capture decision: ordinary idle CM notifications never enter
     * this scope or reset the policy's idle dwell. */
    Iq4DvfsWork117 performance;
    const uintptr_t cm=(uintptr_t)owner;
    unsigned expected=1;
    const bool owned=get(&requested_cm)==cm&&__atomic_compare_exchange_n(&transaction,&expected,2u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    if(!owned){call(0x79c3c8,cm);return;}
    try{
        if(cm_lv_requested(cm))pause_lv(cm);
        if(!live(get(&requested_epoch))){
            /* This exact plan has not entered its body or accepted a flush.
             * CM-owned cancellation may therefore retire without a RAW,
             * still only after its real native Done and idle cleanup. */
            if(get(&mode)==2&&get(&lv_generation)==get(&requested_epoch))
                put(&lv_cancel_epoch,get(&requested_epoch));
            if(get(&maintenance_token)||get(&maintenance_generation)==get(&requested_epoch)){
                put(&maintenance_generation,get(&requested_epoch));
                put(&maintenance_cancel_epoch,get(&requested_epoch));
            }
            cancel(IQ4_STANDBY_STOP_GENERATION96);setbool(cm+0xb48,true);
        }
        else {
            unsigned field=0,detail=0;
            if(!ordinary_plan(cm,&field,&detail)){cancel(IQ4_STANDBY_STOP_PLAN96,field,detail);setbool(cm+0xb48,true);}
        }
        call(0x79c3c8,cm);
    }catch(...){cancel(IQ4_STANDBY_STOP_PLAN_EXCEPTION96);put(&transaction,3u);throw;}
    put(&transaction,3u);
}

extern "C" unsigned iq4_standby_capture_body_96(void *owner,unsigned stage){
    const uintptr_t cm=(uintptr_t)owner;
    if(get(&transaction)!=2||get(&requested_cm)!=cm||(stage!=1&&stage!=6))
        return (unsigned)call(0x799b78,cm,stage);
    unsigned field=0,detail=0,outer_stage=0;
    if(!ordinary_plan(cm,&field,&detail,&outer_stage)){
        note_scope_failure(20+field,detail);
        return (unsigned)call(0x799b78,cm,stage);
    }
    if(stage!=outer_stage){
        note_scope_failure(32,stage);
        return (unsigned)call(0x799b78,cm,stage);
    }
    body_epoch=get(&requested_epoch);body_waited=0;body_canceled=0;
    put(&waiting_epoch,body_epoch);put(&body_cm,cm);
    unsigned result;
    try{result=(unsigned)call(0x799b78,cm,stage);}
    catch(...){put(&waiting_epoch,0u);put(&body_cm,(uintptr_t)0);cancel(IQ4_STANDBY_STOP_BODY_EXCEPTION96);throw;}
    put(&waiting_epoch,0u);
    put(&body_cm,(uintptr_t)0);
    /* The return flag requests a following native Black Ref; it is not an
     * error code. Never cancel that stage because the photo needs a black. */
    if(!body_waited||body_canceled)cancel(body_canceled?IQ4_STANDBY_STOP_BODY_CANCELED96:IQ4_STANDBY_STOP_NO_SYNC96);
    return result;
}

static void accepted_flush157(){
    // The original observer returned a matching synchronization. Earlier
    // pre-sync cancellation no longer waives this photograph's RAW receipt.
    put(&waiting_epoch,0u);
    unsigned expected=body_epoch;
    (void)__atomic_compare_exchange_n(&lv_cancel_epoch,&expected,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    expected=body_epoch;
    (void)__atomic_compare_exchange_n(&maintenance_cancel_epoch,&expected,0u,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
    body_waited=1;diagnostic_flush();
}

extern "C" void *iq4_standby_snapshot_wait_96(void *thread,unsigned timeout,void *observer,void *abort_dto,unsigned external,void *props,unsigned flush){
    const uintptr_t cm=(uintptr_t)thread,o=(uintptr_t)observer;
    unsigned mismatch=0;
    if(!external)mismatch=1;
    else if(!scoped(cm))mismatch=2;
    else if((uintptr_t)abort_dto!=cm+0xb48)mismatch=3;
    else if((uintptr_t)props!=cm+0x2278)mismatch=4;
    else if(!object(o,0xc23c90))mismatch=5;
    else if(word(o+0x30)!=cm)mismatch=6;
    else if(word(o+8)!=(flush?cm+0x12c8:cm+0x1b10))mismatch=7;
    if(mismatch){
        // Observe only this owned CM body. Foreign captures/Black Ref neither
        // extend a wait nor overwrite the stop evidence of an ordinary frame.
        if(get(&transaction)==2&&get(&requested_cm)==cm&&get(&body_cm)==cm)
            note_scope_failure(40+mismatch,flush);
        return (void*)call(0x713a18,cm,timeout,o);
    }
    for(;;){
        if(canceled(cm)){
            /* A real already-arrived sync wins an Off race. No fabricated
             * completion: drain only this exact native observer once. */
            if(flush){void *r=(void*)call(0x713a18,cm,1,o);if(r==observer){accepted_flush157();return r;}}
            abort_owned(cm);return nullptr;
        }
        void *result=(void*)call(0x713a18,cm,100,o);
        if(result==observer){if(flush)accepted_flush157();return result;}
        if(canceled(cm)){abort_owned(cm);return nullptr;}
        if(result){cancel(IQ4_STANDBY_STOP_WAIT_EVENT96);return result;}
    }
}

extern "C" void iq4_standby_arm_96(void *pl,unsigned manual,uint64_t exposure,uint64_t delay,unsigned external){
    const uintptr_t cm=get(&body_cm);
    const bool owned=external&&cm&&call(0x710b0c)==cm&&word(cm+0x20a8)==(uintptr_t)pl;
    if(owned&&canceled(cm)){
        abort_owned(cm);return;
    }
    if(owned)diagnostic_arm();
    if(external)iq4_standby_trace_arm_99(owned?1u:0u);
    call(0x7856b8,(uintptr_t)pl,manual,exposure,delay,external);
}

/* Full CM callback gate, including deferred sensor-power timer events.
 * Atomic close and admission exclude the queued-start/teardown race. */
extern "C" void iq4_standby_cm_event_96(void *cm,void *event,uintptr_t original){
    if(original!=0x79cb08){call(original,(uintptr_t)cm,(uintptr_t)event);return;}
    /* Account for native callbacks from startup: enabling standby while one
     * is already running must not make accepted shutdown see false quiet.
     * Untouched Original mode never closes this admission gate. */
    if(!dispatch_enter(1u))return;
    try{call(original,(uintptr_t)cm,(uintptr_t)event);}
    catch(...){dispatch_leave(1u);throw;}
    dispatch_leave(1u);
}

/* Called only at the native interface Done resume site. A completed owned
 * request entered with Live View off. Its stale pause-history byte must not
 * restore Live View after Off, so use current native request/running states,
 * not the current standby generation. Do not modify the native history byte.
 * Only this interface-thread callback follows requested_interface. */
extern "C" void iq4_standby_resume_lv_96(void *owner){
    if(!dispatch_enter(4u))return;
    try{
        const uintptr_t cm=(uintptr_t)owner,i=get(&requested_interface);
        const bool owned_off=get(&transaction)==3&&get(&requested_cm)==cm&&
            call(0x710b0c)==i&&object(i,0xdc2400)&&object(cm,0xd73008)&&
            word(i+0x670)==cm&&live_view_off(i,cm);
        if(!owned_off)call(0x79d830,cm);
    }catch(...){dispatch_leave(4u);throw;}
    dispatch_leave(4u);
}
extern "C" unsigned iq4_standby_power_request_96(unsigned request){
    if(request>=1&&request<=3){
#ifndef IQ4_STANDBY_HOST96
        iq4_dvfs_shutdown_117();
        iq4_melody_ui_quiesce_99();
        iq4_melody_interrupt_99();
#endif
        cancel(IQ4_STANDBY_STOP_POWER96,0,request);
        /* The native pending dialog can retry with request 2 even when the
         * deferred caller requested signal shutdown (3). Preserve that first
         * accepted intent in both our retry and the native entry's w1. */
        if(get(&power_deferred))return get(&power_request);
        put(&power_request,request);
    }
    return request;
}
extern "C" unsigned iq4_standby_power_gate_96(){
    if(!(__atomic_fetch_or(&touched,SelectionClosed157,__ATOMIC_ACQ_REL)&Selected157))return 1;
    put(&halt,1u);cancel(IQ4_STANDBY_STOP_POWER96);
    const unsigned quiet=(__atomic_fetch_or(&dispatch_state,2u,__ATOMIC_ACQ_REL)&13u)==0;
    put(&power_deferred,quiet?0u:1u);return quiet;
}
extern "C" void iq4_standby_emergency_96(){
#ifndef IQ4_STANDBY_HOST96
    iq4_dvfs_shutdown_117();
    iq4_melody_ui_quiesce_99();
    iq4_melody_interrupt_99();
#endif
    __atomic_fetch_or(&touched,SelectionClosed157,__ATOMIC_ACQ_REL);
    put(&halt,1u);cancel(IQ4_STANDBY_STOP_THERMAL96);
}

/* Manager-thread retry; keep servicing native events, particularly thermal
 * shutdown, instead of blocking that thread waiting for the CM callback. */
extern "C" void *iq4_standby_manager_wait_96(void *manager,unsigned timeout){
    const uintptr_t d=(uintptr_t)manager;
    void *event=(void*)call(0x71384c,d,(get(&power_deferred)||get(&signal_deferred))?100:timeout);
    if(!event&&get(&dispatch_state)==2&&object(d,0xc07738)){
        if(get(&power_deferred))call(0x6b5028,d,get(&power_request));
        /* This runs on the manager's own thread after native shutdown has
         * returned. A failed checked read retains the acknowledgment and a
         * finite next wait; it must neither call NULL nor release signal exit. */
        if(!get(&power_deferred)&&get(&signal_deferred)){
            const uintptr_t dto=word(d+0x3ac28),vt=word(dto);
            const uintptr_t setter=word(vt+0x48);
            if(dto>=4096&&vt>=4096&&setter>=4096){
                call(setter,dto,0);
                put(&signal_deferred,0u);
            }
        }
    }
    return event;
}
extern "C" void iq4_standby_signal_ack_96(void *dto,unsigned value,uintptr_t original){
    if(!value&&get(&power_deferred)){put(&signal_deferred,1u);return;}
    call(original,(uintptr_t)dto,value);
    if(!value)put(&signal_deferred,0u);
}
