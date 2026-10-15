#include "timer_ui.h"
#include "timer_pins.h"
#include "timer_value_pins_105.h"
#include "draw_pins_106.h"
#include "runtime.h"
#include "../native_runtime_01/self_read.h"
#include <stdint.h>
#include <string.h>

namespace {
struct StateTime {uint64_t first,second;};
#ifdef IQ4_STANDBY_TIMER_HOST96
extern "C" StateTime standby_timer96_host_state(void *);
extern "C" unsigned standby_timer106_host_delay(void *);
static StateTime state(void *p) {return standby_timer96_host_state(p);}
static unsigned delay_value(void *p) {return standby_timer106_host_delay(p);}
#else
static StateTime state(void *p) {return ((StateTime(*)(void *))0x58661c)(p);}
static unsigned delay_value(void *p) {return ((unsigned(*)(void *))0x414b28)(p);}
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
template<class Pins>static bool check_pins(const Pins &pins) {
    unsigned char bytes[64];
    for(const auto &p:pins)for(size_t at=0;at<p.size;at+=sizeof bytes) {
        size_t n=p.size-at;if(n>sizeof bytes)n=sizeof bytes;
        if(!read(p.va+at,bytes,n)||memcmp(bytes,p.bytes+at,n))return false;
    }
    return true;
}
}

static int overlay(void *button) {
    /* Presentation follows the effective mode, not a short-lived capture
     * transaction receipt. The native state can remain visible after that
     * receipt retires. LV suspension and Original retain native rendering. */
    if(!iq4_standby_active_103())return 0;
    const uintptr_t child=(uintptr_t)button;
    if((child&7)||!check_pins(standby_timer_pins96)||
       !check_pins(standby_value_pins105)||!check_pins(standby_draw_pins106)||
       !word(child,0xba6ef8))return 0;
    uintptr_t control=0,dto=0,countdown=0;
    unsigned char delay=1;
    if(!read(child+8,&control,sizeof control)||(control&7)||
       !word(control,0xbadbb0)||!word(control+0x80,0xbadd10)||
       !word(control+0x98,child)||
       !read(control+0x288,&dto,sizeof dto)||!word(dto,0xbb2078)||
       !read(control+0x2cd,&delay,1)||delay||
       !read(control+0x280,&countdown,sizeof countdown)||
       !word(countdown,0x9f1c50)||!word(countdown+8,0x9f1cf8)||
       !word(countdown+0x10,0xbb1638)||delay_value((void *)countdown)>1000)return 0;
    const unsigned native_state=(uint32_t)state((void *)dto).first;
    /* Only known idle / ordinary exposure / long exposure states. Black Ref
     * (3), sequence states and actual Delay keep their native presentation.
     * Ordinary exposure overlays are also hidden while Always On is active.
     * Nothing in the native button or capture state is modified. */
    return native_state<=2&&iq4_standby_active_103();
}

extern "C" int iq4_standby_button_overlay_106(void *button) {
    /* This is an injected mid-draw predicate. No new exception may escape it
     * into the caller's pre-existing frame: failure keeps native graphics. */
    try {return overlay(button);} catch(...) {return 0;}
}
