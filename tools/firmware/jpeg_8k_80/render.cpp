#include "render.h"
#include "geometry.h"
#include "../jpeg_24_opt_82/pack.h"
#include "../native_runtime_01/self_read.h"
#include "../power_diagnostics_116/activity.h"
#if !defined(IQ4_JPEG8K_HOST80) || defined(IQ4_DVFS_TEST117)
#include "../power_policy_117/runtime.h"
#endif
#include <string.h>
#if !defined(IQ4_JPEG8K_HOST80) && (!defined(__aarch64__) || !defined(__linux__))
#error "Production native JPEG bridges require AArch64 Linux; use explicit host ports for tests."
#endif
void *operator new(size_t);
void operator delete(void *) noexcept;

/* 6.03.21 only. Each replacement remains a BL with the original call ABI.
 * No original IFM descriptor, arena or RAW processing setting is modified.
 * The only altered request is a privately identified ordinary 24MP request. */
namespace {
struct RGB {uint32_t format,width,height,stride;uintptr_t pixels;};
static_assert(sizeof(RGB)==24,"stock descriptor ABI");
static_assert(sizeof(uintptr_t)==8,"native AArch64 pointer ABI");
using Request=Iq4Jpeg8kRequest80;
static_assert(sizeof(Request)==128,"stock request sret ABI");
/* The catalog request uses X,Y; the consumer converts it to Settings Y,X.
 * Stock full-image construction transforms inclusive endpoints before it
 * stores the four rectangle fields. Use that exact native construction. */
struct NativeRect {uintptr_t vtable;int32_t x,y,w,h;};
static_assert(sizeof(NativeRect)==24&&alignof(NativeRect)==8,"stock rectangle sret ABI");
#ifndef IQ4_JPEG8K_HOST80
#include "render_pins.h"
#endif
#ifdef IQ4_JPEG8K_HOST80
extern "C" uintptr_t iq4_jpeg8k_test_target_80(uintptr_t);
extern "C" void *iq4_jpeg8k_test_alloc_80(size_t);
extern "C" void iq4_jpeg8k_test_free_80(void *);
extern "C" int iq4_jpeg8k_test_pins_80(void);
extern "C" uint64_t iq4_jpeg8k_test_clock_80(void);
constexpr uint32_t small_edge=5; /* Nonintegral short edge exercises native result ROI writeback. */
constexpr uint32_t cached_4k_edge=4;
static void *allocate(size_t n){return iq4_jpeg8k_test_alloc_80(n);}
static void dispose(void *p){if(p)iq4_jpeg8k_test_free_80(p);}
#else
constexpr uint32_t small_edge=5660;
constexpr uint32_t cached_4k_edge=3840;
static void *allocate(size_t n){try{return ::operator new(n);}catch(...){return nullptr;}}
static void dispose(void *p){if(p)::operator delete(p);}
#endif
template<class T>static T native(uintptr_t p){
#ifdef IQ4_JPEG8K_HOST80
    p=iq4_jpeg8k_test_target_80(p);
#endif
    return reinterpret_cast<T>(p);
}
static uintptr_t call(uintptr_t f,uintptr_t p){return native<uintptr_t(*)(uintptr_t)>(f)(p);}
static uint64_t tid(){return iq4_native_current_tid_01();}
template<class T>static int read(uintptr_t p,T *v){
    return p>=4096&&p<=UINTPTR_MAX-sizeof(T)&&
        iq4_native_self_read_01(nullptr,p,v,sizeof(T))==1;
}
template<class T>static T field(const Request&r,size_t o){T v;memcpy(&v,(const char*)&r+o,sizeof v);return v;}
template<class T>static void put(Request&r,size_t o,T v){memcpy((char*)&r+o,&v,sizeof v);}

struct Job {
    unsigned lock,busy; /* 0 idle, 1 producer, 2 detached, 3 transition, 4 unknown release */
    uint32_t failure,index,photo_id,w,h,ow,oh,orientation,x,y,tw,th;
    uint32_t mode,pw,ph;
    unsigned cached_network;
    uintptr_t external_encoder,external_buffer;
    uint32_t external_capacity;
    int32_t initial_rect[4];
    float source_angle;
    float scale;
    uintptr_t task,ifm,manager,node,raw,mono,raw_package,mono_package,queue;
    uint64_t owner,consumer,generation,consumed_generation,profile_serial;
    uint64_t covered;
    RGB output,tile,gray;
    uintptr_t rgba_source,mono_source;
    uint64_t rgba_source_bytes,mono_source_bytes;
    uint32_t rgba_stride,mono_stride;
    size_t tile_bytes,gray_bytes;
    uint8_t abort;
    unsigned borrowed,loading,submitted,terminal,published,rendered,no_publish;
    /* terminal: 0 queued/consuming, 2 publishing, 1 all accesses complete. */
    uintptr_t result_property;
    uintptr_t bounded_compress,bounded_encoder,bounded_error;
    Request result;
};
static Job job;
static uint64_t sequence;
static uint32_t recorded_mode;
static unsigned timing_lock;
static Iq4Jpeg8kTiming80 timing;
static uint64_t timing_sequence,timing_start,timing_owner;
/* Observes4K only; it never holds or modifies native resource references. */
struct NativeTiming {
    uintptr_t ifm,node,manager,queue,rgb,mono;
    uint32_t index,photo_id;
    uint64_t serial,consumer;
    unsigned loading,submitted,pixel_active;
    Request request;
};
static NativeTiming observed;
struct TimingLock {TimingLock(){while(__atomic_exchange_n(&timing_lock,1,__ATOMIC_ACQUIRE)){} }
    ~TimingLock(){__atomic_store_n(&timing_lock,0,__ATOMIC_RELEASE);}};
static uint64_t clock_raw(){
#ifdef IQ4_JPEG8K_HOST80
    return iq4_jpeg8k_test_clock_80();
#else
    struct {int64_t seconds,nanoseconds;} t;
    register long x8 __asm__("x8")=113; /* AArch64 clock_gettime */
    register long x0 __asm__("x0")=1;   /* CLOCK_MONOTONIC */
    register long x1 __asm__("x1")=(long)&t;
    __asm__ volatile("svc 0":"+r"(x0):"r"(x8),"r"(x1):"memory","cc");
    if(x0||t.seconds<0||t.nanoseconds<0||t.nanoseconds>=1000000000||
       (uint64_t)t.seconds>UINT64_MAX/UINT64_C(1000000000))return 0;
    const uint64_t seconds=(uint64_t)t.seconds*UINT64_C(1000000000);
    if((uint64_t)t.nanoseconds>UINT64_MAX-seconds)return 0;
    return seconds+(uint64_t)t.nanoseconds;
#endif
}
static uint64_t timing_begin(uint32_t mode){
    const uint64_t start=clock_raw();TimingLock l;timing={};
    timing.serial=++timing_sequence;timing.active=1;timing.clock_error=!start;
    timing.mode=mode;observed={};
    timing_start=start;timing_owner=tid();return timing.serial;
}
static void timing_finish(uint32_t result){
    const uint64_t now=clock_raw();TimingLock l;
    if(!timing.active||timing_owner!=tid())return;
    if(!now||!timing_start||now<timing_start)timing.clock_error=1;
    else timing.total_ns=now-timing_start;
    timing.result=result;timing.active=0;timing.valid=1;
}
enum Measure {MEASURE_RENDER=3,MEASURE_DECODE=4,MEASURE_PROCESS=5,MEASURE_ASSEMBLE=6,MEASURE_CACHE=7,MEASURE_PACK=8};
static void timing_accumulate(uint32_t phase,uint64_t serial,uint64_t start,uint64_t end){
    TimingLock l;if(!timing.active||timing.serial!=serial)return;
    if(phase==MEASURE_DECODE)++timing.decode_calls;
    if(phase==MEASURE_PROCESS)++timing.process_calls;
    if(!start||!end||end<start){timing.clock_error=1;return;}
    uint64_t *value=nullptr;
    switch(phase){
        case IQ4_JPEG8K_ENCODE80:value=&timing.encode_ns;break;
        case IQ4_JPEG8K_WRITE80:value=&timing.write_ns;break;
        case MEASURE_RENDER:value=&timing.render_ns;break;
        case MEASURE_DECODE:value=&timing.decode_ns;break;
        case MEASURE_PROCESS:value=&timing.process_ns;break;
        case MEASURE_ASSEMBLE:value=&timing.assemble_ns;break;
        case MEASURE_CACHE:value=&timing.cache_ns;break;
        case MEASURE_PACK:value=&timing.pack_ns;break;
        default:return;
    }
    const uint64_t delta=end-start;
    if(delta>UINT64_MAX-*value){timing.clock_error=1;return;}
    *value+=delta;
}
struct MeasureScope {
    uint32_t phase;uint64_t serial,start;
    MeasureScope(uint32_t p,bool enabled):phase(p),serial(0),start(0){
        if(enabled){TimingLock l;if(timing.active)serial=timing.serial;}
        if(serial)start=clock_raw();
    }
    ~MeasureScope(){if(serial)timing_accumulate(phase,serial,start,clock_raw());}
};
struct Lock {Lock(){while(__atomic_exchange_n(&job.lock,1,__ATOMIC_ACQUIRE)){} }
    ~Lock(){__atomic_store_n(&job.lock,0,__ATOMIC_RELEASE);}};
static int owner(){return __atomic_load_n(&job.busy,__ATOMIC_ACQUIRE)==1&&job.owner==tid();}
static int private_small_graph(){return job.mode==2||(job.cached_network&&job.mode==0);}
static int consumer_measure(){
    uint64_t own_serial=0;
    {Lock l;if((job.busy==1||job.busy==2)&&job.submitted&&job.consumer==tid()&&
        job.consumed_generation==job.generation)own_serial=job.profile_serial;}
    TimingLock l;return timing.active&&((own_serial&&own_serial==timing.serial)||
        (timing.mode==0&&observed.serial==timing.serial&&observed.consumer==tid()&&observed.pixel_active));
}
static int native_timing_owner(){TimingLock l;return timing.active&&timing.mode==0&&
    timing_owner==tid()&&observed.serial==timing.serial;}
/* The native copy leaves padding uninitialized. Compare only copied fields;
 * result rectangles and status can change later, so this is dequeue-only. */
static int same_native_request(const Request &a,const Request &b){
    static const uint8_t offsets[]={0,8,0x20,0x24,0x28,0x2c,0x30,0x38,0x40,0x48,0x50,0x58,0x60,0x68,0x6c,0x70,0x71,0x74,0x78};
    static const uint8_t widths[]={1,24,4,4,4,4,4,8,8,8,8,8,8,4,4,1,1,4,4};
    for(unsigned i=0;i<sizeof offsets;++i)
        if(memcmp((const char*)&a+offsets[i],(const char*)&b+offsets[i],widths[i]))return 0;
    return 1;
}
static void native_consumer_finished(){
    /* The native consumer can enter before its producer starts timing.
     * Match the serial bound by dequeue, after all synchronous scopes exit.
     * A late consumer from a different TID cannot clear a newer request. */
    TimingLock l;if(timing.active&&timing.mode==0&&observed.serial==timing.serial&&
        observed.consumer==tid()){observed.consumer=0;observed.pixel_active=0;}
}
static int native_timing_consumer(){TimingLock l;return timing.active&&timing.mode==0&&
    observed.serial==timing.serial&&observed.submitted&&observed.consumer==tid();}
static void failure(uint32_t f,uint32_t detail=0){
    uint32_t z=0,pair=(detail<<16)|(f&0xffff);
    __atomic_compare_exchange_n(&job.failure,&z,pair,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE);
}
static int request_matches(const Request&r,bool completion=false){
    /* Native 7b8078..7b80a0 overwrites result ROI extent with the packed
     * output dimensions divided by float32 scale. Ceil output may produce
     * one extra RAW row, so completion differs from the queued input ROI. */
    const uint32_t rw=completion&&private_small_graph()?(uint32_t)((float)job.pw/job.scale):job.tw;
    const uint32_t rh=completion&&private_small_graph()?(uint32_t)((float)job.ph/job.scale):job.th;
    return field<uintptr_t>(r,0x48)==(uintptr_t)&job.tile&&
        field<uintptr_t>(r,0x50)==(uintptr_t)&job.gray&&
        field<uintptr_t>(r,0x58)==job.node&&field<uintptr_t>(r,0x40)==job.raw&&
        !field<uintptr_t>(r,0x38)&&field<uintptr_t>(r,0x60)==(uintptr_t)&job.abort&&
        field<uint32_t>(r,0x28)==job.photo_id&&field<uint32_t>(r,0x10)==job.x&&
        field<uint32_t>(r,0x14)==job.y&&field<uint32_t>(r,0x18)==rw&&
        field<uint32_t>(r,0x1c)==rh&&field<uint32_t>(r,0x68)==job.pw&&
        field<uint32_t>(r,0x6c)==job.ph&&field<float>(r,0x20)==job.scale&&
        field<float>(r,0x24)==0.0f;
}
/* Called only after the complete native consumer returns/unwinds, or before
 * any request has been submitted. Pool releases precede the node release. */
static void cleanup(){
    if(job.raw){call(0x8c2668,job.node);job.raw=0;}
    if(job.mono){call(0x8c27e0,job.node);job.mono=0;}
    if(job.node){call(0x8c2568,job.node);job.node=0;}
    dispose((void*)job.output.pixels);job.output.pixels=0;
    dispose((void*)job.tile.pixels);job.tile.pixels=0;
    dispose((void*)job.gray.pixels);job.gray.pixels=0;
    __atomic_store_n(&job.busy,0,__ATOMIC_RELEASE);
#if !defined(IQ4_JPEG8K_HOST80) || defined(IQ4_DVFS_TEST117)
    /* Only this complete fence releases the asynchronous performance owner.
     * A timeout or unknown native release must keep the lease outstanding. */
    iq4_dvfs_leave_117();
#endif
}
static bool finish_cleanup(){try{cleanup();return true;}catch(...){
    /* An unknown native pool release must never expose these resources to a
     * second job. It does not retain a card request, IFM lock or pending bit. */
    __atomic_store_n(&job.busy,4,__ATOMIC_RELEASE);
    return false;
}}
static uint32_t reject_source(uint32_t detail){
    failure(9,detail);timing_finish(9);finish_cleanup();return 9;
}
/* A pool slot is an owning wrapper, not proof of populated source data.
 * 495094 / 4950ac are distinct, side-effect-free package getters. Native
 * cached rendering needs both packages; RAW package[0] owns the RAW blob.
 * Never use the unrelated decoded-view layout to interpret either package. */
static int cached_source(){
    if(!job.raw||!job.mono||!job.raw_package||!job.mono_package)return 0;
    uintptr_t raw_slot,mono_slot,blob;uint32_t blob_bytes;
    return read(job.node+0x88,&raw_slot)&&raw_slot==job.raw&&
        read(job.node+0x90,&mono_slot)&&mono_slot==job.mono&&
        call(0x495094,job.raw)==job.raw_package&&
        call(0x4950ac,job.mono)==job.mono_package&&
        read(job.raw_package,&blob)&&blob>=4096&&
        read(job.raw_package+0x2d888,&blob_bytes)&&blob_bytes;
}
static int tile_shape(){
    return job.tile.format==0&&job.tile.width==job.pw&&job.tile.height==job.ph&&
        job.tile.stride==job.pw*3&&job.tile.pixels&&
        job.gray.format==1&&job.gray.width==job.pw&&job.gray.height==job.ph&&
        job.gray.stride==job.pw&&job.gray.pixels&&
        (uint64_t)job.pw*job.ph*3<=job.tile_bytes&&
        (uint64_t)job.pw*job.ph<=job.gray_bytes;
}
static int derived_roi(uintptr_t settings){
    uint8_t ready;if(!read(settings+0x291,&ready))return 0;
    if(ready)return 1;
    alignas(16) unsigned char matrix[0x118],transform[0x128];
    native<void(*)(void*)>(0x984670)(matrix);
    native<void(*)(void*,uintptr_t)>(0x9846c0)(matrix,settings+4);
    native<void(*)(void*,void*,uintptr_t)>(0x9834e8)(transform,matrix,settings);
    native<void(*)(void*,uintptr_t,uintptr_t)>(0x982498)(transform,settings+0x2b8,settings+0x10);
    native<void(*)(void*)>(0x983540)(transform);
    native<void(*)(void*)>(0x9846b8)(matrix);
    /* Do not set +291. Native 963a28 repeats its own transformation and
     * retains the original processing-path decision. */
    return 1;
}
static int view_bounds(uintptr_t p,uint32_t format,uint32_t components,
                       uintptr_t arena,uint64_t capacity){
    uint32_t values[9],bytes;uintptr_t base;
    if(iq4_native_self_read_01(nullptr,p+4,values,sizeof values)!=1||
       !read(p+0x28,&base)||!read(p+0x30,&bytes))return 0;
    /* CImageBuffer stores region Y at +0xc and X at +0x10.
     * 9043c8 forms base + Y*stride + X*bytes_per_pixel. */
    const uint32_t wholew=values[0],wholeh=values[1],y=values[2],x=values[3];
    const uint32_t w=values[4],h=values[5],fmt=values[6],stride=values[8];
    if(fmt!=format||w<job.pw||h<job.ph||w>job.pw+128||h>job.ph+128||
       (uint64_t)x+w>wholew||(uint64_t)y+h>wholeh||
       (uint64_t)wholew*components>stride||base<arena||
       arena>UINTPTR_MAX-capacity||base>arena+capacity||bytes>arena+capacity-base)return 0;
    const uint64_t end=(uint64_t)(y+h-1)*stride+(uint64_t)(x+w)*components;
    return end<=bytes;
}
static int view_region(uintptr_t p,uint32_t components,uintptr_t *source,
                       uint64_t *remaining,uint32_t *row_stride){
    uintptr_t base;uint32_t bytes,x,y,stride;
    if(!read(p+0x28,&base)||!read(p+0x30,&bytes)||!read(p+0xc,&y)||
       !read(p+0x10,&x)||!read(p+0x24,&stride))return 0;
    const uint64_t offset=(uint64_t)y*stride+(uint64_t)x*components;
    if(offset>bytes||offset>UINTPTR_MAX-base)return 0;
    *source=base+(uintptr_t)offset;*remaining=bytes-offset;*row_stride=stride;return 1;
}
static int assemble(){
    if(!tile_shape()||!private_small_graph())return 0;
    /* The producer reads this descriptor's pixels only after dispatch and
     * the consumer fence. Transfer the completed packed image without a
     * second72MB pixel walk; both allocations retain one cleanup owner. */
    if(!job.orientation){
        const uintptr_t spare=job.output.pixels;
        job.output.pixels=job.tile.pixels;job.tile.pixels=spare;
        job.covered=(uint64_t)job.ow*job.oh;return 1;
    }
    // For a packed 180-degree image the output is simply the input
    // pixels in reverse order. Preserve RGB channel order within pixels.
    if(job.orientation==180&&job.pw==job.ow&&job.ph==job.oh&&job.output.stride==job.ow*3){
        const auto *src=(const uint8_t*)job.tile.pixels;
        auto *dst=(uint8_t*)job.output.pixels;
        const size_t n=(size_t)job.ow*job.oh;
        size_t x=0;
#if defined(__aarch64__) && !defined(IQ4_JPEG24_PACK_HOST82)
        for(;n-x>=16;x+=16){
            auto v=vld3q_u8(src+3*x);
            auto t0=vrev64q_u8(v.val[0]);
            v.val[0]=vextq_u8(t0,t0,8);
            auto t1=vrev64q_u8(v.val[1]);
            v.val[1]=vextq_u8(t1,t1,8);
            auto t2=vrev64q_u8(v.val[2]);
            v.val[2]=vextq_u8(t2,t2,8);
            vst3q_u8(dst+3*(n-x-16),v);
        }
#endif
        for(;x<n;x++)for(size_t k=0;k<3;k++) dst[3*(n-x-1)+k]=src[3*x+k];
        job.covered=n;return 1;
    }
    /* Blocked transpose avoids a whole output-stride jump for every source
     * pixel. Byte stores replace millions of out-of-line memcpy(3) calls. */
    constexpr uint32_t block=32;
    for(uint32_t by=0;by<job.oh;by+=block)for(uint32_t bx=0;bx<job.ow;bx+=block){
        const uint32_t ey=by+block<job.oh?by+block:job.oh;
        const uint32_t ex=bx+block<job.ow?bx+block:job.ow;
        for(uint32_t y=by;y<ey;++y)for(uint32_t x=bx;x<ex;++x){
            uint32_t dx=x,dy=y;
            if(job.orientation==90){dx=job.oh-1-y;dy=x;}
            else if(job.orientation==180){dx=job.ow-1-x;dy=job.oh-1-y;}
            else if(job.orientation==270){dx=y;dy=job.ow-1-x;}
            const uint8_t *src=(const uint8_t*)job.tile.pixels+(size_t)y*job.tile.stride+x*3;
            uint8_t *dst=(uint8_t*)job.output.pixels+(size_t)dy*job.output.stride+dx*3;
            dst[0]=src[0];dst[1]=src[1];dst[2]=src[2];
        }
    }
    job.covered=(uint64_t)job.ow*job.oh;return 1;
}
static void signal_result(int ok){
    native<void(*)(uintptr_t,int)>(0x4149b0)(job.ifm+0xed0,ok);
    /* OsBool may suppress an identical value, but the outer observer must
     * receive an event after synchronous dispatch has completed. */
    native<void(*)(uintptr_t)>(0x70f2f8)(job.ifm+0xed8);
}
struct Hook {uintptr_t va,target,bridge;uint32_t original;};
static const Hook hooks[]={
    {0x8e1940,0x4979d0,(uintptr_t)&iq4_jpeg8k_borrow_80,0},
    {0x8e196c,0x40c8b4,(uintptr_t)&iq4_jpeg8k_dispatch_80,0},
    {0x496b4c,0x48c394,(uintptr_t)&iq4_jpeg8k_load_80,0},
    {0x48c7d4,0x48f390,(uintptr_t)&iq4_jpeg8k_scale_80,0},
    {0x48c948,0x48fff8,(uintptr_t)&iq4_jpeg8k_submit_80,0},
    {0x7b74d8,0x490098,(uintptr_t)&iq4_jpeg8k_request_80,0},
    {0x7b7ed0,0x963a28,(uintptr_t)&iq4_jpeg8k_pixels_80,0},
    {0x7b78c4,0x48fff8,(uintptr_t)&iq4_jpeg8k_publish_80,0},
    {0x7b8308,0x48fff8,(uintptr_t)&iq4_jpeg8k_publish_80,0},
    {0x48c98c,0x713a18,(uintptr_t)&iq4_jpeg8k_wait_80,0},
    {0x7b672c,0x7b749c,(uintptr_t)&iq4_jpeg8k_consume_80,0},
    {0x98d700,0x9a28d0,(uintptr_t)&iq4_jpeg8k_memdest_80,0},
    {0x91af0c,0x74654c,(uintptr_t)&iq4_jpeg8k_workspace_error_80,0},
    {0x963d28,0x9227b0,(uintptr_t)&iq4_jpeg8k_decode_profile_80,0},
    {0x964860,0x919d58,(uintptr_t)&iq4_jpeg8k_process_profile_80,0},
    {0x963c40,0x966350,(uintptr_t)&iq4_jpeg8k_cache_profile_80,0},
    {0x7b8250,0x7b982c,(uintptr_t)&iq4_jpeg24_rgb_pack_82,0},
    {0x7b8298,0x7b976c,(uintptr_t)&iq4_jpeg24_mono_pack_82,0}
};
static uint32_t branch(uintptr_t from,uintptr_t to){
    const int64_t d=(int64_t)to-(int64_t)from;
    if((d&3)||d<-(INT64_C(1)<<27)||d>=(INT64_C(1)<<27))return 0;
    return 0x94000000u|((uint32_t)(d/4)&0x03ffffffu);
}
static int pins(){
#ifdef IQ4_JPEG8K_HOST80
    return iq4_jpeg8k_test_pins_80();
#else
    for(const Hook &h:hooks){uint32_t op;
        if(!read(h.va,&op)||!branch(h.va,h.bridge)||op!=branch(h.va,h.bridge))return 0;}
    unsigned char data[64];
    for(const auto &p:Jpeg8kPins80)for(size_t offset=0;offset<p.bytes;offset+=sizeof data){
        size_t n=p.bytes-offset;if(n>sizeof data)n=sizeof data;
        if(iq4_native_self_read_01(nullptr,p.va+offset,data,n)!=1||
           !iq4_jpeg8k_normalize_pins_80(p.va+offset,data,n)||memcmp(data,p.data+offset,n))return 0;
    }
    return 1;
#endif
}
}

