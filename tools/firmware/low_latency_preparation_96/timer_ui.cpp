#include "timer_ui.h"
#include "timer_pins.h"
#include "runtime.h"
#include "../native_runtime_01/self_read.h"
#include <stdint.h>
#include <string.h>

namespace {
struct StateTime {uint64_t first,second;};
#ifdef IQ4_STANDBY_TIMER_HOST96
extern "C" int standby_timer96_host_format(char *,size_t,const char *,const char *,unsigned);
extern "C" StateTime standby_timer96_host_state(void *);
static int format(char *b,size_t n,const char *f,const char *p,unsigned s) {
    return standby_timer96_host_format(b,n,f,p,s);
}
static StateTime state(void *p) {return standby_timer96_host_state(p);}
#else
static int format(char *b,size_t n,const char *f,const char *p,unsigned s) {
    return ((int(*)(char *,size_t,const char *,const char *,unsigned))0x409f30)(b,n,f,p,s);
}
static StateTime state(void *p) {return ((StateTime(*)(void *))0x58661c)(p);}
#endif
static bool read(uintptr_t p,void *out,size_t n) {
    unsigned char again[64];
    return p>=4096&&n&&n<=sizeof again&&p<=UINTPTR_MAX-n&&
        iq4_native_self_read_01(nullptr,p,out,n)==1&&
        iq4_native_self_read_01(nullptr,p,again,n)==1&&!memcmp(out,again,n);
}
static bool word(uintptr_t p,uintptr_t wanted) {
    uintptr_t value=0;return read(p,&value,sizeof value)&&value==wanted;
}
static bool pins() {
    unsigned char bytes[64];
    for(const auto &p:standby_timer_pins96)for(size_t at=0;at<p.size;at+=sizeof bytes) {
        size_t n=p.size-at;if(n>sizeof bytes)n=sizeof bytes;
        if(!read(p.va+at,bytes,n)||memcmp(bytes,p.bytes+at,n))return false;
    }
    return true;
}
}

extern "C" int iq4_standby_timer_text_96(char *b,size_t n,const char *f,const char *p,unsigned s) {
    /* Preserve the exact native call and its exception path before considering
     * presentation. Only the UI owner's text and seconds cache may be edited. */
    const int result=format(b,n,f,p,s);
    if(result<0||!iq4_standby_display_body_102()||n!=32||
       (uintptr_t)f!=0xbadab0||(uintptr_t)p!=0xbadaa8||
       (uintptr_t)b<4096+0x2a1)return result;
    const uintptr_t control=(uintptr_t)b-0x2a1;
    uintptr_t child=0,dto=0;
    unsigned seconds=0;unsigned char image=1,direction=0,delay=1;
    if((control&7)||!pins()||!word(control,0xbadbb0)||
       !word(control+0x80,0xbadd10)||
       !read(control+0x98,&child,sizeof child)||!word(child,0xba6ef8)||
       !read(control+0x288,&dto,sizeof dto)||!word(dto,0xbb2078)||
       !read(control+0xa0,&image,1)||image||
       !read(control+0x2cc,&direction,1)||direction!=1||
       !read(control+0x2cd,&delay,1)||delay||
       !read(control+0x2c8,&seconds,sizeof seconds)||seconds!=s)return result;
    /* StateTime's native locked getter returns a 16-byte aggregate in x0/x1.
     * CaptureExposing (1) spans preparation and the initial short exposure;
     * the native DoneFlushing receipt does not end this UI state. Hide its
     * elapsed overlay throughout our owned ordinary body. Long exposure (2),
     * Black Ref (3), idle/delay and foreign bodies keep native presentation. */
    if((uint32_t)state((void *)dto).first!=1||!iq4_standby_display_body_102())return result;
    const unsigned zero=0;
    memcpy((void *)(control+0x2c8),&zero,sizeof zero);
    b[0]=0;
    /* Do not stop/restart the timer. The next tick in native state 2/3, after
     * body return, or after Off resumes native presentation. This also hides
     * the initial state-1 portion of an actual Always On exposure; it does not
     * alter that exposure or assert a measured electrical edge. */
    return 0;
}
