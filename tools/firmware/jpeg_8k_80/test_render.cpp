#include "render.h"
#include "geometry.h"
#include "../power_diagnostics_116/activity.h"
#include <assert.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <stdio.h>
#include <stdlib.h>
#include <setjmp.h>
#include <string.h>
#include <thread>
#include <vector>

#ifdef IQ4_DVFS_TEST117
static std::atomic<unsigned> performance_leases117{0},performance_enters117{0},performance_leaves117{0};
extern "C" void iq4_dvfs_enter_117(){++performance_leases117;++performance_enters117;}
extern "C" void iq4_dvfs_leave_117(){assert(performance_leases117.fetch_sub(1)>0);++performance_leaves117;}
extern "C" void iq4_dvfs_boost_117(){}
#endif

namespace {
using Request=Iq4Jpeg8kRequest80;
struct RGB {uint32_t format,width,height,stride;uintptr_t pixels;};
struct NativeRect {uintptr_t vtable;int32_t x,y,w,h;};
/* This is the native CImageBuffer view, not the 24-byte packed RGB target.
 * 9043c8 adds region_y*stride + region_x*bytes_per_pixel to base. */
struct NativeView {
    uint32_t flags,whole_w,whole_h,region_y,region_x,width,height,format,alignment,stride;
    uintptr_t base;uint32_t bytes;
};
static_assert(sizeof(NativeRect)==24,"native rectangle sret ABI");
static_assert(offsetof(NativeView,region_y)==0xc&&offsetof(NativeView,region_x)==0x10&&
              offsetof(NativeView,base)==0x28&&offsetof(NativeView,bytes)==0x30,"native CImageBuffer ABI");
constexpr uintptr_t ifm=0x10000000,manager=0x20000000,queue=0x30000000,renderer=0x40000000;
constexpr uintptr_t reader=0x41000000;
constexpr uint32_t source_w=32,source_h=24;
/* 495094 returns the RAW package, not the renderer's temporary CImageBuffer.
 * Keep them distinct so a successful fixture cannot invent a shared layout. */
alignas(16) unsigned char node[0xe0],raw_package[0x2d8a0],mono_package[0x60],raw_blob[0x40],raw_view[0x60],raw[0x50],mono[0x50];
thread_local uint64_t current_tid=1;
std::atomic<uint64_t> profile_clock_ns{1000000};
bool profile_clock_bad;
Request queued,result,foreign_submitted;
enum class Source {CACHE_ONLY,BOTH,FILE_ONLY,NONE};
Source source_mode;
struct Loader {bool locked,closed;unsigned unlocks,closes;};
Loader foreign_loader;
unsigned producer_loaders,producer_unlocks,producer_closes,consumer_files,consumer_caches;
unsigned consumer_raw_acquires,consumer_raw_releases,consumer_mono_acquires,consumer_mono_releases;
unsigned raw_package_gets,mono_package_gets;
bool consumer_source_ready;
unsigned refs,raw_refs=1,mono_refs=1,node_refs=1,allocs,frees,alloc_fail;
unsigned native_waits,publishes,foreign_publishes,zero_views,render_calls;
unsigned delegate_borrow,delegate_dispatch,delegate_load,delegate_scale,delegate_submit,delegate_get,delegate_render,delegate_wait;
bool render_fail,timeout_mode,throw_consumer,foreign_consumer,tail_done,pins_ok=true;
bool ifm_busy;
bool wrong_rectangle,wrong_raw,wrong_settings,low_capacity,wrong_scale,unexpected_aux,wrong_completion;
unsigned workspace_fail_tile,workspace_logs;
bool foreign_workspace_error;
uint32_t logged_kind,logged_line;
uintptr_t logged_source,logged_message;
bool wrong_photo_id,wrong_angle,wrong_stock_extent;
unsigned full_rect_calls,rect_destructors;
bool invalid_view,invalid_region,short_view;
alignas(64) unsigned char native_arena[16384],native_snapshot[sizeof native_arena];
unsigned native_rgb_copies,native_gray_copies,native_padded_rows,native_origins;
unsigned delegated_rgb_packs,delegated_mono_packs;
bool wrong_pack_source,wrong_pack_destination,wrong_pack_stride,wrong_mono_source,wrong_mono_destination,wrong_mono_stride;
uintptr_t packed_tile_pixels;
enum class Native4Case {OK,PADDING,WRONG_NODE,WRONG_RGB,WRONG_MONO,WRONG_PHOTO,NO_SOURCE,
    NO_ABORT,AUX_REQUEST,WRONG_QUEUE,WRONG_INDEX,WRONG_MANAGER_IFM,WRONG_DEQUEUE,
    WRONG_ABORT,PIXEL_THROW,LOAD_THROW,LATE_SERIAL,EARLY_ENTRY};
Native4Case native4_case;
bool native4_mode,native4_timing_ended,native4_defer_consume;
uint8_t native4_abort;
RGB native4_rgb,native4_mono;
unsigned native4_calls;
struct Allocation {unsigned char *storage,*data;size_t size;bool live;};
std::vector<Allocation> allocations;
unsigned package_view_reads;
uint32_t reader_full_w,reader_full_h,reader_active_w,reader_active_h,reader_crop_x,reader_crop_y;
uint64_t workspace_capacity;
unsigned reader_calls;
bool missing_reader;
std::atomic<unsigned> publish_entered{0},publish_exit_allowed{1};
bool concurrent_publish;
uintptr_t stored_output;
std::vector<std::thread> threads;
alignas(16) unsigned char codec_task[0x220],codec[0x480];
uintptr_t codec_dest[10];jmp_buf codec_env;
unsigned codec_setups,codec_errors,codec_direct_jumps,codec_destroys;
bool codec_bad_dest;
template<class T>T get(const Request&r,size_t off){T x;memcpy(&x,(const char*)&r+off,sizeof x);return x;}
template<class T>void set(Request&r,size_t off,T x){memcpy((char*)&r+off,&x,sizeof x);}
template<class T>void poke(unsigned char *p,size_t off,T x){memcpy(p+off,&x,sizeof x);}
static void reset(){
#ifdef IQ4_DVFS_TEST117
    assert(performance_leases117==0&&performance_enters117==performance_leaves117);
#endif
    profile_clock_ns=1000000;profile_clock_bad=false;
    assert(allocs==frees);assert(raw_refs==1&&mono_refs==1&&node_refs==1&&refs==0);
    for(const Allocation &a:allocations)assert(!a.live);
    allocations.clear();
    assert(producer_loaders==producer_unlocks&&producer_loaders==producer_closes);
    assert(consumer_raw_acquires==consumer_raw_releases&&consumer_mono_acquires==consumer_mono_releases);
    assert(!consumer_source_ready);
    allocs=frees=0;
    memset(node,0,sizeof node);memset(raw_package,0,sizeof raw_package);
    memset(mono_package,0,sizeof mono_package);memset(raw_blob,0,sizeof raw_blob);
    memset(raw_view,0,sizeof raw_view);memset(raw,0,sizeof raw);memset(mono,0,sizeof mono);
    poke(node,0x38,source_w);poke(node,0x3c,source_h);poke(node,0x70,0);
    poke(node,0x88,(uintptr_t)raw);poke(node,0x90,(uintptr_t)mono);
    /* A catalog slot is not the native monotonically assigned photo ID. */
    poke(node,0xdc,4242u);
    /* These package bytes are deliberately invalid as view geometry. In the
     * native package +14 is part of an owning metadata-vector pointer. */
    poke(raw_package,0x14,0xfeedbeefu);poke(raw_package,0x50,0xa5a5a5a5u);
    poke(raw_view,0x14,12u);poke(raw_view,0x50,32u);
    poke(raw,0x40,(uintptr_t)raw_package);poke(mono,0x40,(uintptr_t)mono_package);
    poke(raw_package,0,(uintptr_t)raw_blob);
    poke(raw_package,0x2d888,(uint32_t)sizeof raw_blob);
    source_mode=Source::BOTH;foreign_loader={true,false,0,0};
    producer_loaders=producer_unlocks=producer_closes=consumer_files=consumer_caches=0;
    consumer_raw_acquires=consumer_raw_releases=consumer_mono_acquires=consumer_mono_releases=0;
    raw_package_gets=mono_package_gets=0;
    package_view_reads=0;
    reader_full_w=reader_active_w=source_w;reader_full_h=reader_active_h=source_h;
    reader_crop_x=reader_crop_y=0;workspace_capacity=0;reader_calls=0;missing_reader=false;
    native_waits=publishes=foreign_publishes=zero_views=render_calls=0;
    delegate_borrow=delegate_dispatch=delegate_load=delegate_scale=delegate_submit=delegate_get=delegate_render=delegate_wait=0;
    render_fail=timeout_mode=throw_consumer=foreign_consumer=wrong_rectangle=wrong_raw=wrong_settings=low_capacity=concurrent_publish=invalid_view=invalid_region=short_view=false;
    wrong_scale=unexpected_aux=wrong_completion=false;
    workspace_fail_tile=workspace_logs=0;foreign_workspace_error=false;
    logged_kind=logged_line=0;logged_source=logged_message=0;
    native_rgb_copies=native_gray_copies=native_padded_rows=native_origins=0;
    delegated_rgb_packs=delegated_mono_packs=0;wrong_pack_source=wrong_pack_destination=wrong_pack_stride=wrong_mono_source=wrong_mono_destination=wrong_mono_stride=false;packed_tile_pixels=0;
    native4_mode=native4_timing_ended=native4_defer_consume=false;native4_case=Native4Case::OK;native4_abort=0;native4_calls=0;
    native4_rgb={0,8,6,24,0};native4_mono={1,8,6,8,0};
    memset(native_arena,0xa7,sizeof native_arena);memcpy(native_snapshot,native_arena,sizeof native_arena);
    wrong_photo_id=wrong_angle=wrong_stock_extent=false;full_rect_calls=rect_destructors=0;
    tail_done=false;alloc_fail=0;pins_ok=true;stored_output=0;ifm_busy=false;
    publish_entered=0;publish_exit_allowed=1;memset(&queued,0,sizeof queued);memset(&result,0,sizeof result);
    memset(&foreign_submitted,0,sizeof foreign_submitted);
    memset(codec_task,0,sizeof codec_task);memset(codec,0,sizeof codec);memset(codec_dest,0,sizeof codec_dest);
    poke(codec_task,0x1f0,(uintptr_t)codec);poke(codec,0,(uintptr_t)0xdce100);
    poke(codec,0x140,(uintptr_t)(codec+0x388));poke(codec,0x388,(uintptr_t)0x98cf08);
    poke(codec,0x430,(uintptr_t)codec);
    codec_setups=codec_errors=codec_direct_jumps=codec_destroys=0;codec_bad_dest=false;
}
static uintptr_t borrow(uintptr_t){++delegate_borrow;if(ifm_busy)return 0;++refs;static RGB stock;return (uintptr_t)&stock;}
static uintptr_t release_ifm(uintptr_t){assert(refs);--refs;return 0;}
static uintptr_t retain_node(uintptr_t p){assert(p==(uintptr_t)node);++node_refs;return 0;}
static bool release_error157;
static uintptr_t release_node(uintptr_t p){
    assert(p==(uintptr_t)node&&node_refs>1);--node_refs;
    if(release_error157)throw 157;
    return 0;
}
static uintptr_t node_slot(uintptr_t p,size_t offset){assert(p==(uintptr_t)node);uintptr_t slot;memcpy(&slot,(void*)(p+offset),sizeof slot);return slot;}
static uintptr_t retain_raw(uintptr_t p){const uintptr_t slot=node_slot(p,0x88);if(slot)++raw_refs;return slot;}
static uintptr_t release_raw(uintptr_t p){assert(p==(uintptr_t)node&&raw_refs>1);--raw_refs;return 0;}
static uintptr_t retain_mono(uintptr_t p){const uintptr_t slot=node_slot(p,0x90);if(slot)++mono_refs;return slot;}
static uintptr_t release_mono(uintptr_t p){assert(p==(uintptr_t)node&&mono_refs>1);--mono_refs;return 0;}
static uintptr_t raw_image(uintptr_t p){assert(p==(uintptr_t)raw);++raw_package_gets;uintptr_t package;memcpy(&package,(void*)(p+0x40),8);return package;}
static uintptr_t mono_image(uintptr_t p){assert(p==(uintptr_t)mono);++mono_package_gets;uintptr_t package;memcpy(&package,(void*)(p+0x40),8);return package;}
static void unlock_loader(Loader *p){assert(p->locked&&!p->closed&&!p->unlocks);p->locked=false;++p->unlocks;++producer_unlocks;}
static void close_loader(Loader *p){assert(!p->locked&&!p->closed&&!p->closes);p->closed=true;++p->closes;++producer_closes;}
struct ProducerLoaderScope {
    Loader loader{true,false,0,0};
    ProducerLoaderScope(){++producer_loaders;}
    ~ProducerLoaderScope(){unlock_loader(&loader);close_loader(&loader);}
};
struct ConsumerCacheScope {
    uintptr_t n;
    ConsumerCacheScope(const Request &r):n(get<uintptr_t>(r,0x58)){
        const uintptr_t rp=retain_raw(n),mp=retain_mono(n);
        assert(rp==get<uintptr_t>(r,0x40)&&rp==(uintptr_t)raw&&mp==(uintptr_t)mono);
        ++consumer_raw_acquires;++consumer_mono_acquires;
        const uintptr_t raw_data=raw_image(rp),mono_data=mono_image(mp);
        assert(raw_data==(uintptr_t)raw_package&&mono_data==(uintptr_t)mono_package&&raw_data!=mono_data);
        uintptr_t blob;memcpy(&blob,(void*)raw_data,sizeof blob);assert(blob==(uintptr_t)raw_blob);
        uint32_t bytes;memcpy(&bytes,(void*)(raw_data+0x2d888),sizeof bytes);assert(bytes==sizeof raw_blob);
        assert(!consumer_source_ready);consumer_source_ready=true;++consumer_caches;
    }
    ~ConsumerCacheScope(){consumer_source_ready=false;release_mono(n);++consumer_mono_releases;release_raw(n);++consumer_raw_releases;}
};
static uint32_t photo_id(uintptr_t p){assert(p==(uintptr_t)node);uint32_t id;memcpy(&id,node+0xdc,4);return id;}
static void rect_ctor(NativeRect *p,int32_t x,int32_t y,int32_t w,int32_t h){*p={0xb73b98,x,y,w,h};}
static void rect_dtor(NativeRect *p){p->vtable=0xb73b98;++rect_destructors;}
static NativeRect full_rect(uintptr_t p,uintptr_t n,uint32_t orientation){
    assert(n==(uintptr_t)node&&orientation==1);++full_rect_calls;
    NativeRect &r=*(NativeRect*)p;
    int32_t degrees;memcpy(&degrees,node+0x70,4);
    /* The exact zero-angle native contract comes from 464658's inclusive
     * endpoint and 487ccc's difference without +1. For rotated fixtures use
     * a deterministic native-port transform; portrait stock floating-point
     * endpoints remain bound by native pins, not claimed by this host port. */
    double a[2]={double(r.x),double(r.y)},b[2]={double(r.x+r.w-1),double(r.y+r.h-1)};
    if(degrees){
        const double angle=double(degrees)*0.017453292519943295;
        const double c=std::cos(angle),s=std::sin(angle),cx=r.w*.5,cy=r.h*.5;
        for(double *q:{a,b}){const double x=q[0]-cx,y=q[1]-cy;q[0]=c*x-s*y+cx;q[1]=s*x+c*y+cy;}
    }
    r.x=(int32_t)std::min(a[0],b[0]);r.y=(int32_t)std::min(a[1],b[1]);
    r.w=(int32_t)std::abs(b[0]-a[0]);r.h=(int32_t)std::abs(b[1]-a[1]);
    return r;
}
static uint32_t full_w(uintptr_t p){assert(p==reader);++reader_calls;return reader_full_w;}
static uint32_t full_h(uintptr_t p){assert(p==reader);++reader_calls;return reader_full_h;}
static uint32_t active_w(uintptr_t p){assert(p==reader);++reader_calls;return reader_active_w;}
static uint32_t active_h(uintptr_t p){assert(p==reader);++reader_calls;return reader_active_h;}
static uint32_t crop_x(uintptr_t p){assert(p==reader);++reader_calls;return reader_crop_x;}
static uint32_t crop_y(uintptr_t p){assert(p==reader);++reader_calls;return reader_crop_y;}
static int rendered_ok;
static uintptr_t bool_get(uintptr_t){return rendered_ok;}
static void bool_set(uintptr_t,int v){rendered_ok=v;}
static void event_notify(uintptr_t){}
static void property_set(uintptr_t p,uintptr_t request){
    ++delegate_submit;
    const Request &r=*(const Request*)request;
    if(p==queue+8){queued=r;return;}
    if(p==queue+0x1e0){
        if(!native4_mode){assert(tail_done);assert(raw_refs>=2&&node_refs>=2);}
        result=r;++publishes;
        if(concurrent_publish){publish_entered=1;while(!publish_exit_allowed.load())std::this_thread::yield();}
    }else{foreign_submitted=r;++foreign_publishes;}
}
static Request property_get(uintptr_t){++delegate_get;Request r=queued;
    if(native4_mode&&native4_case==Native4Case::PADDING){
        memset((char*)&r+1,0x37,7);memset((char*)&r+0x72,0x83,2);memset((char*)&r+0x7c,0xf4,4);
    }
    if(native4_mode&&native4_case==Native4Case::WRONG_DEQUEUE)set(r,0x28,4243u);
    return r;
}
static const float *clamp(const float *v,const float*,const float*){++delegate_scale;return v;}
static void dispatch(uintptr_t,int32_t){++delegate_dispatch;}
static void zero_view(uintptr_t p,uint32_t w,uint32_t h){
    assert(!w&&!h);poke((unsigned char*)p,0x14,w);poke((unsigned char*)p,0x18,h);++zero_views;
}
static void matrix_ctor(void *p){memset(p,0,0x118);}
static void matrix_config(void *p,uintptr_t dimensions){memcpy(p,(void*)dimensions,12);}
static void transform_ctor(void *p,void *matrix,uintptr_t settings){
    memset(p,0,0x128);memcpy(p,matrix,0x118);memcpy((char*)p+0x120,&settings,8);
}
static void transform_roi(void *transform,uintptr_t output,uintptr_t input){
    uintptr_t settings;memcpy(&settings,(char*)transform+0x120,8);
    float dims[3],scale;memcpy(dims,(void*)(settings+4),12);memcpy(&scale,(void*)settings,4);
    assert(dims[2]==0.0f&&(scale==1.0f||scale==.15625f||scale==.125f)); /* Identity RAW ROI; scale belongs to the graph. */
    int32_t public_rect[4];memcpy(public_rect,(void*)input,16);
    const double ly=public_rect[0]+.5,lx=public_rect[1]+.5;
    const double uy=ly+public_rect[3],ux=lx+public_rect[2];
    /* 982498: reflected/clipped upper edges ceil, clipped lower edges floor.
     * In particular a +5 trailing border produces +6 before edge clamping. */
    const int32_t x=(int32_t)std::floor(std::max(0.0,std::min(2.0*dims[0]-ux,lx)));
    const int32_t y=(int32_t)std::floor(std::max(0.0,std::min(2.0*dims[1]-uy,ly)));
    const int32_t right=(int32_t)std::ceil(std::min(double(dims[0]),std::max(-lx,ux)));
    const int32_t bottom=(int32_t)std::ceil(std::min(double(dims[1]),std::max(-ly,uy)));
    const int32_t derived[4]={y,x,right-x,bottom-y};memcpy((void*)output,derived,16);
}
static void noop_dtor(void*){}
static Source select_native_source(const Request &r){
    /* Native ICE prefers a file loader when both source fields exist. The
     * bridge must clear only its private copy, leaving the producer's local
     * loader available for its own normal unlock/close path. */
    if(const uintptr_t p=get<uintptr_t>(r,0x38)){
        const Loader &loader=*(const Loader*)p;
        assert(loader.locked&&!loader.closed);++consumer_files;return Source::FILE_ONLY;
    }
    return get<uintptr_t>(r,0x40)?Source::CACHE_ONLY:Source::NONE;
}
static void allocation_guards(){
    for(const Allocation &a:allocations)if(a.live){
        for(size_t i=0;i<32;++i)assert(a.storage[i]==0x91&&a.data[a.size+i]==0xe3);
    }
}
static NativeView read_view(uintptr_t p){NativeView v;memcpy(&v,(void*)p,sizeof v);return v;}
static unsigned char *region_start(const NativeView &v,unsigned channels){
    /* Independent model of native 9043c8, including its Y/X ordering. */
    assert(v.region_x+v.width<=v.whole_w&&v.region_y+v.height<=v.whole_h);
    assert(v.stride>=v.whole_w*channels);
    assert(v.base>=(uintptr_t)native_arena&&v.base+v.bytes<=(uintptr_t)(native_arena+sizeof native_arena));
    assert((uint64_t)(v.region_y+v.height-1)*v.stride+(v.region_x+v.width)*channels<=v.bytes);
    return (unsigned char*)v.base+(size_t)v.region_y*v.stride+v.region_x*channels;
}
static void write_native_plane(uintptr_t out,unsigned channels,unsigned tile_number,
                               uint32_t source_x,uint32_t source_y,uint32_t width,uint32_t height){
    static const uint32_t rgb_x[4]={4,2,5,3},rgb_y[4]={1,5,2,4};
    static const uint32_t gray_x[4]={2,5,1,4},gray_y[4]={4,1,3,2};
    NativeView v={};v.flags=1;v.format=channels==4?5:12;v.alignment=16;
    v.region_x=(channels==4?rgb_x:gray_x)[tile_number%4];
    v.region_y=(channels==4?rgb_y:gray_y)[tile_number%4];
    /* The native image includes trailing border pixels. Consumer copy clamps
     * them to the request; neither these nor row padding belong in the tile. */
    v.width=width+1;v.height=height+2;
    v.whole_w=v.region_x+v.width+1;v.whole_h=v.region_y+v.height+1;
    v.stride=(v.whole_w*channels+1+15)&~15u;
    v.base=(uintptr_t)(native_arena+(channels==4?64:8192));v.bytes=v.stride*v.whole_h;
    assert(v.region_x&&v.region_y&&v.region_x!=v.region_y&&v.stride>v.whole_w*channels);
    unsigned char *first=region_start(v,channels);
    for(uint32_t row=0;row<v.height;++row)for(uint32_t col=0;col<v.width;++col){
        unsigned char *p=first+(size_t)row*v.stride+col*channels;
        if(channels==4){
            p[0]=(uint8_t)(0xd0+row); /* Native format 5 is A,R,G,B. */
            p[1]=(uint8_t)(source_x+col);p[2]=(uint8_t)(source_y+row);
            p[3]=(uint8_t)(source_x+col+3*(source_y+row));
        }else p[0]=(uint8_t)(1+7*(source_x+col)+11*(source_y+row));
    }
    memcpy((void*)out,&v,sizeof v);
}
static void native_rgb_pack(uintptr_t thread,uintptr_t src,uintptr_t dst,uint32_t w,uint32_t h,uint32_t stride){
    assert(thread==0x50000000);++delegated_rgb_packs;
    auto *d=(uint8_t*)dst;const auto *p=(const uint8_t*)src;
    for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x)for(unsigned c=0;c<3;++c)
        d[((size_t)y*w+x)*3+c]=p[(size_t)y*stride+x*4+c+1];
}
static void native_mono_pack(uintptr_t thread,uintptr_t src,uintptr_t dst,uint32_t w,uint32_t h,uint32_t stride){
    assert(thread==0x50000000);++delegated_mono_packs;
    auto *d=(uint8_t*)dst;const auto *p=(const uint8_t*)src;
    for(uint32_t y=0;y<h;++y)for(uint32_t x=0;x<w;++x)d[(size_t)y*w+x]=p[(size_t)y*stride+x];
}
static void native_copy_planes(Request &r,uintptr_t rgba,uintptr_t gray){
    const NativeView color=read_view(rgba),mono_view=read_view(gray);
    if(!color.width||!color.height||!mono_view.width||!mono_view.height){
        ((RGB*)get<uintptr_t>(r,0x48))->width=0;
        ((RGB*)get<uintptr_t>(r,0x50))->width=0;
        set(r,0x18,0u);set(r,0x1c,0u);return;
    }
    assert(color.format==5&&mono_view.format==12);
    RGB &target=*(RGB*)get<uintptr_t>(r,0x48),&mono_target=*(RGB*)get<uintptr_t>(r,0x50);
    const uint32_t width=std::min(color.width,get<uint32_t>(r,0x68));
    const uint32_t height=std::min(color.height,get<uint32_t>(r,0x6c));
    const uint32_t gray_width=std::min(mono_view.width,get<uint32_t>(r,0x68));
    const uint32_t gray_height=std::min(mono_view.height,get<uint32_t>(r,0x6c));
    assert(width==target.width&&height==target.height&&width*3==target.stride);
    assert(gray_width==mono_target.width&&gray_height==mono_target.height&&gray_width==mono_target.stride);
    assert(color.width>width&&color.height>height&&mono_view.width>gray_width&&mono_view.height>gray_height);
    unsigned char *dst=(unsigned char*)target.pixels,*gray_dst=(unsigned char*)mono_target.pixels;packed_tile_pixels=target.pixels;
    const unsigned char *src=region_start(color,4),*gray_src=region_start(mono_view,1);
    /* An independent scalar oracle checks actual production pack hooks.
     * Alpha, source padding/border, both region offsets and destination guards
     * are distinct; no fixture pre-populates a successful packed output. */
    std::vector<uint8_t> expected((size_t)width*height*3),gray_expected((size_t)gray_width*gray_height);
    for(uint32_t y=0;y<height;++y)for(uint32_t x=0;x<width;++x)for(unsigned c=0;c<3;++c)
        expected[((size_t)y*width+x)*3+c]=src[(size_t)y*color.stride+x*4+c+1];
    for(uint32_t y=0;y<gray_height;++y)for(uint32_t x=0;x<gray_width;++x)
        gray_expected[(size_t)y*gray_width+x]=gray_src[(size_t)y*mono_view.stride+x];
    iq4_jpeg24_rgb_pack_82(0x50000000,wrong_pack_source?1u:(uintptr_t)src,
        wrong_pack_destination?1u:(uintptr_t)dst,width,height,wrong_pack_stride?color.stride+1:color.stride);
    iq4_jpeg24_mono_pack_82(0x50000000,wrong_mono_source?1u:(uintptr_t)gray_src,wrong_mono_destination?1u:(uintptr_t)gray_dst,
        gray_width,gray_height,wrong_mono_stride?mono_view.stride+1:mono_view.stride);
    if(wrong_pack_source||wrong_pack_destination||wrong_pack_stride||wrong_mono_source||wrong_mono_destination||wrong_mono_stride){
        assert(iq4_jpeg8k_failure_80()==11&&!delegated_rgb_packs&&!delegated_mono_packs);
        if(wrong_pack_source||wrong_pack_destination||wrong_pack_stride){for(size_t i=0;i<expected.size();++i)assert(dst[i]==0xcd);}
        else assert(!memcmp(dst,expected.data(),expected.size()));
        for(size_t i=0;i<gray_expected.size();++i)assert(gray_dst[i]==0xcd);
        allocation_guards();assert(!memcmp(native_arena,native_snapshot,sizeof native_arena));return;
    }
    assert(!memcmp(dst,expected.data(),expected.size())&&!memcmp(gray_dst,gray_expected.data(),gray_expected.size()));
    const uint32_t source_x=get<uint32_t>(r,0x10),source_y=get<uint32_t>(r,0x14);
    for(uint32_t row=0;row<gray_height;++row)for(uint32_t col=0;col<gray_width;++col)
        assert(((uint8_t*)mono_target.pixels)[row*gray_width+col]==(uint8_t)(1+7*(source_x+col)+11*(source_y+row)));
    assert(!memcmp(native_arena,native_snapshot,sizeof native_arena)); /* Source and padding are read-only. */
    allocation_guards();++native_rgb_copies;++native_gray_copies;
    native_padded_rows+=height+gray_height;
    native_origins|=1u<<((source_x?1u:0u)|(source_y?2u:0u));
    /* Stock completion describes packed output divided by scale. In the
     * nonintegral fixture this is 32x25, although queued RAW ROI is 32x24. */
    const float scale=get<float>(r,0x20);
    set(r,0x18,(uint32_t)((float)width/scale));set(r,0x1c,(uint32_t)((float)height/scale));
}
static void profile_cache(uintptr_t a0,uint32_t a1,uintptr_t a2,uintptr_t a3,uintptr_t a4,uintptr_t a5){
    assert(a0==1&&a1==2&&a2==3&&a3==4&&a4==5&&a5==6);profile_clock_ns.fetch_add(300);
}
static Iq4Jpeg8kDecodedView80 profile_decode(
    uintptr_t a0,uintptr_t a1,uintptr_t a2,uintptr_t a3,uintptr_t a4,uintptr_t a5,uintptr_t a6,uintptr_t a7,
    uintptr_t a8,uintptr_t a9,uintptr_t a10,uintptr_t a11,uintptr_t a12,uintptr_t a13,uintptr_t a14,uintptr_t a15,
    uintptr_t a16,uintptr_t a17){
    const uintptr_t arguments[]={a0,a1,a2,a3,a4,a5,a6,a7,a8,a9,a10,a11,a12,a13,a14,a15,a16,a17};
    for(unsigned i=0;i<18;++i)assert(arguments[i]==i+1);
    Iq4Jpeg8kDecodedView80 result{};for(unsigned i=0;i<12;++i)result.opaque[i]=0x12340000+i;
    profile_clock_ns.fetch_add(500);return result;
}
static void profile_process(uintptr_t a0,uintptr_t a1,uintptr_t a2,uintptr_t a3,uintptr_t a4,
                            uintptr_t a5,uintptr_t a6,uintptr_t a7,uintptr_t a8){
    const uintptr_t arguments[]={a0,a1,a2,a3,a4,a5,a6,a7,a8};
    for(unsigned i=0;i<9;++i)assert(arguments[i]==i+1);profile_clock_ns.fetch_add(700);
}
static void measure_native_ports(){
    iq4_jpeg8k_cache_profile_80(1,2,3,4,5,6);
    const auto view=iq4_jpeg8k_decode_profile_80(1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18);
    for(unsigned i=0;i<12;++i)assert(view.opaque[i]==0x12340000+i);
    iq4_jpeg8k_process_profile_80(1,2,3,4,5,6,7,8,9);
}
static int pixels(uintptr_t,uintptr_t,uintptr_t rgba,uintptr_t gray,uintptr_t settings,uintptr_t,uintptr_t abort){
    ++delegate_render;++render_calls;
    if(native4_mode){
        ++native4_calls;measure_native_ports();
        if(native4_case==Native4Case::PIXEL_THROW)throw 124;
        return 1;
    }
    if(foreign_consumer)return 7;
    assert(consumer_source_ready&&raw_refs>=3&&mono_refs>=3);
    if(iq4_jpeg8k_mode_80()==2){
        assert(get<float>(queued,0x20)==(iq4_jpeg8k_mode_80()==0?.125f:.15625f));
        assert(get<uint32_t>(queued,0x10)==0&&get<uint32_t>(queued,0x14)==0);
        assert(get<uint32_t>(queued,0x18)==source_w&&get<uint32_t>(queued,0x1c)==source_h);
        const bool cached4=iq4_jpeg8k_mode_80()==0;
        assert(get<uint32_t>(queued,0x68)==(cached4?4u:5u)&&get<uint32_t>(queued,0x6c)==(cached4?3u:4u));
    }
    if(render_fail||*(uint8_t*)abort)return 0;
    measure_native_ports();
    uint32_t y,x;memcpy(&y,(void*)(settings+0x10),4);memcpy(&x,(void*)(settings+0x14),4);
    RGB *tile=(RGB*)get<uintptr_t>(queued,0x48),*g=(RGB*)get<uintptr_t>(queued,0x50);
    memset(native_arena,0xa7,sizeof native_arena);
    const unsigned tile_number=render_calls-1;
    write_native_plane(rgba,4,tile_number,x,y,tile->width,tile->height);
    write_native_plane(gray,1,tile_number,x,y,g->width,g->height);
    memcpy(native_snapshot,native_arena,sizeof native_arena);
    if(invalid_view)poke((unsigned char*)rgba,0x24,1u);
    if(invalid_region){const NativeView v=read_view(rgba);poke((unsigned char*)rgba,0x10,v.whole_w-v.width+1);}
    if(short_view){const NativeView v=read_view(rgba);poke((unsigned char*)rgba,0x30,(v.region_y+v.height-1)*v.stride+(v.region_x+v.width)*4-1);}
    if(foreign_workspace_error){
        const uint64_t saved_tid=current_tid;current_tid=99;
        iq4_jpeg8k_workspace_error_80(4,0xdc64b0,104,0xdc6560);
        current_tid=saved_tid;
        assert(!iq4_jpeg8k_failure_80()&&!*(uint8_t*)abort);
    }
    if(workspace_fail_tile==render_calls){
        /* 919d58 emits this void log and returns without producing a new
         * image; the outer 963a28 still returns 1. Even valid old view
         * dimensions must not authorize a copy or final image publication. */
        iq4_jpeg8k_workspace_error_80(4,0xdc64b0,104,0xdc6560);
        assert(*(uint8_t*)abort&&iq4_jpeg8k_failure_80()==10);
    }
    return 1;
}
static void workspace_log(uint32_t kind,uintptr_t source,uint32_t line,uintptr_t message){
    ++workspace_logs;logged_kind=kind;logged_source=source;logged_line=line;logged_message=message;
}
static void consume_native4(){
    Request r=iq4_jpeg8k_request_80(queue+8),before=r;
    /* Decoder calls outside the pixel function must not be attributed. */
    measure_native_ports();
    uint8_t rgba[8*6*4],rgb[8*6*3],mono_src[8*6],mono_dst[8*6];
    for(size_t i=0;i<sizeof rgba;++i)rgba[i]=(uint8_t)(i*3+7);
    for(size_t i=0;i<sizeof mono_src;++i)mono_src[i]=(uint8_t)(i*7+3);
    const uint8_t *first=rgba;
    const uintptr_t abort=native4_case==Native4Case::WRONG_ABORT?(uintptr_t)&native4_calls:get<uintptr_t>(r,0x60);
    iq4_jpeg8k_pixels_80(renderer,0,0,0,0,0,abort);
    iq4_jpeg24_rgb_pack_82(0x50000000,(uintptr_t)rgba,(uintptr_t)rgb,8,6,32);
    iq4_jpeg24_mono_pack_82(0x50000000,(uintptr_t)mono_src,(uintptr_t)mono_dst,8,6,8);
    for(size_t i=0;i<sizeof rgb/3;++i)for(unsigned c=0;c<3;++c)assert(rgb[i*3+c]==first[i*4+c+1]);
    assert(!memcmp(mono_src,mono_dst,sizeof mono_src));
    /* 4K timing observation does not modify status, rectangles, color
     * settings, sources, descriptors or native producer notification order. */
    iq4_jpeg8k_publish_80(queue+0x1e0,(uintptr_t)&r);assert(!memcmp(&r,&before,sizeof r));
    tail_done=true;
}
static void load_native4(int32_t,uintptr_t,uint32_t,uintptr_t);
static void consumer(uintptr_t){
#ifdef IQ4_DVFS_TEST117
    assert(performance_leases117>0); // Native/foreign replay also enters before computation.
#endif
    tail_done=false;if(native4_mode){
        if(native4_case==Native4Case::EARLY_ENTRY){
            /* ICE entered its loop before the producer created a timing
             * serial. It obtains the request only after the producer submits. */
            current_tid=1;iq4_jpeg_timing_81_begin(0,ifm,42,(uintptr_t)node);
            native4_defer_consume=true;
            iq4_jpeg8k_load_80(manager,42,(uintptr_t)&native4_rgb,144,(uintptr_t)&native4_mono);
            native4_defer_consume=false;current_tid=2;
        }
        consume_native4();return;
    }
    Request r=iq4_jpeg8k_request_80(foreign_consumer?queue+0x1000:queue+8);
    if(foreign_consumer){
        const Request before=r;select_native_source(r);
        iq4_jpeg8k_publish_80(queue+0x2000,(uintptr_t)&r);
        assert(!memcmp(&r,&before,sizeof r));tail_done=true;return;
    }
    assert(select_native_source(r)==Source::CACHE_ONLY);
    try{
        /* A host scope supplies the ordinary native consumer's independent
         * leases through this synthetic completion/unwind. It cannot prove
         * which leases the real native exception landing releases. */
        ConsumerCacheScope source(r);
        alignas(16) unsigned char settings[0x2d0]={},rgba[0x58]={},gray[0x58]={};
        const float scale=get<float>(r,0x20);
        poke(settings,0,wrong_scale?scale+.01f:scale);poke(settings,4,(float)source_w);poke(settings,8,(float)source_h);poke(settings,0xc,0.0f);
        /* Native 7b7b58..64 and 7b7dc0..7e04 convert request X,Y to Settings Y,X. */
        poke(settings,0x10,get<uint32_t>(r,0x14));poke(settings,0x14,get<uint32_t>(r,0x10));
        const uint32_t extra=6*(uint32_t)(1.0f/scale)-1;
        poke(settings,0x18,get<uint32_t>(r,0x18)+extra);poke(settings,0x1c,get<uint32_t>(r,0x1c)+extra);
        if(wrong_settings)poke(settings,0x18,get<uint32_t>(r,0x18)+extra+1);
        if(unexpected_aux)poke(settings,0x30,1u);
        /* Poison uninitialized derived fields: the wrapper must compute them. */
        memset(settings+0x2b8,0xa5,16);
        iq4_jpeg8k_pixels_80(renderer,0,(uintptr_t)rgba,(uintptr_t)gray,(uintptr_t)settings,0,get<uintptr_t>(r,0x60));
        if(throw_consumer)throw 123;
        native_copy_planes(r,(uintptr_t)rgba,(uintptr_t)gray);
        if(wrong_completion)set(r,0x1c,get<uint32_t>(r,0x1c)+1);
        set(r,0,(uint8_t)!*(uint8_t*)get<uintptr_t>(r,0x60));
        iq4_jpeg8k_publish_80(queue+0x1e0,(uintptr_t)&r);
    }catch(...){tail_done=true;throw;}
    assert(!publishes||render_calls>1); /* Current publication is deferred. */
    tail_done=true; /* Simulates the last native scope destructor. */
}
static void consume_now(){current_tid=2;iq4_jpeg8k_consume_80(0x50000000);current_tid=1;}
static uintptr_t wait_native(uintptr_t,uint32_t ms,uintptr_t observer){
    ++delegate_wait;++native_waits;assert(ms==60000||ms==17);
    if(ms==17)return observer;
    if(timeout_mode)return 0;
    if(concurrent_publish){
        publish_entered=0;
        threads.emplace_back([]{consume_now();});
        while(!publish_entered.load())std::this_thread::yield();
        /* Native observer woke synchronously before publication returned. */
        return observer;
    }
    consume_now();return observer;
}
static void load_native4(int32_t index,uintptr_t rgb,uint32_t cap,uintptr_t gray){
    if(native4_case==Native4Case::LOAD_THROW)throw 125;
    Request r;memset(&r,0xa5,sizeof r);
    set(r,0,(uint8_t)1);set(r,8,0u);set(r,0xc,0u);set(r,0x10,0u);set(r,0x14,0u);set(r,0x18,31u);set(r,0x1c,23u);
    set(r,0x20,.25f);set(r,0x24,0.f);set(r,0x28,photo_id((uintptr_t)node));set(r,0x2c,cap);set(r,0x30,0u);
    set(r,0x38,(uintptr_t)&foreign_loader);set(r,0x40,(uintptr_t)raw);
    set(r,0x48,rgb);set(r,0x50,gray);set(r,0x58,(uintptr_t)node);set(r,0x60,(uintptr_t)&native4_abort);
    set(r,0x68,8u);set(r,0x6c,6u);set(r,0x70,(uint8_t)0);set(r,0x71,(uint8_t)0);set(r,0x74,0u);set(r,0x78,0u);
    switch(native4_case){
      case Native4Case::WRONG_NODE:set(r,0x58,(uintptr_t)raw_package);break;
      case Native4Case::WRONG_RGB:set(r,0x48,(uintptr_t)&native4_mono);break;
      case Native4Case::WRONG_MONO:set(r,0x50,(uintptr_t)&native4_rgb);break;
      case Native4Case::WRONG_PHOTO:set(r,0x28,4243u);break;
      case Native4Case::NO_SOURCE:set(r,0x38,(uintptr_t)0);set(r,0x40,(uintptr_t)0);break;
      case Native4Case::NO_ABORT:set(r,0x60,(uintptr_t)0);break;
      case Native4Case::AUX_REQUEST:set(r,0x71,(uint8_t)1);break;
      default:break;
    }
    const Request original=r;
    iq4_jpeg8k_submit_80(native4_case==Native4Case::WRONG_QUEUE?queue+0x1000:queue+8,(uintptr_t)&r);
    assert(!memcmp(&r,&original,sizeof r));
    if(native4_case==Native4Case::WRONG_QUEUE)queued=r;
    if(native4_case==Native4Case::LATE_SERIAL){
        iq4_jpeg_timing_81_end(7);native4_timing_ended=true;
        iq4_jpeg_timing_81_begin(0,ifm,42,(uintptr_t)node);
    }
    if(native4_defer_consume)return;
    current_tid=2;try{iq4_jpeg8k_consume_80(0x50000000);}catch(...){current_tid=1;throw;}
    current_tid=1;assert(index==42||native4_case==Native4Case::WRONG_INDEX);
    assert(!memcmp(&r,&original,sizeof r));
}
static void load(uintptr_t,int32_t index,uintptr_t rgb,uint32_t cap,uintptr_t gray){
    ++delegate_load;if(native4_mode){load_native4(index,rgb,cap,gray);return;}if(foreign_consumer)return;
    ProducerLoaderScope loader;
    assert(index==42);NativeRect rect;rect_ctor(&rect,0,0,source_w,source_h);
    const NativeRect stock=full_rect((uintptr_t)&rect,(uintptr_t)node,1);
    Request r={};set(r,0x10,stock.x);set(r,0x14,stock.y);set(r,0x18,stock.w);set(r,0x1c,stock.h);
    int32_t degrees;memcpy(&degrees,node+0x70,4);
    set(r,0x20,1.0f);set(r,0x24,wrong_angle?45.0f:(float)degrees);
    set(r,0x28,wrong_photo_id?(uint32_t)index:photo_id((uintptr_t)node));set(r,0x2c,cap);
    if(wrong_stock_extent){set(r,0x18,source_w);set(r,0x1c,source_h);}
    const bool has_file=source_mode==Source::BOTH||source_mode==Source::FILE_ONLY;
    const bool has_cache=source_mode==Source::BOTH||source_mode==Source::CACHE_ONLY;
    set(r,0x38,has_file?(uintptr_t)&loader.loader:0);
    set(r,0x40,!wrong_raw&&has_cache?(uintptr_t)raw:0);
    set(r,0x48,rgb);set(r,0x50,gray);set(r,0x58,(uintptr_t)node);set(r,0x60,queue+0x789);
    set(r,0x68,8u);set(r,0x6c,6u);if(wrong_rectangle)set(r,0x10,1u);
    float a=.5f,b=.01f,c=.49f;assert(*iq4_jpeg8k_scale_80(&a,&b,&c)==(iq4_jpeg8k_mode_80()==2?.15625f:.125f));
    const Request original=r;
    iq4_jpeg8k_submit_80(queue+8,(uintptr_t)&r);
    assert(!memcmp(&r,&original,sizeof r));
    if(!iq4_jpeg8k_failure_80()){
        assert(!get<uintptr_t>(queued,0x38)&&get<uintptr_t>(queued,0x40)==get<uintptr_t>(original,0x40));
        assert(get<uintptr_t>(queued,0x58)==get<uintptr_t>(original,0x58));
    }
    uintptr_t observed=iq4_jpeg8k_wait_80(0x111,10000,0x222);
    if(!observed)observed=iq4_jpeg8k_wait_80(0x111,10000,0x222);
    rendered_ok=observed&&get<uint8_t>(result,0);
}
static void ifm_worker(uintptr_t,int32_t index){iq4_jpeg8k_load_80(manager,index,0x555,123,0x666);}
static void codec_setup(uintptr_t compress,uintptr_t bp,uintptr_t cp){
    ++codec_setups;uintptr_t buffer=*(uintptr_t*)bp,cap=*(uintptr_t*)cp;
    const uintptr_t values[10]={buffer,cap,0x9a2658,0x9a26e8,0x9a2660,bp,cp,0,buffer,cap};
    memcpy(codec_dest,values,sizeof values);if(codec_bad_dest)codec_dest[7]=0x1234;
    *(uintptr_t*)(compress+0x28)=(uintptr_t)codec_dest;
}
static void codec_error(uintptr_t compress){
    ++codec_errors;assert(compress==(uintptr_t)(codec+0x140));
    assert(*(uint32_t*)(codec+0x388+0x28)==56&&*(uint32_t*)(codec+0x388+0x2c)==10);
    longjmp(codec_env,1);
}
static void codec_direct_jump(uintptr_t env,int value){
    assert(env==(uintptr_t)(codec+8)&&value==1);++codec_direct_jumps;longjmp(codec_env,1);
}
static int codec_invoke(int overflow,uintptr_t output,uint64_t capacity=104857600){
    if(setjmp(codec_env)){++codec_destroys;return 0;}
    uintptr_t buffer=output;
    iq4_jpeg8k_memdest_80((uintptr_t)(codec+0x140),(uintptr_t)&buffer,(uintptr_t)&capacity);
    if(overflow)((int(*)(uintptr_t))codec_dest[3])((uintptr_t)(codec+0x140));
    return 77;
}
static uint32_t run_small(){assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);
    stored_output=iq4_jpeg8k_borrow_80(ifm);assert(stored_output);
    iq4_jpeg8k_dispatch_80(ifm+0xb58,42);release_ifm(ifm);return iq4_jpeg8k_end_80(0);}
