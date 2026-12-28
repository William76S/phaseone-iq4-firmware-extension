#include "render.h"
#include "../jpeg_8k_80/render.h"
#include "../native_runtime_01/self_read.h"
#include <stddef.h>
#include <string.h>
#if !defined(IQ4_TETHER_RENDER_HOST97) && (!defined(__aarch64__) || !defined(__linux__))
#error "Native cached RAW tether JPEG requires AArch64 Linux or explicit host ports"
#endif
void *operator new(size_t);
void operator delete(void *) noexcept;
namespace {
constexpr uint32_t capacity=104857600;
struct RGB {uint32_t format,width,height,stride;uintptr_t pixels;};
static_assert(sizeof(RGB)==24,"native packed RGB descriptor");
#ifdef IQ4_TETHER_RENDER_HOST97
extern "C" uintptr_t iq4_tether_render_target_97(uintptr_t);
extern "C" int iq4_tether_render_pins_97(void);
extern "C" void *iq4_tether_render_alloc_97(size_t);
extern "C" void iq4_tether_render_free_97(void *);
static void *allocate(size_t n){return iq4_tether_render_alloc_97(n);}
static void dispose(void *p){if(p)iq4_tether_render_free_97(p);}
#else
#include "render_pins.h"
static void *allocate(size_t n){try{return ::operator new(n);}catch(...){return nullptr;}}
static void dispose(void *p){if(p)::operator delete(p);}
#endif
template<class F>static F native(uintptr_t p){
#ifdef IQ4_TETHER_RENDER_HOST97
    p=iq4_tether_render_target_97(p);
#endif
    return reinterpret_cast<F>(p);
}
template<class T>static int read(uintptr_t p,T *v){return p>=4096&&p<=UINTPTR_MAX-sizeof(T)&&
    iq4_native_self_read_01(nullptr,p,v,sizeof(T))==1;}
static int pins(){
#ifdef IQ4_TETHER_RENDER_HOST97
    return iq4_tether_render_pins_97();
#else
    unsigned char data[64];
    for(const auto &p:TetherRenderPins97)for(size_t off=0;off<p.bytes;off+=sizeof data){
        size_t n=p.bytes-off;if(n>sizeof data)n=sizeof data;
        if(iq4_native_self_read_01(nullptr,p.va+off,data,n)!=1||
           !iq4_jpeg8k_normalize_pins_80(p.va+off,data,n)||memcmp(data,p.data+off,n))return 0;
    }
    return 1;
#endif
}
struct Resources {
    uintptr_t ifm=0;void *encoder=nullptr;uint8_t *jpeg=nullptr;
    bool constructed=false,begun=false,borrowed=false,encoding=false;
    uint32_t finish(uint32_t result){
        /* The worker owns the try-lock, so this runs on the acquiring TID.
         * Releasing IFM does not release a late consumer's private pixels. */
        if(borrowed){
            borrowed=false;
            // An uncertain IFM release must never be retried. Retire the
            // separate render job even when this is the destructor path.
            try{native<void(*)(uintptr_t)>(0x497a9c)(ifm);}
            catch(...){result=11;}
        }
        if(begun){begun=false;return iq4_jpeg8k_end_80(result);}
        return result;
    }
    ~Resources(){
        try{finish(11);}catch(...){/* Never repeat uncertain native cleanup. */}
        if(constructed){
            /* Native98d8a8 catches its own libjpeg longjmp. A C++ exception
             * still needs jpeg_destroy before its outer encoder is freed. */
            try{
                if(encoding)native<void(*)(uintptr_t)>(0x98d62c)((uintptr_t)encoder);
                native<void(*)(uintptr_t)>(0x98de78)((uintptr_t)encoder);
            }catch(...){encoder=nullptr;} // bounded quarantine if native unwind itself fails
        }
        dispose(encoder);dispose(jpeg);
    }
};
}
extern "C" void iq4_tether_jpeg_free_97(Iq4TetherJpeg97 *out){
    if(!out)return;dispose(out->data);*out={};
}
extern "C" int iq4_tether_jpeg_copy_146(const uint8_t*data,uint32_t bytes,uint32_t w,uint32_t h,Iq4TetherJpeg97*out){
 if(!out||out->data||!data||bytes<4||bytes>capacity||!w||!h||w>5660||h>5660||
    (uint64_t)w*h>24026700u||data[0]!=0xff||data[1]!=0xd8||data[bytes-2]!=0xff||data[bytes-1]!=0xd9)return 0;
 const uint32_t room=bytes>capacity-4096?capacity:bytes+4096;
 uint8_t*p=(uint8_t*)allocate(room);if(!p)return 0;memcpy(p,data,bytes);
 *out={p,bytes,w,h,room};return 1;
}
extern "C" uint32_t iq4_tether_jpeg_render_97(uintptr_t ifm,uintptr_t node,uint32_t index,
    uint32_t mode,uint32_t quality,Iq4TetherJpeg97 *out,Iq4TetherTransform97 transform,void *ctx){
    /* Do not overwrite an unconsumed successful transfer allocation. */
    if(!out||out->data||!ifm||!node||index>0x7fffffffu||(mode!=0&&mode!=2)||!quality||quality>100)
        return IQ4_TETHER_RENDER_CONTRACT97;
    *out={};
    if(!pins())return IQ4_TETHER_RENDER_CONTRACT97;
    Resources r;r.ifm=ifm;
    try{
        /* Factory98cf48 proves each98d0d8 encoder owns exactly0x480 bytes;
         * use a dedicated instance, never the card JPEG worker's encoder. */
        r.encoder=allocate(0x480);
        if(!r.encoder)return IQ4_TETHER_RENDER_MEMORY97;
        memset(r.encoder,0,0x480);
        native<void(*)(uintptr_t)>(0x98d0d8)((uintptr_t)r.encoder);r.constructed=true;
        uintptr_t vt=0,method=0;
        if(!read((uintptr_t)r.encoder,&vt)||vt!=0xdce100||
           !read(vt+0x20,&method)||method!=0x98d8a8)return IQ4_TETHER_RENDER_CONTRACT97;
        r.jpeg=(uint8_t*)allocate(capacity);
        if(!r.jpeg)return IQ4_TETHER_RENDER_MEMORY97;
        const uint32_t started=iq4_jpeg_cached_begin_80(ifm,index,node,mode,
            (uintptr_t)r.encoder,(uintptr_t)r.jpeg,capacity);
        if(started)return started==7?IQ4_TETHER_RENDER_BUSY97:
            started==10?IQ4_TETHER_RENDER_CACHE_RESOURCE157:IQ4_TETHER_RENDER_SOURCE97;
        r.begun=true;
        const uintptr_t descriptor=iq4_jpeg8k_borrow_80(ifm);
        /* Only a failed try-lock is retryable. A successful native borrow
         * with an invalid reference count has already recorded its error
         * and performed the matching release. Preserve that verdict. */
        if(!descriptor)return r.finish(7)==7?IQ4_TETHER_RENDER_BUSY97:IQ4_TETHER_RENDER_CONTRACT97;
        r.borrowed=true;
        iq4_jpeg8k_dispatch_80(ifm+0xb58,(int32_t)index);
        if(iq4_jpeg8k_failure_80())return IQ4_TETHER_RENDER_FAILED97;
        RGB rgb{};
        if(!read(descriptor,&rgb)||rgb.format||!rgb.width||!rgb.height||
           rgb.width>5660||rgb.height>5660||rgb.stride!=rgb.width*3||!rgb.pixels)
            return IQ4_TETHER_RENDER_CONTRACT97;
        const size_t source_bytes=(size_t)rgb.stride*rgb.height;
        if(rgb.pixels<4096||rgb.pixels>UINTPTR_MAX-source_bytes)
            return IQ4_TETHER_RENDER_CONTRACT97;
        Iq4TetherPixels97 pixels{(const uint8_t*)rgb.pixels,rgb.width,rgb.height,rgb.stride,source_bytes};
        if(transform&&!transform(ctx,pixels.data,rgb.width,rgb.height,&pixels))
            return IQ4_TETHER_RENDER_TRANSFORM97;
        const size_t output_bytes=(size_t)pixels.width*pixels.height*3;
        const uintptr_t output_pointer=(uintptr_t)pixels.data;
        if(!pixels.width||!pixels.height||pixels.width>rgb.width||pixels.height>rgb.height||
           pixels.stride!=pixels.width*3||pixels.capacity<output_bytes||output_pointer<4096||
           output_pointer>UINTPTR_MAX-output_bytes)
            return IQ4_TETHER_RENDER_TRANSFORM97;
        /* Native RGB is immutable. A transform must provide a separate packed
         * allocation when it changes geometry, never a row-strided subview. */
        if(output_pointer==rgb.pixels){
            if(pixels.width!=rgb.width||pixels.height!=rgb.height)
                return IQ4_TETHER_RENDER_TRANSFORM97;
        }else if(output_pointer<rgb.pixels+source_bytes&&rgb.pixels<output_pointer+output_bytes)
            return IQ4_TETHER_RENDER_TRANSFORM97;
        r.encoding=true;
        const uint32_t bytes=native<uint32_t(*)(uintptr_t,uintptr_t,uint32_t,uint32_t,uint32_t,uintptr_t,uint32_t)>
            (0x98d8a8)((uintptr_t)r.encoder,(uintptr_t)pixels.data,pixels.width,pixels.height,quality,(uintptr_t)r.jpeg,capacity);
        r.encoding=false;
        if(bytes<4||bytes>capacity||r.jpeg[0]!=0xff||r.jpeg[1]!=0xd8||
           r.jpeg[bytes-2]!=0xff||r.jpeg[bytes-1]!=0xd9||iq4_jpeg8k_failure_80())
            return IQ4_TETHER_RENDER_ENCODE97;
        if(r.finish(0))return IQ4_TETHER_RENDER_FAILED97;
        *out={r.jpeg,bytes,pixels.width,pixels.height,capacity};r.jpeg=nullptr;
        return IQ4_TETHER_RENDER_OK97;
    }catch(...){return IQ4_TETHER_RENDER_FAILED97;}
}
