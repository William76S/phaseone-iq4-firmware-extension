#include "backend.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <sstream>
#include <vector>

namespace {
struct File {std::string text;int open_error=0,read_error=0,close_error=0;unsigned interrupts=0;size_t chunk=0;};
struct Handle {std::string path;size_t offset;bool writing;};
std::map<std::string,File> files;
std::map<long,Handle> handles;
std::vector<uint32_t> requests;
const std::string policy="/sys/devices/system/cpu/cpufreq/policy0/",legacy="/sys/devices/system/cpu/cpu0/cpufreq/";
std::string selected=policy;
int mock_errno;long next_fd=20;
unsigned opens,reads,closes,sleeps;
unsigned delay_snapshots,pending_delay;
uint32_t pending_request,original_request,wrong_actual;
bool lock_frequency,fail_restore,short_write,write_eintr,write_error,close_write_error,sleep_error,alter_bounds_on_write;
bool change_actual_on_prepare,unknown_request_on_write;
std::string text(uint32_t n){return std::to_string(n)+"\n";}
void put(const char *suffix,const std::string &value){files[selected+suffix].text=value;}
void apply_request(uint32_t n){
 uint32_t nominal=n;
 if(n==original_request){uint32_t f,best=0;std::istringstream values(files[selected+"scaling_available_frequencies"].text);
  while(values>>f)if(f>=n&&(!best||f<best))best=f;
  if(best)nominal=best;
 }
 put("scaling_setspeed",text(nominal));put("scaling_cur_freq",text(nominal));
 if(lock_frequency||(fail_restore&&n==original_request))return;
 uint32_t actual=n==original_request?1066666:(uint32_t)(((uint64_t)n*8)/9);
 if(wrong_actual&&n!=original_request){actual=wrong_actual;wrong_actual=0;}
 if(change_actual_on_prepare&&n==original_request)actual=800000;
 put("cpuinfo_cur_freq",text(actual));
}
void setup(){
 assert(handles.empty());files.clear();requests.clear();selected=policy;
 opens=reads=closes=sleeps=0;delay_snapshots=pending_delay=pending_request=0;
 original_request=1066666;wrong_actual=0;mock_errno=0;
 lock_frequency=fail_restore=short_write=write_eintr=write_error=close_write_error=sleep_error=alter_bounds_on_write=false;
 change_actual_on_prepare=unknown_request_on_write=false;
 put("scaling_governor","userspace\n");put("scaling_driver","cpufreq-dt\n");
 put("scaling_min_freq","300000\n");put("scaling_max_freq","1200000\n");
 put("cpuinfo_min_freq","300000\n");put("cpuinfo_max_freq","1200000\n");
 put("cpuinfo_transition_latency","300000\n");
 put("scaling_available_frequencies","1200000 300000 800000 600000\n");
 put("related_cpus","0 1 2 3\n");put("scaling_setspeed",text(original_request));
 put("scaling_cur_freq","1066666\n");put("cpuinfo_cur_freq","1066666\n");
}
Iq4PowerBackend117 fresh(){Iq4PowerBackend117 b;iq4_power_backend_init_117(&b);return b;}
Iq4PowerBackend117 ready(){auto b=fresh();assert(iq4_power_backend_prepare_117(&b));assert(handles.empty());return b;}
void readback_and_rounding(){
 setup();auto b=ready();
 assert(requests==std::vector<uint32_t>{1066666});assert(b.low_request_khz==800000);
 assert(b.original.visible_khz==1066666&&b.original.hardware_khz==1066666);
 assert(b.observed_valid&&b.last_visible_khz==1200000&&b.last_policy_khz==1200000&&b.last_hardware_khz==1066666);
 assert(b.original.frequency_count==4&&b.original.related_cpus==15);
 assert(b.status==IQ4_POWER_BACKEND_READY117&&!b.restore_needed);
 assert(iq4_power_backend_check_117(&b));assert(iq4_power_backend_set_low_117(&b));
 assert(b.status==IQ4_POWER_BACKEND_LOW117&&b.restore_needed&&b.expected_request_khz==800000);
 assert(b.last_hardware_khz==711111);assert(iq4_power_backend_check_117(&b));
 // Stock cpuinfo_cur_freq can resynchronize policy->cur to hardware. This
 // changes both visible reads without changing the hidden userspace request.
 put("scaling_setspeed","711111\n");put("scaling_cur_freq","711111\n");
 assert(iq4_power_backend_check_117(&b));
 assert(iq4_power_backend_set_low_117(&b)&&requests.size()==2);
 assert(iq4_power_backend_restore_117(&b));assert(b.status==IQ4_POWER_BACKEND_READY117&&!b.restore_needed);
 assert(requests==std::vector<uint32_t>({1066666,800000,1066666}));
 assert(iq4_power_backend_restore_117(&b)&&requests.size()==3);
 assert(!iq4_power_backend_prepare_117(&b)); // Original snapshot cannot be overwritten.
 assert(iq4_power_backend_set_low_117(&b)&&iq4_power_backend_restore_117(&b));
 setup();original_request=1100000;put("scaling_setspeed",text(original_request));put("scaling_cur_freq",text(original_request));b=ready();
 assert(b.low_request_khz==800000&&iq4_power_backend_set_low_117(&b)&&iq4_power_backend_restore_117(&b));
 assert(requests.back()==1100000); // Restore the original visible input, not a guessed hidden request.
}
void setup_observed_table(){
 setup();put("scaling_min_freq","299999\n");put("cpuinfo_min_freq","299999\n");
 put("scaling_available_frequencies","299999 399999 599999 1199999\n");
}
void multiple_levels_and_rounding(){
 setup_observed_table();auto b=ready();
 assert(b.level_count==3&&b.level_request_khz[0]==599999&&b.level_request_khz[1]==399999&&b.level_request_khz[2]==299999);
 assert(b.active_level==IQ4_POWER_BACKEND_WORK_LEVEL117&&b.low_request_khz==599999);
 const unsigned sequence[]={0,1,2,1,0,2};
 for(unsigned level:sequence){
  const size_t before=requests.size();assert(iq4_power_backend_set_level_117(&b,level));
  assert(requests.size()==before+1&&requests.back()==b.level_request_khz[level]&&b.active_level==level);
  assert(b.level_hardware_khz[level]==b.level_request_khz[level]*8/9&&b.level_policy_khz[level]==b.level_request_khz[level]);
  assert(iq4_power_backend_check_117(&b));
  put("scaling_setspeed",text(b.level_hardware_khz[level]));put("scaling_cur_freq",text(b.level_hardware_khz[level]));
  assert(iq4_power_backend_check_117(&b));
  assert(iq4_power_backend_set_level_117(&b,level)&&requests.size()==before+1);
 }
 assert(b.low_hardware_khz==533332&&b.low_request_khz==599999);
 assert(iq4_power_backend_restore_117(&b)&&b.active_level==IQ4_POWER_BACKEND_WORK_LEVEL117&&!b.restore_needed);
 assert(b.level_hardware_khz[2]==266665); // No original-half floor rejects quarter-speed PLL rounding.
 const size_t before=requests.size();assert(!iq4_power_backend_set_level_117(&b,3)&&requests.size()==before&&!b.disabled);
 assert(!iq4_power_backend_set_level_117(&b,UINT32_MAX)&&requests.size()==before);
 assert(iq4_power_backend_set_low_117(&b)&&b.active_level==0&&iq4_power_backend_restore_117(&b));
 // The accepted per-level hardware value remains bound on later uses.
 assert(iq4_power_backend_set_level_117(&b,2));put("cpuinfo_cur_freq","280000\n");
 assert(!iq4_power_backend_check_117(&b)&&b.disabled);assert(iq4_power_backend_restore_117(&b));
}
void table_bounds_and_quarter_floor(){
 setup();put("scaling_available_frequencies","1200000 800000 600000 400000 300000 200000\n");
 put("cpuinfo_min_freq","200000\n");put("scaling_min_freq","200000\n");auto b=ready();
 assert(b.level_count==4&&b.level_request_khz[3]==300000); // 200 MHz is below quarter of initial visible.
 setup_observed_table();put("scaling_min_freq","399999\n");b=ready();
 assert(b.level_count==2&&b.level_request_khz[1]==399999);
 setup_observed_table();put("scaling_min_freq","599999\n");b=ready();assert(b.level_count==1);
}
void cross_level_faults_restore_original(){
 setup_observed_table();auto b=ready();assert(iq4_power_backend_set_level_117(&b,0));
 lock_frequency=true;assert(!iq4_power_backend_set_level_117(&b,1));
 assert(b.disabled&&b.restore_needed&&b.status==IQ4_POWER_BACKEND_RESTORE_FAILED117);
 assert(requests==std::vector<uint32_t>({1066666,599999,399999,1066666}));
 const size_t before=requests.size();assert(!iq4_power_backend_restore_117(&b)&&requests.size()==before);
 // A wrong target readback is rejected, even though lower than work frequency.
 setup_observed_table();b=ready();assert(iq4_power_backend_set_level_117(&b,0));wrong_actual=266665;
 assert(!iq4_power_backend_set_level_117(&b,1)&&b.disabled&&!b.restore_needed&&b.active_level==IQ4_POWER_BACKEND_WORK_LEVEL117);
 assert(requests.back()==1066666&&requests[requests.size()-2]==399999);
 // A legal but nonlinear/unexpected hardware result is conservatively refused.
 setup_observed_table();b=ready();wrong_actual=300000;
 assert(!iq4_power_backend_set_level_117(&b,2)&&b.disabled&&!b.restore_needed&&requests.back()==1066666);
 // Failed 600->400 write leaves 600 active; restoring work may itself be delayed.
 setup_observed_table();b=ready();assert(iq4_power_backend_set_level_117(&b,0));short_write=true;delay_snapshots=2;
 assert(!iq4_power_backend_set_level_117(&b,1));
 assert(b.disabled&&!b.restore_needed&&b.status==IQ4_POWER_BACKEND_DISABLED117&&b.active_level==IQ4_POWER_BACKEND_WORK_LEVEL117);
 assert(requests==std::vector<uint32_t>({1066666,599999,399999,1066666}));
 // A lower request delayed beyond verification cannot remain queued after
 // seeing the still-original hardware: restoration must supersede the request.
 setup_observed_table();b=ready();delay_snapshots=8;
 assert(!iq4_power_backend_set_level_117(&b,0)&&b.disabled&&!b.restore_needed);
 assert(requests==std::vector<uint32_t>({1066666,599999,1066666}));
 assert(pending_request==1066666);
 // Raising from the deepest tier is checked, too; a rejected raise restores work.
 setup_observed_table();b=ready();assert(iq4_power_backend_set_level_117(&b,2));wrong_actual=266665;
 assert(!iq4_power_backend_set_level_117(&b,0)&&b.disabled&&!b.restore_needed&&requests.back()==1066666);
 // An observed external tier change is never silently adopted or overwritten.
 setup_observed_table();b=ready();assert(iq4_power_backend_set_level_117(&b,0));
 put("scaling_setspeed","399999\n");put("scaling_cur_freq","399999\n");put("cpuinfo_cur_freq","355554\n");
 assert(!iq4_power_backend_set_level_117(&b,2)&&b.status==IQ4_POWER_BACKEND_EXTERNAL117&&requests.size()==2);
 assert(!iq4_power_backend_restore_117(&b)&&requests.size()==2);
 setup_observed_table();b=ready();assert(iq4_power_backend_set_level_117(&b,2));put("scaling_max_freq","599999\n");
 assert(!iq4_power_backend_set_level_117(&b,0)&&b.status==IQ4_POWER_BACKEND_EXTERNAL117&&requests.size()==2);
 assert(!iq4_power_backend_restore_117(&b)&&requests.size()==2);
}

void unsupported_observations_remain_visible(){
 setup();put("scaling_governor","performance\n");auto b=fresh();
 assert(!iq4_power_backend_prepare_117(&b)&&b.observed_valid&&!b.snapshot_valid&&!b.restore_needed&&requests.empty());
 assert(b.observed.frequency_count==4&&b.observed.visible_khz==1066666&&b.last_hardware_khz==1066666);
 assert(!iq4_power_backend_set_low_117(&b)&&!iq4_power_backend_restore_117(&b)&&requests.empty());
 setup();put("scaling_min_freq","1066666\n");b=fresh();
 assert(!iq4_power_backend_prepare_117(&b)&&b.observed_valid&&!b.snapshot_valid&&requests.empty());
 assert(b.observed.policy_min_khz==1066666&&b.observed.frequency_count==4);
}
void missing_and_fallback(){
 setup();std::vector<std::string> names;for(const auto &item:files)names.push_back(item.first);
 for(const auto &name:names){setup();files.erase(name);auto b=fresh();assert(!iq4_power_backend_prepare_117(&b));assert(requests.empty()&&handles.empty());}
 setup();auto original=files;files.clear();
 for(const auto &item:original)files[legacy+item.first.substr(policy.size())]=item.second;
 selected=legacy;auto b=ready();assert(b.original.path==2);assert(iq4_power_backend_set_low_117(&b)&&iq4_power_backend_restore_117(&b));
 setup();for(const auto &item:original)files[legacy+item.first.substr(policy.size())]=item.second;
 files.erase(policy+"scaling_governor");b=fresh();assert(!iq4_power_backend_prepare_117(&b)&&requests.empty());
 setup();files[policy+"scaling_governor"].open_error=13;b=fresh();
 assert(!iq4_power_backend_prepare_117(&b)&&b.os_error==13&&requests.empty());
}
void malformed_and_locked(){
 const char *bad_lists[]={"", "300000 300000 800000", "-300000 800000", "0 800000", "300000x 800000",
  "300000 18446744073709551616", "300000 1200001", "299999 800000", "800000\nJUNK", "300000 400000"};
 for(const char *list:bad_lists){setup();put("scaling_available_frequencies",list);auto b=fresh();assert(!iq4_power_backend_prepare_117(&b)&&requests.empty());}
 setup();std::string many;for(unsigned i=0;i<65;++i)many+=std::to_string(300000+i*10000)+" ";
 put("scaling_available_frequencies",many);auto b=fresh();assert(!iq4_power_backend_prepare_117(&b)&&requests.empty());
 setup();put("scaling_available_frequencies",std::string("300000\0 800000",14));b=fresh();assert(!iq4_power_backend_prepare_117(&b)&&requests.empty());
 setup();put("scaling_available_frequencies",std::string(2000,'1'));b=fresh();assert(!iq4_power_backend_prepare_117(&b)&&requests.empty());
 const std::pair<const char*,const char*> bad_numbers[]={
  {"scaling_setspeed","0"},{"scaling_setspeed","1300000"},{"scaling_setspeed","-1"},{"scaling_setspeed","1200000junk"},
  {"scaling_min_freq","1200000"},{"scaling_max_freq","700000"},{"cpuinfo_min_freq","400000"},
  {"cpuinfo_max_freq","800000"},{"scaling_cur_freq","0"},{"cpuinfo_cur_freq","0"},
  {"scaling_cur_freq","500000"},{"cpuinfo_cur_freq","1300000"},
  {"cpuinfo_transition_latency","10000001"},{"scaling_governor","performance"},{"scaling_driver","cpufreq dt"},
  {"related_cpus","1 2 3"},{"related_cpus","0 0"},{"related_cpus","0 64"},{"related_cpus","0-3"}};
 for(const auto &bad:bad_numbers){setup();put(bad.first,bad.second);b=fresh();assert(!iq4_power_backend_prepare_117(&b)&&requests.empty());}
}
void bounded_io_and_delay(){
 setup();files[policy+"scaling_available_frequencies"].chunk=2;
 files[policy+"scaling_governor"].interrupts=2;auto b=ready();
 delay_snapshots=2;assert(iq4_power_backend_set_low_117(&b));assert(sleeps==2);
 assert(iq4_power_backend_restore_117(&b));assert(sleeps==4);
 setup();files[policy+"scaling_governor"].interrupts=100;b=fresh();
 assert(!iq4_power_backend_prepare_117(&b)&&requests.empty()&&reads<=32&&handles.empty());
 setup();files[policy+"cpuinfo_cur_freq"].read_error=5;b=fresh();assert(!iq4_power_backend_prepare_117(&b)&&b.os_error==5&&requests.empty());
 setup();files[policy+"scaling_driver"].close_error=5;b=fresh();assert(!iq4_power_backend_prepare_117(&b)&&requests.empty()&&handles.empty());
 setup();b=ready();lock_frequency=true;sleep_error=true;
 assert(!iq4_power_backend_set_low_117(&b)&&b.disabled&&!b.restore_needed&&requests.size()==3&&sleeps==1);
}
void rejected_low_and_write_failures(){
 setup();auto b=ready();lock_frequency=true;
 assert(!iq4_power_backend_set_low_117(&b));
 assert(b.disabled&&b.status==IQ4_POWER_BACKEND_DISABLED117&&!b.restore_needed);
 assert(requests==std::vector<uint32_t>({1066666,800000,1066666}));
 assert(!iq4_power_backend_set_low_117(&b)&&requests.size()==3);
 setup();b=ready();short_write=true;assert(!iq4_power_backend_set_low_117(&b));
 assert(b.disabled&&!b.restore_needed&&requests.size()==3); // Reassert work after an ambiguous lower transaction.
 setup();b=ready();write_eintr=true;assert(!iq4_power_backend_set_low_117(&b));
 assert(b.disabled&&!b.restore_needed&&b.os_error==4&&requests.size()==3);
 setup();b=ready();write_error=true;assert(!iq4_power_backend_set_low_117(&b));
 assert(b.disabled&&!b.restore_needed&&b.os_error==13&&requests.size()==3);
 setup();b=ready();close_write_error=true;assert(!iq4_power_backend_set_low_117(&b));
 assert(b.disabled&&!b.restore_needed&&requests.size()==3); // Applied low, then exact guarded restoration.
 setup();change_actual_on_prepare=true;b=fresh();assert(!iq4_power_backend_prepare_117(&b));
 assert(b.status==IQ4_POWER_BACKEND_RESTORE_FAILED117&&b.restore_needed&&requests.size()==2);
 assert(!iq4_power_backend_restore_117(&b)&&requests.size()==2);
}
void external_change_yields(){
 const std::pair<const char*,const char*> changes[]={
  {"scaling_governor","performance"},{"scaling_driver","replacement"},{"scaling_max_freq","800000"},
  {"scaling_min_freq","600000"},{"scaling_available_frequencies","300000 800000 1200000"},
  {"related_cpus","0 1"},{"scaling_setspeed","600000"},{"cpuinfo_transition_latency","500000"}};
 for(const auto &change:changes){setup();auto b=ready();put(change.first,change.second);
  assert(!iq4_power_backend_set_low_117(&b)&&b.status==IQ4_POWER_BACKEND_EXTERNAL117&&requests.size()==1);
  assert(!iq4_power_backend_restore_117(&b)&&requests.size()==1);
 }
 setup();auto b=ready();assert(iq4_power_backend_set_low_117(&b));put("scaling_max_freq","800000");
 assert(!iq4_power_backend_restore_117(&b)&&b.status==IQ4_POWER_BACKEND_EXTERNAL117&&requests.size()==2&&b.restore_needed);
 setup();b=ready();alter_bounds_on_write=true;assert(!iq4_power_backend_set_low_117(&b));
 assert(b.status==IQ4_POWER_BACKEND_EXTERNAL117&&requests.size()==2&&b.restore_needed);
 setup();b=ready();unknown_request_on_write=true;assert(!iq4_power_backend_set_low_117(&b));
 assert(b.status==IQ4_POWER_BACKEND_EXTERNAL117&&requests.size()==2);
}
void restore_failure_latches(){
 setup();auto uncertain=ready();assert(iq4_power_backend_set_low_117(&uncertain));
 close_write_error=true;
 assert(!iq4_power_backend_restore_117(&uncertain)&&uncertain.restore_needed&&
        uncertain.status==IQ4_POWER_BACKEND_RESTORE_FAILED117&&uncertain.restore_attempted);
 assert(!iq4_power_backend_restore_117(&uncertain)&&requests.size()==3);
 setup();auto b=ready();assert(iq4_power_backend_set_low_117(&b));fail_restore=true;
 assert(!iq4_power_backend_restore_117(&b)&&b.status==IQ4_POWER_BACKEND_RESTORE_FAILED117&&b.restore_needed);
 assert(requests.size()==3&&sleeps==2);
 for(unsigned i=0;i<10;++i)assert(!iq4_power_backend_restore_117(&b));
 assert(requests.size()==3&&!iq4_power_backend_set_low_117(&b));
 setup();b=ready();assert(iq4_power_backend_set_low_117(&b));write_error=true;
 assert(!iq4_power_backend_restore_117(&b)&&b.status==IQ4_POWER_BACKEND_RESTORE_FAILED117&&b.restore_needed);
 assert(requests.size()==3);assert(!iq4_power_backend_restore_117(&b)&&requests.size()==3);
 setup();b=ready();assert(iq4_power_backend_set_low_117(&b));files[policy+"scaling_setspeed"].read_error=5;
 assert(!iq4_power_backend_restore_117(&b)&&b.status==IQ4_POWER_BACKEND_RESTORE_FAILED117&&requests.size()==2);
 const unsigned previous_opens=opens;files[policy+"scaling_setspeed"].read_error=0;
 assert(!iq4_power_backend_restore_117(&b)&&opens==previous_opens&&requests.size()==2&&b.restore_needed);
}
}