static void check_small_pixels(unsigned degrees,uint32_t ow=5,uint32_t oh=4){
    RGB *o=(RGB*)stored_output;
    assert(native_rgb_copies==1&&native_gray_copies==1&&render_calls==1&&publishes==1);
    allocation_guards();
    assert(o->width==((degrees==90||degrees==270)?oh:ow));
    assert(o->height==((degrees==90||degrees==270)?ow:oh));
    if(!degrees)assert(o->pixels==packed_tile_pixels); /* One ownership transfer after completion, no image recopy. */
    else assert(o->pixels!=packed_tile_pixels);
    for(uint32_t y=0;y<oh;++y)for(uint32_t x=0;x<ow;++x){
        uint32_t dx=x,dy=y;if(degrees==90){dx=oh-1-y;dy=x;}
        if(degrees==180){dx=ow-1-x;dy=oh-1-y;}if(degrees==270){dx=y;dy=ow-1-x;}
        const uint8_t *p=(uint8_t*)o->pixels+(size_t)dy*o->stride+dx*3;
        /* Native fixture already emits scaled pixels; the extension may only orient/copy. */
        assert(p[0]==x&&p[1]==y&&p[2]==x+y*3);
    }
}

}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void *out,size_t n){
    if(p==(uintptr_t)raw_package+0x14||p==(uintptr_t)raw_package+0x50)++package_view_reads;
    if(p==ifm+0x7f4cc40&&n==4){memcpy(out,&refs,n);return 1;}
    if(p==manager+0x328&&n==8){const uintptr_t value=native4_mode&&native4_case==Native4Case::WRONG_MANAGER_IFM?ifm+0x100:ifm;memcpy(out,&value,n);return 1;}
    if(p==manager+0x4d0&&n==8){memcpy(out,&queue,n);return 1;}
    if(p==renderer+0x198&&n==8){const uint64_t cap=low_capacity?1024:workspace_capacity?workspace_capacity:UINT64_C(912261120);memcpy(out,&cap,n);return 1;}
    if(p==renderer+0x1a0&&n==8){
        /* Only the small planes are touched by this native port. The separate
         * capacity port supplies the real workspace budget for admission. */
        const uintptr_t arena=(uintptr_t)native_arena;memcpy(out,&arena,n);return 1;
    }
    if(p==renderer+0x1a8&&n==8){assert(consumer_source_ready);const uintptr_t metadata_reader=missing_reader?0:reader;memcpy(out,&metadata_reader,n);return 1;}
    if(p==0xdce120&&n==8){const uintptr_t fn=0x98d8a8;memcpy(out,&fn,n);return 1;}
    memcpy(out,(void*)p,n);return 1;
}
extern "C" uint64_t iq4_native_current_tid_01(){return current_tid;}
extern "C" uint64_t iq4_jpeg8k_test_clock_80(){
    return profile_clock_bad?0:profile_clock_ns.fetch_add(100);
}
extern "C" int iq4_jpeg8k_test_pins_80(){return pins_ok;}
extern "C" void *iq4_jpeg8k_test_alloc_80(size_t n){
#ifdef IQ4_DVFS_TEST117
    assert(performance_leases117>0); // Private preparation must boost before allocation.
#endif
    if(alloc_fail)return nullptr;
    auto *storage=(unsigned char*)malloc(n+64);assert(storage);
    memset(storage,0x91,32);memset(storage+32,0xcd,n);memset(storage+32+n,0xe3,32);
    allocations.push_back({storage,storage+32,n,true});++allocs;return storage+32;
}
extern "C" void iq4_jpeg8k_test_free_80(void *p){
    allocation_guards();
    for(Allocation &a:allocations)if(a.live&&a.data==p){a.live=false;++frees;free(a.storage);return;}
    assert(!"free of an unknown or already released allocation");
}
extern "C" uintptr_t iq4_jpeg8k_test_target_80(uintptr_t f){
#define TARGET(va,fn) case va:return (uintptr_t)&fn
    switch(f){
    TARGET(0x4979d0,borrow);TARGET(0x497a9c,release_ifm);TARGET(0x8c253c,retain_node);TARGET(0x8c2568,release_node);
    TARGET(0x8c25c0,retain_raw);TARGET(0x8c2668,release_raw);TARGET(0x8c2750,retain_mono);TARGET(0x8c27e0,release_mono);
    TARGET(0x495094,raw_image);TARGET(0x4950ac,mono_image);
    TARGET(0x41497c,bool_get);TARGET(0x4149b0,bool_set);TARGET(0x70f2f8,event_notify);
    TARGET(0x457cf0,rect_ctor);TARGET(0x487e98,full_rect);TARGET(0x457ca4,rect_dtor);TARGET(0x48da44,photo_id);
    TARGET(0x943378,full_w);TARGET(0x9431f8,full_h);TARGET(0x943978,active_w);
    TARGET(0x943c88,active_h);TARGET(0x943078,crop_x);TARGET(0x9437f8,crop_y);
    TARGET(0x48fff8,property_set);TARGET(0x490098,property_get);TARGET(0x48f390,clamp);TARGET(0x40c8b4,dispatch);
    TARGET(0x904010,zero_view);TARGET(0x963a28,pixels);TARGET(0x713a18,wait_native);TARGET(0x48c394,load);
    TARGET(0x74654c,workspace_log);TARGET(0x7b982c,native_rgb_pack);TARGET(0x7b976c,native_mono_pack);
    TARGET(0x9227b0,profile_decode);TARGET(0x919d58,profile_process);TARGET(0x966350,profile_cache);
    TARGET(0x496ab0,ifm_worker);TARGET(0x7b749c,consumer);
    TARGET(0x984670,matrix_ctor);TARGET(0x9846c0,matrix_config);TARGET(0x9834e8,transform_ctor);
    TARGET(0x982498,transform_roi);TARGET(0x983540,noop_dtor);TARGET(0x9846b8,noop_dtor);
    TARGET(0x9a28d0,codec_setup);TARGET(0x98cf08,codec_error);TARGET(0x40b060,codec_direct_jump);
    default:assert(!"unexpected native target");return 0;
    }
#undef TARGET
}
int main(){
    reset();uint32_t w,h;
    Iq4Jpeg8kTiming80 timings={};
    assert(!iq4_jpeg8k_timing_80(nullptr)&&!iq4_jpeg8k_timing_80(&timings));
    NativeRect stock;rect_ctor(&stock,0,0,source_w,source_h);
    stock=full_rect((uintptr_t)&stock,(uintptr_t)node,1);
    assert(stock.x==0&&stock.y==0&&stock.w==31&&stock.h==23&&photo_id((uintptr_t)node)==4242);
    uint64_t decoded;
    assert(iq4_jpeg8k_decoded_bytes_80(16,12,0,0,16,12,&decoded)&&decoded==384);
    assert(iq4_jpeg8k_decoded_bytes_80(17,13,6,4,16,12,&decoded)&&decoded==1024);
    /* The stock size getter multiplies uint32 stride*height. Check exact
     * legal boundaries before native arithmetic could wrap to a small size. */
    assert(iq4_jpeg8k_decoded_bytes_80(0x7ffffff0,1,0,0,1,1,&decoded)&&decoded==0xffffffe0);
    assert(!iq4_jpeg8k_decoded_bytes_80(0x7ffffff1,1,0,0,1,1,&decoded));
    assert(iq4_jpeg8k_decoded_bytes_80(16,134217727,0,0,1,1,&decoded)&&decoded==0xffffffe0);
    assert(!iq4_jpeg8k_decoded_bytes_80(16,134217728,0,0,1,1,&decoded));
    assert(!iq4_jpeg8k_decoded_bytes_80(16,12,UINT32_MAX,0,16,12,&decoded));
    assert(!iq4_jpeg8k_decoded_bytes_80(16,12,0,UINT32_MAX,16,12,&decoded));
    assert(!iq4_jpeg8k_decoded_bytes_80(0,12,0,0,16,12,&decoded));
    assert(!iq4_jpeg8k_decoded_bytes_80(15,12,0,0,16,12,&decoded));
    assert(!iq4_jpeg8k_decoded_bytes_80(16,11,0,0,16,12,&decoded));
    assert(!iq4_jpeg8k_decoded_bytes_80(16,12,0,0,16,12,nullptr));
    float native_scale;
    assert(iq4_jpeg24_shape_81(14204,10652,5660,&w,&h,&native_scale)&&w==5660&&h==4245);
    assert(native_scale>0.398f&&native_scale<0.399f&&native_scale<=.5f);
    assert(iq4_jpeg24_shape_81(10652,14204,5660,&w,&h,&native_scale)&&w==4245&&h==5660);
    assert(iq4_jpeg24_shape_81(11320,8490,5660,&w,&h,&native_scale)&&w==5660&&h==4245&&native_scale==.5f);
    assert(!iq4_jpeg24_shape_81(7102,5326,5660,&w,&h,&native_scale));
    assert(!iq4_jpeg24_shape_81(11319,8488,5660,&w,&h,&native_scale));
    assert(!iq4_jpeg24_shape_81(14204,10652,5660,&w,&h,nullptr));
    assert(!iq4_jpeg24_shape_81(0,10652,5660,&w,&h,&native_scale));
    /* Host ports do not implement debayer. These cases verify the actual
     * native small-scale request, copied pixel ABI, ownership and cleanup. */
    for(int32_t degrees:{0,90,180,270,-90}){
        reset();poke(node,0x70,degrees);
        assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);
        stored_output=iq4_jpeg8k_borrow_80(ifm);assert(stored_output);
        iq4_jpeg8k_dispatch_80(ifm+0xb58,42);
        assert(!iq4_jpeg8k_failure_80()&&!iq4_jpeg8k_detail_80());
        check_small_pixels(degrees==-90?270u:(unsigned)degrees);
        assert(consumer_caches==1&&!consumer_files&&producer_loaders==1&&producer_unlocks==1&&producer_closes==1);
        assert(reader_calls==6&&!package_view_reads);
        iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_ENCODE80,1000);
        iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_WRITE80,2000);
        release_ifm(ifm);assert(iq4_jpeg8k_end_80(0)==0);
        assert(iq4_jpeg8k_timing_80(&timings)&&timings.mode==2&&timings.valid&&timings.tiles==1);
        assert(timings.decode_calls==1&&timings.process_calls==1&&timings.encode_ns==1000&&timings.write_ns==2000);
        assert(allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1);
    }
    reset();wrong_scale=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_REQUEST80&&render_calls==0);
    reset();wrong_settings=true;assert(run_small()==9&&render_calls==0);
    reset();unexpected_aux=true;assert(run_small()==10&&render_calls==0&&zero_views==2);
    reset();low_capacity=true;assert(run_small()==10&&render_calls==0&&zero_views==2);
    const uint64_t small_budget=UINT64_C(1536)+UINT64_C(133)*132*20+UINT64_C(67108864);
    reset();workspace_capacity=small_budget;assert(run_small()==0&&render_calls==1);
    reset();workspace_capacity=small_budget-1;assert(run_small()==10&&render_calls==0);
    reset();workspace_fail_tile=1;assert(run_small()==10&&render_calls==1&&publishes==1&&!rendered_ok);
    assert(!native_rgb_copies&&!native_gray_copies&&allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1);
    reset();invalid_view=true;assert(run_small()==11&&render_calls==1&&!native_rgb_copies);
    reset();missing_reader=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_METADATA80&&render_calls==0);
    reset();wrong_completion=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_REQUEST80&&render_calls==1&&publishes==1&&!rendered_ok);
    assert(allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1);
    reset();profile_clock_bad=true;assert(run_small()==0&&publishes==1);
    assert(iq4_jpeg8k_timing_80(&timings)&&timings.mode==2&&timings.clock_error&&timings.tiles==1&&!timings.total_ns);
    reset();timeout_mode=true;assert(run_small()==11&&publishes==0&&producer_loaders==1);
    assert(allocs-frees==2&&raw_refs==2&&mono_refs==2&&node_refs==2);
    consume_now();assert(!publishes&&allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1);
    reset();poke(node,0x38,6u);poke(node,0x3c,4u);
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_SIZE80&&!allocs);
    reset();assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);
    stored_output=iq4_jpeg8k_borrow_80(ifm);iq4_jpeg8k_dispatch_80(ifm+0xb58,42);
    assert(publishes==1&&render_calls==1&&!package_view_reads&&reader_calls==6);
    check_small_pixels(0);
    assert(iq4_jpeg8k_timing_80(&timings)&&timings.active&&!timings.valid&&!timings.clock_error);
    assert(timings.mode==2&&timings.tiles==1&&timings.decode_calls==1&&timings.process_calls==1);
    assert(timings.decode_ns&&timings.process_ns&&timings.cache_ns&&timings.pack_ns);
    assert(timings.render_ns>=timings.decode_ns+timings.process_ns+timings.cache_ns);
    const uint64_t render_duration=timings.render_ns,decode_duration=timings.decode_ns;
    current_tid=99;measure_native_ports();iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_ENCODE80,999);current_tid=1;
    assert(iq4_jpeg8k_timing_80(&timings)&&timings.decode_ns==decode_duration&&!timings.encode_ns);
    iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_ENCODE80,1000);
    iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_WRITE80,2000);iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_WRITE80,3000);
    const Request private_request=queued;
    set(queued,0x38,(uintptr_t)&foreign_loader);set(queued,0x40,(uintptr_t)raw);
    const Request foreign_request=queued;
    foreign_consumer=true;consume_now();assert(foreign_publishes==1&&publishes==1&&consumer_files==1);
    assert(!memcmp(&queued,&foreign_request,sizeof queued)&&foreign_loader.locked&&!foreign_loader.closed);
    assert(!foreign_loader.unlocks&&!foreign_loader.closes&&raw_refs==2&&mono_refs==2);queued=private_request;
    release_ifm(ifm);assert(iq4_jpeg8k_end_80(0)==0);
    assert(iq4_jpeg8k_timing_80(&timings)&&!timings.active&&timings.valid&&!timings.result&&!timings.clock_error);
    assert(timings.total_ns>=render_duration&&timings.encode_ns==1000&&timings.write_ns==5000);
    const Iq4Jpeg8kTiming80 completed=timings;
    measure_native_ports();iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_WRITE80,4000);
    assert(iq4_jpeg8k_timing_80(&timings)&&!memcmp(&timings,&completed,sizeof timings));
    const uint64_t previous_serial=timings.serial;
    reset();profile_clock_bad=true;assert(run_small()==0&&publishes==1);
    assert(iq4_jpeg8k_timing_80(&timings)&&timings.serial>previous_serial&&timings.valid&&timings.clock_error);
    assert(!timings.result&&timings.tiles==1&&timings.decode_calls==1&&timings.process_calls==1);
    assert(!timings.total_ns&&!timings.render_ns&&!timings.encode_ns&&!timings.write_ns);
    reset();poke(node,0xdc,0u);assert(run_small()==0&&!iq4_jpeg8k_detail_80()&&publishes==1); /* ID zero is valid. */
    reset();source_mode=Source::CACHE_ONLY;assert(run_small()==0&&publishes==1&&consumer_caches==1&&!consumer_files);
    assert(raw_package_gets>=2&&mono_package_gets>=2&&consumer_raw_acquires==1&&consumer_raw_releases==1);
    assert(consumer_mono_acquires==1&&consumer_mono_releases==1);
    /* The native reader supplies physical dimensions independently from the
     * active node geometry. Crop+active width 38 makes a 96-byte decoded row;
     * crop+active height 28 exceeds node height 24. Neither is unsupported. */
    reset();reader_full_w=33;reader_full_h=25;reader_crop_x=6;reader_crop_y=4;
    const uint64_t cropped_budget=UINT64_C(28)*96+UINT64_C(133)*132*20+UINT64_C(67108864);
    workspace_capacity=cropped_budget;
    assert(run_small()==0&&!iq4_jpeg8k_detail_80()&&render_calls==1&&reader_calls==6&&!package_view_reads);
    reset();reader_full_w=33;reader_full_h=25;reader_crop_x=6;reader_crop_y=4;
    workspace_capacity=cropped_budget-1;
    assert(run_small()==10&&render_calls==0&&zero_views==2&&!package_view_reads);
    reset();missing_reader=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_METADATA80&&render_calls==0&&reader_calls==0);
    reset();reader_full_w=0;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_METADATA80&&render_calls==0&&!package_view_reads);
    reset();reader_active_w=source_w-1;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_METADATA80&&render_calls==0&&!package_view_reads);
    reset();reader_full_w=UINT32_MAX;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_METADATA80&&render_calls==0&&!package_view_reads);
    reset();reader_crop_x=UINT32_MAX;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_METADATA80&&render_calls==0&&!package_view_reads);
    reset();render_fail=true;assert(run_small()==11&&zero_views==2&&publishes==1);
    reset();low_capacity=true;assert(run_small()==10&&zero_views==2&&render_calls==0);
    for(unsigned fail_at:{1u}){
        reset();workspace_fail_tile=fail_at;
        assert(run_small()==10&&iq4_jpeg8k_failure_80()==10&&!iq4_jpeg8k_detail_80());
        assert(render_calls==fail_at&&zero_views==2&&publishes==fail_at&&rendered_ok==0);
        assert(native_rgb_copies==fail_at-1&&native_gray_copies==fail_at-1);
        assert(workspace_logs==1&&logged_kind==4&&logged_source==0xdc64b0&&logged_line==104&&logged_message==0xdc6560);
        assert(allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1);
        assert(producer_loaders==producer_unlocks&&producer_loaders==producer_closes);
    }
    reset();foreign_workspace_error=true;assert(run_small()==0&&workspace_logs==1&&publishes==1);
    reset();workspace_fail_tile=1;throw_consumer=true;
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);
    stored_output=iq4_jpeg8k_borrow_80(ifm);
    try{iq4_jpeg8k_dispatch_80(ifm+0xb58,42);assert(false);}catch(int){current_tid=1;}
    release_ifm(ifm);
    assert(iq4_jpeg8k_end_80(8)==10);
    assert(workspace_logs==1&&zero_views==2);
    assert(publishes==1&&!get<uint8_t>(result,0)); /* Failure wakeup, never a saved image. */
    assert(allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1);
    assert(consumer_raw_acquires==consumer_raw_releases&&consumer_mono_acquires==consumer_mono_releases);
    reset();invalid_view=true;assert(run_small()==11&&zero_views==2&&publishes==1);
    assert(!native_rgb_copies&&!native_gray_copies);
    reset();invalid_region=true;assert(run_small()==11&&zero_views==2&&publishes==1);
    assert(!native_rgb_copies&&!native_gray_copies);
    reset();short_view=true;assert(run_small()==11&&zero_views==2&&publishes==1);
    assert(!native_rgb_copies&&!native_gray_copies);
    for(unsigned bad=0;bad<6;++bad){
        reset();wrong_pack_source=bad==0;wrong_pack_destination=bad==1;wrong_pack_stride=bad==2;
        wrong_mono_source=bad==3;wrong_mono_destination=bad==4;wrong_mono_stride=bad==5;
        assert(run_small()==11&&!native_rgb_copies&&!native_gray_copies);
        assert(!delegated_rgb_packs&&!delegated_mono_packs&&allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1);
    }
    /* File-only is an actual empty RAW slot, not a BOTH request with r38
     * toggled. The cache bridge does not implement native file acquisition. */
    reset();source_mode=Source::FILE_ONLY;poke(node,0x88,(uintptr_t)0);
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_CACHE80);
    assert(!allocs&&!delegate_load&&!delegate_submit&&!render_calls&&foreign_loader.locked&&!foreign_loader.closed);
    reset();source_mode=Source::NONE;poke(node,0x88,(uintptr_t)0);poke(node,0x90,(uintptr_t)0);
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_CACHE80&&!allocs);
    reset();poke(node,0x90,(uintptr_t)0);
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_CACHE80);
    assert(!allocs&&!delegate_load&&!delegate_submit&&raw_refs==1&&mono_refs==1&&node_refs==1);
    reset();poke(raw,0x40,(uintptr_t)0);
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_CACHE80);
    assert(!allocs&&!delegate_load&&!delegate_submit&&raw_refs==1&&mono_refs==1&&node_refs==1);
    reset();poke(mono,0x40,(uintptr_t)0);
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_CACHE80);
    assert(!allocs&&!delegate_load&&!delegate_submit&&raw_refs==1&&mono_refs==1&&node_refs==1);
    reset();poke(raw_package,0,(uintptr_t)0);
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_CACHE80);
    assert(!allocs&&!delegate_load&&!delegate_submit&&raw_refs==1&&mono_refs==1&&node_refs==1);
    reset();poke(raw_package,0x2d888,0u);
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_CACHE80);
    assert(!allocs&&!delegate_load&&!delegate_submit&&raw_refs==1&&mono_refs==1&&node_refs==1);
    reset();wrong_raw=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_REQUEST80&&publishes==0);
    reset();wrong_rectangle=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_REQUEST80&&publishes==0);
    reset();wrong_stock_extent=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_REQUEST80&&publishes==0);
    reset();wrong_photo_id=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_REQUEST80&&publishes==0);
    reset();wrong_angle=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_REQUEST80&&publishes==0);
    reset();wrong_settings=true;assert(run_small()==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_REQUEST80&&render_calls==0&&zero_views==2);
    reset();alloc_fail=1;assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==10);
    reset();pins_ok=false;assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_INTERFACE80);
    reset();poke(node,0x88,(uintptr_t)0);assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_CACHE80);
    reset();poke(node,0x38,8u);poke(node,0x3c,6u);assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_SIZE80);
    reset();poke(node,0x70,45);assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==9&&iq4_jpeg8k_detail_80()==IQ4_JPEG8K_DETAIL_ORIENTATION80);
    /* Native8e17c8 has pre-RGB result7 exits after a successful render, too:
     * missing-photo lookup8e1a58 or outer notification timeout8e1ce0. Execute
     * the actual private Request/consumer/fence/pixel assembly, then model
     * that native return. It must not claim the Replay-busy retry contract. */
    for(int32_t degrees:{0,90,270}){
        reset();poke(node,0x70,degrees);
        assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);
        stored_output=iq4_jpeg8k_borrow_80(ifm);assert(stored_output);
        iq4_jpeg8k_dispatch_80(ifm+0xb58,42);
        assert(!iq4_jpeg8k_failure_80());check_small_pixels((unsigned)degrees);
        release_ifm(ifm);
        assert(iq4_jpeg8k_end_80(7)==11&&iq4_jpeg8k_failure_80()==11);
        assert(allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1&&!refs);
        assert(consumer_raw_acquires==consumer_raw_releases&&
               consumer_mono_acquires==consumer_mono_releases);
    }
    /* Conversely a real null IFM borrow has submitted no private request and
     * supplied no pixels. Keep7 so the storage receipt can be retried after
     * Replay gives back its buffer. Repeated attempts release only our leases. */
    for(unsigned attempt=0;attempt<20;++attempt){
        reset();ifm_busy=true;
        assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);
        assert(!iq4_jpeg8k_borrow_80(ifm)&&!refs&&!render_calls&&!publishes);
        assert(iq4_jpeg8k_end_80(7)==7&&!iq4_jpeg8k_failure_80());
        assert(allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1);
    }
    reset();assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);refs=1;
    assert(!iq4_jpeg8k_borrow_80(ifm)&&refs==1);refs=0;assert(iq4_jpeg8k_end_80(7)==10);
    reset();throw_consumer=true;assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);
    stored_output=iq4_jpeg8k_borrow_80(ifm);try{iq4_jpeg8k_dispatch_80(ifm+0xb58,42);assert(false);}catch(int){current_tid=1;}
    release_ifm(ifm);assert(iq4_jpeg8k_end_80(8)==11);
    assert(consumer_raw_acquires==1&&consumer_raw_releases==1&&consumer_mono_acquires==1&&consumer_mono_releases==1);
    assert(raw_refs==1&&mono_refs==1&&producer_loaders==1&&producer_unlocks==1&&producer_closes==1);
    reset();timeout_mode=true;assert(run_small()==11&&native_waits==2&&publishes==0);
    Iq4PowerRender116 power_sample116{};
    assert(iq4_power_render_observe_116(&power_sample116)&&power_sample116.phase==2);