extern "C" int iq4_jpeg8k_normalize_pins_80(uintptr_t va,void *bytes,size_t n){
    if(!bytes||va>UINTPTR_MAX-n)return 0;
    for(const Hook &h:hooks){
        if(h.va>=va+n||h.va+4<=va)continue;
        if(h.va<va||h.va+4>va+n)return 0;
        uint32_t op;memcpy(&op,(char*)bytes+h.va-va,4);
        const uint32_t original=branch(h.va,h.target),patched=branch(h.va,h.bridge);
        if(op!=original&&(!patched||op!=patched))return 0;
        memcpy((char*)bytes+h.va-va,&original,4);
    }
    return 1;
}
static uint32_t begin_cached(uintptr_t task,uintptr_t ifm,uint32_t index,uintptr_t node,uint32_t mode,
                             uintptr_t encoder,uintptr_t output,uint32_t capacity){
#if !defined(IQ4_JPEG8K_HOST80) || defined(IQ4_DVFS_TEST117)
    /* Reserve before publishing preparation. On admission it belongs to the
     * job, not this producer's stack: late consumers may outlive end_80. */
    iq4_dvfs_enter_117();
#endif
    unsigned zero=0;if(!__atomic_compare_exchange_n(&job.busy,&zero,3,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE)){
#if !defined(IQ4_JPEG8K_HOST80) || defined(IQ4_DVFS_TEST117)
        iq4_dvfs_leave_117();
#endif
        // A concurrent cached IQP producer or an earlier consumer still
        // owns this slot. The card dispatcher preserves pending work on 7.
        // Never turn an unknown native release into a retry.
        return zero==4?10:7;
    }
    {Lock l;memset((char*)&job+offsetof(Job,failure),0,sizeof job - offsetof(Job,failure));
        job.task=task;job.ifm=ifm;job.index=index;job.owner=tid();job.mode=mode;
        job.cached_network=encoder!=0;job.external_encoder=encoder;
        job.external_buffer=output;job.external_capacity=capacity;
        job.scale=1.0f;}
    __atomic_store_n(&recorded_mode,mode,__ATOMIC_RELEASE);
    job.profile_serial=timing_begin(mode);
    if(!private_small_graph())return reject_source(IQ4_JPEG8K_DETAIL_SIZE80);
    if(!pins())return reject_source(IQ4_JPEG8K_DETAIL_INTERFACE80);
    if((!job.cached_network&&!task)||!ifm||!node||index>0x7fffffffu||
       (job.cached_network&&(!output||capacity!=104857600)))return reject_source(IQ4_JPEG8K_DETAIL_IDENTITY80);
    int32_t degrees;uintptr_t slot,mono_slot;
    if(!read(node+0x38,&job.w)||!read(node+0x3c,&job.h)||
       !read(node+0x70,&degrees)||!read(node+0x88,&slot))
        return reject_source(IQ4_JPEG8K_DETAIL_IDENTITY80);
    if(!slot||!read(node+0x90,&mono_slot)||!mono_slot)
        return reject_source(IQ4_JPEG8K_DETAIL_CACHE80);
    uint32_t edge=small_edge;
    if(job.cached_network&&mode==0){
        const uint32_t large=job.w>job.h?job.w:job.h;
        const uint32_t limited=(uint32_t)((float)large*0.49f);
        edge=cached_4k_edge<limited?cached_4k_edge:limited;
    }
    const int shape=iq4_jpeg24_shape_81(job.w,job.h,edge,&job.ow,&job.oh,&job.scale);
    if(!shape||
       job.w>14204||job.h>14204||(job.w&1)||(job.h&1))
        return reject_source(IQ4_JPEG8K_DETAIL_SIZE80);
    /* 48c88c..48c894 converts the node's signed integer degrees to float. */
    if(degrees==0)job.orientation=0;else if(degrees==90)job.orientation=90;
    else if(degrees==180)job.orientation=180;else if(degrees==270||degrees==-90)job.orientation=270;
    else return reject_source(IQ4_JPEG8K_DETAIL_ORIENTATION80);
    const uint64_t outbytes=(uint64_t)job.ow*job.oh*3;
    const uint32_t mw=job.ow,mh=job.oh;
    job.tile_bytes=(size_t)mw*mh*3;job.gray_bytes=(size_t)mw*mh;
    if(outbytes>UINT64_C(176947200)||job.tile_bytes>UINT64_C(151400000)){
        timing_finish(10);finish_cleanup();return 10;
    }
    try{
        call(0x8c253c,node);job.node=node;
        job.photo_id=native<uint32_t(*)(uintptr_t)>(0x48da44)(node);
        job.source_angle=(float)degrees;
        NativeRect rect;
        native<void(*)(NativeRect*,int32_t,int32_t,int32_t,int32_t)>(0x457cf0)
            (&rect,0,0,(int32_t)job.w,(int32_t)job.h);
        NativeRect transformed=native<NativeRect(*)(uintptr_t,uintptr_t,uint32_t)>(0x487e98)
            ((uintptr_t)&rect,node,1);
        job.initial_rect[0]=transformed.x;job.initial_rect[1]=transformed.y;
        job.initial_rect[2]=transformed.w;job.initial_rect[3]=transformed.h;
        /* These non-deleting destructors only restore the native vtable.
         * Both objects and the transform matrix have stack-only ownership. */
        native<void(*)(NativeRect*)>(0x457ca4)(&transformed);
        native<void(*)(NativeRect*)>(0x457ca4)(&rect);
        job.raw=call(0x8c25c0,node);
        if(job.raw!=slot)return reject_source(IQ4_JPEG8K_DETAIL_CACHE80);
        job.mono=call(0x8c2750,node);
        if(job.mono!=mono_slot)return reject_source(IQ4_JPEG8K_DETAIL_CACHE80);
        job.raw_package=call(0x495094,job.raw);
        job.mono_package=call(0x4950ac,job.mono);
        if(job.raw_package<4096||job.mono_package<4096||!cached_source())
            return reject_source(IQ4_JPEG8K_DETAIL_CACHE80);
        /* 495094 returns a RAW package, not the temporary decoded view.
         * The actual reader is initialized by 960478 on the consumer; its
         * typed geometry is checked there, before native pixel processing. */
        job.output={0,job.ow,job.oh,job.ow*3,(uintptr_t)allocate((size_t)outbytes)};
        if(job.orientation==90||job.orientation==270){
            job.output.width=job.oh;job.output.height=job.ow;job.output.stride=job.oh*3;}
        job.tile.pixels=(uintptr_t)allocate(job.tile_bytes);
        job.gray.pixels=(uintptr_t)allocate(job.gray_bytes);
        if(!job.output.pixels||!job.tile.pixels||!job.gray.pixels){timing_finish(10);finish_cleanup();return 10;}
        job.generation=++sequence;__atomic_store_n(&job.busy,1,__ATOMIC_RELEASE);return 0;
    }catch(...){timing_finish(10);finish_cleanup();return 10;}
}
extern "C" uint32_t iq4_jpeg8k_begin_mode_80(uintptr_t task,uintptr_t ifm,uint32_t index,uintptr_t node,uint32_t mode){
    return begin_cached(task,ifm,index,node,mode,0,0,0);
}
extern "C" uint32_t iq4_jpeg_cached_begin_80(uintptr_t ifm,uint32_t index,uintptr_t node,uint32_t mode,
                                           uintptr_t encoder,uintptr_t output,uint32_t capacity){
    if(!encoder||!output||capacity!=104857600)return 9;
    return begin_cached(0,ifm,index,node,mode,encoder,output,capacity);
}
extern "C" uint32_t iq4_jpeg8k_failure_80(){return __atomic_load_n(&job.failure,__ATOMIC_ACQUIRE)&0xffff;}
extern "C" uint32_t iq4_jpeg8k_detail_80(){return __atomic_load_n(&job.failure,__ATOMIC_ACQUIRE)>>16;}
extern "C" uint32_t iq4_jpeg8k_mode_80(){return __atomic_load_n(&recorded_mode,__ATOMIC_ACQUIRE);}
extern "C" int iq4_power_render_observe_116(Iq4PowerRender116 *out){
 if(!out)return 0;
 /* Unlike timing.active, busy remains2 while a detached consumer may still
  * process RAW. Neither owning lock nor TimingLock is acquired here. */
 *out={__atomic_load_n(&job.busy,__ATOMIC_ACQUIRE)};
 return 1;
}
extern "C" int iq4_jpeg8k_timing_80(Iq4Jpeg8kTiming80 *out){
    if(!out)return 0;TimingLock l;*out=timing;return timing.serial?1:0;
}
extern "C" void iq4_jpeg_timing_81_begin(uint32_t mode,uintptr_t ifm,uint32_t index,uintptr_t node){
    if(mode!=0)return;
    const uint64_t serial=timing_begin(0);uint32_t photo=0;
    const int valid=ifm>=4096&&node>=4096&&read(node+0xdc,&photo);
    TimingLock l;if(valid&&timing.serial==serial){
        observed.ifm=ifm;observed.node=node;observed.index=index;
        observed.photo_id=photo;observed.serial=serial;
    }
}
extern "C" void iq4_jpeg_timing_81_end(int result){timing_finish((uint32_t)result);}
extern "C" uint64_t iq4_jpeg8k_clock_80(){
    const uint64_t value=clock_raw();
    if(!value){TimingLock l;if(timing.active&&timing_owner==tid())timing.clock_error=1;}
    return value;
}
extern "C" void iq4_jpeg8k_timing_add_80(uint32_t phase,uint64_t ns){
    if(phase!=IQ4_JPEG8K_ENCODE80&&phase!=IQ4_JPEG8K_WRITE80)return;
    TimingLock l;if(!timing.active||timing_owner!=tid())return;
    uint64_t *value=phase==IQ4_JPEG8K_ENCODE80?&timing.encode_ns:&timing.write_ns;
    if(ns>UINT64_MAX-*value){timing.clock_error=1;return;}*value+=ns;
}
extern "C" Iq4Jpeg8kDecodedView80 iq4_jpeg8k_decode_profile_80(
    uintptr_t a0,uintptr_t a1,uintptr_t a2,uintptr_t a3,uintptr_t a4,uintptr_t a5,uintptr_t a6,uintptr_t a7,
    uintptr_t a8,uintptr_t a9,uintptr_t a10,uintptr_t a11,uintptr_t a12,uintptr_t a13,uintptr_t a14,uintptr_t a15,
    uintptr_t a16,uintptr_t a17){
    static_assert(sizeof(Iq4Jpeg8kDecodedView80)==96&&alignof(Iq4Jpeg8kDecodedView80)==8,"native decoded view sret ABI");
    MeasureScope measure(MEASURE_DECODE,consumer_measure());
    return native<Iq4Jpeg8kDecodedView80(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,
        uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)>(0x9227b0)
        (a0,a1,a2,a3,a4,a5,a6,a7,a8,a9,a10,a11,a12,a13,a14,a15,a16,a17);
}
extern "C" void iq4_jpeg8k_process_profile_80(uintptr_t a0,uintptr_t a1,uintptr_t a2,uintptr_t a3,uintptr_t a4,
    uintptr_t a5,uintptr_t a6,uintptr_t a7,uintptr_t a8){
    MeasureScope measure(MEASURE_PROCESS,consumer_measure());
    native<void(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)>(0x919d58)
        (a0,a1,a2,a3,a4,a5,a6,a7,a8);
}
extern "C" void iq4_jpeg8k_cache_profile_80(uintptr_t a0,uint32_t a1,uintptr_t a2,uintptr_t a3,uintptr_t a4,uintptr_t a5){
    MeasureScope measure(MEASURE_CACHE,consumer_measure());
    native<void(*)(uintptr_t,uint32_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)>(0x966350)(a0,a1,a2,a3,a4,a5);
}
extern "C" uint32_t iq4_jpeg8k_end_80(uint32_t result){
    if(!owner())return result?result:11;
    uint32_t f=iq4_jpeg8k_failure_80();if(!f&&!result&&job.covered!=(uint64_t)job.ow*job.oh)f=11;
    int clean;uintptr_t final_pixels=0;
    for(;;){
        while(__atomic_load_n(&job.terminal,__ATOMIC_ACQUIRE)==2){}
        Lock l;if(job.terminal==2)continue;
        clean=!job.submitted||job.terminal==1;
        /* Stock8e17c8 also returns7 after a successful render when its later
         * photo lookup or outer notification fails. This is not the null IFM
         * try-lock branch: the private24 request has completed and supplied
         * all output pixels. Retrying that exact capture indefinitely keeps
         * pending256 alive without reaching the RGB callback. Only this
         * positively completed card-render owner becomes terminal failure;
         * pre-borrow busy and unknown/late consumer cleanup retain their own
         * existing contracts. No source, card client or pending flag is reset. */
        if(!f&&result==7&&job.mode==2&&!job.cached_network&&clean&&
           job.borrowed&&job.submitted&&job.terminal==1&&job.published&&
           job.rendered&&!job.abort&&job.covered==(uint64_t)job.ow*job.oh){
            failure(11);f=iq4_jpeg8k_failure_80();
        }
        __atomic_store_n(&job.busy,clean?3:2,__ATOMIC_RELEASE);
        if(!clean){__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);
            final_pixels=job.output.pixels;job.output.pixels=0;}
        break;
    }
    if(!clean&&!f)f=11;
    timing_finish(f?f:result);
    if(clean){
        const uint64_t profile=job.profile_serial;
        if(!finish_cleanup()&&!f&&(result==0||result==7)){
            /* Uncertain release is neither a completed save nor a retryable
             * renderer. Keep the RAW and expose this job's resource error. */
            f=10;
            TimingLock l;
            if(profile&&timing.serial==profile)timing.result=f;
        }
    }else{
        /* Native consumer only writes tile/gray; the final image has never
         * been handed to a late consumer. Release it immediately. */
        dispose((void*)final_pixels);
    }
    return f?f:result;
}
extern "C" uintptr_t iq4_jpeg8k_borrow_80(uintptr_t ifm){
    const uintptr_t original=call(0x4979d0,ifm);
    if(!owner()||ifm!=job.ifm||!original)return original;
    uint32_t refs;if(!read(ifm+0x7f4cc40,&refs)||refs!=1){
        failure(10);call(0x497a9c,ifm);return 0;}
    job.borrowed=1;return (uintptr_t)&job.output;
}
extern "C" void iq4_jpeg8k_dispatch_80(uintptr_t property,int32_t index){
    if(!owner()||property!=job.ifm+0xb58||(uint32_t)index!=job.index){
        native<void(*)(uintptr_t,int32_t)>(0x40c8b4)(property,index);return;}
    if(!job.borrowed){failure(10);signal_result(0);return;}
    for(unsigned i=0;i<1&&!iq4_jpeg8k_failure_80();++i){
        job.x=job.y=0;job.tw=job.w;job.th=job.h;job.pw=job.ow;job.ph=job.oh;
        const uintptr_t pixels=job.tile.pixels,gray=job.gray.pixels;
        job.tile={0,job.pw,job.ph,job.pw*3,pixels};job.gray={1,job.pw,job.ph,job.pw,gray};
        {Lock l;job.submitted=job.terminal=job.published=job.rendered=job.no_publish=0;job.consumer=0;
            job.consumed_generation=0;job.abort=0;job.generation=++sequence;}
        try{MeasureScope measure(MEASURE_RENDER,true);
            native<void(*)(uintptr_t,int32_t)>(0x496ab0)(job.ifm,index);}
        catch(...){failure(11);throw;}
        if(!job.submitted||__atomic_load_n(&job.terminal,__ATOMIC_ACQUIRE)!=1||
           !job.published||!job.rendered||job.abort||
           call(0x41497c,job.ifm+0xed0)!=1){failure(11);break;}
        {MeasureScope measure(MEASURE_ASSEMBLE,true);if(!assemble()){failure(11);break;}}
        {TimingLock l;if(timing.active)++timing.tiles;}
    }
    if(job.covered!=(uint64_t)job.ow*job.oh)failure(11);
    signal_result(!iq4_jpeg8k_failure_80());
}
extern "C" void iq4_jpeg8k_load_80(uintptr_t manager,int32_t index,uintptr_t rgb,uint32_t cap,uintptr_t mono){
#if !defined(IQ4_JPEG8K_HOST80) || defined(IQ4_DVFS_TEST117)
    Iq4DvfsWork117 performance; /* Native preparation, including 4K/replay. */
#endif
    if(!owner()||!job.borrowed||(uint32_t)index!=job.index){
        uint64_t serial=0;uintptr_t expected_ifm=0,actual_ifm=0;
        if(native_timing_owner()){
            TimingLock l;if(observed.index==(uint32_t)index){serial=observed.serial;expected_ifm=observed.ifm;}
        }
        const int measured=serial&&rgb>=4096&&mono>=4096&&
            read(manager+0x328,&actual_ifm)&&actual_ifm==expected_ifm;
        if(measured){TimingLock l;if(timing.serial==serial){observed.manager=manager;
            observed.rgb=rgb;observed.mono=mono;observed.loading=1;}}
        try{MeasureScope measure(MEASURE_RENDER,measured);
            native<void(*)(uintptr_t,int32_t,uintptr_t,uint32_t,uintptr_t)>(0x48c394)(manager,index,rgb,cap,mono);}
        catch(...){if(measured){TimingLock l;if(observed.serial==serial)observed.loading=0;}throw;}
        if(measured){TimingLock l;if(observed.serial==serial)observed.loading=0;}
        return;
    }
    uintptr_t ifm;if(!read(manager+0x328,&ifm)||ifm!=job.ifm){failure(9,IQ4_JPEG8K_DETAIL_INTERFACE80);return;}
    job.manager=manager;job.loading=1;
    try{native<void(*)(uintptr_t,int32_t,uintptr_t,uint32_t,uintptr_t)>(0x48c394)
        (manager,index,(uintptr_t)&job.tile,(uint32_t)job.tile_bytes,(uintptr_t)&job.gray);}
    catch(...){job.loading=0;throw;}job.loading=0;
}
extern "C" const float *iq4_jpeg8k_scale_80(const float *v,const float *lo,const float *hi){
    if(owner()&&job.loading)return &job.scale;
    return native<const float*(*)(const float*,const float*,const float*)>(0x48f390)(v,lo,hi);
}
extern "C" void iq4_jpeg8k_submit_80(uintptr_t property,uintptr_t request){
    if(!owner()||!job.loading){
        Request r;uintptr_t manager=0,queue=0;uint64_t serial=0;
        if(native_timing_owner()){TimingLock l;if(observed.loading){manager=observed.manager;serial=observed.serial;}}
        if(serial&&read(request,&r)&&read(manager+0x4d0,&queue)&&property==queue+8){
            TimingLock l;
            if(timing.active&&timing.serial==serial&&observed.serial==serial&&
               field<uintptr_t>(r,0x48)==observed.rgb&&field<uintptr_t>(r,0x50)==observed.mono&&
               field<uintptr_t>(r,0x58)==observed.node&&field<uint32_t>(r,0x28)==observed.photo_id&&
               (field<uintptr_t>(r,0x38)||field<uintptr_t>(r,0x40))&&field<uintptr_t>(r,0x60)&&
               !field<uint8_t>(r,0x70)&&!field<uint8_t>(r,0x71)){
                observed.queue=queue;observed.request=r;observed.submitted=1;
            }
        }
        native<void(*)(uintptr_t,uintptr_t)>(0x48fff8)(property,request);return;
    }
    Request r;uintptr_t queue;
    if(!read(request,&r)||!read(job.manager+0x4d0,&queue)||property!=queue+8||
       field<uintptr_t>(r,0x48)!=(uintptr_t)&job.tile||field<uintptr_t>(r,0x50)!=(uintptr_t)&job.gray||
       field<uintptr_t>(r,0x58)!=job.node||field<uintptr_t>(r,0x40)!=job.raw||
       field<uint32_t>(r,0x28)!=job.photo_id||
       field<int32_t>(r,0x10)!=job.initial_rect[0]||field<int32_t>(r,0x14)!=job.initial_rect[1]||
       field<int32_t>(r,0x18)!=job.initial_rect[2]||field<int32_t>(r,0x1c)!=job.initial_rect[3]||
       field<float>(r,0x24)!=job.source_angle||
       field<uint8_t>(r,0x70)||field<uint8_t>(r,0x71)){
        failure(9,IQ4_JPEG8K_DETAIL_REQUEST80);return;}
    if(!cached_source()){failure(9,IQ4_JPEG8K_DETAIL_CACHE80);return;}
    /* Native producer may supply BOTH a file loader (+38) and RAW (+40).
     * Consumer gives the loader priority. Select the fully populated, held
     * cached RAW+mono path in this private copy only: a queued/late consumer
     * must never borrow the producer's loader or card lifetime. Producer
     * retains its independent sp+380 loader and performs normal close/unlock.
     * Pure file-only requests are not converted to invented cache packages. */
    put(r,0x38,(uintptr_t)0);
    /* Request is X,Y. 7b7dc0..7b7df4 swaps it into Settings Y,X,
     * whose derived rectangle is then transformed by 982498. */
    put(r,0x10,job.x);put(r,0x14,job.y);put(r,0x18,job.tw);put(r,0x1c,job.th);
    put(r,0x20,job.scale);put(r,0x24,0.0f);put(r,0x60,(uintptr_t)&job.abort);
    put(r,0x68,job.pw);put(r,0x6c,job.ph);
    job.queue=queue;job.result=r;job.result_property=queue+0x1e0;
    __atomic_store_n(&job.submitted,1,__ATOMIC_RELEASE);
    native<void(*)(uintptr_t,uintptr_t)>(0x48fff8)(property,(uintptr_t)&r);
}
extern "C" Request iq4_jpeg8k_request_80(uintptr_t property){
    Request r=native<Request(*)(uintptr_t)>(0x490098)(property);
    {Lock l;
      if((job.busy==1||job.busy==2)&&job.submitted&&!job.terminal&&
         property==job.queue+8&&request_matches(r)){
          job.consumer=tid();job.consumed_generation=job.generation;
      }
    }
    {TimingLock l;
      if(timing.active&&timing.mode==0&&observed.serial==timing.serial&&observed.submitted&&
         property==observed.queue+8&&same_native_request(r,observed.request))observed.consumer=tid();
    }
    return r;
}
extern "C" int iq4_jpeg8k_pixels_80(uintptr_t renderer,uintptr_t metadata,uintptr_t rgba,uintptr_t mono,uintptr_t settings,uintptr_t color,uintptr_t abort){
    int own;
    {Lock l;own=(job.busy==1||job.busy==2)&&job.submitted&&job.consumer==tid()&&
        job.consumed_generation==job.generation&&abort==(uintptr_t)&job.abort;}
    if(!own){
        uint64_t serial=0;
        {TimingLock l;if(timing.active&&timing.mode==0&&observed.serial==timing.serial&&
            observed.consumer==tid()&&abort==field<uintptr_t>(observed.request,0x60)){
            serial=observed.serial;observed.pixel_active=1;}}
        int result;
        try{result=native<int(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)>(0x963a28)
            (renderer,metadata,rgba,mono,settings,color,abort);}
        catch(...){if(serial){TimingLock l;if(observed.serial==serial)observed.pixel_active=0;}throw;}
        if(serial){TimingLock l;if(timing.active&&observed.serial==serial){
            observed.pixel_active=0;if(result==1)++timing.tiles;}}
        return result;
    }
    float scale;uint32_t w,h,x,y,dy,dx,dw,dh;uint64_t capacity,decoded;
    uintptr_t reader;
    /* 7b7a54 initializes this reader before this hook. Its six metadata
     * getters supply the exact 16-bit decoded-view constructor dimensions.
     * RAW package +14/+50 are unrelated vector/metadata fields. */
    int valid=read(renderer+0x1a8,&reader)&&reader>=4096;
    if(valid){
        const uint32_t fullw=native<uint32_t(*)(uintptr_t)>(0x943378)(reader);
        const uint32_t fullh=native<uint32_t(*)(uintptr_t)>(0x9431f8)(reader);
        const uint32_t cropx=native<uint32_t(*)(uintptr_t)>(0x943078)(reader);
        const uint32_t cropy=native<uint32_t(*)(uintptr_t)>(0x9437f8)(reader);
        const uint32_t activew=native<uint32_t(*)(uintptr_t)>(0x943978)(reader);
        const uint32_t activeh=native<uint32_t(*)(uintptr_t)>(0x943c88)(reader);
        valid=activew==job.w&&activeh==job.h&&
            iq4_jpeg8k_decoded_bytes_80(fullw,fullh,cropx,cropy,activew,activeh,&decoded);
    }
    if(!valid){
        failure(9,IQ4_JPEG8K_DETAIL_METADATA80);__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);
        native<void(*)(uintptr_t,uint32_t,uint32_t)>(0x904010)(rgba,0,0);
        native<void(*)(uintptr_t,uint32_t,uint32_t)>(0x904010)(mono,0,0);return 0;
    }
    /* +2b8 derived ROI does not exist until 963a28 transforms Settings.
     * Validate the public rectangle and derive it through the native matrix.
     * Ordinary +71=0 adds 6*int(1/scale)-1 trailing pixels: 5 at scale1,
     * 11 for the new 5660/14204 small-scale request. */
    const uint32_t extra=6*(uint32_t)(1.0f/job.scale)-1;
    if(!read(settings,&scale)||scale!=job.scale||!read(settings+0x10,&y)||
       !read(settings+0x14,&x)||!read(settings+0x18,&w)||!read(settings+0x1c,&h)||
       x!=job.x||y!=job.y||w!=job.tw+extra||h!=job.th+extra||
       !derived_roi(settings)||!read(settings+0x2b8,&dy)||!read(settings+0x2bc,&dx)||
       !read(settings+0x2c0,&dw)||!read(settings+0x2c4,&dh)||
       dx!=job.x||dy!=job.y||dw<job.tw||dh<job.th||dw>job.tw+128||dh>job.th+128){
        failure(9,IQ4_JPEG8K_DETAIL_REQUEST80);__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);
        native<void(*)(uintptr_t,uint32_t,uint32_t)>(0x904010)(rgba,0,0);
        native<void(*)(uintptr_t,uint32_t,uint32_t)>(0x904010)(mono,0,0);return 0;}
    /* Conservative admission guard, not an exact native workspace formula:
     * the RAW processor can retain several 16-bit multi-channel intermediates
     * at once. Its allocation failure is independently caught below. */
    uint32_t aux=0;
    const uint64_t workspace=decoded+(uint64_t)(job.pw+128)*(job.ph+128)*20+UINT64_C(67108864);
    /* Low-scale normal JPEG has Settings+30=0, so the input-sized fmt13
     * auxiliary plane is absent. The native graph reserves RGBA4, mono1 and
     * two six-byte intermediates; use 20B/output-pixel plus margins.
     * Native allocation checking and the exact OOM hook remain authoritative. */
    if((private_small_graph()&&(!read(settings+0x30,&aux)||aux||scale<=0.0f||scale>0.5f))||
       !read(renderer+0x198,&capacity)||workspace>capacity){
        failure(10);__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);
        native<void(*)(uintptr_t,uint32_t,uint32_t)>(0x904010)(rgba,0,0);
        native<void(*)(uintptr_t,uint32_t,uint32_t)>(0x904010)(mono,0,0);return 0;}
    int ok=native<int(*)(uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t,uintptr_t)>(0x963a28)
        (renderer,metadata,rgba,mono,settings,color,abort);
    /* 919d58 returns void after its out-of-memory log, so 963a28 may report 1
     * while its views still contain a previous render. Never copy those. */
    if(__atomic_load_n(&job.abort,__ATOMIC_ACQUIRE)||iq4_jpeg8k_failure_80())ok=0;
    uintptr_t arena;
    if(ok&&(!read(renderer+0x1a0,&arena)||!view_bounds(rgba,5,4,arena,capacity)||
            !view_bounds(mono,12,1,arena,capacity)||
            !view_region(rgba,4,&job.rgba_source,&job.rgba_source_bytes,&job.rgba_stride)||
            !view_region(mono,1,&job.mono_source,&job.mono_source_bytes,&job.mono_stride)))ok=0;
    if(!ok){failure(11);__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);
        native<void(*)(uintptr_t,uint32_t,uint32_t)>(0x904010)(rgba,0,0);
        native<void(*)(uintptr_t,uint32_t,uint32_t)>(0x904010)(mono,0,0);}
    __atomic_store_n(&job.rendered,ok?1u:0u,__ATOMIC_RELEASE);return ok;
}
static int pack_owned(){Lock l;return (job.busy==1||job.busy==2)&&private_small_graph()&&
    job.submitted&&job.consumer==tid()&&job.consumed_generation==job.generation;}
