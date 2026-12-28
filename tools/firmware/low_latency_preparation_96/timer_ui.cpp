#include "timer_ui.h"
#include "timer_pins.h"
#include "timer_value_pins_105.h"
#include "draw_pins_106.h"
#include "draw_source_pins_108.h"
#include "runtime.h"
#include "../delay_capture_98/cancel.h"
#include "../native_runtime_01/self_read.h"
#include <stdint.h>
#include <string.h>

namespace {
struct StateTime {uint64_t first,second;};
#ifdef IQ4_STANDBY_TIMER_HOST96
extern "C" StateTime standby_timer96_host_state(void *);
static StateTime state(void *p) {return standby_timer96_host_state(p);}
#else
static StateTime state(void *p) {return ((StateTime(*)(void *))0x58661c)(p);}
#endif
static bool read(uintptr_t p,void *out,size_t n) {
    unsigned char again[sizeof(uintptr_t)];
    return p>=4096&&n&&n<=sizeof again&&p<=UINTPTR_MAX-n&&
        iq4_native_self_read_01(nullptr,p,out,n)==1&&
        iq4_native_self_read_01(nullptr,p,again,n)==1&&!memcmp(out,again,n);
}
static bool word(uintptr_t p,uintptr_t wanted) {
    uintptr_t value=0;return read(p,&value,sizeof value)&&value==wanted;
}
template<class Pins>static bool check_pins(const Pins &pins) {
    unsigned char bytes[164];
    for(const auto &p:pins)for(size_t at=0;at<p.size;at+=sizeof bytes) {
        size_t n=p.size-at;if(n>sizeof bytes)n=sizeof bytes;
        // Each read must match the same immutable reference. Preserve
        // both reads without holding two copies of this larger window.
        for(unsigned pass=0;pass<2;++pass)
            if(iq4_native_self_read_01(nullptr,p.va+at,bytes,n)!=1||
               memcmp(bytes,p.bytes+at,n))return false;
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
       !check_pins(standby_source_pins108)||
       !word(child,0xba6ef8))return 0;
    uintptr_t control=0,dto=0,numeric=0,remote=0;
    if(!read(child+8,&control,sizeof control)||(control&7))return 0;
    if(word(control,0xbadbb0)) {
        if(!word(control+0x80,0xbadd10)||!word(control+0x98,child)||
           !read(control+0x288,&dto,sizeof dto)||
           !read(control+0x280,&numeric,sizeof numeric)||
           !word(numeric,0x9f1c50)||!word(numeric+8,0x9f1cf8)||
           !word(numeric+0x10,0xbd07a0)||
           !read(control+0x270,&remote,sizeof remote)||!word(child+0x90,remote))return 0;
    } else {
        /* ES-off technical-camera screen has a different control. Its child
         * is inside three original layout widgets, not attached directly to
         * UiIQ4CaptureButtonControl. Follow only that exact native hierarchy. */
        uintptr_t box=0,panel=0;
        if(!word(control,0xb84aa0)||!read(control+8,&box,sizeof box)||
           !word(box,0xb8b3f8)||!read(box+8,&panel,sizeof panel)||
           !word(panel,0xb84aa0)||!read(panel+8,&control,sizeof control)||
           !word(control,0xbac0a8)||!word(control+0x80,0xbac210)||
           !word(control+0x88,0xbac238)||!word(control+0xa8,child)||
           !read(control+0x1d8,&dto,sizeof dto)||
           !read(control+0x1d0,&numeric,sizeof numeric)||
           !word(numeric,0x9f1c50)||!word(numeric+8,0x9f1cf8)||
           !word(numeric+0x10,0xbb1638)||
           !read(child+0x90,&remote,sizeof remote))return 0;
    }
    if(!word(dto,0xbb2078)||!word(remote,0x9f18e0)||
       !word(remote+8,0x9f1988)||!word(remote+0x10,0xbd4d58))return 0;
    /* Original main constructor passes SequenceStartDelayMs as x7, stored
     * at control+280. It is not TechCamTimeToCapture. A configured value or
     * the UI's old +2cd flag cannot identify a current delayed capture.
     * Preserve only an actual pre-commit ticket for this exact RemoteCapture;
     * this read-only query never changes the native timer or capture state. */
    if(iq4_delay_precommit_157(remote))return 0;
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

extern "C" int iq4_standby_image_overlay_108(void *image) {
    /* TechCam elapsed-state iris is a separate UiImageControl nested inside
     * UiBoolButton. Its independent tree draw survives skipping button text. */
    try {
        if(!iq4_standby_active_103())return 0;
        uintptr_t child=0;const uintptr_t icon=(uintptr_t)image;
        if((icon&7)||!word(icon,0xb848f0)||!read(icon+8,&child,sizeof child)||
           !word(child,0xba6ef8)||!word(child+0xd8,icon))return 0;
        return overlay((void *)child);
    } catch(...) {return 0;}
}
