#include "backend.h"
#include <stddef.h>

extern "C" long iq4_f3_original_syscall_03(long,...);
extern "C" int *iq4_f3_original_errno_location_03(void);
namespace {
enum { OpenAt=56,Close=57,Read=63,Write=64,Nanosleep=101,AtCwd=-100,
       ReadFlags=0x80000,WriteFlags=0x80001,Eintr=4,Enoent=2,Enotdir=20,
       MaxKhz=10000000,MaxLatency=10000000,ReadAttempts=32,VerifyAttempts=3 };
struct Error {uint32_t code;int os;};
static Error ok(){return {0,0};}
static int os_error(){int *e=iq4_f3_original_errno_location_03();return e?*e:0;}
static Error io(){return {IQ4_POWER_BACKEND_IO117,os_error()};}
static void clear(void *p,size_t n){unsigned char *q=(unsigned char*)p;while(n--)*q++=0;}
static bool equal(const char *a,const char *b){while(*a&&*a==*b){++a;++b;}return *a==*b;}
static bool space(char c){return c==' '||c=='\t'||c=='\n'||c=='\r';}
static bool digit(char c){return c>='0'&&c<='9';}
static const char *base(uint32_t path){return path==1?"/sys/devices/system/cpu/cpufreq/policy0/":"/sys/devices/system/cpu/cpu0/cpufreq/";}
static void path_name(char *out,uint32_t p,const char *suffix){
 const char *b=base(p);while(*b)*out++=*b++;while(*suffix)*out++=*suffix++;*out=0;
}
static Error read_text(uint32_t p,const char *suffix,char *out,size_t cap){
 char name[128];path_name(name,p,suffix);out[0]=0;long fd=-1;
 for(unsigned i=0;i<4;++i){
  fd=iq4_f3_original_syscall_03(OpenAt,(long)AtCwd,name,(long)ReadFlags,0L);
  if(fd>=0)break;
  Error e=io();if(e.os!=Eintr||i==3)return e;
 }
 size_t used=0;Error result={IQ4_POWER_BACKEND_PARSE117,0};
 for(unsigned i=0;i<ReadAttempts;++i){
  char extra;bool full=used==cap-1;
  long n=iq4_f3_original_syscall_03(Read,fd,full?&extra:out+used,(long)(full?1:cap-1-used));
  if(n<0){result=io();if(result.os==Eintr)continue;break;}
  if(n==0){result=ok();break;}
  result={IQ4_POWER_BACKEND_PARSE117,0};
  if(full||(uint64_t)n>cap-1-used)break;
  bool nul=false;for(long j=0;j<n;++j)if(out[used+(size_t)j]==0)nul=true;
  used+=(size_t)n;if(nul)break;
 }
 out[used]=0;
 if(iq4_f3_original_syscall_03(Close,fd)<0&&!result.code)result=io();
 return result;
}
static bool number(const char *&p,uint32_t &v,uint32_t maximum){
 if(!digit(*p))return false;v=0;
 do{unsigned d=(unsigned)(*p++-'0');if(v>maximum/10||(v==maximum/10&&d>maximum%10))return false;v=v*10+d;}while(digit(*p));
 return true;
}
static Error read_number(uint32_t path,const char *suffix,uint32_t &v,uint32_t maximum=MaxKhz){
 char text[64];Error e=read_text(path,suffix,text,sizeof text);if(e.code)return e;
 const char *p=text;if(!number(p,v,maximum))return {IQ4_POWER_BACKEND_PARSE117,0};
 while(space(*p))++p;return *p?Error{IQ4_POWER_BACKEND_PARSE117,0}:ok();
}
static Error read_label(uint32_t path,const char *suffix,char *out,size_t size){
 Error e=read_text(path,suffix,out,size);if(e.code)return e;
 size_t n=0;while(out[n])++n;while(n&&space(out[n-1]))out[--n]=0;
 if(!n)return {IQ4_POWER_BACKEND_PARSE117,0};
 for(size_t i=0;i<n;++i)if((unsigned char)out[i]<33||(unsigned char)out[i]>126)return {IQ4_POWER_BACKEND_PARSE117,0};
 return ok();
}
static Error read_list(Iq4PowerPolicySnapshot117 &s){
 char text[1024];Error e=read_text(s.path,"scaling_available_frequencies",text,sizeof text);if(e.code)return e;
 const char *p=text;while(space(*p))++p;s.frequency_count=0;
 while(*p){
  uint32_t f;if(s.frequency_count==IQ4_POWER_BACKEND_MAX_FREQUENCIES117||!number(p,f,MaxKhz)||!f||(*p&&!space(*p)))return {IQ4_POWER_BACKEND_PARSE117,0};
  unsigned at=s.frequency_count;
  for(unsigned i=0;i<s.frequency_count;++i){if(s.frequencies_khz[i]==f)return {IQ4_POWER_BACKEND_PARSE117,0};if(f<s.frequencies_khz[i]){at=i;break;}}
  for(unsigned i=s.frequency_count;i>at;--i)s.frequencies_khz[i]=s.frequencies_khz[i-1];
  s.frequencies_khz[at]=f;++s.frequency_count;while(space(*p))++p;
 }
 return s.frequency_count?ok():Error{IQ4_POWER_BACKEND_PARSE117,0};
}
static Error read_cpus(Iq4PowerPolicySnapshot117 &s){
 char text[256];Error e=read_text(s.path,"related_cpus",text,sizeof text);if(e.code)return e;
 const char *p=text;s.related_cpus=0;while(space(*p))++p;
 while(*p){
  uint32_t cpu;if(!number(p,cpu,63)||(*p&&!space(*p)))return {IQ4_POWER_BACKEND_PARSE117,0};
  const uint64_t bit=UINT64_C(1)<<cpu;if(s.related_cpus&bit)return {IQ4_POWER_BACKEND_PARSE117,0};s.related_cpus|=bit;
  while(space(*p))++p;
 }
 return (s.related_cpus&1)?ok():Error{IQ4_POWER_BACKEND_UNSUPPORTED117,0};
}
static Error read_snapshot(uint32_t p,Iq4PowerPolicySnapshot117 &s){
 clear(&s,sizeof s);s.path=p;Error e;
 // Governor first makes fallback possible only when the selected policy does
 // not exist. Partial/malformed policy0 is never silently replaced by cpu0.
 if((e=read_label(p,"scaling_governor",s.governor,sizeof s.governor)).code)return e;
 if((e=read_label(p,"scaling_driver",s.driver,sizeof s.driver)).code)return e;
 if((e=read_number(p,"scaling_min_freq",s.policy_min_khz)).code)return e;
 if((e=read_number(p,"scaling_max_freq",s.policy_max_khz)).code)return e;
 if((e=read_number(p,"cpuinfo_min_freq",s.cpuinfo_min_khz)).code)return e;
 if((e=read_number(p,"cpuinfo_max_freq",s.cpuinfo_max_khz)).code)return e;
 if((e=read_number(p,"cpuinfo_transition_latency",s.transition_latency_ns,MaxLatency)).code)return e;
 if((e=read_list(s)).code)return e;
 if((e=read_cpus(s)).code)return e;
 if((e=read_number(p,"scaling_setspeed",s.visible_khz)).code)return e;
 if((e=read_number(p,"scaling_cur_freq",s.policy_khz)).code)return e;
 return read_number(p,"cpuinfo_cur_freq",s.hardware_khz);
}
static bool policy_absent(uint32_t p){
 static const char *const names[]={"scaling_governor","scaling_driver","scaling_min_freq","scaling_max_freq",
  "cpuinfo_min_freq","cpuinfo_max_freq","cpuinfo_transition_latency","scaling_available_frequencies",
  "related_cpus","scaling_setspeed","scaling_cur_freq","cpuinfo_cur_freq"};
 for(const char *name:names){char text[2];Error e=read_text(p,name,text,sizeof text);
  if(e.code!=IQ4_POWER_BACKEND_IO117||(e.os!=Enoent&&e.os!=Enotdir))return false;
 }
 return true;
}
static bool sane(const Iq4PowerPolicySnapshot117 &s){
 if(!equal(s.governor,"userspace")||!s.driver[0]||!s.policy_min_khz||!s.cpuinfo_min_khz||
    s.cpuinfo_min_khz>s.policy_min_khz||s.policy_min_khz>s.policy_max_khz||
    s.policy_max_khz>s.cpuinfo_max_khz||s.visible_khz<s.policy_min_khz||
    s.visible_khz>s.policy_max_khz||!s.policy_khz||!s.hardware_khz)return false;
 // Accept the observed downward PLL rounding without treating arbitrary or
 // apparently boosted reports as evidence for a controllable stable policy.
 const uint32_t margin=s.visible_khz/100<1000?1000:s.visible_khz/100;
 if((uint64_t)s.policy_khz*2<s.visible_khz||(uint64_t)s.hardware_khz*2<s.visible_khz||
    s.policy_khz>s.visible_khz+margin||s.hardware_khz>s.visible_khz+margin)return false;
 for(unsigned i=0;i<s.frequency_count;++i)
  if(s.frequencies_khz[i]<s.cpuinfo_min_khz||s.frequencies_khz[i]>s.cpuinfo_max_khz)return false;
 return true;
}
static bool metadata(const Iq4PowerPolicySnapshot117 &a,const Iq4PowerPolicySnapshot117 &b){
 if(a.path!=b.path||a.frequency_count!=b.frequency_count||a.policy_min_khz!=b.policy_min_khz||
    a.policy_max_khz!=b.policy_max_khz||a.cpuinfo_min_khz!=b.cpuinfo_min_khz||a.cpuinfo_max_khz!=b.cpuinfo_max_khz||
    a.transition_latency_ns!=b.transition_latency_ns||a.related_cpus!=b.related_cpus||
    !equal(a.driver,b.driver)||!equal(a.governor,b.governor))return false;
 for(unsigned i=0;i<a.frequency_count;++i)if(a.frequencies_khz[i]!=b.frequencies_khz[i])return false;
 return true;
}
static uint32_t tolerance(uint32_t reference){const uint32_t t=reference/100;return t<1000?1000:t;}
static bool near(uint32_t value,uint32_t reference){return value&&((value>reference?value-reference:reference-value)<=tolerance(reference));}
static bool original_actual(const Iq4PowerBackend117 &b,const Iq4PowerPolicySnapshot117 &s){
 const bool visible=near(s.visible_khz,b.original.visible_khz)||s.visible_khz==b.restore_opp_khz||near(s.visible_khz,b.original.hardware_khz);
 const bool policy=near(s.policy_khz,b.original.policy_khz)||s.policy_khz==b.restore_opp_khz||near(s.policy_khz,b.original.hardware_khz);
 return visible&&policy&&near(s.hardware_khz,b.original.hardware_khz);
}
static uint32_t level_expected_hardware(const Iq4PowerBackend117 &b,uint32_t level){
 // This table is the clock driver's nominal OPP domain. Calibrate its PLL
 // scaling with the admitted work OPP and hardware report; do not invent a
 // frequency or accept a broad half-to-full interval for every lower request.
 return (uint32_t)(((uint64_t)b.level_request_khz[level]*b.original.hardware_khz+b.restore_opp_khz/2)/b.restore_opp_khz);
}
static uint32_t distance(uint32_t a,uint32_t b){return a>b?a-b:b-a;}
static bool level_hardware(const Iq4PowerBackend117 &b,const Iq4PowerPolicySnapshot117 &s,uint32_t level){
 if(level>=b.level_count)return false;
 const uint32_t expected=level_expected_hardware(b,level);
 if(!near(s.hardware_khz,expected)||s.hardware_khz>=b.original.hardware_khz||
    b.original.hardware_khz-s.hardware_khz<=tolerance(b.original.hardware_khz)||
    (b.level_hardware_khz[level]&&!near(s.hardware_khz,b.level_hardware_khz[level])))return false;
 // In unusually dense tables the 1% windows can overlap. A readback must be
 // unambiguously closest to this target, never another OPP or the work tier.
 const uint32_t d=distance(s.hardware_khz,expected);
 if(distance(s.hardware_khz,b.original.hardware_khz)<=d)return false;
 for(unsigned i=0;i<b.level_count;++i)
  if(i!=level&&distance(s.hardware_khz,level_expected_hardware(b,i))<=d)return false;
 return true;
}
static bool level_actual(const Iq4PowerBackend117 &b,const Iq4PowerPolicySnapshot117 &s,uint32_t level){
 if(level==IQ4_POWER_BACKEND_WORK_LEVEL117)return original_actual(b,s);
 if(!level_hardware(b,s,level))return false;
 const uint32_t request=b.level_request_khz[level];
 return (s.visible_khz==request||near(s.visible_khz,s.hardware_khz))&&
        (s.policy_khz==request||near(s.policy_khz,s.hardware_khz));
}
static void observed(Iq4PowerBackend117 &b,const Iq4PowerPolicySnapshot117 &s){
 b.observed=s;b.observed_valid=1;b.last_visible_khz=s.visible_khz;b.last_policy_khz=s.policy_khz;b.last_hardware_khz=s.hardware_khz;
}
static bool known_visible(const Iq4PowerBackend117 &b,const Iq4PowerPolicySnapshot117 &s,uint32_t level){
 if(level==IQ4_POWER_BACKEND_WORK_LEVEL117)
  return near(s.visible_khz,b.original.visible_khz)||s.visible_khz==b.restore_opp_khz||near(s.visible_khz,b.original.hardware_khz);
 if(level>=b.level_count)return false;
 return s.visible_khz==b.level_request_khz[level]||
  (level_hardware(b,s,level)&&near(s.visible_khz,s.hardware_khz))||
  (b.level_hardware_khz[level]&&near(s.visible_khz,b.level_hardware_khz[level]));
}
static void fail(Iq4PowerBackend117 &b,Error e,bool external=false){
 b.disabled=1;b.error=e.code;b.os_error=e.os;
 b.status=external?IQ4_POWER_BACKEND_EXTERNAL117:IQ4_POWER_BACKEND_DISABLED117;
}
static bool wait_transition(Iq4PowerBackend117 &b){
 const int64_t ns=b.original.transition_latency_ns<1000000?1000000:b.original.transition_latency_ns;
 const int64_t delay[2]={0,ns};
 // One bounded sleep, not an unbounded EINTR retry. An interrupt fails this
 // transaction so a caller's power/shutdown event is never concealed.
 if(iq4_f3_original_syscall_03(Nanosleep,delay,(void*)nullptr)<0){fail(b,io());return false;}return true;
}
static bool owned_read(Iq4PowerBackend117 &b,Iq4PowerPolicySnapshot117 &s,bool allow_original){
 Error e=read_snapshot(b.original.path,s);if(e.code){fail(b,e);return false;}observed(b,s);
 const bool current=known_visible(b,s,b.active_level);
 const bool previous=b.transition_pending&&known_visible(b,s,b.previous_level);
 if(!metadata(b.original,s)||(!current&&!previous&&!(allow_original&&known_visible(b,s,IQ4_POWER_BACKEND_WORK_LEVEL117)))){
  fail(b,{IQ4_POWER_BACKEND_CHANGED117,0},true);return false;
 }
 return true;
}
static Error write_request(Iq4PowerBackend117 &b,uint32_t value){
 if(!value||value>b.original.visible_khz||value<b.original.policy_min_khz||value>b.original.policy_max_khz)
  return {IQ4_POWER_BACKEND_UNSUPPORTED117,0};
 char name[128];path_name(name,b.original.path,"scaling_setspeed");
 char text[16],digits[12];unsigned n=0,count=0;uint32_t rest=value;
 do{digits[count++]=(char)('0'+rest%10);rest/=10;}while(rest);
 while(count)text[n++]=digits[--count];text[n++]='\n';
 long fd=iq4_f3_original_syscall_03(OpenAt,(long)AtCwd,name,(long)WriteFlags,0L);
 if(fd<0)return {IQ4_POWER_BACKEND_WRITE117,os_error()};
 // Sysfs requires a single complete decimal transaction. Never append a short
 // write or repeat an EINTR write whose side effects cannot be established.
 b.restore_needed=1;++b.writes;
 long result=iq4_f3_original_syscall_03(Write,fd,text,(long)n);
 Error e=result==(long)n?ok():Error{IQ4_POWER_BACKEND_WRITE117,result<0?os_error():0};
 if(iq4_f3_original_syscall_03(Close,fd)<0&&!e.code)e={IQ4_POWER_BACKEND_WRITE117,os_error()};
 return e;
}
static bool verify(Iq4PowerBackend117 &b,uint32_t level,uint32_t previous){
 for(unsigned attempt=0;attempt<VerifyAttempts;++attempt){
  Iq4PowerPolicySnapshot117 s{};Error e=read_snapshot(b.original.path,s);
  if(e.code){fail(b,e);return false;}observed(b,s);
  const bool earlier=b.transition_pending&&known_visible(b,s,b.previous_level);
  if(!metadata(b.original,s)||(!known_visible(b,s,level)&&!known_visible(b,s,previous)&&!earlier)){
   fail(b,{IQ4_POWER_BACKEND_CHANGED117,0},true);return false;
  }
  if(level_actual(b,s,level)){
   b.active_level=level;b.transition_pending=0;b.previous_level=IQ4_POWER_BACKEND_WORK_LEVEL117;
   if(level!=IQ4_POWER_BACKEND_WORK_LEVEL117){
    b.expected_request_khz=b.level_request_khz[level];
    b.level_policy_khz[level]=s.policy_khz;
    /* Keep the first accepted measurement as the reference. Comparing
     * only adjacent samples allows repeated small steps to hide drift. */
    if(!b.level_hardware_khz[level])b.level_hardware_khz[level]=s.hardware_khz;
    if(level==0){b.low_policy_khz=s.policy_khz;b.low_hardware_khz=s.hardware_khz;}
    b.status=IQ4_POWER_BACKEND_LOW117;
   }else{
    b.expected_request_khz=b.original.visible_khz;b.restore_needed=0;
    b.status=b.disabled?IQ4_POWER_BACKEND_DISABLED117:IQ4_POWER_BACKEND_READY117;
   }
   return true;
  }
  if(attempt+1<VerifyAttempts&&!wait_transition(b))return false;
 }
 fail(b,{IQ4_POWER_BACKEND_VERIFY117,0});return false;
}
static int restore(Iq4PowerBackend117 &b){
 if(!b.snapshot_valid)return 0;
 if(b.status==IQ4_POWER_BACKEND_EXTERNAL117||b.restore_attempted)return 0;
 // An unreadable precondition is also a failed restoration. Latch before the
 // first read so later callbacks cannot silently turn it into repeated tries.
 if(b.restore_needed)b.restore_attempted=1;
 Iq4PowerPolicySnapshot117 s{};
 if(!owned_read(b,s,true)){
  if(b.status!=IQ4_POWER_BACKEND_EXTERNAL117)b.status=IQ4_POWER_BACKEND_RESTORE_FAILED117;
  return 0;
 }
 // A failed lower transaction may not yet be visible. Reassert work once to
 // supersede that potential late request, even if hardware still reads work.
 const bool pending_lower=b.transition_pending&&b.active_level!=IQ4_POWER_BACKEND_WORK_LEVEL117;
 if(original_actual(b,s)&&!pending_lower){
  b.expected_request_khz=b.original.visible_khz;b.restore_needed=0;
  b.active_level=IQ4_POWER_BACKEND_WORK_LEVEL117;b.previous_level=IQ4_POWER_BACKEND_WORK_LEVEL117;b.transition_pending=0;
  b.restore_attempted=0;
  b.status=b.disabled?IQ4_POWER_BACKEND_DISABLED117:IQ4_POWER_BACKEND_READY117;return 1;
 }
 if(!b.restore_needed){fail(b,{IQ4_POWER_BACKEND_VERIFY117,0});return 0;}
 const uint32_t previous=b.active_level;
 // A second complete read brackets the last ownership decision before write.
 if(!owned_read(b,s,true)){
  if(b.status!=IQ4_POWER_BACKEND_EXTERNAL117)b.status=IQ4_POWER_BACKEND_RESTORE_FAILED117;
  return 0;
 }
 Error e=write_request(b,b.original.visible_khz);
 // A previous downshift may still be in flight. Reading the old work
 // frequency cannot confirm a restore whose write or close failed.
 const bool valid=!e.code&&verify(b,IQ4_POWER_BACKEND_WORK_LEVEL117,previous);
 if(!e.code&&valid){b.restore_attempted=0;return 1;}
 if(e.code&&b.status!=IQ4_POWER_BACKEND_EXTERNAL117)fail(b,e);
 if(b.status!=IQ4_POWER_BACKEND_EXTERNAL117)b.status=IQ4_POWER_BACKEND_RESTORE_FAILED117;
 b.disabled=1;if(!b.error)b.error=IQ4_POWER_BACKEND_RESTORE117;return 0;
}
} // namespace