extern "C" void iq4_jpeg24_rgb_pack_82(uintptr_t thread,uintptr_t src,uintptr_t dst,
                                      uint32_t w,uint32_t h,uint32_t stride){
    const int own=pack_owned();MeasureScope measure(MEASURE_PACK,own?consumer_measure():native_timing_consumer());
    if(!own){native<void(*)(uintptr_t,uintptr_t,uintptr_t,uint32_t,uint32_t,uint32_t)>(0x7b982c)
        (thread,src,dst,w,h,stride);return;}
    if(job.abort||!job.rendered||src!=job.rgba_source||dst!=job.tile.pixels||
       w!=job.pw||h!=job.ph||stride!=job.rgba_stride||
       !iq4_jpeg24_pack_rgb_82((void*)src,job.rgba_source_bytes,stride,(void*)dst,job.tile_bytes,w,h)){
        failure(11);__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);
    }
}
extern "C" void iq4_jpeg24_mono_pack_82(uintptr_t thread,uintptr_t src,uintptr_t dst,
                                       uint32_t w,uint32_t h,uint32_t stride){
    const int own=pack_owned();MeasureScope measure(MEASURE_PACK,own?consumer_measure():native_timing_consumer());
    if(!own){native<void(*)(uintptr_t,uintptr_t,uintptr_t,uint32_t,uint32_t,uint32_t)>(0x7b976c)
        (thread,src,dst,w,h,stride);return;}
    if(job.abort||!job.rendered||src!=job.mono_source||dst!=job.gray.pixels||
       w!=job.pw||h!=job.ph||stride!=job.mono_stride||
       !iq4_jpeg24_pack_mono_82((void*)src,job.mono_source_bytes,stride,(void*)dst,job.gray_bytes,w,h)){
        failure(11);__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);
    }
}
extern "C" void iq4_jpeg8k_workspace_error_80(uint32_t kind,uintptr_t source,
                                              uint32_t line,uintptr_t message){
    {Lock l;
        if((job.busy==1||job.busy==2)&&job.submitted&&job.consumer==tid()&&
           job.consumed_generation==job.generation){
            failure(10);__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);
        }
    }
    native<void(*)(uint32_t,uintptr_t,uint32_t,uintptr_t)>(0x74654c)(kind,source,line,message);
}
extern "C" void iq4_jpeg8k_publish_80(uintptr_t property,uintptr_t request){
    Request r;
    {Lock l;
      if((job.busy==1||job.busy==2)&&job.submitted&&job.consumer==tid()&&job.consumed_generation==job.generation&&
         property==job.queue+0x1e0){
        /* Claim the exact private consumer result even if it is malformed or
         * failed before ROI writeback. Never bypass the lifetime fence and
         * notify its producer before native consumer scopes have ended. */
        if(read(request,&r)&&request_matches(r,true))job.result=r;
        else{failure(9,IQ4_JPEG8K_DETAIL_REQUEST80);__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);put(job.result,0,(uint8_t)0);}
        job.result_property=property;job.published=1;return;
      }
    }
    native<void(*)(uintptr_t,uintptr_t)>(0x48fff8)(property,request);
}
static void consumer_finished_80(){
    int detached=0,matched=0,suppress=0;Request result;uintptr_t property=0;
    {Lock l;if((job.busy==1||job.busy==2)&&job.submitted&&!job.terminal&&
        job.consumer==tid()&&job.consumed_generation==job.generation){
        matched=1;detached=job.busy==2;suppress=detached||job.no_publish;
        result=job.result;property=job.result_property;
        if(!job.published||!job.rendered||job.abort){put(result,0,(uint8_t)0);failure(11);}
        job.consumer=0;job.consumed_generation=0; /* This completion is claimed once. */
        __atomic_store_n(&job.terminal,suppress?1u:2u,__ATOMIC_RELEASE);
        if(detached)__atomic_store_n(&job.busy,3,__ATOMIC_RELEASE);
    }}
    if(!matched)return;
    if(detached){finish_cleanup();return;} /* Late result cannot wake another 4K job. */
    if(suppress)return; /* Timed out producer may still be unwinding its observer. */
    try{if(property)native<void(*)(uintptr_t,uintptr_t)>(0x48fff8)(property,(uintptr_t)&result);}
    catch(...){failure(11);__atomic_store_n(&job.terminal,1,__ATOMIC_RELEASE);throw;}
    __atomic_store_n(&job.terminal,1,__ATOMIC_RELEASE);
}
extern "C" void iq4_jpeg8k_consume_80(uintptr_t thread){
#if !defined(IQ4_JPEG8K_HOST80) || defined(IQ4_DVFS_TEST117)
    /* The complete native consumer includes final destructors and unwind;
     * producer wait/timeout alone is never its completion boundary. */
    Iq4DvfsWork117 performance;
#endif
    try{native<void(*)(uintptr_t)>(0x7b749c)(thread);}
    catch(...){consumer_finished_80();native_consumer_finished();throw;}
    consumer_finished_80();native_consumer_finished();
}
extern "C" uintptr_t iq4_jpeg8k_wait_80(uintptr_t thread,uint32_t milliseconds,uintptr_t observer){
    if(!owner()||!job.loading)return native<uintptr_t(*)(uintptr_t,uint32_t,uintptr_t)>(0x713a18)(thread,milliseconds,observer);
    if(!job.submitted)return observer; /* Rejected before enqueue: no asynchronous owner. */
    if(__atomic_load_n(&job.terminal,__ATOMIC_ACQUIRE)==1)return observer;
    const uintptr_t result=native<uintptr_t(*)(uintptr_t,uint32_t,uintptr_t)>(0x713a18)(thread,60000,observer);
    /* Native 48fff8 assigns and notifies; it never waits for producer work.
     * A synchronous notification may wake us before that function returns.
     * The exact publishing phase is the completion fence, not a sleep. */
    for(;;){
        while(__atomic_load_n(&job.terminal,__ATOMIC_ACQUIRE)==2){}
        Lock l;if(job.terminal==2)continue;
        if(job.terminal==1)return result?result:observer;
        /* Claim suppression before the native observer can be destroyed.
         * busy remains producer-owned, so only end may free its final RGB. */
        job.no_publish=1;failure(11);__atomic_store_n(&job.abort,1,__ATOMIC_RELEASE);
        return result;
    }
}

