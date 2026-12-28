#include "render.h"
#include "../jpeg_8k_80/render.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
namespace {
constexpr uintptr_t ifm=0x11000000,node=0x22000000;
constexpr uint32_t photo_index=321,capacity=104857600;
struct RGB {uint32_t format,width,height,stride;uintptr_t pixels;};
struct Block {void *p;size_t requested;bool live;};
std::vector<Block> blocks;
uint8_t rgb[36],transformed[36];RGB descriptor;
enum Fault {NONE,PINS,CTOR,CTOR_IDENTITY,BEGIN_SOURCE,BEGIN_BUSY,BEGIN_MEMORY,BORROW_BUSY,BORROW_INVALID,DISPATCH_THROW,
    DISPATCH_FAIL,DESCRIPTOR,ENCODE_ZERO,ENCODE_LARGE,ENCODE_BAD,ENCODE_THROW,END_FAIL,LATE};
Fault fault;
unsigned allocation_calls,free_calls,ctor_calls,dtor_calls,destroy_calls,begin_calls,end_calls;
unsigned borrow_calls,release_calls,dispatch_calls,encode_calls,transform_calls;
int allocation_failure=-1;
bool pins_ok=true,prepared,held,late_pending,release_throws157;
uintptr_t own_encoder,own_buffer;
uint32_t last_mode,last_quality,last_width,last_height,render_failure;
const uint8_t *encoded_pixels;
static unsigned live(){unsigned n=0;for(auto b:blocks)n+=b.live;return n;}
static void reset(){
    assert(!live()&&!prepared&&!held&&!late_pending);
    blocks.clear();allocation_calls=free_calls=ctor_calls=dtor_calls=destroy_calls=begin_calls=end_calls=0;
    borrow_calls=release_calls=dispatch_calls=encode_calls=transform_calls=0;
    allocation_failure=-1;fault=NONE;pins_ok=true;own_encoder=own_buffer=0;
    last_mode=last_quality=last_width=last_height=render_failure=0;encoded_pixels=nullptr;
    for(unsigned i=0;i<sizeof rgb;++i){rgb[i]=(uint8_t)i;transformed[i]=(uint8_t)(255-i);}
    descriptor={0,4,3,12,(uintptr_t)rgb};
}
static void ctor(uintptr_t p){
    ++ctor_calls;if(fault==CTOR)throw 41;
    *(uintptr_t*)p=fault==CTOR_IDENTITY?0xdce101:0xdce100;
}
static void dtor(uintptr_t p){assert(p&&*(uintptr_t*)p>=0xdce100);++dtor_calls;}
static void destroy(uintptr_t p){assert(p==own_encoder);++destroy_calls;}
static void release(uintptr_t p){
    assert(p==ifm&&held);held=false;++release_calls;
    if(release_throws157)throw 1;
}
static uint32_t encode(uintptr_t codec,uintptr_t pixels,uint32_t w,uint32_t h,
    uint32_t quality,uintptr_t output,uint32_t n){
    assert(prepared&&held&&codec==own_encoder&&output==own_buffer&&n==capacity);
    assert(w&&h&&w<=4&&h<=3&&quality>0&&quality<=100);last_quality=quality;last_width=w;last_height=h;
    ++encode_calls;encoded_pixels=(const uint8_t*)pixels;
    if(fault==ENCODE_THROW)throw 42;
    if(fault==ENCODE_ZERO)return 0;
    if(fault==ENCODE_LARGE)return capacity+1;
    uint8_t *p=(uint8_t*)output;p[0]=0xff;p[1]=0xd8;p[2]=0xff;p[3]=fault==ENCODE_BAD?0:0xd9;
    return 4;
}
static int transform(void *ctx,const uint8_t *in,uint32_t w,uint32_t h,Iq4TetherPixels97 *out){
    assert(ctx&&in==rgb&&w==4&&h==3);++transform_calls;
    const int mode=*(int*)ctx;
    if(mode==0)return 0;
    if(mode==3)throw 43;
    *out={transformed,4,3,12,sizeof transformed};
    switch(mode){
        case 2:out->data=nullptr;break;
        case 4:*out={transformed,2,2,6,12};break;
        case 5:out->width=0;break;
        case 6:out->height=0;break;
        case 7:out->width=5;out->stride=15;break;
        case 8:out->height=4;break;
        case 9:out->stride=11;break;
        case 10:out->capacity=35;break;
        case 11:out->data=(const uint8_t*)(UINTPTR_MAX-3);break;
        case 12:*out={rgb,2,2,6,sizeof rgb};break;
        case 13:*out={rgb+3,2,2,6,sizeof rgb-3};break;
        case 14:out->width=UINT32_MAX;out->height=UINT32_MAX;break;
    }
    return 1;
}
static uint32_t run(Iq4TetherJpeg97 *out,uint32_t mode=0,uint32_t quality=100,
                    Iq4TetherTransform97 fn=nullptr,void *ctx=nullptr){
    return iq4_tether_jpeg_render_97(ifm,node,photo_index,mode,quality,out,fn,ctx);
}
}
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void *out,size_t n){
    if(p==0xdce120&&n==8){const uintptr_t method=0x98d8a8;memcpy(out,&method,8);return 1;}
    if(p<4096)return 0;memcpy(out,(const void*)p,n);return 1;
}
extern "C" int iq4_tether_render_pins_97(){return fault!=PINS&&pins_ok;}
extern "C" uintptr_t iq4_tether_render_target_97(uintptr_t p){
    switch(p){
        case 0x98d0d8:return (uintptr_t)&ctor;
        case 0x98de78:return (uintptr_t)&dtor;
        case 0x98d62c:return (uintptr_t)&destroy;
        case 0x98d8a8:return (uintptr_t)&encode;
        case 0x497a9c:return (uintptr_t)&release;
    }
    assert(!"Unexpected native call");return 0;
}
extern "C" void *iq4_tether_render_alloc_97(size_t n){
    const unsigned call=allocation_calls++;
    if(allocation_failure==(int)call)return nullptr;
    assert(n==0x480||n==capacity);
    /* Native encode is an explicit synthetic four-byte JPEG port here.
     * The real100MiB memdest and overflow fence are tested in render80. */
    void *p=malloc(n==capacity?64:n);assert(p);blocks.push_back({p,n,true});return p;
}
extern "C" void iq4_tether_render_free_97(void *p){
    for(auto &b:blocks)if(b.live&&b.p==p){b.live=false;free(p);++free_calls;return;}
    assert(!"Double or foreign free");
}
extern "C" uint32_t iq4_jpeg_cached_begin_80(uintptr_t f,uint32_t i,uintptr_t nd,uint32_t mode,
    uintptr_t encoder,uintptr_t output,uint32_t n){
    assert(f==ifm&&i==photo_index&&nd==node&&(mode==0||mode==2)&&n==capacity&&!held);
    ++begin_calls;last_mode=mode;
    if(fault==BEGIN_SOURCE)return 9;
    if(fault==BEGIN_MEMORY)return 10;
    if(fault==BEGIN_BUSY||late_pending)return 7;
    assert(!prepared);prepared=true;own_encoder=encoder;own_buffer=output;return 0;
}
extern "C" uintptr_t iq4_jpeg8k_borrow_80(uintptr_t f){
    assert(f==ifm&&prepared&&!held);++borrow_calls;
    if(fault==BORROW_BUSY)return 0;
    if(fault==BORROW_INVALID){render_failure=10;return 0;}
    held=true;return (uintptr_t)&descriptor;
}
extern "C" void iq4_jpeg8k_dispatch_80(uintptr_t property,int32_t i){
    assert(property==ifm+0xb58&&i==(int32_t)photo_index&&held&&prepared);++dispatch_calls;
    if(fault==DISPATCH_THROW)throw 44;
    if(fault==DISPATCH_FAIL||fault==LATE)render_failure=11;
    if(fault==LATE)late_pending=true;
    if(fault==DESCRIPTOR)descriptor.stride=11;
}
extern "C" uint32_t iq4_jpeg8k_failure_80(){return render_failure;}
extern "C" uint32_t iq4_jpeg8k_end_80(uint32_t result){
    assert(prepared&&!held);prepared=false;++end_calls;
    return fault==END_FAIL?11:render_failure?render_failure:result;
}
int main(){
    Iq4TetherJpeg97 out{};
    for(uint32_t mode:{0u,2u}){
        reset();assert(run(&out,mode,97)==IQ4_TETHER_RENDER_OK97);
        assert(out.data&&out.bytes==4&&out.width==4&&out.height==3&&out.capacity==capacity);
        assert(last_mode==mode&&last_quality==97&&ctor_calls==1&&dtor_calls==1&&live()==1);
        assert(begin_calls==1&&end_calls==1&&borrow_calls==1&&release_calls==1&&encoded_pixels==rgb);
        uint8_t *saved=out.data;assert(run(&out)==IQ4_TETHER_RENDER_CONTRACT97&&out.data==saved&&out.bytes==4);
        assert(allocation_calls==2);iq4_tether_jpeg_free_97(&out);assert(!out.data&&!live());
        iq4_tether_jpeg_free_97(&out);
    }
    for(unsigned i=0;i<2;++i){reset();allocation_failure=(int)i;assert(run(&out)==IQ4_TETHER_RENDER_MEMORY97&&!live());}
    for(Fault f:{PINS,CTOR,CTOR_IDENTITY,BEGIN_SOURCE,BEGIN_BUSY,BEGIN_MEMORY,BORROW_BUSY,BORROW_INVALID,DISPATCH_THROW,
                  DISPATCH_FAIL,DESCRIPTOR,ENCODE_ZERO,ENCODE_LARGE,ENCODE_BAD,ENCODE_THROW,END_FAIL}){
        reset();fault=f;const uint32_t r=run(&out);
        assert(r!=0&&!out.data&&!prepared&&!held&&!live());
        if(f==PINS)assert(!allocation_calls&&!ctor_calls&&!begin_calls);
        if(f==CTOR)assert(ctor_calls==1&&!dtor_calls);
        if(f==BEGIN_BUSY||f==BORROW_BUSY)assert(r==IQ4_TETHER_RENDER_BUSY97);
        if(f==BEGIN_MEMORY)assert(r==IQ4_TETHER_RENDER_CACHE_RESOURCE157);
        if(f==BEGIN_SOURCE)assert(r==IQ4_TETHER_RENDER_SOURCE97);
        if(f==BORROW_BUSY)assert(end_calls==1&&!release_calls&&!dispatch_calls);
        if(f==BORROW_INVALID)assert(r==IQ4_TETHER_RENDER_CONTRACT97&&end_calls==1&&!release_calls&&!dispatch_calls);
        if(f==ENCODE_THROW)assert(destroy_calls==1&&dtor_calls==1&&release_calls==1&&end_calls==1);
    }
    reset();int transform_mode=1;
    for(uint32_t mode:{0u,2u})for(Fault f:{NONE,DISPATCH_THROW,ENCODE_THROW,LATE}){
        reset();fault=f;release_throws157=true;
        assert(run(&out,mode)==IQ4_TETHER_RENDER_FAILED97);
        assert(!prepared&&!held&&!out.data&&!live()&&release_calls==1&&end_calls==1);
        assert(late_pending==(f==LATE));
        late_pending=false;release_throws157=false;
    }
    reset();
    assert(run(&out,2,100,transform,&transform_mode)==0&&transform_calls==1&&encoded_pixels==transformed);
    for(unsigned i=0;i<sizeof rgb;++i)assert(rgb[i]==i);
    iq4_tether_jpeg_free_97(&out);
    reset();transform_mode=4;
    assert(run(&out,2,100,transform,&transform_mode)==0&&encoded_pixels==transformed);
    assert(last_width==2&&last_height==2&&out.width==2&&out.height==2);
    for(unsigned i=0;i<sizeof rgb;++i)assert(rgb[i]==i);
    iq4_tether_jpeg_free_97(&out);
    for(int m:{0,2,3,5,6,7,8,9,10,11,12,13,14}){
        reset();int cm=m;assert(run(&out,0,100,transform,&cm)!=0&&transform_calls==1&&!encode_calls&&!live());
    }
    reset();fault=LATE;assert(run(&out)==IQ4_TETHER_RENDER_FAILED97&&late_pending&&!held&&!prepared&&!live());
    fault=NONE;assert(run(&out)==IQ4_TETHER_RENDER_BUSY97&&!live());
    late_pending=false;render_failure=0;assert(run(&out)==0);iq4_tether_jpeg_free_97(&out);
    reset();assert(run(&out,1)==IQ4_TETHER_RENDER_CONTRACT97&&!allocation_calls);
    assert(run(&out,0,0)==IQ4_TETHER_RENDER_CONTRACT97&&!allocation_calls);
    assert(run(&out,0,101)==IQ4_TETHER_RENDER_CONTRACT97&&!allocation_calls);
    assert(run(nullptr)==IQ4_TETHER_RENDER_CONTRACT97&&!allocation_calls);
    puts("tether JPEG render: cached4K/24MP orchestration, independent codec/buffer, try-lock busy, crop dimensions/capacity/alias guards, transform exception/late cleanup, ACK-owned output; native ports simulated PASS");
}