#ifdef IQ4_DVFS_TEST117
    assert(performance_leases117==1); // Producer returned; asynchronous owner remains.
#endif
    assert(consumer_caches==0&&consumer_files==0&&producer_loaders==1&&producer_unlocks==1&&producer_closes==1);
    assert(raw_refs==2&&mono_refs==2&&node_refs==2&&allocs-frees==2);
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==7);
#ifdef IQ4_DVFS_TEST117
    assert(performance_leases117==1); // Refused contender releases only its temporary lease.
#endif
    set(result,0,(uint8_t)0x5a);consume_now();assert(publishes==0&&get<uint8_t>(result,0)==0x5a);
    assert(consumer_caches==1&&consumer_files==0&&consumer_raw_acquires==1&&consumer_raw_releases==1&&consumer_mono_acquires==1&&consumer_mono_releases==1);
    assert(raw_refs==1&&mono_refs==1&&node_refs==1&&allocs==frees);
    assert(iq4_power_render_observe_116(&power_sample116)&&power_sample116.phase==0);
#ifdef IQ4_DVFS_TEST117
    assert(performance_leases117==0);
#endif
    foreign_consumer=true;consume_now();assert(foreign_publishes==1&&publishes==0);
    /* A timeout followed by native7 is still an uncompleted consumer, never
     * the completed-render case above. Keep its input/tile owners until the
     * exact late consumer ends, without publishing or exposing another job. */
    reset();timeout_mode=true;
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);
    stored_output=iq4_jpeg8k_borrow_80(ifm);assert(stored_output);
    iq4_jpeg8k_dispatch_80(ifm+0xb58,42);release_ifm(ifm);
    assert(iq4_jpeg8k_end_80(7)==11&&!publishes&&raw_refs==2&&mono_refs==2&&node_refs==2);
    assert(allocs-frees==2&&iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==7);
    consume_now();assert(!publishes&&allocs==frees&&raw_refs==1&&mono_refs==1&&node_refs==1);
    reset();timeout_mode=true;assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);
    stored_output=iq4_jpeg8k_borrow_80(ifm);iq4_jpeg8k_dispatch_80(ifm+0xb58,42);
    assert(iq4_jpeg8k_failure_80()==11&&allocs-frees==3);
    /* Late native completion while the producer still owns output/observer. */
    consume_now();assert(publishes==0&&allocs-frees==3&&raw_refs==2&&node_refs==2);
    release_ifm(ifm);assert(iq4_jpeg8k_end_80(8)==11);assert(allocs==frees);
    reset();concurrent_publish=true;publish_exit_allowed=0;
    assert(iq4_jpeg8k_begin_mode_80(0x70000000,ifm,42,(uintptr_t)node,2)==0);stored_output=iq4_jpeg8k_borrow_80(ifm);
    std::atomic<bool> returned{false};std::thread producer([&]{current_tid=1;iq4_jpeg8k_dispatch_80(ifm+0xb58,42);returned=true;});
    while(!publish_entered.load())std::this_thread::yield();assert(!returned.load());
    publish_exit_allowed=1;producer.join();for(auto &t:threads)t.join();threads.clear();
    assert(returned&&publishes==1);check_small_pixels(0);release_ifm(ifm);assert(iq4_jpeg8k_end_80(0)==0);
    for(unsigned c=0;c<5;++c){
        reset();assert(iq4_jpeg8k_begin_mode_80((uintptr_t)codec_task,ifm,42,(uintptr_t)node,2)==0);
        stored_output=iq4_jpeg8k_borrow_80(ifm);iq4_jpeg8k_dispatch_80(ifm+0xb58,42);
        if(c==1)codec_bad_dest=true;
        if(c==2)poke(codec,0x388,(uintptr_t)0x1234);
        const int count=codec_invoke(c==0,(uintptr_t)(codec_task+0x1f8),c==3?1024:104857600);
        if(c<4){assert(!count&&codec_destroys==1&&iq4_jpeg8k_failure_80()==10);
            assert(codec_errors==(c==2?0u:1u)&&codec_direct_jumps==(c==2?1u:0u));
            assert(codec_setups==((c==2||c==3)?0u:1u));}
        else{assert(count==77&&!codec_destroys&&codec_dest[3]!=0x9a26e8);}
        release_ifm(ifm);assert(iq4_jpeg8k_end_80(0)==(c<4?10u:0u));
    }
    reset();assert(iq4_jpeg8k_begin_mode_80((uintptr_t)codec_task,ifm,42,(uintptr_t)node,2)==0);
    stored_output=iq4_jpeg8k_borrow_80(ifm);iq4_jpeg8k_dispatch_80(ifm+0xb58,42);
    assert(codec_invoke(0,(uintptr_t)raw_package)==77&&codec_dest[3]==0x9a26e8); /* DE output differs. */
    release_ifm(ifm);assert(iq4_jpeg8k_end_80(0)==0);
    reset();assert(codec_invoke(0,(uintptr_t)(codec_task+0x1f8))==77&&codec_dest[3]==0x9a26e8); /* 4K. */
    /* The independent network producer has no card task or source path.
     * Exercise the actual shared RAW/consumer/packing path at both sizes,
     * including the private encoder's bounded destination identity. */
    for(uint32_t mode:{0u,2u})for(unsigned degrees:{0u,90u,180u,270u}){
        reset();source_mode=Source::CACHE_ONLY;poke(node,0x70,(int32_t)degrees);
        assert(iq4_jpeg_cached_begin_80(ifm,42,(uintptr_t)node,mode,(uintptr_t)codec,
            (uintptr_t)raw_package,104857600)==0);
        stored_output=iq4_jpeg8k_borrow_80(ifm);assert(stored_output);
        iq4_jpeg8k_dispatch_80(ifm+0xb58,42);
        check_small_pixels(degrees,mode?5:4,mode?4:3);
        assert(codec_invoke(0,(uintptr_t)raw_package)==77&&codec_dest[3]!=0x9a26e8);
        assert(consumer_caches==1&&!consumer_files);
        assert(iq4_jpeg8k_timing_80(&timings)&&timings.mode==mode&&timings.decode_calls==1&&timings.process_calls==1);
        release_ifm(ifm);assert(iq4_jpeg8k_end_80(0)==0);
    }
    reset();source_mode=Source::CACHE_ONLY;
    assert(iq4_jpeg_cached_begin_80(ifm,42,(uintptr_t)node,0,(uintptr_t)codec,(uintptr_t)raw_package,104857600)==0);
    ifm_busy=true;assert(!iq4_jpeg8k_borrow_80(ifm)&&!refs&&!delegate_load);
    assert(iq4_jpeg8k_end_80(10)==10&&allocs==frees&&raw_refs==1&&node_refs==1);
    reset();source_mode=Source::CACHE_ONLY;
    assert(iq4_jpeg_cached_begin_80(ifm,42,(uintptr_t)node,0,(uintptr_t)codec,(uintptr_t)raw_package,104857600)==0);
    stored_output=iq4_jpeg8k_borrow_80(ifm);iq4_jpeg8k_dispatch_80(ifm+0xb58,42);
    assert(!codec_invoke(1,(uintptr_t)raw_package)&&codec_errors==1&&codec_destroys==1);
    release_ifm(ifm);assert(iq4_jpeg8k_end_80(0)==10);
    reset();source_mode=Source::CACHE_ONLY;timeout_mode=true;
    assert(iq4_jpeg_cached_begin_80(ifm,42,(uintptr_t)node,0,(uintptr_t)codec,(uintptr_t)raw_package,104857600)==0);
    stored_output=iq4_jpeg8k_borrow_80(ifm);iq4_jpeg8k_dispatch_80(ifm+0xb58,42);
    release_ifm(ifm);assert(iq4_jpeg8k_end_80(0)==11&&raw_refs==2&&node_refs==2&&!refs);