/* No nontrivial automatic objects may exist between here and longjmp. The
 * exact original public 98d8a8 wrapper has already established encoder+8 and
 * its nonzero landing calls jpeg_destroy_compress, then returns count 0. */
[[noreturn]] static void fail_encode_80(uintptr_t compress,uintptr_t encoder,
                                      uintptr_t error,int trusted_error){
    failure(10);
    if(trusted_error){
        *(uint32_t*)(error+0x28)=56; /* Stock JERR_OUT_OF_MEMORY. */
        *(uint32_t*)(error+0x2c)=10; /* Same parameter as native 9a2764. */
        native<void(*)(uintptr_t)>(0x98cf08)(compress);
    }else{
        native<void(*)(uintptr_t,int)>(0x40b060)(encoder+8,1);
    }
    __builtin_unreachable();
}
static int bounded_empty_80(uintptr_t compress){
    /* This callback is installed only on this synchronous encoder invocation.
     * It never allocates, locks, returns suspension, or crosses C++ RAII. */
    const uintptr_t encoder=job.bounded_encoder,error=job.bounded_error;
    uintptr_t actual,exit,owner_pointer;
    const int trusted=read(compress,&actual)&&actual==error&&
        read(error,&exit)&&exit==0x98cf08&&read(error+0xa8,&owner_pointer)&&owner_pointer==encoder;
    fail_encode_80(compress,encoder,error,trusted);
}
extern "C" void iq4_jpeg8k_memdest_80(uintptr_t compress,uintptr_t buffer_pointer,
                                     uintptr_t capacity_pointer){
    uintptr_t encoder=0,vt=0,method=0,buffer=0,error=0,exit=0,error_owner=0;
    uint64_t capacity=0;
    if(!owner()){native<void(*)(uintptr_t,uintptr_t,uintptr_t)>(0x9a28d0)
        (compress,buffer_pointer,capacity_pointer);return;}
    const int selected=job.cached_network?(encoder=job.external_encoder,encoder!=0):read(job.task+0x1f0,&encoder);
    const uintptr_t expected_buffer=job.cached_network?job.external_buffer:job.task+0x1f8;
    const uint64_t expected_capacity=job.cached_network?job.external_capacity:UINT64_C(104857600);
    const int own=selected&&read(encoder,&vt)&&vt==0xdce100&&
        read(vt+0x20,&method)&&method==0x98d8a8&&compress==encoder+0x140&&
        read(buffer_pointer,&buffer)&&buffer==expected_buffer;
    if(!own){native<void(*)(uintptr_t,uintptr_t,uintptr_t)>(0x9a28d0)
        (compress,buffer_pointer,capacity_pointer);return;}
    /* Before any native setup allocation can fail, prove its error landing.
     * A changed error-manager identity is rejected through the known live
     * encoder+8 landing instead of invoking an unproven callback. */
    const int trusted=read(compress,&error)&&error==encoder+0x388&&
        read(error,&exit)&&exit==0x98cf08&&read(error+0xa8,&error_owner)&&error_owner==encoder;
    if(!trusted)fail_encode_80(compress,encoder,error,0);
    if(job.covered!=(uint64_t)job.ow*job.oh||iq4_jpeg8k_failure_80()||
       !read(capacity_pointer,&capacity)||capacity!=expected_capacity)
        fail_encode_80(compress,encoder,error,1);
    native<void(*)(uintptr_t,uintptr_t,uintptr_t)>(0x9a28d0)(compress,buffer_pointer,capacity_pointer);
    uintptr_t dest=0,fields[10];
    if(!read(compress+0x28,&dest)||
       iq4_native_self_read_01(nullptr,dest,fields,sizeof fields)!=1||
       fields[0]!=buffer||fields[1]!=capacity||fields[2]!=0x9a2658||
       fields[3]!=0x9a26e8||fields[4]!=0x9a2660||fields[5]!=buffer_pointer||
       fields[6]!=capacity_pointer||fields[7]!=0||fields[8]!=buffer||fields[9]!=capacity){
        fail_encode_80(compress,encoder,error,1);
    }
    job.bounded_compress=compress;job.bounded_encoder=encoder;job.bounded_error=error;
    *(uintptr_t*)(dest+0x18)=(uintptr_t)&bounded_empty_80;
}
