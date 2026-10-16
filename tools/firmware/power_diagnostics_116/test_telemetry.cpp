#include "telemetry.h"
#include <cassert>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>

namespace {
struct File {std::string text; int open_error=0,read_error=0,close_error=0; unsigned eintr=0; size_t chunk=0;};
struct Handle {std::string path; size_t offset=0;};
std::map<std::string,File> files;
std::map<long,Handle> handles;
int mock_errno=0;
long next_fd=20;
unsigned opens=0,reads=0,closes=0;
const char *policy="/sys/devices/system/cpu/cpufreq/policy0/";
const char *legacy="/sys/devices/system/cpu/cpu0/cpufreq/";
static std::string cpu(unsigned user,unsigned system,unsigned idle,unsigned iowait,unsigned cpus=4) {
    std::string s="cpu "+std::to_string(user)+" 0 "+std::to_string(system)+" "+std::to_string(idle)+" "+std::to_string(iowait)+" 0 0 0 0 0\n";
    for(unsigned i=0;i<cpus;++i) s+="cpu"+std::to_string(i)+" 1 0 1 100 1 0 0 0 0 0\n";
    return s+"intr 10 1 2 3\nctxt 600\nbtime 1600000000\n";
}
static std::string proc(uint64_t user,uint64_t system,const std::string &comm="native) ((app)") {
    // Fields 4..13, then 14=utime and 15=stime. Linux comm contains parentheses.
    return "123 ("+comm+") R 1 2 3 4 -1 6 7 8 9 10 "+std::to_string(user)+" "+std::to_string(system)+" 0 0 20 0 4 0 99 100 200\n";
}
static void put(const std::string &p,const std::string &text) {files[p].text=text;}
static void baseline() {
    assert(handles.empty()); files.clear(); opens=reads=closes=0;
    put("/proc/stat",cpu(100,100,700,100)); put("/proc/self/stat",proc(100,30));
    put(std::string(policy)+"scaling_cur_freq","1199999\n");
    put(std::string(policy)+"cpuinfo_cur_freq","1066666\n");
    put(std::string(policy)+"scaling_governor","userspace\n");
    put(std::string(policy)+"scaling_driver","cpufreq-dt\n");
    put("/sys/class/thermal/thermal_zone0/type","zynqmp-ps\n");
    put("/sys/class/thermal/thermal_zone0/temp","42000\n");
    put("/sys/class/thermal/thermal_zone1/type","card\n");
    put("/sys/class/thermal/thermal_zone1/temp","-1250\n");
}
static void sample(Iq4PowerTelemetryState116 &s,Iq4PowerTelemetry116 &r) {
    unsigned before=opens;
    iq4_power_telemetry_sample_116(&s,&r);
    assert(handles.empty());
    assert(opens-before<=18); // 2 proc + 8 frequency fallback + 8 thermal.
}
static void valid_deltas() {
    baseline(); Iq4PowerTelemetryState116 s={}; Iq4PowerTelemetry116 r;
    sample(s,r);
    assert(r.cpu_read.status==IQ4_TELEM_OK_116 && r.process_read.status==IQ4_TELEM_OK_116);
    assert(r.cpu_interval.status==IQ4_TELEM_BASELINE_116 && r.process_interval.status==IQ4_TELEM_BASELINE_116);
    assert(r.online_cpus==4 && r.scaling_khz.value==1199999 && r.cpuinfo_khz.value==1066666);
    assert(std::strcmp(r.governor.value,"userspace")==0 && std::strcmp(r.driver.value,"cpufreq-dt")==0);
    assert(r.cpufreq_path==1 && r.thermal[0].millidegrees_c==42000 && r.thermal[1].millidegrees_c==-1250);
    assert(std::strcmp(r.thermal[1].type.value,"card")==0);
    assert(r.thermal[2].result.status==IQ4_TELEM_UNAVAILABLE_116 && r.thermal[2].result.os_error==2);
    put("/proc/stat",cpu(140,120,920,200)); put("/proc/self/stat",proc(140,40));
    sample(s,r);
    assert(r.cpu_interval.status==IQ4_TELEM_OK_116 && r.process_interval.status==IQ4_TELEM_OK_116);
    assert(r.total_tick_delta==380 && r.process_tick_delta==50);
    assert(r.cpu_busy_permille==157 && r.cpu_iowait_permille==263);
    assert(r.process_machine_permille==131 && r.process_core_permille==526);
    assert(opens==closes+8); // Each sample has four expected missing thermal files.
}
static void missing_and_fallback() {
    baseline();
    for(const char *suffix:{"scaling_cur_freq","cpuinfo_cur_freq","scaling_governor","scaling_driver"}) {
        files[std::string(legacy)+suffix]=files[std::string(policy)+suffix];
        files.erase(std::string(policy)+suffix);
    }
    Iq4PowerTelemetryState116 s={}; Iq4PowerTelemetry116 r;
    sample(s,r); assert(r.cpufreq_path==2 && r.scaling_khz.value==1199999);
    files.clear(); sample(s,r);
    assert(r.cpu_read.status==IQ4_TELEM_UNAVAILABLE_116 && r.process_read.status==IQ4_TELEM_UNAVAILABLE_116);
    assert(r.cpu_interval.status==IQ4_TELEM_UNAVAILABLE_116 && r.process_interval.status==IQ4_TELEM_UNAVAILABLE_116);
    assert(r.cpufreq_path==0 && r.scaling_khz.value==0 && r.scaling_khz.result.status==IQ4_TELEM_UNAVAILABLE_116);
    assert(r.governor.result.os_error==2 && !s.cpu_valid && !s.process_valid);
    baseline(); sample(s,r); assert(r.cpu_interval.status==IQ4_TELEM_BASELINE_116);
}
static void resets_and_zero_intervals() {
    baseline(); Iq4PowerTelemetryState116 s={}; Iq4PowerTelemetry116 r;
    sample(s,r); sample(s,r);
    assert(r.cpu_interval.status==IQ4_TELEM_NO_INTERVAL_116 && r.process_interval.status==IQ4_TELEM_NO_INTERVAL_116);
    put("/proc/stat",cpu(90,100,900,100)); // One counter rolls back despite larger total.
    sample(s,r); assert(r.cpu_interval.status==IQ4_TELEM_COUNTER_RESET_116 && r.process_interval.status==IQ4_TELEM_COUNTER_RESET_116);
    put("/proc/stat",cpu(100,100,1000,100)); put("/proc/self/stat",proc(1,1));
    sample(s,r); assert(r.process_interval.status==IQ4_TELEM_COUNTER_RESET_116);
    put("/proc/stat",cpu(110,100,1100,100,2)); put("/proc/self/stat",proc(3,2));
    sample(s,r); assert(r.cpu_interval.status==IQ4_TELEM_COUNTER_RESET_116 && r.process_interval.status==IQ4_TELEM_COUNTER_RESET_116);
    iq4_power_telemetry_reset_116(&s); sample(s,r);
    assert(r.cpu_interval.status==IQ4_TELEM_BASELINE_116 && r.process_interval.status==IQ4_TELEM_BASELINE_116);
}
static void malformed_truncated_overflow() {
    baseline(); Iq4PowerTelemetryState116 s={}; Iq4PowerTelemetry116 r;
    put("/proc/stat","cpu 1 2 3 -4 5 6 7 8\ncpu0 1\nintr 2\n");
    put("/proc/self/stat","123 (oops) R 1 2"); sample(s,r);
    assert(r.cpu_read.status==IQ4_TELEM_MALFORMED_116 && r.process_read.status==IQ4_TELEM_MALFORMED_116);
    put("/proc/stat","cpu 18446744073709551616 0 0 0 0 0 0 0\ncpu0 1\nintr 1\n"); sample(s,r);
    assert(r.cpu_read.status==IQ4_TELEM_OVERFLOW_116);
    put("/proc/stat","cpu 18446744073709551615 1 0 0 0 0 0 0\ncpu0 1\nintr 1\n"); sample(s,r);
    assert(r.cpu_read.status==IQ4_TELEM_OVERFLOW_116);
    baseline(); put("/proc/stat",cpu(1,2,30,4)+std::string(9000,'1')); sample(s,r);
    assert(r.cpu_read.status==IQ4_TELEM_OK_116); // Unused intr tail is deliberately bounded.
    put("/proc/self/stat",proc(1,2)+std::string(5000,'1')); sample(s,r);
    assert(r.process_read.status==IQ4_TELEM_TRUNCATED_116);
    put("/proc/stat","cpu 1 0 2 30 4 0 0 0\ncpu0 1 2"); sample(s,r);
    assert(r.cpu_read.status==IQ4_TELEM_TRUNCATED_116);
    baseline(); put("/proc/self/stat",proc(UINT64_MAX,1)); sample(s,r);
    assert(r.process_read.status==IQ4_TELEM_OVERFLOW_116);
    put(std::string(policy)+"scaling_cur_freq","123junk\n");
    put(std::string(policy)+"scaling_governor",std::string(60,'a'));
    put("/sys/class/thermal/thermal_zone0/temp","2147483648\n");
    sample(s,r);
    assert(r.scaling_khz.result.status==IQ4_TELEM_MALFORMED_116);
    assert(r.governor.result.status==IQ4_TELEM_TRUNCATED_116);
    assert(r.thermal[0].result.status==IQ4_TELEM_OVERFLOW_116);
    put(std::string(policy)+"scaling_cur_freq",std::string("123\0junk\n",9)); sample(s,r);
    assert(r.scaling_khz.result.status==IQ4_TELEM_MALFORMED_116);
}
static void io_errors_and_interrupts() {
    baseline(); Iq4PowerTelemetryState116 s={}; Iq4PowerTelemetry116 r;
    files["/proc/stat"].eintr=2;
    files["/proc/self/stat"].chunk=16;
    sample(s,r); assert(r.cpu_read.status==IQ4_TELEM_OK_116 && r.process_read.status==IQ4_TELEM_OK_116);
    files[std::string(policy)+"scaling_cur_freq"].open_error=13;
    files["/proc/self/stat"].read_error=5;
    files["/proc/stat"].close_error=5;
    sample(s,r);
    assert(r.scaling_khz.result.status==IQ4_TELEM_IO_ERROR_116 && r.scaling_khz.result.os_error==13);
    assert(r.process_read.status==IQ4_TELEM_IO_ERROR_116 && r.process_read.os_error==5);
    assert(r.cpu_read.status==IQ4_TELEM_IO_ERROR_116 && r.cpu_read.os_error==5);
    assert(!s.cpu_valid && !s.process_valid);
    baseline(); files["/proc/stat"].eintr=100;
    unsigned before=reads; sample(s,r); assert(reads-before<80 && handles.empty());
    assert(r.cpu_read.status==IQ4_TELEM_IO_ERROR_116 && r.cpu_read.os_error==4);
}
static void bounded_mutated_input() {
    baseline();
    const std::string original_cpu=files["/proc/stat"].text;
    const std::string original_proc=files["/proc/self/stat"].text;
    unsigned random=0x214ec;
    for(unsigned i=0;i<2048;++i) {
        Iq4PowerTelemetryState116 s={}; Iq4PowerTelemetry116 r;
        std::string a=original_cpu,b=original_proc;
        random=random*1664525u+1013904223u;
        if(i%3==0) a.resize(random%a.size());
        else a[random%a.size()]=(char)(random>>24);
        random=random*1664525u+1013904223u;
        if(i%3==1) b.resize(random%b.size());
        else b[random%b.size()]=(char)(random>>24);
        put("/proc/stat",a); put("/proc/self/stat",b);
        sample(s,r);
        assert(r.cpu_read.status<=IQ4_TELEM_NO_INTERVAL_116 && r.process_read.status<=IQ4_TELEM_NO_INTERVAL_116);
        assert(r.cpu_interval.status!=IQ4_TELEM_OK_116 && r.process_interval.status!=IQ4_TELEM_OK_116);
    }
}
}

