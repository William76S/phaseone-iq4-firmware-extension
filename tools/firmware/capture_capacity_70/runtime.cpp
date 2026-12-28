#include "capacity.h"
#include "../stock_storage_router_55/router.h"
#include "../double_exposure_74/core.h"
#include "../jpeg_4k_rollback_61/size.h"
#include "../native_runtime_01/self_read.h"
#include "pins.h"
#include <string.h>

static uintptr_t widget;
static unsigned validated, refreshing;
/* Each native output mode starts at its own conservative ceiling. */
static uint32_t observed_max[2];
#ifdef IQ4_CAPACITY_HOST70
extern "C" uintptr_t iq4_capacity_test_call_70(uintptr_t,uintptr_t);
#endif
static uintptr_t call(uintptr_t fn,uintptr_t arg) {
#ifdef IQ4_CAPACITY_HOST70
    return iq4_capacity_test_call_70(fn,arg);
#else
    return ((uintptr_t(*)(uintptr_t))fn)(arg);
#endif
}
static int read(uintptr_t p,void *out,size_t n) {
    unsigned char again[8];
    return p >= 4096 && n && n <= 8 && p <= UINTPTR_MAX-n &&
        iq4_native_self_read_01(nullptr,p,out,n)==1 &&
        iq4_native_self_read_01(nullptr,p,again,n)==1 && !memcmp(out,again,n);
}
static int shape(uintptr_t info,uintptr_t event,uintptr_t *camera) {
    uintptr_t vt,context,c;
    return read(info,&vt,8) && vt==0xbaa610 &&
        read(info+0x28,&context,8) && read(context+0x20,&c,8) &&
        c <= UINTPTR_MAX-0x2480 && c+0x2480==event &&
        read(event,&vt,8) && vt==0x9f1c50 &&
        read(c+0x22c0,&vt,8) && vt==0x9f1c50 &&
        read(c+0x23a0,&vt,8) && vt==0x9f1c50 &&
        ((*camera=c),1);
}
static int pins() {
    if (validated) return 1;
    unsigned char bytes[32];
    for (const auto &pin : CaptureCapacityPins70) for(size_t i=0;i<pin.bytes;i+=sizeof bytes) {
        size_t n=pin.bytes-i;if(n>sizeof bytes)n=sizeof bytes;
        if(iq4_native_self_read_01(nullptr,pin.va+i,bytes,n)!=1 || memcmp(bytes,pin.data+i,n))return 0;
    }
    validated=1;return 1;
}
static int group(uintptr_t vm,unsigned card,uintptr_t out) {
    uintptr_t ptr,vt;uint8_t flag;
    size_t off=card?0x1c0:0x1c8;
    if(!read(vm+off,&ptr,8)||ptr<8||ptr-8!=out)return 0;ptr-=8;
    if(!read(ptr,&vt,8)||vt!=0xbca228||!read(ptr+0x13f3,&flag,1)||flag!=(card?2:4))return 0;
    return 1;
}
extern "C" void iq4_capacity_observe_jpeg_70(uint32_t bytes) {
    if(bytes<4||bytes>IQ4_CAPACITY_JPEG_BYTES_70)return;
    uint32_t choice;
    if(!iq4_stock_jpeg_extended_size_get_02(&choice)||(choice!=0&&choice!=2))return;
    uint32_t *bucket=observed_max+(choice==2);
    uint32_t old=__atomic_load_n(bucket,__ATOMIC_RELAXED);
    while(bytes>old&&!__atomic_compare_exchange_n(bucket,&old,bytes,0,__ATOMIC_RELEASE,__ATOMIC_RELAXED)){}
}
static uint64_t jpeg_budget(uint32_t choice) {
    if(choice!=0&&choice!=2)return IQ4_CAPACITY_JPEG_BYTES_70;
    uint32_t observed=__atomic_load_n(observed_max+(choice==2),__ATOMIC_ACQUIRE);
    if(!observed)return IQ4_CAPACITY_JPEG_BYTES_70;
    uint64_t budget=(uint64_t)observed*2+IQ4_CAPACITY_SLACK_BYTES_70;
    if(budget<16u*1024u*1024u)budget=16u*1024u*1024u;
    return budget>IQ4_CAPACITY_JPEG_BYTES_70?IQ4_CAPACITY_JPEG_BYTES_70:budget;
}
extern "C" uint32_t iq4_capacity_read_ui_70(uintptr_t event,uintptr_t info) {
    /* Preserve the original getter and its native mutex path exactly once. */
    uint32_t original=(uint32_t)call(0x414b28,event);
    try {
        uintptr_t vm,camera,g[2];
        if(!pins()||!shape(info,event,&camera))return original;
        widget=info;
        Iq4CapacityInput70 s={};s.native_count=original;
        if(!iq4_stock_storage_capture_format_55(&s.format)||!s.format)return original;
        uintptr_t vt;
        if(!iq4_capacity_storage_binding_70(&vm,g,g+1)||!read(vm,&vt,8)||vt!=0xbbd068||
            !group(vm,0,g[0])||!group(vm,1,g[1]))return original;
        s.sd_mode=(uint32_t)call(0x495448,vm+0x1d8);
        s.raw_typical=(uint32_t)call(0x414b28,camera+0x22c0);
        s.raw_maximum=(uint32_t)call(0x414b28,camera+0x23a0);
        uint32_t choice=UINT32_MAX;
        int size_known=iq4_stock_jpeg_extended_size_get_02(&choice)&&(choice==0||choice==2);
        for(unsigned card=0;card!=2;++card){
            uintptr_t present=call(0x41497c,g[card]+0x468);if(present>1)return original;
            if(present)s.presence|=1u<<card;
            s.free_bytes[card]=call(0x525034,g[card]+0xdc8);
            if(!read(g[card]+0x13f4,s.pending+card,4))return original;
        }
        Iq4DeView74 de={};
        /* Non-blocking core view, no configuration file or directory scan.
         * If the writer owns the lock, every pair may still need a file. */
        if(iq4_de_capacity_view_157(&de,&s.pending_composites)==1)s.de_save=de.enabled&&de.save;
        else{s.de_save=1;s.pending_composites=IQ4_DE_MAX_PAIRS157;}
        /* Reject a hot-swap or format transition during this short snapshot. */
        uint32_t format;
        uint32_t next_choice=UINT32_MAX;
        int next_known=iq4_stock_jpeg_extended_size_get_02(&next_choice)&&(next_choice==0||next_choice==2);
        if(!iq4_stock_storage_capture_format_55(&format)||format!=s.format||
            size_known!=next_known||(size_known&&next_choice!=choice)||
            call(0x495448,vm+0x1d8)!=s.sd_mode||
            call(0x414b28,camera+0x22c0)!=s.raw_typical||
            call(0x414b28,camera+0x23a0)!=s.raw_maximum)return original;
        for(unsigned card=0;card!=2;++card){uint32_t pending;
            if(call(0x41497c,g[card]+0x468)!=!!(s.presence&(1u<<card))||
                call(0x525034,g[card]+0xdc8)!=s.free_bytes[card]||
                !read(g[card]+0x13f4,&pending,4)||pending!=s.pending[card])return original;
        }
        // Read the latest completed sample after the slower native snapshot.
        s.jpeg_budget=jpeg_budget(size_known?choice:UINT32_MAX);
        uint32_t result;
        return iq4_capacity_estimate_70(&s,&result)?result:original;
    } catch(...) { return original; }
}
extern "C" void iq4_capacity_ui_refresh_70(void) {
    if(!widget||refreshing)return;
    uintptr_t context,camera,event;
    if(!read(widget+0x28,&context,8)||!read(context+0x20,&camera,8)||
        camera>UINTPTR_MAX-0x2480)return;
    event=camera+0x2480;
    if(!shape(widget,event,&camera))return;
    refreshing=1;
    try{call(0x55c688,widget);}catch(...){/* Original UI remains available. */}
    refreshing=0;
}