#ifdef IQ4_DVFS_TEST117
    assert(performance_leases117==1); // Tether timeout has the same retained owner.
#endif
    /* Caller codec/JPEG may be destroyed after return; late native consumer
     * accesses only separately retained source/tile/gray resources. */
    memset(codec,0xcc,sizeof codec);consume_now();
    assert(raw_refs==1&&mono_refs==1&&node_refs==1&&allocs==frees&&!publishes);
    reset();assert(run_small()==0); // next card job after network timeout remains usable
    for(Native4Case variant:{Native4Case::OK,Native4Case::PADDING,Native4Case::WRONG_NODE,
        Native4Case::WRONG_RGB,Native4Case::WRONG_MONO,Native4Case::WRONG_PHOTO,Native4Case::NO_SOURCE,
        Native4Case::NO_ABORT,Native4Case::AUX_REQUEST,Native4Case::WRONG_QUEUE,Native4Case::WRONG_INDEX,
        Native4Case::WRONG_MANAGER_IFM,Native4Case::WRONG_DEQUEUE,Native4Case::WRONG_ABORT,
        Native4Case::PIXEL_THROW,Native4Case::LOAD_THROW,Native4Case::LATE_SERIAL,Native4Case::EARLY_ENTRY}){
        reset();native4_mode=true;native4_case=variant;
        uint64_t admitted_serial=0;
        if(variant!=Native4Case::EARLY_ENTRY){
            iq4_jpeg_timing_81_begin(0,ifm,42,(uintptr_t)node);
            assert(iq4_jpeg8k_timing_80(&timings)&&timings.active&&timings.mode==0);admitted_serial=timings.serial;
        }
        bool threw=false;
        try{
            if(variant==Native4Case::EARLY_ENTRY){
                current_tid=2;iq4_jpeg8k_consume_80(0x50000000);current_tid=1;
                assert(iq4_jpeg8k_timing_80(&timings));admitted_serial=timings.serial;
            }else iq4_jpeg8k_load_80(manager,variant==Native4Case::WRONG_INDEX?43:42,
                (uintptr_t)&native4_rgb,144,(uintptr_t)&native4_mono);
        }
        catch(int e){assert(e==124||e==125);threw=true;}
        const bool exception=variant==Native4Case::PIXEL_THROW||variant==Native4Case::LOAD_THROW;
        assert(threw==exception&&delegate_load==1&&!allocs&&!frees&&refs==0);
        assert(raw_refs==1&&mono_refs==1&&node_refs==1&&!producer_loaders&&!consumer_source_ready);
        const bool associated=variant==Native4Case::OK||variant==Native4Case::PADDING||variant==Native4Case::PIXEL_THROW||variant==Native4Case::EARLY_ENTRY;
        assert(iq4_jpeg8k_timing_80(&timings)&&timings.active&&timings.mode==0);
        if(associated){
            assert(timings.decode_calls==1&&timings.process_calls==1&&timings.decode_ns&&timings.process_ns&&timings.cache_ns);
            assert(timings.tiles==(exception?0u:1u));
            if(!exception)assert(timings.pack_ns&&delegated_rgb_packs==1&&delegated_mono_packs==1&&publishes==1);
        }else{
            assert(!timings.decode_calls&&!timings.process_calls&&!timings.decode_ns&&!timings.process_ns&&!timings.cache_ns&&!timings.tiles);
            if(variant!=Native4Case::WRONG_ABORT)assert(!timings.pack_ns);
        }
        if(variant==Native4Case::LATE_SERIAL)assert(native4_timing_ended&&timings.serial>admitted_serial&&!timings.render_ns);
        else assert(timings.serial==admitted_serial);
        /* A completed/throwing consumer cannot attribute later same-thread
         * calls; neither can a foreign producer inject encoder/write costs. */
        const auto after_consumer=timings;
        current_tid=2;measure_native_ports();
        uint8_t retired_rgba[4]={0xaa,1,2,3},retired_rgb[3],retired_gray=4,retired_mono;
        iq4_jpeg24_rgb_pack_82(0x50000000,(uintptr_t)retired_rgba,(uintptr_t)retired_rgb,1,1,4);
        iq4_jpeg24_mono_pack_82(0x50000000,(uintptr_t)&retired_gray,(uintptr_t)&retired_mono,1,1,1);
        assert(retired_rgb[0]==1&&retired_rgb[1]==2&&retired_rgb[2]==3&&retired_mono==4);
        current_tid=99;iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_ENCODE80,999);current_tid=1;
        assert(iq4_jpeg8k_timing_80(&timings)&&!memcmp(&timings,&after_consumer,sizeof timings));
        iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_ENCODE80,1000);iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_WRITE80,2000);
        iq4_jpeg_timing_81_end(exception?8:0);
        assert(iq4_jpeg8k_timing_80(&timings)&&timings.valid&&!timings.active&&timings.result==(exception?8u:0u));
        assert(timings.encode_ns==1000&&timings.write_ns==2000);
        const auto ended=timings;measure_native_ports();iq4_jpeg8k_timing_add_80(IQ4_JPEG8K_WRITE80,5000);
        assert(iq4_jpeg8k_timing_80(&timings)&&!memcmp(&timings,&ended,sizeof timings));
    }
    reset();
    /* Every nonmatching hook delegates with the original argument ABI. */
    iq4_jpeg8k_workspace_error_80(7,0x12345678,819,0x87654321);
    assert(!iq4_jpeg8k_failure_80()&&workspace_logs==1&&logged_kind==7&&logged_source==0x12345678&&logged_line==819&&logged_message==0x87654321);
    iq4_jpeg8k_borrow_80(ifm);release_ifm(ifm);iq4_jpeg8k_dispatch_80(ifm+1,17);
    float a=.25f,b=.01f,c=.49f;assert(iq4_jpeg8k_scale_80(&a,&b,&c)==&a);
    assert(iq4_jpeg8k_wait_80(1,17,2)==2);
    set(queued,0x38,(uintptr_t)&foreign_loader);set(queued,0x40,(uintptr_t)raw);set(queued,0x58,(uintptr_t)node);
    const Request foreign_original=queued;
    iq4_jpeg8k_submit_80(queue+0x1000,(uintptr_t)&queued);
    assert(!memcmp(&queued,&foreign_original,sizeof queued)&&!memcmp(&foreign_submitted,&foreign_original,sizeof queued));
    const Request delegated=iq4_jpeg8k_request_80(queue+0x1000);
    assert(!memcmp(&delegated,&foreign_original,sizeof delegated));
    iq4_jpeg8k_publish_80(queue+0x1000,(uintptr_t)&queued);foreign_consumer=true;consume_now();
    iq4_jpeg8k_load_80(manager,17,0,1,0);
    assert(iq4_jpeg8k_pixels_80(renderer,0,0,0,0,0,0)==7);
    assert(delegate_borrow==1&&delegate_dispatch==1&&delegate_scale==1&&delegate_wait==1&&delegate_get==2&&
        delegate_load==1&&delegate_render==1&&foreign_publishes==3);
    assert(consumer_files==1&&consumer_caches==0&&foreign_loader.locked&&!foreign_loader.closed&&
        !foreign_loader.unlocks&&!foreign_loader.closes&&!producer_loaders&&raw_refs==1&&mono_refs==1);
    uint8_t foreign_rgba[32],foreign_rgb[26],foreign_gray[8],foreign_mono[10];
    for(size_t i=0;i<sizeof foreign_rgba;++i)foreign_rgba[i]=(uint8_t)(i+5);
    for(size_t i=0;i<sizeof foreign_gray;++i)foreign_gray[i]=(uint8_t)(i+11);
    memset(foreign_rgb,0x66,sizeof foreign_rgb);memset(foreign_mono,0x77,sizeof foreign_mono);
    iq4_jpeg24_rgb_pack_82(0x50000000,(uintptr_t)foreign_rgba,(uintptr_t)(foreign_rgb+1),4,2,16);
    iq4_jpeg24_mono_pack_82(0x50000000,(uintptr_t)foreign_gray,(uintptr_t)(foreign_mono+1),4,2,4);
    assert(delegated_rgb_packs==1&&delegated_mono_packs==1&&foreign_rgb[0]==0x66&&foreign_rgb[25]==0x66&&foreign_mono[0]==0x77&&foreign_mono[9]==0x77);
    for(unsigned i=0;i<8;++i){for(unsigned c=0;c<3;++c)assert(foreign_rgb[1+i*3+c]==foreign_rgba[i*4+c+1]);assert(foreign_mono[1+i]==foreign_gray[i]);}
    uint32_t original=0x94000000u|((uint32_t)((0x4979d0-0x8e1940)/4)&0x03ffffffu);
    assert(iq4_jpeg8k_normalize_pins_80(0x8e1940,&original,4));original^=1;
    assert(!iq4_jpeg8k_normalize_pins_80(0x8e1940,&original,4));
    assert(!iq4_jpeg8k_normalize_pins_80(0x8e1941,&original,3));
    // Last scenario: unknown cleanup deliberately keeps this renderer
    // unavailable. A successful render alone cannot confirm the job.
    reset();release_error157=true;
    assert(run_small()==10);
    assert(iq4_jpeg8k_timing_80(&timings)&&!timings.active&&timings.result==10);
    puts("jpeg render: native24 whole-frame/rotations/nonintegral ROI/fence, exact cache leases/reader budgets/owned pack hooks/padded regions/OOM/invalid view/timeout, native4K read-only timings and foreign passthrough PASS");
}
