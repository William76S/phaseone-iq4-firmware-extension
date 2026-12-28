#include "telemetry.h"
#include <stddef.h>

extern "C" long iq4_f3_original_syscall_03(long, ...);
extern "C" int *iq4_f3_original_errno_location_03(void);

namespace {
enum { kOpenAt=56, kClose=57, kRead=63, kAtFdcwd=-100,
       kReadOnlyCloseExec=0x80000, kEintr=4, kEnoent=2, kEnotdir=20 };

static void clear(void *p, size_t n) {
    unsigned char *b=static_cast<unsigned char *>(p);
    while(n--) *b++=0;
}
static Iq4TelemetryResult116 status(uint32_t s, int e=0) {
    Iq4TelemetryResult116 r={s,e}; return r;
}
static int error_number() {
    int *p=iq4_f3_original_errno_location_03(); return p ? *p : 0;
}
static Iq4TelemetryResult116 io_error(int e) {
    return status(e==kEnoent || e==kEnotdir ? IQ4_TELEM_UNAVAILABLE_116 : IQ4_TELEM_IO_ERROR_116,e);
}
static bool digit(char c) { return c>='0' && c<='9'; }
static bool starts(const char *p,const char *s) {
    while(*s) if(*p++!=*s++) return false;
    return true;
}
/* 32 attempts and the fixed output capacity bound every read, including EINTR.
 * /proc/stat may be larger than this buffer; its parser deliberately consumes
 * just the complete aggregate and cpuN prefix, never the interrupt arrays. */
static Iq4TelemetryResult116 read_text(const char *name,char *out,size_t cap) {
    out[0]=0;
    long fd=-1;
    for(unsigned i=0;i<4;++i) {
        fd=iq4_f3_original_syscall_03(kOpenAt,(long)kAtFdcwd,name,(long)kReadOnlyCloseExec,0L);
        if(fd>=0) break;
        int e=error_number();
        if(e!=kEintr || i==3) return io_error(e);
    }
    size_t used=0;
    Iq4TelemetryResult116 r=status(IQ4_TELEM_TRUNCATED_116);
    for(unsigned attempt=0;attempt<32;++attempt) {
        char extra;
        bool full=(used==cap-1);
        long n=iq4_f3_original_syscall_03(kRead,fd,full?&extra:out+used,(long)(full?1:cap-1-used));
        if(n<0) {
            int e=error_number();
            if(e==kEintr) {r=io_error(e);continue;}
            r=io_error(e); break;
        }
        if(n==0) { r=status(IQ4_TELEM_OK_116); break; }
        r=status(IQ4_TELEM_TRUNCATED_116);
        if(full) break;
        if((uint64_t)n>cap-1-used) { r=status(IQ4_TELEM_MALFORMED_116); break; }
        bool nul=false;
        for(long i=0;i<n;++i) if(!out[used+(size_t)i]) nul=true;
        used+=(size_t)n;
        if(nul) {r=status(IQ4_TELEM_MALFORMED_116);break;}
    }
    out[used]=0;
    /* Linux can already release a descriptor on interrupted close; do not retry. */
    /* A complete CPU prefix can be usable even in a truncated file.
     * A close error must not be hidden when that prefix is parsed. */
    if(iq4_f3_original_syscall_03(kClose,fd)<0)
        r=io_error(error_number());
    return r;
}

static uint32_t number(const char *&p,uint64_t &v) {
    if(!digit(*p)) return IQ4_TELEM_MALFORMED_116;
    v=0;
    while(digit(*p)) {
        unsigned d=(unsigned)(*p++-'0');
        if(v>(UINT64_MAX-d)/10) return IQ4_TELEM_OVERFLOW_116;
        v=v*10+d;
    }
    return IQ4_TELEM_OK_116;
}
static bool add(uint64_t a,uint64_t b,uint64_t &v) {
    if(a>UINT64_MAX-b) return false;
    v=a+b; return true;
}
static uint32_t parse_cpu(const char *p,uint64_t ticks[8],uint32_t &cpus) {
    if(!starts(p,"cpu ")) return IQ4_TELEM_MALFORMED_116;
    p+=4;
    unsigned fields=0;
    while(*p && *p!='\n') {
        while(*p==' ' || *p=='\t') ++p;
        if(*p=='\n') break;
        uint64_t v;
        uint32_t s=number(p,v);
        if(s) return s;
        if(fields<8) ticks[fields]=v;
        if(++fields>10 || (*p!='\n' && *p!=' ' && *p!='\t')) return IQ4_TELEM_MALFORMED_116;
    }
    if(fields<8 || *p++!='\n') return IQ4_TELEM_MALFORMED_116;
    cpus=0;
    while(starts(p,"cpu") && digit(p[3])) {
        const char *q=p+3;
        uint64_t id;
        uint32_t s=number(q,id);
        if(s || (*q!=' ' && *q!='\t') || id>UINT32_MAX) return s?s:IQ4_TELEM_MALFORMED_116;
        while(*q && *q!='\n') ++q;
        if(*q!='\n') return IQ4_TELEM_TRUNCATED_116;
        p=q+1;
        if(++cpus>64) return IQ4_TELEM_OVERFLOW_116;
    }
    /* The read limit may cut the next CPU label at "", "c", "cp" or
     * "cpu". Only a distinguishable non-CPU line completes the sample. */
    if(!cpus || starts("cpu",p)) return IQ4_TELEM_TRUNCATED_116;
    return IQ4_TELEM_OK_116;
}
static bool ratio(uint64_t part,uint64_t whole,uint32_t multiplier,uint32_t &out) {
    if(!whole || part>UINT64_MAX/multiplier) return false;
    // The power policy compares strict upper bounds in permille. Preserve
    // a fractional excess without overflowing at the rounding step.
    const uint64_t scaled=part*multiplier;
    const uint64_t v=scaled/whole+(scaled%whole!=0);
    if(v>UINT32_MAX) return false;
    out=(uint32_t)v; return true;
}
} // namespace

