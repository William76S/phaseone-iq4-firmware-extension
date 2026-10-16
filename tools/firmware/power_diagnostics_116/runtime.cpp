#include "runtime.h"
#include "telemetry.h"
#include "activity.h"
#include "../localization_70/localization.h"
#include <stddef.h>
#include <string.h>
#ifndef IQ4_POWER_HOST116
#include "../f4_native_source_02/thread_calls.h"
#include "../native_runtime_01/self_read.h"
#endif
extern "C" uint64_t iq4_standby_trace_clock_99(void);
namespace {
template<class T> T get(const T *p){return __atomic_load_n(p,__ATOMIC_ACQUIRE);}
template<class T> void put(T *p,T v){__atomic_store_n(p,v,__ATOMIC_RELEASE);}
static uint32_t state,stop,closed,live,done,created,control,publication;
static uint32_t capture_active;
static uint64_t capture_calls,draws,thread;
struct Summary {
 Iq4PowerTelemetry116 last;
 Iq4PowerActivity116 activity;
 uint32_t samples,cpu_count,cpu_peak,app_peak,overhead_peak_us,capture_now,lv_draws;
 uint32_t frequency_count;
 uint64_t cpu_sum,app_sum,frequency_min,frequency_max,captures,elapsed_ms;
};
static Summary summary;
static Iq4PowerTelemetryState116 baseline;
static uint32_t dropped;
#ifdef IQ4_POWER_HOST116
extern "C" int power116_host_launch(uint64_t*,void *(*)(void*),void*);
extern "C" int power116_host_join(uint64_t);
extern "C" void power116_host_wait(uint32_t*,uint32_t);
extern "C" void power116_host_wake(uint32_t*);
extern "C" int power116_host_pins(void);
static int pins(){return power116_host_pins();}
static int launch(void *(*fn)(void*)){return power116_host_launch(&thread,fn,nullptr);}
static int join(){return power116_host_join(thread);}
static void wait(){power116_host_wait(&stop,0);}
static void wake(){power116_host_wake(&stop);}
#else
static int pins(){return iq4_f4_thread_pins_02(iq4_native_self_read_01,nullptr);}
static int launch(void *(*fn)(void*)){int rc=-1;return iq4_f4_thread_create_02(&thread,fn,nullptr,&rc)&&!rc;}
static int join(){int rc=-1;void *v=nullptr;return iq4_f4_thread_join_02(thread,&v,&rc)&&!rc;}
static long futex(unsigned op,const void *timeout){
 register long x8 __asm__("x8")=98,x0 __asm__("x0")=(long)&stop;
 register long x1 __asm__("x1")=op,x2 __asm__("x2")=op==129?1:0;
 register long x3 __asm__("x3")=(long)timeout,x4 __asm__("x4")=0,x5 __asm__("x5")=0;
 __asm__ volatile("svc 0":"+r"(x0):"r"(x8),"r"(x1),"r"(x2),"r"(x3),"r"(x4),"r"(x5):"memory","cc");return x0;
}
static void wait(){const int64_t timeout[2]={1,0};(void)futex(128,timeout);}
static void wake(){(void)futex(129,nullptr);}
#endif
static uint64_t now(){return iq4_standby_trace_clock_99();}
static void publish(const Summary &s){
 if(__atomic_exchange_n(&publication,1u,__ATOMIC_ACQUIRE)){__atomic_add_fetch(&dropped,1u,__ATOMIC_RELAXED);return;}
 summary=s;put(&publication,0u);
}
static bool snapshot(Summary &s){
 if(__atomic_exchange_n(&publication,1u,__ATOMIC_ACQUIRE))return false;
 s=summary;put(&publication,0u);return true;
}
static void *worker(void*){
 Summary s{};const uint64_t begin=now();
 const uint64_t initial_capture=get(&capture_calls);uint64_t previous_draw=get(&draws);
 uint64_t next=begin;
 unsigned terminal=2;
 if(!begin){terminal=4;goto finished;}
 while(!get(&stop)&&!get(&closed)){
  const uint64_t before=now();
  if(!before||before<begin){terminal=4;break;}
  if(before-begin>=UINT64_C(180000000000)||s.samples>=180){terminal=3;break;}
  /* A spurious/interrupted futex must not turn the sampler into a busy loop.
   * Recheck the monotonic cadence before any filesystem read. */
  if(before<next){wait();continue;}
  next=before+UINT64_C(1000000000);
  iq4_power_telemetry_sample_116(&baseline,&s.last);
  iq4_power_activity_observe_116(&s.activity);
  s.capture_now=get(&capture_active);s.captures=get(&capture_calls)-initial_capture;
  {const uint64_t current=get(&draws);s.lv_draws=(uint32_t)(current-previous_draw);previous_draw=current;}
  const uint64_t after=now();
  if(!after||after<before){terminal=4;break;}
  s.elapsed_ms=(after-begin)/1000000;
  const uint64_t cost=(after-before)/1000;
  if(cost>s.overhead_peak_us)s.overhead_peak_us=cost>UINT32_MAX?UINT32_MAX:(uint32_t)cost;
  ++s.samples;
  if(s.last.cpu_interval.status==IQ4_TELEM_OK_116){
   ++s.cpu_count;s.cpu_sum+=s.last.cpu_busy_permille;
   if(s.last.cpu_busy_permille>s.cpu_peak)s.cpu_peak=s.last.cpu_busy_permille;
  }
  if(s.last.process_interval.status==IQ4_TELEM_OK_116){
   s.app_sum+=s.last.process_core_permille;
   if(s.last.process_core_permille>s.app_peak)s.app_peak=s.last.process_core_permille;
  }
  if(s.last.scaling_khz.result.status==IQ4_TELEM_OK_116){
   const uint64_t f=s.last.scaling_khz.value;
   if(!s.frequency_count||f<s.frequency_min)s.frequency_min=f;
   if(!s.frequency_count||f>s.frequency_max)s.frequency_max=f;
   ++s.frequency_count;
  }
  publish(s);
 }
finished:
 put(&live,0u);put(&state,get(&closed)?5u:terminal);put(&done,1u);return nullptr;
}
struct Text {
 char *b;size_t n,at;
 Text(char *p,int32_t z):b(p),n(z>0?(size_t)z:0),at(0){if(n)b[0]=0;}
 void add(const char *s){if(!n)return;while(*s&&at+1<n)b[at++]=*s++;b[at]=0;}
 void integer(uint64_t v){char d[24];unsigned i=0;do{d[i++]=(char)('0'+v%10);v/=10;}while(v);while(i){char c[2]={d[--i],0};add(c);}}
 void percent(uint32_t p){integer(p/10);add(".");integer(p%10);add("%");}
};
static char *text(char *b,int32_t n,const char *s){return iq4_l10n_copy_70(b,n,s);}
static char *unavailable(char *b,int32_t n,const Iq4TelemetryResult116 &r){
 char t[96];iq4_l10n_copy_70(t,sizeof t,r.status==IQ4_TELEM_BASELINE_116?"Baseline sample":"Unavailable");
 Text out(b,n);out.add(t);out.add(" (");out.integer(r.status);out.add("/");out.integer(r.os_error<0?0:(uint32_t)r.os_error);out.add(")");return b;
}
}
extern "C" int iq4_power_start_116(){
 if(__atomic_exchange_n(&control,1u,__ATOMIC_ACQUIRE))return 0;
 if(get(&closed)||get(&live)||(get(&created)&&!get(&done))){put(&control,0u);return 0;}
 if(get(&created)){
  if(!join()){put(&state,4u);put(&control,0u);return 0;}
  put(&created,0u);
 }
 if(!pins()){put(&state,4u);put(&control,0u);return 0;}
 /* Only UI action can reset, after the former worker is fully joined. */
 iq4_power_telemetry_reset_116(&baseline);Summary fresh{};publish(fresh);put(&dropped,0u);
 put(&stop,0u);put(&done,0u);put(&live,1u);put(&state,1u);
 if(get(&closed)){put(&live,0u);put(&done,1u);put(&state,5u);put(&control,0u);return 0;}
 if(!launch(worker)){put(&live,0u);put(&done,1u);put(&state,4u);put(&control,0u);return 0;}
 put(&created,1u);put(&control,0u);return 1;
}
extern "C" void iq4_power_stop_116(){put(&stop,1u);if(get(&live))wake();}
extern "C" void iq4_power_quiesce_116(){put(&closed,1u);iq4_power_stop_116();}
extern "C" unsigned iq4_power_state_116(){return get(&state);}
extern "C" void iq4_power_capture_enter_116(){__atomic_add_fetch(&capture_active,1u,__ATOMIC_ACQ_REL);__atomic_add_fetch(&capture_calls,UINT64_C(1),__ATOMIC_RELAXED);}
extern "C" void iq4_power_capture_leave_116(){__atomic_sub_fetch(&capture_active,1u,__ATOMIC_ACQ_REL);}
extern "C" void iq4_power_lv_draw_116(){if(get(&live))__atomic_add_fetch(&draws,UINT64_C(1),__ATOMIC_RELAXED);}
extern "C" char *iq4_power_value_116(unsigned field,char *b,int32_t n){
 if(!b||n<=0)return (char*)"";
 if(field==0){const char *names[]={"Not started","Collecting","Stopped","Time limit reached","Unavailable","Stopping for power"};unsigned v=get(&state);return text(b,n,v<6?names[v]:"Unavailable");}
 Summary s{};if(!snapshot(s))return text(b,n,"Busy");
 if(!s.samples)return text(b,n,"No samples yet");
 Text o(b,n);
 switch(field){
 case 1:o.integer(s.samples);o.add(" / ");o.integer(s.elapsed_ms/1000);o.add("s");break;
 case 2:if(s.last.cpu_interval.status)return unavailable(b,n,s.last.cpu_interval);o.percent(s.last.cpu_busy_permille);o.add(" / ");o.percent(s.cpu_peak);break;
 case 3:if(s.last.process_interval.status)return unavailable(b,n,s.last.process_interval);o.percent(s.last.process_core_permille);o.add(" / ");o.percent(s.app_peak);break;
 case 4:if(s.last.scaling_khz.result.status)return unavailable(b,n,s.last.scaling_khz.result);o.integer(s.last.scaling_khz.value/1000);o.add(" MHz");break;
 case 5:if(s.last.governor.result.status)return unavailable(b,n,s.last.governor.result);o.add(s.last.governor.value);break;
 case 6:o.integer(s.capture_now);o.add(" / ");o.integer(s.captures);break;
 case 7:o.integer(s.lv_draws);break;
 case 8:if(!(s.activity.valid&IQ4_POWER_CARD116))return text(b,n,"Unavailable");o.integer(s.activity.card.receipts);o.add(" / ");o.integer(s.activity.card.actor);o.add(" / ");o.integer(s.activity.render.phase);break;
 case 9:if(!(s.activity.valid&IQ4_POWER_VIDEO116))return text(b,n,"Unavailable");return text(b,n,s.activity.video_actor?"Active or retained":"No movie owner");
 case 10:return text(b,n,s.activity.uncertain?"Ownership unknown":s.activity.busy||s.capture_now||s.lv_draws?"Work observed":"Observed idle only");
 case 11:{unsigned i=0;while(i<4&&(s.last.thermal[i].result.status||s.last.thermal[i].type.result.status))++i;
  if(i==4)return unavailable(b,n,s.last.thermal[0].result.status?s.last.thermal[0].result:s.last.thermal[0].type.result);
  o.add(s.last.thermal[i].type.value);o.add(" ");int64_t t=s.last.thermal[i].millidegrees_c;if(t<0){o.add("-");t=-t;}o.integer((uint64_t)t/1000);o.add(".");o.integer(((uint64_t)t%1000)/100);o.add(" C");break;}
 case 12:o.integer(s.overhead_peak_us/1000);o.add(".");o.integer((s.overhead_peak_us%1000)/100);o.add("ms / ");o.integer(get(&dropped));break;
 case 13:if(!s.frequency_count)return unavailable(b,n,s.last.scaling_khz.result);o.integer(s.frequency_min/1000);o.add(" / ");o.integer(s.frequency_max/1000);o.add(" MHz");break;
 case 14:if(s.last.driver.result.status)return unavailable(b,n,s.last.driver.result);o.add(s.last.driver.value);break;
 case 15:if(s.last.cpuinfo_khz.result.status)return unavailable(b,n,s.last.cpuinfo_khz.result);o.integer(s.last.cpuinfo_khz.value/1000);o.add(" MHz");break;
 case 16:if(!(s.activity.valid&IQ4_POWER_TETHER116))return text(b,n,"Unavailable");o.integer(s.activity.tether.pending);o.add(" / ");o.integer(s.activity.tether.worker);o.add(" / ");o.integer(s.activity.tether.transport);break;
 case 17:if(!(s.activity.valid&IQ4_POWER_DE116))return text(b,n,"Unavailable");o.integer(s.activity.de.workers);o.add(" / ");o.integer(s.activity.de.pending_second);o.add(" / ");o.integer(s.activity.de.full_leases+s.activity.de.preview_leases);break;
 case 18:if(!s.cpu_count)return unavailable(b,n,s.last.cpu_interval);o.percent((uint32_t)(s.cpu_sum/s.cpu_count));break;
 case 19:o.integer(s.activity.uncertain);break;
 default:return text(b,n,"");
 }
 return b;
}