extern "C" int *iq4_f3_original_errno_location_03(void){return &mock_errno;}
static unsigned inject_second157;
extern "C" long iq4_f3_original_syscall_03(long call,...){
 va_list ap;va_start(ap,call);long result=-1;
 if(call==56){
  ++opens;long dir=va_arg(ap,long);const char *name=va_arg(ap,const char*);long flags=va_arg(ap,long),mode=va_arg(ap,long);
  assert(dir==-100&&mode==0&&(flags==0x80000||flags==0x80001));const bool writing=flags==0x80001;
  if(writing)assert(std::string(name)==selected+"scaling_setspeed");
  if(!writing&&std::string(name)==selected+"scaling_governor"&&pending_request){
   if(pending_delay)--pending_delay;else{apply_request(pending_request);pending_request=0;}
  }
  if(!writing&&inject_second157&&std::string(name)==selected+"cpuinfo_cur_freq"&&!--inject_second157)
   put("cpuinfo_cur_freq","1080000\n");
  auto file=files.find(name);if(file==files.end())mock_errno=2;
  else if(file->second.open_error)mock_errno=file->second.open_error;
  else{result=next_fd++;handles[result]={name,0,writing};}
 }else if(call==63){
  ++reads;long fd=va_arg(ap,long);char *data=va_arg(ap,char*);long cap=va_arg(ap,long);
  assert(handles.count(fd)&&!handles[fd].writing&&cap>0&&cap<=1023);
  Handle &h=handles[fd];File &f=files[h.path];
  if(f.interrupts){--f.interrupts;mock_errno=4;}
  else if(f.read_error)mock_errno=f.read_error;
  else{size_t n=f.text.size()-h.offset;if(n>(size_t)cap)n=(size_t)cap;if(f.chunk&&n>f.chunk)n=f.chunk;
   std::memcpy(data,f.text.data()+h.offset,n);h.offset+=n;result=(long)n;}
 }else if(call==64){
  long fd=va_arg(ap,long);const char *data=va_arg(ap,const char*);long size=va_arg(ap,long);
  assert(handles.count(fd)&&handles[fd].writing&&size>1&&size<16&&data[size-1]=='\n');
  const uint32_t request=(uint32_t)std::stoul(std::string(data,(size_t)size));requests.push_back(request);
  assert(request<=original_request);
  if(short_write){short_write=false;result=size-1;}
  else if(write_eintr){write_eintr=false;mock_errno=4;}
  else if(write_error){write_error=false;mock_errno=13;}
  else{result=size;if(delay_snapshots){pending_request=request;pending_delay=delay_snapshots;}else apply_request(request);}
  if(alter_bounds_on_write){put("scaling_max_freq","800000\n");alter_bounds_on_write=false;}
  if(unknown_request_on_write){put("scaling_setspeed","600000\n");unknown_request_on_write=false;}
 }else if(call==57){
  ++closes;long fd=va_arg(ap,long);assert(handles.count(fd));
  const Handle h=handles[fd];int e=files[h.path].close_error;handles.erase(fd);
  if(h.writing&&close_write_error){e=5;close_write_error=false;}
  if(e)mock_errno=e;else result=0;
 }else if(call==101){
  const int64_t *delay=va_arg(ap,const int64_t*);void *remaining=va_arg(ap,void*);
  assert(delay[0]==0&&delay[1]>=1000000&&delay[1]<=10000000&&!remaining);++sleeps;
  if(sleep_error){sleep_error=false;mock_errno=4;}else result=0;
 }else assert(!"Unexpected backend syscall");
 va_end(ap);return result;
}
int main(){
 {
  setup_observed_table();auto b=ready();
  for(unsigned khz:{529000u,533332u,538000u}){
   wrong_actual=khz;
   int ok=iq4_power_backend_set_level_117(&b,0);
   assert(ok==(khz!=538000)&&b.level_hardware_khz[0]==529000u);
   if(ok)assert(iq4_power_backend_check_117(&b)&&iq4_power_backend_restore_117(&b));
   else assert(b.disabled&&!b.restore_needed&&requests.back()==1066666);
  }
  setup_observed_table();put("cpuinfo_cur_freq","1076666\n");inject_second157=2;b=fresh();
  assert(!iq4_power_backend_prepare_117(&b)&&!inject_second157&&requests.empty()&&handles.empty());
 }
 readback_and_rounding();multiple_levels_and_rounding();table_bounds_and_quarter_floor();cross_level_faults_restore_original();unsupported_observations_remain_visible();missing_and_fallback();malformed_and_locked();bounded_io_and_delay();
 rejected_low_and_write_failures();external_change_yields();restore_failure_latches();
 iq4_power_backend_init_117(nullptr);assert(!iq4_power_backend_prepare_117(nullptr));
 assert(!iq4_power_backend_set_level_117(nullptr,0));
 assert(!iq4_power_backend_check_117(nullptr)&&!iq4_power_backend_set_low_117(nullptr)&&!iq4_power_backend_restore_117(nullptr));
 assert(handles.empty());
 std::puts("power backend: multi-tier OPP selection, per-tier PLL verification, cross-tier faults/original restoration, visible input/rounded hardware restoration, policy ownership, bounded delayed reads, short writes and restore failure passed");
}