extern "C" int *iq4_f3_original_errno_location_03(void) {return &mock_errno;}
extern "C" long iq4_f3_original_syscall_03(long call,...) {
    va_list ap; va_start(ap,call); long result=-1;
    if(call==56) {
        ++opens;
        long dir=va_arg(ap,long); const char *name=va_arg(ap,const char *);
        long flags=va_arg(ap,long),mode=va_arg(ap,long);
        assert(dir==-100 && flags==0x80000 && mode==0); // O_RDONLY only, no mutation.
        auto it=files.find(name);
        if(it==files.end()) mock_errno=2;
        else if(it->second.open_error) mock_errno=it->second.open_error;
        else {result=next_fd++;handles[result]={name,0};}
    } else if(call==63) {
        ++reads;
        long fd=va_arg(ap,long); char *buf=va_arg(ap,char *); long cap=va_arg(ap,long);
        assert(handles.count(fd) && cap>0 && cap<=4095);
        Handle &h=handles[fd]; File &f=files[h.path];
        if(f.eintr) {--f.eintr;mock_errno=4;}
        else if(f.read_error) mock_errno=f.read_error;
        else {
            size_t n=f.text.size()-h.offset; if(n>(size_t)cap)n=(size_t)cap;
            if(f.chunk && n>f.chunk)n=f.chunk;
            std::memcpy(buf,f.text.data()+h.offset,n);h.offset+=n;result=(long)n;
        }
    } else if(call==57) {
        ++closes; long fd=va_arg(ap,long); assert(handles.count(fd));
        int e=files[handles[fd].path].close_error; handles.erase(fd);
        if(e) mock_errno=e; else result=0;
    } else assert(!"Telemetry attempted a non-read-only syscall");
    va_end(ap);return result;
}

int main() {
    valid_deltas(); missing_and_fallback(); resets_and_zero_intervals();
    malformed_truncated_overflow(); io_errors_and_interrupts();
    bounded_mutated_input();
    iq4_power_telemetry_reset_116(nullptr);
    iq4_power_telemetry_sample_116(nullptr,nullptr);
    assert(handles.empty());
    std::puts("power telemetry: CPU/process deltas, policy fallback, labelled temperatures, malformed/overflow/truncation/reset and read-only I/O passed");
}
