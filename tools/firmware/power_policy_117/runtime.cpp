#include "runtime.h"
#include "backend.h"
#include "native.h"
#include "../power_diagnostics_116/activity.h"
#include "../power_diagnostics_116/telemetry.h"
#include "../localization_70/localization.h"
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
static uint64_t thread,quiet_since;
static uint32_t seen_sequence,cpu;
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
 ++boost_count;return true;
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
 if(!iq4_power_backend_check_117(&backend)){fault();return;}
 uint32_t why=owners_idle();
 const uint32_t seq=get(&sequence);cpu=sample.cpu_busy_permille;
 if(why==LOW&&(sample.cpu_interval.status!=IQ4_TELEM_OK_116||!now))why=UNKNOWN;
 if(why==LOW&&(sample.cpu_busy_permille>50||sample.cpu_iowait_permille>10))why=CPU_BUSY;
 if(seq!=seen_sequence){seen_sequence=seq;quiet_since=0;if(why==LOW)why=DWELL;}
 if(why!=LOW){quiet_since=0;if(restore())put(&reason,why);return;}
 if(quiet_since&&now<quiet_since){quiet_since=0;if(restore())put(&reason,(uint32_t)UNKNOWN);return;}
 if(!quiet_since){quiet_since=now;put(&reason,(uint32_t)DWELL);return;}
 if(now-quiet_since<UINT64_C(10000000000)){put(&reason,(uint32_t)DWELL);return;}
 if(backend.status==IQ4_POWER_BACKEND_LOW117){put(&reason,(uint32_t)LOW);return;}
 /* If a new producer races this point, its enter() waits on this same gate,
  * then restores performance BEFORE calling original hardware/compute. */
 if(get(&sequence)!=seq||owners_idle()!=LOW){quiet_since=0;put(&reason,(uint32_t)WORK);return;}
 if(!iq4_power_backend_set_low_117(&backend)){fault();return;}
 ++down_count;put(&reason,(uint32_t)LOW);
}
static void *worker(void*){
 uint64_t next=0,last=0;
 while(!get(&stop)&&!get(&closed)){
  uint64_t now=iq4_standby_trace_clock_99();
  if(!now||now<last||now>UINT64_MAX-UINT64_C(1000000000)){Guard lock;fault();break;}
  last=now;
  if(now>=next){next=now+UINT64_C(1000000000);Iq4PowerTelemetry116 s{};
   iq4_power_telemetry_sample_116(&baseline,&s);tick(now,s);
  }
  if(!get(&stop)&&!get(&closed))wait(&stop,0,1);
 }
 {Guard lock;if(backend.restore_needed)(void)restore();
  if(get(&reason)!=FAULT)put(&reason,get(&closed)?(uint32_t)CLOSING:(uint32_t)OFF);
  put(&gate_needed,backend.restore_needed?1u:0u);
 }
 put(&live,0u);put(&done,1u);return nullptr;
}
struct Text {
 char *b;size_t n,at;
 Text(char *p,int32_t z):b(p),n(z>0?(size_t)z:0),at(0){if(n)b[0]=0;}
 void add(const char *s){if(n){while(*s&&at+1<n)b[at++]=*s++;b[at]=0;}}
 void integer(uint64_t v){char d[24];unsigned i=0;do{d[i++]=(char)('0'+v%10);v/=10;}while(v);while(i){char c[2]={d[--i],0};add(c);}}
};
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
    iq4_power_telemetry_reset_116(&baseline);quiet_since=0;seen_sequence=get(&sequence);
    down_count=boost_count=cpu=0;put(&stop,0u);put(&done,0u);put(&live,1u);put(&requested,1u);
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
extern "C" void iq4_dvfs_enter_117(){
 __atomic_add_fetch(&refs,1u,__ATOMIC_ACQ_REL);__atomic_add_fetch(&sequence,1u,__ATOMIC_ACQ_REL);
 if(!get(&gate_needed))return;
 Guard lock;quiet_since=0;
 if(restore()&&get(&requested))put(&reason,(uint32_t)WORK);
}
extern "C" void iq4_dvfs_leave_117(){__atomic_sub_fetch(&refs,1u,__ATOMIC_ACQ_REL);}
extern "C" void iq4_dvfs_boost_117(){Iq4DvfsWork117 work;}
extern "C" char *iq4_dvfs_value_117(unsigned field,char *b,int32_t n){
 if(!b||n<=0)return (char*)"";
 if(field==0)return iq4_l10n_copy_70(b,n,get(&requested)?"On (test)":"Off");
 if(field==1){const char *names[]={"Off","Checking frequencies","Performance for work","Native resources active","Ownership unknown","CPU work detected","Waiting for idle","Idle frequency active","Frequency policy stopped","Stopping for power"};
  const unsigned r=get(&reason);return iq4_l10n_copy_70(b,n,r<10?names[r]:"Unavailable");}
 Guard lock(true);if(!lock.acquired)return iq4_l10n_copy_70(b,n,"Busy");
 Text o(b,n);
 if(field==6){o.integer(iq4_dvfs_native_bound_117());o.add(" / 7");return b;}
 if(field==7){o.integer(backend.error);o.add(" / ");if(backend.os_error<0)o.add("-");o.integer(backend.os_error<0?-(int64_t)backend.os_error:backend.os_error);return b;}
 if(!backend.observed_valid)return iq4_l10n_copy_70(b,n,"Unavailable");
 const Iq4PowerPolicySnapshot117 &visible=backend.observed;
 switch(field){
 case 2:for(unsigned i=0;i<visible.frequency_count;++i){if(i)o.add(" / ");o.integer(visible.frequencies_khz[i]);}o.add(" kHz");break;
 case 3:o.integer((backend.snapshot_valid?backend.original.visible_khz:visible.visible_khz)/1000);o.add(" / ");if(backend.low_request_khz)o.integer(backend.low_request_khz/1000);else{o.add("-");}o.add(" MHz");break;
 case 4:o.integer(backend.last_visible_khz/1000);o.add(" / ");o.integer(backend.last_policy_khz/1000);o.add(" / ");o.integer(backend.last_hardware_khz/1000);o.add(" MHz");break;
 case 5:o.integer(down_count);o.add(" / ");o.integer(boost_count);break;
 case 8:o.integer(get(&refs));o.add(" / ");o.integer(cpu/10);o.add(".");o.integer(cpu%10);o.add("%");break;
 default:break;
 }return b;
}