extern "C" void iq4_power_backend_init_117(Iq4PowerBackend117 *b){
 if(b){clear(b,sizeof *b);b->active_level=IQ4_POWER_BACKEND_WORK_LEVEL117;b->previous_level=IQ4_POWER_BACKEND_WORK_LEVEL117;}
}
extern "C" int iq4_power_backend_prepare_117(Iq4PowerBackend117 *b){
 if(!b||b->snapshot_valid||b->restore_needed||b->status!=IQ4_POWER_BACKEND_EMPTY117)return 0;
 Iq4PowerPolicySnapshot117 first{},second{};Error e=read_snapshot(1,first);
 // A partially present policy is an error. Legacy fallback is permitted only
 // when every fixed attribute of policy0 is absent.
 if(e.code==IQ4_POWER_BACKEND_IO117&&(e.os==Enoent||e.os==Enotdir)&&!first.governor[0]&&policy_absent(1))e=read_snapshot(2,first);
 if(e.code){fail(*b,e);return 0;}
 observed(*b,first);
 if(!sane(first)){fail(*b,{IQ4_POWER_BACKEND_UNSUPPORTED117,0});return 0;}
 uint32_t low=0,restore_opp=0;
 for(unsigned i=0;i<first.frequency_count;++i){const uint32_t f=first.frequencies_khz[i];
  if(f<first.visible_khz&&f>=first.policy_min_khz&&f<=first.policy_max_khz&&(uint64_t)f*2>=first.visible_khz)low=f;
  if(!restore_opp&&f>=first.visible_khz&&f>=first.policy_min_khz&&f<=first.policy_max_khz)restore_opp=f;
 }
 if(!low||!restore_opp){fail(*b,{IQ4_POWER_BACKEND_UNSUPPORTED117,0});return 0;}
 e=read_snapshot(first.path,second);
 if(e.code){fail(*b,e);return 0;}
 observed(*b,second);
 if(!sane(second)){fail(*b,{IQ4_POWER_BACKEND_UNSUPPORTED117,0});return 0;}
 if(!metadata(first,second)||first.visible_khz!=second.visible_khz||
    !near(second.policy_khz,first.policy_khz)||!near(second.hardware_khz,first.hardware_khz)){
  fail(*b,{IQ4_POWER_BACKEND_CHANGED117,0},true);return 0;
 }
 b->original=first;b->snapshot_valid=1;b->low_request_khz=low;b->restore_opp_khz=restore_opp;
 // Start at the previous conservative tier; deeper requests must come from
 // the same admitted table/bounds and remain at least one quarter of visible.
 for(unsigned i=first.frequency_count;i>0;--i){const uint32_t f=first.frequencies_khz[i-1];
  if(f<=low&&f>=first.policy_min_khz&&f<=first.policy_max_khz&&(uint64_t)f*4>=first.visible_khz)
   b->level_request_khz[b->level_count++]=f;
 }
 b->active_level=IQ4_POWER_BACKEND_WORK_LEVEL117;b->previous_level=IQ4_POWER_BACKEND_WORK_LEVEL117;
 b->expected_request_khz=first.visible_khz;observed(*b,second);
 e=write_request(*b,first.visible_khz);
 const bool valid=verify(*b,IQ4_POWER_BACKEND_WORK_LEVEL117,IQ4_POWER_BACKEND_WORK_LEVEL117);
 if(!e.code&&valid){b->status=IQ4_POWER_BACKEND_READY117;return 1;}
 if(e.code&&b->status!=IQ4_POWER_BACKEND_EXTERNAL117)fail(*b,e);
 if(b->restore_needed&&b->status!=IQ4_POWER_BACKEND_EXTERNAL117)(void)restore(*b);
 return 0;
}
extern "C" int iq4_power_backend_check_117(Iq4PowerBackend117 *b){
 if(!b||!b->snapshot_valid||b->disabled)return 0;
 Iq4PowerPolicySnapshot117 s{};if(!owned_read(*b,s,false))return 0;
 const bool valid=level_actual(*b,s,b->active_level);
 if(!valid){fail(*b,{IQ4_POWER_BACKEND_VERIFY117,0});return 0;}return 1;
}
extern "C" int iq4_power_backend_set_level_117(Iq4PowerBackend117 *b,uint32_t level){
 if(!b||b->disabled||!b->snapshot_valid||level>=b->level_count)return 0;
 if(b->status!=IQ4_POWER_BACKEND_READY117&&b->status!=IQ4_POWER_BACKEND_LOW117)return 0;
 if(!iq4_power_backend_check_117(b))return 0;
 if(b->active_level==level)return 1;
 Iq4PowerPolicySnapshot117 s{};if(!owned_read(*b,s,false))return 0;
 if(!level_actual(*b,s,b->active_level)){fail(*b,{IQ4_POWER_BACKEND_VERIFY117,0});return 0;}
 const uint32_t previous=b->active_level;
 b->previous_level=previous;b->transition_pending=1;b->active_level=level;
 b->expected_request_khz=b->level_request_khz[level];b->restore_attempted=0;
 Error e=write_request(*b,b->level_request_khz[level]);
 const bool valid=verify(*b,level,previous);
 if(!e.code&&valid)return 1;
 if(e.code&&b->status!=IQ4_POWER_BACKEND_EXTERNAL117)fail(*b,e);
 if(b->restore_needed&&b->status!=IQ4_POWER_BACKEND_EXTERNAL117)(void)restore(*b);
 return 0;
}
extern "C" int iq4_power_backend_set_low_117(Iq4PowerBackend117 *b){return iq4_power_backend_set_level_117(b,0);}
extern "C" int iq4_power_backend_restore_117(Iq4PowerBackend117 *b){return b?restore(*b):0;}
