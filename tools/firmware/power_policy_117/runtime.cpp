#include "runtime.h"
#include "backend.h"
#include "settings.h"
#include "native.h"
#include "../power_diagnostics_116/activity.h"
#include "../power_diagnostics_116/telemetry.h"
#include <stddef.h>
#ifndef IQ4_DVFS_HOST117
#include "../f4_native_source_02/thread_calls.h"
#include "../native_runtime_01/self_read.h"
#endif
extern "C" uint64_t iq4_standby_trace_clock_99(void);
namespace {
template<class T> T get(const T *p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
template<class T> void put(T *p,T v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
/* io serializes the one writable sysfs setting and the final idle admission.
 * A new work owner increments refs BEFORE waiting for io. Native request bits
 * have likewise already been set before the two reviewed dispatch hooks. */
static uint32_t io,io_waiters,control,requested,closed,gate_needed,refs,sequence;
static uint32_t live,done,created,stop,reason,down_count,boost_count;
/* Preference I/O is serialized independently of frequency I/O. A shutdown
 * revokes runtime admission without ever rewriting the saved user choice. */
static uint32_t preference_control,preference_loaded,desired;
static uint64_t thread,quiet_since,last_tick_ns;
static uint32_t seen_sequence,cpu,settle_sample;
static Iq4PowerBackend117 backend;
static Iq4PowerTelemetryState116 baseline;
enum { OFF,STARTING,WORK,NATIVE_BUSY,UNKNOWN,CPU_BUSY,DWELL,LOW,FAULT,CLOSING };
#ifdef IQ4_DVFS_HOST117
extern "C" int dvfs117_host_pins(void);
extern "C" int dvfs117_host_launch(uint64_t*,void *(*)(void*),void*);
extern "C" int dvfs117_host_join(uint64_t);
extern "C" void dvfs117_host_wait(uint32_t*,uint32_t,int);
extern "C" void dvfs117_host_wake(uint32_t*);
static int pins(){return dvfs117_host_pins();}
static int launch(void *(*f)(void*)){return dvfs117_host_launch(&thread,f,nullptr);}
static int join(){return dvfs117_host_join(thread);}
static void wait(uint32_t *p,uint32_t expected,int timed){dvfs117_host_wait(p,expected,timed);}
static void wake(uint32_t *p){dvfs117_host_wake(p);}
#else
static int pins(){return iq4_f4_thread_pins_02(iq4_native_self_read_01,nullptr);}
static int launch(void *(*f)(void*)){int rc=-1;return iq4_f4_thread_create_02(&thread,f,nullptr,&rc)&&!rc;}
static int join(){int rc=-1;void *v=nullptr;return iq4_f4_thread_join_02(thread,&v,&rc)&&!rc;}
static long futex(uint32_t *p,unsigned op,uint32_t expected,const void *timeout){
 register long x8 __asm__("x8")=98,x0 __asm__("x0")=(long)p;
 register long x1 __asm__("x1")=op,x2 __asm__("x2")=expected,x3 __asm__("x3")=(long)timeout;
 register long x4 __asm__("x4")=0,x5 __asm__("x5")=0;
 __asm__ volatile("svc 0":"+r"(x0):"r"(x8),"r"(x1),"r"(x2),"r"(x3),"r"(x4),"r"(x5):"memory","cc");return x0;
}
static void wait(uint32_t *p,uint32_t expected,int timed){const int64_t t[2]={1,0};(void)futex(p,128,expected,timed?t:nullptr);}
static void wake(uint32_t *p){(void)futex(p,129,0x7fffffff,nullptr);}
#endif
struct Guard {
 bool acquired;
 explicit Guard(bool attempt=false):acquired(false){
  bool registered=false;
  do{uint32_t expected=0;if(__atomic_compare_exchange_n(&io,&expected,1u,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED)){acquired=true;break;}
   if(attempt)break;
   if(!registered){__atomic_add_fetch(&io_waiters,1u,__ATOMIC_ACQ_REL);registered=true;}
   wait(&io,1,0);
  }while(true);
  if(registered)__atomic_sub_fetch(&io_waiters,1u,__ATOMIC_ACQ_REL);
 }
 ~Guard(){if(acquired){put(&io,0u);if(get(&io_waiters))wake(&io);}}
};
static void stop_worker(){
 put(&requested,0u);
 if(!__atomic_exchange_n(&stop,1u,__ATOMIC_ACQ_REL)&&get(&live))wake(&stop);
}
static void fault(bool restore_original=true){
 stop_worker();put(&reason,(uint32_t)FAULT);quiet_since=0;
 /* The backend preserves the original snapshot, refuses external changes and
  * allows only one guarded restore after a failed low transaction. */
 if(restore_original&&backend.restore_needed)(void)iq4_power_backend_restore_117(&backend);
 put(&gate_needed,backend.restore_needed?1u:0u);
}
static bool restore(){
 if(!backend.restore_needed)return true;
 if(!iq4_power_backend_restore_117(&backend)){fault(false);return false;}
 ++boost_count;settle_sample=1;return true;
}
static bool change_level(unsigned level){
 const unsigned previous=backend.active_level;
 if(previous==level)return true;
 if(!iq4_power_backend_set_level_117(&backend,level)){fault();return false;}
 if(previous==UINT32_MAX||level>previous)++down_count;else ++boost_count;
 settle_sample=1;
 return true;
}
static uint32_t owners_idle(){
 if(get(&refs))return WORK;
 if(!iq4_dvfs_native_idle_117())return NATIVE_BUSY;
 Iq4PowerActivity116 a{};
 if(!iq4_power_activity_observe_116(&a)||a.valid!=IQ4_POWER_ALL116||a.uncertain)return UNKNOWN;
 return a.busy?WORK:LOW;
}
/* Called at most once per second by our single worker. CPU sampling never
 * authorizes lowering by itself. Every transition rechecks original native
 * resource owners AND extension leases while holding the frequency gate. */
static void tick(uint64_t now,const Iq4PowerTelemetry116 &sample){
 Guard lock;
 if(!get(&requested)||get(&closed))return;
 uint32_t why=owners_idle();
 /* Busy/unknown resources cannot authorize a downshift. At the original
  * work tier there is nothing to restore, so do not reread the whole sysfs
  * policy each second during capture/LV/JPEG work. A real restore validates
  * ownership itself; an idle decision still checks the complete policy. */
 if(why==LOW&&!iq4_power_backend_check_117(&backend)){fault();return;}
 const uint32_t seq=get(&sequence);cpu=sample.cpu_busy_permille;
 const bool sample_gap=last_tick_ns&&now>last_tick_ns&&now-last_tick_ns>UINT64_C(3000000000);
 if(why==LOW&&(sample.cpu_interval.status!=IQ4_TELEM_OK_116||!now||now<last_tick_ns||
               cpu>1000||sample.cpu_iowait_permille>1000))why=UNKNOWN;
 if(now>=last_tick_ns)last_tick_ns=now;
 if(why==LOW&&(cpu>500||sample.cpu_iowait_permille>10))why=CPU_BUSY;
 if(seq!=seen_sequence){seen_sequence=seq;quiet_since=0;if(why==LOW)why=DWELL;}
 if(why!=LOW){quiet_since=0;if(restore())put(&reason,why);return;}
 const bool reduced=backend.active_level!=UINT32_MAX;
 /* /proc/stat describes the interval since the previous worker sample. The
  * first valid interval after any transition can straddle two frequencies.
  * It may request more performance, but cannot contribute idle dwell. This
  * flag is also set by work-side restoration under this same I/O gate. */
 const bool crossed_frequency=settle_sample!=0||sample_gap;settle_sample=0;
 /* CPU load may select another admitted frequency only when ALL real native
  * and extension owners are idle. Image/hardware work bypasses this policy and
  * restores original performance in enter(), before calling original code. */
 if(cpu>250){
  quiet_since=0;
  if(reduced&&backend.active_level>0){
   // Disable and shutdown restore the original tier directly. Do not
   // issue a stale intermediate request after admission was revoked.
   if(!get(&requested)||get(&closed)||get(&stop))return;
   if(change_level(backend.active_level-1))put(&reason,(uint32_t)CPU_BUSY);
  }else if(restore())put(&reason,(uint32_t)CPU_BUSY);
  return;
 }
 if(cpu>50){quiet_since=0;put(&reason,reduced?(uint32_t)LOW:(uint32_t)CPU_BUSY);return;}
 if(reduced&&backend.active_level+1>=backend.level_count){
  quiet_since=0;put(&reason,(uint32_t)LOW);return;
 }
 if(crossed_frequency){quiet_since=now;put(&reason,(uint32_t)DWELL);return;}
 if(!quiet_since){quiet_since=now;put(&reason,(uint32_t)DWELL);return;}
 const uint64_t dwell=reduced?UINT64_C(20000000000):UINT64_C(10000000000);
 if(now-quiet_since<dwell){put(&reason,(uint32_t)DWELL);return;}
 /* If a new producer races this point, its enter() waits on this same gate,
  * then restores performance BEFORE calling original hardware/compute. */
 if(get(&sequence)!=seq||owners_idle()!=LOW){quiet_since=0;if(restore())put(&reason,(uint32_t)WORK);return;}
 /* Disable and shutdown revoke admission before waiting on the IO gate.
  * A late observation cannot authorize a new request after that point. */
 if(!get(&requested)||get(&closed)||get(&stop))return;
 if(!change_level(reduced?backend.active_level+1:0))return;
 /* A delayed sample never catches up by skipping several frequency levels. */
 quiet_since=now;put(&reason,(uint32_t)LOW);
}
static void *worker(void*){
 uint64_t next=0,last=0;
 while(!get(&stop)&&!get(&closed)){
  uint64_t now=iq4_standby_trace_clock_99();
  if(!now||now<last||now>UINT64_MAX-UINT64_C(1000000000)){Guard lock;fault();break;}
  last=now;
  if(now>=next){next=now+UINT64_C(1000000000);Iq4PowerTelemetry116 s{};
   iq4_power_cpu_sample_116(&baseline,&s);tick(now,s);
  }
  if(!get(&stop)&&!get(&closed))wait(&stop,0,1);
 }
 {Guard lock;if(backend.restore_needed)(void)restore();
  if(get(&reason)!=FAULT)put(&reason,get(&closed)?(uint32_t)CLOSING:(uint32_t)OFF);
  put(&gate_needed,backend.restore_needed?1u:0u);
 }
 put(&live,0u);put(&done,1u);return nullptr;
}
}
extern "C" int iq4_dvfs_enable_117(){
 if(__atomic_exchange_n(&control,1u,__ATOMIC_ACQUIRE))return 0;
 if(get(&closed)||get(&live)||(get(&created)&&!get(&done))){put(&control,0u);return 0;}
 if(get(&created)){if(!join()){put(&reason,(uint32_t)FAULT);put(&control,0u);return 0;}put(&created,0u);}
 int result=0;
 {Guard lock;
  if(!get(&closed)&&!backend.restore_needed&&pins()){
   put(&gate_needed,1u);put(&reason,(uint32_t)STARTING);iq4_power_backend_init_117(&backend);
   if(iq4_power_backend_prepare_117(&backend)&&!get(&closed)){
    iq4_power_telemetry_reset_116(&baseline);quiet_since=last_tick_ns=0;seen_sequence=get(&sequence);
    down_count=boost_count=cpu=settle_sample=0;put(&stop,0u);put(&done,0u);put(&live,1u);put(&requested,1u);
    if(launch(worker)){put(&created,1u);result=1;}
    else{put(&live,0u);put(&done,1u);fault();}
   }else fault();
  }else put(&reason,(uint32_t)FAULT);
 }
 put(&control,0u);return result;
}
extern "C" void iq4_dvfs_disable_117(){
 stop_worker();
 Guard lock;
 /* enable may have held io during prepare and rearmed the worker after the
  * first stop request. Revoke admission again under the same gate before
  * clearing gate_needed; otherwise work could bypass an active policy. */
 stop_worker();(void)restore();
 if(get(&reason)!=FAULT)put(&reason,get(&closed)?(uint32_t)CLOSING:(uint32_t)OFF);
 put(&gate_needed,backend.restore_needed?1u:0u);quiet_since=0;
}
extern "C" void iq4_dvfs_shutdown_117(){put(&closed,1u);iq4_dvfs_disable_117();}
extern "C" unsigned iq4_dvfs_enabled_117(){return get(&requested);}
namespace {
static void load_preference(){
 if(get(&preference_loaded))return;
 uint32_t value=0;
 const int status=iq4_dvfs_settings_load_117(&value);
 put(&desired,status==IQ4_DVFS_SETTINGS_OK117&&value==1?1u:0u);
 // Absent has a defined Off default. I/O errors keep the current boot
 // conservative without asserting which preference will apply next boot.
 put(&preference_loaded,status==IQ4_DVFS_SETTINGS_OK117||status==IQ4_DVFS_SETTINGS_ABSENT117?1u:2u);
}
}
extern "C" void iq4_dvfs_startup_117(){
 /* Invoked by the existing, validated native JPEG-thread wait lifecycle after
  * the owning task is bound. No constructor-time sysfs/file I/O and no polling
  * for startup. Both menu and startup serialize this single preference load. */
 if(get(&closed)||get(&preference_loaded)||__atomic_exchange_n(&preference_control,1u,__ATOMIC_ACQUIRE))return;
 load_preference();
 if(get(&desired)&&!get(&closed))(void)iq4_dvfs_enable_117();
 put(&preference_control,0u);
}
extern "C" unsigned iq4_dvfs_desired_117(){return get(&desired);}
extern "C" unsigned iq4_dvfs_preference_known_157(){return get(&preference_loaded)==1;}
extern "C" int iq4_dvfs_set_desired_117(unsigned value){
 if(value>1||get(&closed)||__atomic_exchange_n(&preference_control,1u,__ATOMIC_ACQUIRE))return 0;
 load_preference();
 int result=0;
 if(!get(&closed)){
  bool ready=true;
  if(!value){
   iq4_dvfs_disable_117();
   Guard lock;
   ready=!backend.restore_needed&&backend.status!=IQ4_POWER_BACKEND_RESTORE_FAILED117&&
         !get(&requested);
  }
  const bool already_running=value&&get(&requested);
  if(ready&&(!value||already_running||iq4_dvfs_enable_117())){
   /* Persist only after an On request has passed this boot's full userspace
    * admission. Off restores first. No old-session frequency is ever loaded. */
   const int saved=get(&closed)?IQ4_DVFS_SETTINGS_IO117:iq4_dvfs_settings_save_117(value);
   if(saved==IQ4_DVFS_SETTINGS_UNCERTAIN157)put(&preference_loaded,2u);
   if(saved==IQ4_DVFS_SETTINGS_OK117){
    put(&desired,value);put(&preference_loaded,1u);
    /* Shutdown may race a durable user preference write. Retain the saved
     * next-boot choice, but never acknowledge a now-closed runtime as applied. */
    result=!get(&closed)&&(!value||get(&requested));
   }else if(value&&!already_running)iq4_dvfs_disable_117();
  }
 }
 put(&preference_control,0u);return result;
}
extern "C" void iq4_dvfs_enter_117(){
 __atomic_add_fetch(&refs,1u,__ATOMIC_ACQ_REL);__atomic_add_fetch(&sequence,1u,__ATOMIC_ACQ_REL);
 if(!get(&gate_needed))return;
 Guard lock;quiet_since=0;
 if(restore()&&get(&requested))put(&reason,(uint32_t)WORK);
}
extern "C" void iq4_dvfs_leave_117(){__atomic_sub_fetch(&refs,1u,__ATOMIC_ACQ_REL);}
extern "C" void iq4_dvfs_boost_117(){Iq4DvfsWork117 work;}