extern "C" void iq4_power_telemetry_reset_116(Iq4PowerTelemetryState116 *s) {
    if(s) clear(s,sizeof(*s));
}

extern "C" void iq4_power_cpu_sample_116(Iq4PowerTelemetryState116 *s,Iq4PowerTelemetry116 *r) {
    if(!r) return;
    clear(r,sizeof(*r));
    r->cpu_interval=status(IQ4_TELEM_BASELINE_116);
    char b[4096]; uint64_t ticks[8]={0},total=0;
    r->cpu_read=read_text("/proc/stat",b,sizeof(b));
    if(r->cpu_read.status==IQ4_TELEM_OK_116 || r->cpu_read.status==IQ4_TELEM_TRUNCATED_116)
        r->cpu_read=status(parse_cpu(b,ticks,r->online_cpus));
    if(!r->cpu_read.status)
        for(unsigned i=0;i<8;++i) if(!add(total,ticks[i],total)) {r->cpu_read=status(IQ4_TELEM_OVERFLOW_116);break;}
    if(s && !r->cpu_read.status) {
        if(s->cpu_valid) {
            bool reset=(s->online_cpus!=r->online_cpus);
            uint64_t delta[8]={0},sum=0;
            for(unsigned i=0;i<8;++i) {
                if(ticks[i]<s->cpu_ticks[i]) reset=true;
                else { delta[i]=ticks[i]-s->cpu_ticks[i]; sum+=delta[i]; }
            }
            if(reset) r->cpu_interval=status(IQ4_TELEM_COUNTER_RESET_116);
            else if(!sum) r->cpu_interval=status(IQ4_TELEM_NO_INTERVAL_116);
            else {
                uint64_t busy=sum-delta[3]-delta[4];
                r->total_tick_delta=sum;
                r->cpu_interval=status(ratio(busy,sum,1000,r->cpu_busy_permille) &&
                    ratio(delta[4],sum,1000,r->cpu_iowait_permille) ? IQ4_TELEM_OK_116:IQ4_TELEM_OVERFLOW_116);
            }
        }
        for(unsigned i=0;i<8;++i) s->cpu_ticks[i]=ticks[i];
        s->cpu_valid=1; s->online_cpus=r->online_cpus;
    } else {
        if(s) s->cpu_valid=0;
        r->cpu_interval=r->cpu_read.status?r->cpu_read:status(IQ4_TELEM_BASELINE_116);
    }
}
