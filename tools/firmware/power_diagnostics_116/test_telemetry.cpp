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
static std::string cpu(unsigned user,unsigned system,unsigned idle,unsigned iowait,unsigned cpus=4) {
    std::string s="cpu "+std::to_string(user)+" 0 "+std::to_string(system)+" "+std::to_string(idle)+" "+std::to_string(iowait)+" 0 0 0 0 0\n";
    for(unsigned i=0;i<cpus;++i) s+="cpu"+std::to_string(i)+" 1 0 1 100 1 0 0 0 0 0\n";
    return s+"intr 10 1 2 3\nctxt 600\nbtime 1600000000\n";
}
static void put(const std::string &p,const std::string &text) {files[p].text=text;}
static void baseline() {
    assert(handles.empty()); files.clear(); opens=reads=closes=0;
    put("/proc/stat",cpu(100,100,700,100));
}
static void sample(Iq4PowerTelemetryState116 &s,Iq4PowerTelemetry116 &r) {
    unsigned before=opens;
    iq4_power_cpu_sample_116(&s,&r);
    assert(handles.empty() && opens==before+1); // Only /proc/stat, no diagnostics.
}
static void valid_deltas() {
    baseline();Iq4PowerTelemetryState116 s={};Iq4PowerTelemetry116 r;
    sample(s,r);assert(r.cpu_read.status==IQ4_TELEM_OK_116&&r.cpu_interval.status==IQ4_TELEM_BASELINE_116&&r.online_cpus==4);
    put("/proc/stat",cpu(140,120,920,200));sample(s,r);
    assert(r.cpu_interval.status==IQ4_TELEM_OK_116&&r.total_tick_delta==380&&r.cpu_busy_permille==158&&r.cpu_iowait_permille==264);
    assert(opens==closes&&opens==2);
    sample(s,r);assert(r.cpu_interval.status==IQ4_TELEM_NO_INTERVAL_116);
    put("/proc/stat",cpu(130,120,1200,200));sample(s,r);assert(r.cpu_interval.status==IQ4_TELEM_COUNTER_RESET_116);
    put("/proc/stat",cpu(140,120,1300,200,2));sample(s,r);assert(r.cpu_interval.status==IQ4_TELEM_COUNTER_RESET_116);
    iq4_power_telemetry_reset_116(&s);sample(s,r);assert(r.cpu_interval.status==IQ4_TELEM_BASELINE_116);
}
static void errors() {
    baseline();Iq4PowerTelemetryState116 s={};Iq4PowerTelemetry116 r;sample(s,r);
    files.clear();sample(s,r);assert(r.cpu_read.status==IQ4_TELEM_UNAVAILABLE_116&&!s.cpu_valid);
    baseline();sample(s,r);assert(r.cpu_interval.status==IQ4_TELEM_BASELINE_116);
    put("/proc/stat","cpu 1 2 3 -4 5 6 7 8\ncpu0 1\nintr 2\n");sample(s,r);assert(r.cpu_read.status==IQ4_TELEM_MALFORMED_116);
    put("/proc/stat","cpu 18446744073709551616 0 0 0 0 0 0 0\ncpu0 1\nintr 1\n");sample(s,r);assert(r.cpu_read.status==IQ4_TELEM_OVERFLOW_116);
    put("/proc/stat","cpu 18446744073709551615 1 0 0 0 0 0 0\ncpu0 1\nintr 1\n");sample(s,r);assert(r.cpu_read.status==IQ4_TELEM_OVERFLOW_116);
    put("/proc/stat",cpu(1,2,30,4)+std::string(9000,'1'));sample(s,r);assert(r.cpu_read.status==IQ4_TELEM_OK_116);
    files["/proc/stat"].close_error=5;sample(s,r);
    assert(r.cpu_read.status==IQ4_TELEM_IO_ERROR_116&&!s.cpu_valid);
    files["/proc/stat"].close_error=0;
    put("/proc/stat","cpu 1 0 2 30 4 0 0 0\ncpu0 1 2");sample(s,r);assert(r.cpu_read.status==IQ4_TELEM_TRUNCATED_116);
    baseline();files["/proc/stat"].eintr=2;sample(s,r);assert(r.cpu_read.status==IQ4_TELEM_OK_116);
    files["/proc/stat"].close_error=5;sample(s,r);assert(r.cpu_read.status==IQ4_TELEM_IO_ERROR_116&&!s.cpu_valid);
    baseline();files["/proc/stat"].eintr=100;unsigned before=reads;sample(s,r);assert(reads-before==32&&r.cpu_read.status==IQ4_TELEM_IO_ERROR_116);
    baseline();files["/proc/stat"].read_error=5;sample(s,r);assert(r.cpu_interval.status==IQ4_TELEM_IO_ERROR_116);
    for(unsigned prefix=0;prefix<=3;++prefix){
        baseline();
        auto &file=files["/proc/stat"];
        file.text=cpu(100,100,700,100,3);sample(s,r);assert(s.cpu_valid);
        file.text=cpu(120,100,1076,104,4);file.chunk=4;
        const size_t cut=file.text.find("cpu3 ")+prefix;
        assert(cut<128);file.text.insert(4,128-cut,' ');
        sample(s,r);
        assert(!s.cpu_valid&&r.cpu_read.status==IQ4_TELEM_TRUNCATED_116);
        assert(r.cpu_interval.status==IQ4_TELEM_TRUNCATED_116);
        baseline();sample(s,r);assert(r.cpu_interval.status==IQ4_TELEM_BASELINE_116);
    }
}
static void bounded_mutated_input(){
    baseline();const std::string original=files["/proc/stat"].text;unsigned random=0x117;
    for(unsigned i=0;i<1000;++i){
        std::string a=original;random=random*1664525u+1013904223u;
        if(i%3==0)a.resize(random%a.size());else a[random%a.size()]=(char)(random>>24);
        put("/proc/stat",a);Iq4PowerTelemetryState116 s={};Iq4PowerTelemetry116 r;sample(s,r);
        assert(r.cpu_read.status<=IQ4_TELEM_NO_INTERVAL_116&&r.cpu_interval.status!=IQ4_TELEM_OK_116);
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
        assert(!strcmp(name,"/proc/stat"));auto it=files.find(name);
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

int main(){
 valid_deltas();errors();bounded_mutated_input();iq4_power_telemetry_reset_116(nullptr);iq4_power_cpu_sample_116(nullptr,nullptr);
 assert(handles.empty());puts("CPU policy sampler: single /proc/stat read, CPU/iowait deltas, hotplug/reset/overflow/truncation/I/O vetoes and no diagnostic scans pass");
}
