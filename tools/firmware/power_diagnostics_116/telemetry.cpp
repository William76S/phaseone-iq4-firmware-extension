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
static bool space(char c) { return c==' ' || c=='\t' || c=='\r' || c=='\n'; }
static bool digit(char c) { return c>='0' && c<='9'; }
static bool starts(const char *p,const char *s) {
    while(*s) if(*p++!=*s++) return false;
    return true;
}
static void path(char *out,const char *a,const char *b) {
    while(*a) *out++=*a++;
    while(*b) *out++=*b++;
    *out=0;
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
    if(iq4_f3_original_syscall_03(kClose,fd)<0 && r.status==IQ4_TELEM_OK_116)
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
    /* A following non-CPU line establishes the complete CPU prefix. */
    if(!cpus || !*p) return IQ4_TELEM_TRUNCATED_116;
    return IQ4_TELEM_OK_116;
}
static uint32_t parse_process(const char *p,uint64_t &ticks) {
    uint64_t pid;
    uint32_t s=number(p,pid);
    if(s || !pid || *p++!=' ' || *p++!='(') return s?s:IQ4_TELEM_MALFORMED_116;
    /* comm may contain spaces, '(' and ')': only the last ')' closes it. */
    const char *end=0;
    for(const char *q=p;*q;++q) if(*q==')') end=q;
    if(!end || end[1]!=' ' || !end[2] || end[3]!=' ') return IQ4_TELEM_MALFORMED_116;
    p=end+4;
    uint64_t utime=0,stime=0;
    for(unsigned field=4;field<=15;++field) {
        while(*p==' ') ++p;
        bool negative=(*p=='-');
        if(negative) ++p;
        uint64_t v;
        s=number(p,v);
        if(s || *p!=' ' || (field>=14 && negative)) return s?s:IQ4_TELEM_MALFORMED_116;
        if(field==14) utime=v;
        if(field==15) stime=v;
    }
    if(!add(utime,stime,ticks)) return IQ4_TELEM_OVERFLOW_116;
    return IQ4_TELEM_OK_116;
}
static Iq4TelemetryNumber116 read_number(const char *name) {
    char b[64]; Iq4TelemetryNumber116 r={read_text(name,b,sizeof(b)),0};
    if(r.result.status) return r;
    const char *p=b;
    r.result.status=number(p,r.value);
    while(space(*p)) ++p;
    if(!r.result.status && *p) r.result.status=IQ4_TELEM_MALFORMED_116;
    if(r.result.status) r.value=0;
    return r;
}
static Iq4TelemetryText116 read_label(const char *name) {
    Iq4TelemetryText116 r; clear(&r,sizeof(r));
    r.result=read_text(name,r.value,sizeof(r.value));
    if(!r.result.status) {
        size_t n=0;
        while(r.value[n]) ++n;
        while(n && space(r.value[n-1])) r.value[--n]=0;
        if(!n) r.result.status=IQ4_TELEM_MALFORMED_116;
        for(size_t i=0;i<n;++i)
            if((unsigned char)r.value[i]<32 || (unsigned char)r.value[i]>126)
                r.result.status=IQ4_TELEM_MALFORMED_116;
    }
    if(r.result.status) r.value[0]=0;
    return r;
}
static void read_policy(const char *base,Iq4PowerTelemetry116 *r) {
    char name[128];
    path(name,base,"scaling_cur_freq"); r->scaling_khz=read_number(name);
    path(name,base,"cpuinfo_cur_freq"); r->cpuinfo_khz=read_number(name);
    path(name,base,"scaling_governor"); r->governor=read_label(name);
    path(name,base,"scaling_driver"); r->driver=read_label(name);
}
static bool policy_absent(const Iq4PowerTelemetry116 *r) {
    return r->scaling_khz.result.status==IQ4_TELEM_UNAVAILABLE_116 &&
           r->cpuinfo_khz.result.status==IQ4_TELEM_UNAVAILABLE_116 &&
           r->governor.result.status==IQ4_TELEM_UNAVAILABLE_116 &&
           r->driver.result.status==IQ4_TELEM_UNAVAILABLE_116;
}
static void read_temperatures(Iq4PowerTelemetry116 *r) {
    for(unsigned i=0;i<4;++i) {
        char base[]="/sys/class/thermal/thermal_zone0/";
        base[31]=(char)('0'+i);
        char name[96];
        path(name,base,"type"); r->thermal[i].type=read_label(name);
        char b[64]; path(name,base,"temp");
        Iq4TelemetryResult116 st=read_text(name,b,sizeof(b));
        int32_t value=0;
        if(!st.status) {
            const char *p=b; bool negative=(*p=='-'); if(negative) ++p;
            uint64_t magnitude=0; st.status=number(p,magnitude);
            while(space(*p)) ++p;
            if(!st.status && *p) st.status=IQ4_TELEM_MALFORMED_116;
            if(!st.status && magnitude>(negative?2147483648ULL:2147483647ULL)) st.status=IQ4_TELEM_OVERFLOW_116;
            if(!st.status) value=negative?(int32_t)(-(int64_t)magnitude):(int32_t)magnitude;
        }
        r->thermal[i].result=st;
        r->thermal[i].millidegrees_c=value;
    }
}
static bool ratio(uint64_t part,uint64_t whole,uint32_t multiplier,uint32_t &out) {
    if(!whole || part>UINT64_MAX/multiplier) return false;
    uint64_t v=part*multiplier/whole;
    if(v>UINT32_MAX) return false;
    out=(uint32_t)v; return true;
}
} // namespace

