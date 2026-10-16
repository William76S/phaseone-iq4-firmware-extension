#define IQ4_POWER_HOST116
#include "runtime.cpp"
#include <cassert>
#include <cstdio>
#include <stdexcept>
static uint64_t fake_ns=1000000000;
static void *(*entry)(void*);
static unsigned launches,joins,reads,waits,wakes;
static int launch_ok=1,join_ok=1,pins_ok=1;
static unsigned auto_stop,quiesce_during_sample,spurious;
extern "C" uint64_t iq4_standby_trace_clock_99(){return fake_ns;}
extern "C" int power116_host_launch(uint64_t *t,void *(*f)(void*),void*){++launches;if(!launch_ok)return 0;*t=42;entry=f;return 1;}
extern "C" int power116_host_join(uint64_t t){assert(t==42&&get(&done));++joins;return join_ok;}
extern "C" int power116_host_pins(){return pins_ok;}
extern "C" void power116_host_wait(uint32_t*,uint32_t){++waits;if(spurious){--spurious;return;}fake_ns+=1000000000;}
extern "C" void power116_host_wake(uint32_t*){++wakes;}
extern "C" void iq4_power_telemetry_reset_116(Iq4PowerTelemetryState116*p){memset(p,0,sizeof*p);}
extern "C" void iq4_power_telemetry_sample_116(Iq4PowerTelemetryState116*,Iq4PowerTelemetry116*p){
 ++reads;*p={};p->cpu_busy_permille=123;p->process_core_permille=456;
 p->scaling_khz.value=1199999;p->cpuinfo_khz.result={1,2};strcpy(p->governor.value,"userspace");
 for(auto&t:p->thermal)t.result=t.type.result={1,2};
 fake_ns+=1000000;
 if(quiesce_during_sample)iq4_power_quiesce_116();
 if(auto_stop&&reads==auto_stop)iq4_power_stop_116();
}
extern "C" int iq4_power_activity_observe_116(Iq4PowerActivity116*p){*p={};p->valid=63;return 1;}
extern "C" char *iq4_l10n_copy_70(char*b,int32_t n,const char*s){if(n>0)snprintf(b,(size_t)n,"%s",s);return b;}
static void reset(){state=stop=closed=live=done=created=control=publication=0;capture_active=0;capture_calls=draws=thread=0;summary={};baseline={};dropped=0;fake_ns=1000000000;entry=nullptr;launches=joins=reads=waits=wakes=0;launch_ok=join_ok=pins_ok=1;auto_stop=quiesce_during_sample=spurious=0;}
int main(){
 reset();assert(!iq4_power_state_116()&&!reads&&!launches);char b[128];
 iq4_power_value_116(0,b,sizeof b);assert(!strcmp(b,"Not started"));
 // No sampling on startup, menu read, stop, or native capture markers.
 {Iq4PowerCaptureScope116 x;assert(capture_active==1);}assert(!capture_active&&!reads);
 try{Iq4PowerCaptureScope116 x;throw std::runtime_error("native");}catch(...){}assert(!capture_active&&capture_calls==2);
 iq4_power_lv_draw_116();assert(!draws);
 assert(iq4_power_start_116()==1&&launches==1&&!reads);assert(!iq4_power_start_116());
 // Stop before thread entry never reads proc/sysfs.
 iq4_power_stop_116();entry(nullptr);assert(!reads&&!live&&done&&state==2);
 assert(iq4_power_start_116()&&joins==1);auto_stop=2;entry(nullptr);
 assert(reads==2&&state==2&&done&&!live);
 iq4_power_value_116(2,b,sizeof b);assert(!strcmp(b,"12.3% / 12.3%"));
 iq4_power_value_116(15,b,sizeof b);assert(strstr(b,"Unavailable")&&strstr(b,"1/2"));
 iq4_power_value_116(18,b,sizeof b);assert(!strcmp(b,"12.3%"));
 // No periodic wake or collection remains after the bounded worker exits.
 unsigned oldreads=reads;for(int i=0;i<10;++i)iq4_power_value_116(1,b,sizeof b);assert(reads==oldreads);
 reset();assert(iq4_power_start_116());spurious=4;entry(nullptr);assert(reads==180&&state==3&&waits>=180);
 // Cancellation during a read keeps at most that in-flight observation, then
 // exits; never resumes because the shutdown request was later canceled.
 reset();assert(iq4_power_start_116());quiesce_during_sample=1;entry(nullptr);assert(reads==1&&state==5&&!live&&!iq4_power_start_116());
 reset();pins_ok=0;assert(!iq4_power_start_116()&&!launches&&!reads&&state==4);
 reset();launch_ok=0;assert(!iq4_power_start_116()&&!live&&done&&state==4);
 reset();assert(iq4_power_start_116());iq4_power_stop_116();entry(nullptr);join_ok=0;assert(!iq4_power_start_116()&&created&&state==4);
 reset();assert(iq4_power_start_116());fake_ns=0;entry(nullptr);assert(state==4&&!reads);
 puts("power runtime: default off, scope exceptions, cancel/start, deadline, no idle timer, source errors PASS");
}
