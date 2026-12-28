#include "shutter.h"
#include "../native_runtime_01/self_read.h"
#include "../delay_capture_98/cancel.h"
#include "../delay_capture_98/tool_ui_107.h"
#include <stddef.h>
#include <string.h>

/* Exact P1Linux 6.03.21 call-site adapter. No capture-manager, BlackRef,
 * sequence, external-connector or XF exposure-state interception. */
namespace {
template<class T> T get(uintptr_t p,size_t o=0) {T v;memcpy(&v,(const void*)(p+o),sizeof v);return v;}
static bool pointer(uintptr_t p) {return p>=4096 && !(p&7);}
extern "C" unsigned iq4_standby_active_103(void);
extern "C" unsigned iq4_standby_mode_96(void);
extern "C" void *iq4_f4_current_lv_on_ui_62(void);
extern "C" void *iq4_f4_current_manager_on_ui_62(void);
#ifdef IQ4_F4_SHUTTER_HOST62
extern "C" int shutter_test_pins(void);
extern "C" int shutter_test_bool(uintptr_t);
extern "C" int shutter_test_current(uintptr_t);
static bool pins() {return shutter_test_pins()==1;}
static int read_bool(uintptr_t p) {return shutter_test_bool(p);}
static int current(uintptr_t p) {return shutter_test_current(p);}
#else
#include "pins.h"
static bool pins() {
    /* The UI and native XT thread both enter this adapter. Publish a single
     * atomic immutable-result state; an in-progress check refuses finitely. */
    static unsigned state;
    unsigned observed=__atomic_load_n(&state,__ATOMIC_ACQUIRE);
    if(observed==0) {
        unsigned expected=0;
        if(!__atomic_compare_exchange_n(&state,&expected,2,false,__ATOMIC_ACQ_REL,__ATOMIC_ACQUIRE))return expected==1;
        unsigned result=1;
        for(const auto &p:iq4_f4_shutter_pins_62)
            if(memcmp((const void*)p.va,p.bytes,p.length)) {result=3;break;}
        __atomic_store_n(&state,result,__ATOMIC_RELEASE);return result==1;
    }
    return observed==1;
}
static int read_bool(uintptr_t p) {return ((bool(*)(void*))0x41497c)((void*)p)?1:0;}
static int current(uintptr_t p) {return ((bool(*)(void*))0x4e159c)((void*)p)?1:0;}
#endif
static bool boolean(uintptr_t p) {
    return pointer(p) && get<uintptr_t>(p)==0x9f18e0;
}
static bool value(uintptr_t p,unsigned expected) {
    return boolean(p) && read_bool(p)==(int)expected;
}
struct LvIdentity {uintptr_t lv,manager,control,button,property;};
static bool identity(LvIdentity *out) {
    if(!pins())return false;
    const uintptr_t lv=(uintptr_t)iq4_f4_current_lv_on_ui_62();
    const uintptr_t manager=(uintptr_t)iq4_f4_current_manager_on_ui_62();
    if(!pointer(lv)||!pointer(manager)||get<uintptr_t>(lv)!=0xb9a9d8 ||
       get<uintptr_t>(manager)!=0xb8f358 ||get<uintptr_t>(lv,0xb0)!=manager)return false;
    const uintptr_t control=get<uintptr_t>(lv,0xaa0);
    if(!pointer(control)||get<uintptr_t>(control)!=0xbadbb0)return false;
    const uintptr_t button=get<uintptr_t>(control,0x98),property=get<uintptr_t>(lv,0x308);
    if(!pointer(button)||get<uintptr_t>(button)!=0xba6ef8 ||!boolean(property)||
       get<uintptr_t>(control,0x270)!=property ||get<uintptr_t>(button,0x90)!=property)return false;
    *out={lv,manager,control,button,property};return true;
}
/* UI-owned paired edge. A consumed press never emits a factory release even
 * if mode is disabled or another dialog opens before the finger is lifted. */
static uintptr_t consumed_lv,consumed_button,consumed_property;
/* These are UI-edge identities only, never retained/dereferenced objects.
 * The same native BoolButton serves the main technical-camera pages and LV.
 * Validate its bound RemoteCapture without depending on the current LV page. */
static uintptr_t standby_lv,standby_button,standby_property,native_button,native_property;
static uintptr_t delay_button,delay_property,delay_remote;
static uintptr_t safe_word(uintptr_t p) {
    uintptr_t v=0;
    if(!pointer(p)||p>UINTPTR_MAX-sizeof(v))return 0;
    // A short identity read must not dispatch a second still capture.
    // Retry the read once. A complete but foreign identity stays native.
    if(iq4_native_self_read_01(nullptr,p,&v,sizeof v)==1)return v;
    return iq4_native_self_read_01(nullptr,p,&v,sizeof v)==1?v:0;
}
static bool remote_button(uintptr_t property,uintptr_t button) {
    return pins()&&safe_word(button)==0xba6ef8&&
        safe_word(button+0x90)==property&&safe_word(property)==0x9f18e0&&
        property>=0x1000+0xe0&&safe_word(property-0xe0)==0xbd5758;
}
}