extern "C" void iq4_power_telemetry_reset_116(Iq4PowerTelemetryState116 *s) {
    if(s) clear(s,sizeof(*s));
}

extern "C" void iq4_power_telemetry_sample_116(Iq4PowerTelemetryState116 *s,Iq4PowerTelemetry116 *r) {
    if(!r) return;
    clear(r,sizeof(*r));
    r->cpu_interval=status(IQ4_TELEM_BASELINE_116);
    r->process_interval=status(IQ4_TELEM_BASELINE_116);
    char b[4096]; uint64_t ticks[8]={0},total=0,process=0;
    r->cpu_read=read_text("/proc/stat",b,sizeof(b));
    if(r->cpu_read.status==IQ4_TELEM_OK_116 || r->cpu_read.status==IQ4_TELEM_TRUNCATED_116)
        r->cpu_read=status(parse_cpu(b,ticks,r->online_cpus));
    if(!r->cpu_read.status)
        for(unsigned i=0;i<8;++i) if(!add(total,ticks[i],total)) {r->cpu_read=status(IQ4_TELEM_OVERFLOW_116);break;}
    r->process_read=read_text("/proc/self/stat",b,sizeof(b));
    if(!r->process_read.status) r->process_read=status(parse_process(b,process));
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
        if(!r->process_read.status) {
            if(s->process_valid) {
                if(process<s->process_ticks || total<s->process_cpu_total || s->online_cpus!=r->online_cpus ||
                   r->cpu_interval.status==IQ4_TELEM_COUNTER_RESET_116)
                    r->process_interval=status(IQ4_TELEM_COUNTER_RESET_116);
                else if(total==s->process_cpu_total) r->process_interval=status(IQ4_TELEM_NO_INTERVAL_116);
                else {
                    uint64_t dt=total-s->process_cpu_total;
                    r->process_tick_delta=process-s->process_ticks;
                    r->process_interval=status(ratio(r->process_tick_delta,dt,1000,r->process_machine_permille) &&
                        ratio(r->process_tick_delta,dt,1000*r->online_cpus,r->process_core_permille) ? IQ4_TELEM_OK_116:IQ4_TELEM_OVERFLOW_116);
                }
            }
            s->process_ticks=process; s->process_cpu_total=total; s->process_valid=1;
        } else { s->process_valid=0; r->process_interval=r->process_read; }
        for(unsigned i=0;i<8;++i) s->cpu_ticks[i]=ticks[i];
        s->cpu_valid=1; s->online_cpus=r->online_cpus;
    } else {
        if(s) {s->cpu_valid=0;s->process_valid=0;}
        r->cpu_interval=r->cpu_read.status?r->cpu_read:status(IQ4_TELEM_BASELINE_116);
        r->process_interval=r->cpu_read.status?r->cpu_read:r->process_read.status?r->process_read:status(IQ4_TELEM_BASELINE_116);
    }
    read_policy("/sys/devices/system/cpu/cpufreq/policy0/",r);
    r->cpufreq_path=1;
    if(policy_absent(r)) {read_policy("/sys/devices/system/cpu/cpu0/cpufreq/",r);r->cpufreq_path=2;}
    if(policy_absent(r)) r->cpufreq_path=0;
    read_temperatures(r);
}
