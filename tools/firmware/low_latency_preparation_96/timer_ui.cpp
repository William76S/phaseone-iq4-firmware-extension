#include "timer_ui.h"
#include "timer_pins.h"
#include "timer_value_pins_105.h"
#include "runtime.h"
#include "../native_runtime_01/self_read.h"
#include <stdint.h>
#include <string.h>

namespace {
struct StateTime {uint64_t first,second;};
#ifdef IQ4_STANDBY_TIMER_HOST96
extern "C" int standby_timer96_host_format(char *,size_t,const char *,const char *,unsigned);
extern "C" int standby_timer105_host_value_format(char *,size_t,const char *,int);
extern "C" StateTime standby_timer96_host_state(void *);
static int format(char *b,size_t n,const char *f,const char *p,unsigned s) {
    return standby_timer96_host_format(b,n,f,p,s);
}
static StateTime state(void *p) {return standby_timer96_host_state(p);}
static int value_format(char *b,size_t n,const char *f,int s) {
    return standby_timer105_host_value_format(b,n,f,s);
}
#else
static int format(char *b,size_t n,const char *f,const char *p,unsigned s) {
    return ((int(*)(char *,size_t,const char *,const char *,unsigned))0x409f30)(b,n,f,p,s);
}
static StateTime state(void *p) {return ((StateTime(*)(void *))0x58661c)(p);}
static int value_format(char *b,size_t n,const char *f,int s) {
    return ((int(*)(char *,size_t,const char *,int))0x409f30)(b,n,f,s);
}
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
static bool value_pins() {
    unsigned char bytes[64];
    for(const auto &p:standby_value_pins105)for(size_t at=0;at<p.size;at+=sizeof bytes) {
        size_t n=p.size-at;if(n>sizeof bytes)n=sizeof bytes;
        if(!read(p.va+at,bytes,n)||memcmp(bytes,p.bytes+at,n))return false;
    }
    return true;
}
static bool suppress(uintptr_t control,unsigned policy) {
    if(!policy||(control&7)||!pins()||!word(control,0xbadbb0)||
       !word(control+0x80,0xbadd10))return false;
    uintptr_t child=0,dto=0;
    unsigned char image=1,direction=0,delay=1;
    if(!read(control+0x98,&child,sizeof child)||!word(child,0xba6ef8)||
       !read(control+0x288,&dto,sizeof dto)||!word(dto,0xbb2078)||
       !read(control+0xa0,&image,1)||image||
       !read(control+0x2cc,&direction,1)||direction!=1||
       !read(control+0x2cd,&delay,1)||delay)return false;
    const unsigned native_state=(uint32_t)state((void *)dto).first;
    const unsigned required=native_state==1?1u:native_state==2?2u:0u;
    return required&&(policy&required)&&
        (iq4_standby_display_policy_105()&required);
}
}

extern "C" int iq4_standby_timer_text_96(char *b,size_t n,const char *f,const char *p,unsigned s) {
    /* Preserve the exact native call and its exception path before considering
     * presentation. Only the UI owner's text and seconds cache may be edited. */
    const int result=format(b,n,f,p,s);
    if(result<0||n!=32||
       (uintptr_t)f!=0xbadab0||(uintptr_t)p!=0xbadaa8||
       (uintptr_t)b<4096+0x2a1)return result;
    const uintptr_t control=(uintptr_t)b-0x2a1;
    const unsigned policy=iq4_standby_display_policy_105();
    unsigned seconds=0;
    if(!policy||!read(control+0x2c8,&seconds,sizeof seconds)||seconds!=s||
       !suppress(control,policy))return result;
    /* StateTime's native locked getter returns a 16-byte aggregate in x0/x1.
     * State 1 is hidden for the exact owned ordinary request/body. State 2
     * additionally requires the pre-sync policy bit, so a real later long
     * exposure remains visible. Black Ref, idle/delay and foreign bodies keep
     * native presentation. The policy never supplies acquisition state. */
    const unsigned zero=0;
    memcpy((void *)(control+0x2c8),&zero,sizeof zero);
    b[0]=0;
    /* Do not stop/restart the timer. A later real long exposure, Black Ref,
     * body exit or Off resumes presentation. The initial state-1 portion of
     * an owned exposure is also hidden; no electrical edge is asserted. */
    return 0;
}

extern "C" int iq4_standby_timer_button_value_105(char *b,size_t n,const char *f,int s) {
    /* A separate native draw path formats its numeric DTO with %ds before
     * considering control+2a1 elapsed text. Its stack text is not that member.
     * Preserve native formatting/exceptions; do not change the bound DTO. */
    const int result=value_format(b,n,f,s);
    if(result<0||n!=10||(uintptr_t)f!=0xba6ee0||s<0||
       (uintptr_t)b<4096+sizeof(uintptr_t))return result;
    const unsigned policy=iq4_standby_display_policy_105();
    if(!policy||!value_pins())return result;
    uintptr_t child=0,control=0,bound=0;
    /* At exact call site 54a6bc, the parent draw saved this at SP+48 and
     * created its text at SP+50. The validated child+8 is its native parent. */
    if(!read((uintptr_t)b-sizeof(uintptr_t),&child,sizeof child)||
       !word(child,0xba6ef8)||!read(child+8,&control,sizeof control)||
       !word(control+0x98,child)||
       !read(child+0x98,&bound,sizeof bound)||bound<4096||
       !word(control+0x280,bound)||!suppress(control,policy))return result;
    b[0]=0;
    return 0;
}