extern "C" int iq4_f4_shutter_admissible_on_ui_62(void) {
    try {
        LvIdentity id{};if(!identity(&id)||current(id.lv)!=1)return 0;
        /* Native RemoteCapture belongs to LiveViewData group+e0. The actual
         * LiveViewActive property is group+1520, not a guessed widget flag. */
        if(id.property<0xe0)return 0;
        const uintptr_t group=id.property-0xe0;
        if(get<uintptr_t>(group)!=0xbd5758 ||!value(group+0x1520,1))return 0;
        /* Same factory enable policy as56e41c, excluding its tool-use bypass.
         * RunningSequence rejects Dual Exposure/sequence operation. */
        if(get<uint8_t>(id.control,0x2a0)!=0 ||
           !value(get<uintptr_t>(id.control,0x278),1) ||
           !value(get<uintptr_t>(id.control,0x298),0) ||
           !value(get<uintptr_t>(id.control,0x290),0))return 0;
        return 1;
    } catch(...) {return 0;}
}

extern "C" void iq4_f4_shutter_ui_cleanup_62(void *lv) {
    if(lv&&standby_lv==(uintptr_t)lv)standby_lv=standby_button=standby_property=0;
    if(consumed_lv==(uintptr_t)lv)consumed_lv=consumed_button=consumed_property=0;
}

extern "C" int iq4_f4_touch_edge_62(uintptr_t property,uint32_t edge,uintptr_t button,uintptr_t setter) {
    try {
        if(edge>1||setter!=0x4149b0)return 0;
        if(consumed_button==button && consumed_property==property && consumed_button) {
            if(!edge)consumed_lv=consumed_button=consumed_property=0;
            return 1;
        }
        bool tried_delay=false;
        if(delay_button==button&&delay_property==property&&delay_button){
            if(!edge){delay_button=delay_property=delay_remote=0;return 1;}
            tried_delay=true;
            if(iq4_delay_cancel_request_105(delay_remote)==1)return 1;
            // A page can lose its release. Once this countdown has retired,
            // the next new press must reach normal still/video admission.
            delay_button=delay_property=delay_remote=0;
        }
        const bool standby=iq4_standby_mode_96()==1;
        if(standby_button==button&&standby_property==property&&standby_button) {
            if(!edge){standby_lv=standby_button=standby_property=0;return 1;}
            /* A still page can disappear without an up or an LV destructor.
             * Reuse its addresses only for a verified new paused LV press.
             * An existing LV retains its pair until release or cleanup. */
            if(standby) {
                if(standby_lv||iq4_standby_active_103())return 1;
                LvIdentity now{};
                if(!identity(&now)||now.button!=button||now.property!=property)return 1;
            }
            standby_lv=standby_button=standby_property=0;
        }
        if(native_button==button&&native_property==property&&native_button) {
            native_button=native_property=0;
            /* Preserve the release of an earlier native press. A fresh down
             * must re-evaluate mode, including after a page lost its up. */
            if(!edge)return 0;
        }
        if(!edge)return 0;
        uintptr_t tool_remote=0,tool_abort=0;
        // Dual EXP can expose the same RemoteCapture through both routes.
        // Repeating a lost cancel on this edge could claim the next timer.
        if(!tried_delay&&iq4_delay_tool_input_107(property,button,&tool_remote,&tool_abort)==1){
            tried_delay=true;
            if(iq4_delay_cancel_request_105(tool_remote)==1){
                delay_button=button;delay_property=property;delay_remote=tool_remote;return 1;
            }
        }
        const bool human_capture=remote_button(property,button);
        if(!tried_delay&&human_capture&&iq4_delay_cancel_request_105(property)==1){
            delay_button=button;delay_property=property;delay_remote=property;return 1;
        }
        if(standby&&human_capture) {
            /* The selected mode survives LV as a paused preparation. A native
             * still press would cancel that selection. Only the existing
             * video controller may own this LV key, including recording stop;
             * an unarmed still press stays consumed until Original is chosen. */
            uintptr_t owner=0;
            try {
                LvIdentity id{};
                if(identity(&id)&&id.button==button&&id.property==property) {
                    owner=id.lv;
                    if(!iq4_standby_active_103()&&iq4_f4_shutter_request_62(1)==1) {
                        consumed_lv=id.lv;consumed_button=button;consumed_property=property;return 1;
                    }
                }
            } catch(...) {
                /* This exact still edge is already refused by the selected
                 * mode. A failed optional video dispatch cannot release it. */
            }
            standby_lv=owner;standby_button=button;standby_property=property;return 1;
        }
        LvIdentity id{};
        if(!identity(&id)||id.button!=button||id.property!=property) {
            if(human_capture){native_button=button;native_property=property;}
            return 0;
        }
        /* Exact LV human-button identity determines ownership; the controller
         * separately decides whether native readiness permits enqueue/start.
         * While video mode is armed, a Hold or temporary readiness refusal
         * must consume this press instead of falling through to still capture.
         * Its UI dispatch rechecks all original admission guards. */
        if(iq4_f4_shutter_request_62(1)!=1) {
            if(human_capture){native_button=button;native_property=property;}
            return 0;
        }
        consumed_lv=id.lv;consumed_button=button;consumed_property=property;return 1;
    } catch(...) {return 0;}
}

extern "C" int iq4_f4_xt_forward_62(uintptr_t property,uint32_t edge,uintptr_t self) {
    try {
        if(!pins()||edge!=1||!pointer(self)||get<uintptr_t>(self)!=0xdc2400)return 0;
        const uintptr_t group=get<uintptr_t>(self,0x618),xt=get<uintptr_t>(self,0x650);
        if(!pointer(group)||get<uintptr_t>(group)!=0xbd5758 ||property!=group+0xe0 ||
           !pointer(xt)||get<uintptr_t>(xt)!=0xbc4218 ||
           !value(xt+0x7e8,1)||!value(get<uintptr_t>(self,0x388),0))return 0;
        /* Root's atomic admission snapshot is the only UI-derived data read
         * by this physical-thread request. Root queues and wakes the UI. */
        /* This site forwards XtCaptureButton; mechanical PC-sync and native
         * standby RemoteCapture writes do not pass through this UI adapter. */
        if(iq4_delay_cancel_request_105(property)==1)return 1;
        if(iq4_standby_active_103()==1)return 1;
        const bool standby=iq4_standby_mode_96()==1;
        try {if(iq4_f4_shutter_request_62(2)==1)return 1;}
        catch(...) {/* A refused still key stays refused if video dispatch fails. */}
        /* Mode 2 is a preserved Always On choice, not Original. Do not let
         * a physical still-key forward cancel its LV-resume generation. */
        return standby?1:0;
    } catch(...) {return 0;}
}
