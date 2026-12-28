#include "ui.h"
#include "backend.h"
#include "ui_pins.h"
#include "shortcut_pins_105.h"
#include "shortpress_pins_107.h"
#include "../melody_99/shared_pins.h"
#include "tool_pin_compat_107.h"
#include "tool_ui_107.h"
#include "../localization_70/localization.h"
#include "../f4_native_menu_03/native_calls.h"
#include "../f4_native_source_02/native_calls.h"
#include "../native_runtime_01/self_read.h"
#include "../capture_mode_coupling_79/policy.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>

extern "C" uint32_t iq4_extensions_installation_stage_02(void);
namespace {
struct Leaf { void *object; uintptr_t dto,raw; };
struct Adapter { const uintptr_t *vtable; };
enum Feedback { Edit,Applied,Unavailable };
struct Editor {
    void *dialog,*stepper,*label,*button,*button_label;
    Adapter adjust,observer;
    Leaf *leaf;
    uint32_t draft;
    unsigned blocked,busy,valid,edited;
    Feedback feedback;
    char value[32],action[64];
};
static Leaf leaves[2];
static Editor editor;
static uintptr_t queue,manager,leaf_table[21],stepper_table[47];
static unsigned checked,allowed,tables_ready;
constexpr unsigned apply_tag=0x444c98;

#ifdef IQ4_DELAY_UI_HOST98
extern "C" int delay98_ui_read(uintptr_t,void*,size_t);
extern "C" uintptr_t delay98_ui_target(uintptr_t);
extern "C" uintptr_t delay98_ui_hook_target(unsigned);
static int read(uintptr_t p,void *out,size_t n) {return delay98_ui_read(p,out,n);}
template<class T> static T native(uintptr_t p) {return (T)delay98_ui_target(p);}
static uintptr_t hook_target(unsigned i) {return delay98_ui_hook_target(i);}
#else
static int read(uintptr_t p,void *out,size_t n) {return iq4_native_self_read_01(nullptr,p,out,n);}
template<class T> static T native(uintptr_t p) {return (T)p;}
static uintptr_t hook_target(unsigned i) {
    return i==0?(uintptr_t)&iq4_delay_menu_ctor_lv_98:i==1?
        (uintptr_t)&iq4_delay_menu_ctor_camera_98:i==2?(uintptr_t)&iq4_capture_mode_show_79:
        i==3?(uintptr_t)&iq4_melody_dialog_close_99:i==4?
        (uintptr_t)&iq4_delay_shortcut_show_105:i==5?
        (uintptr_t)&iq4_delay_shortpress_107:(uintptr_t)&iq4_delay_tool_label_wrapper_107;
}
#endif
static bool matching_pin(uintptr_t va,const void *actual,const unsigned char *stock,size_t n){
    if(va<0x4ad4f0&&n<=UINTPTR_MAX-va&&va+n>0x4ad4ec)
        return iq4_delay_tool_pin_compat_107(va,actual,stock,n,0x4ad4ec,0xf9410fe0,
                                            hook_target(6),0x14000000u)!=0;
#ifdef IQ4_DELAY_UI_HOST98
    const Iq4UiPinHook99 hooks[]={{0x4e12f8,hook_target(2),0xd63f0040},
        {0x4e1350,hook_target(3),0xd63f0040}};
    return iq4_ui_pin_targets_99(va,actual,stock,n,hooks,2)!=0;
#else
    return iq4_ui_melody_pin_99(va,actual,stock,n)!=0;
#endif
}
static bool rd(uintptr_t p,void *out,size_t n) {
    return p>=4096&&n&&n<=4096&&p<=UINTPTR_MAX-n&&read(p,out,n)==1;
}
static bool word(uintptr_t p,uintptr_t *v) {uintptr_t b;return rd(p,v,8)&&rd(p,&b,8)&&b==*v;}
static bool pointer(uintptr_t p) {return p>=4096&&!(p&7);}
template<class T> static void put(void *p,size_t o,T v) {memcpy((char*)p+o,&v,sizeof v);}
static bool bridge(uintptr_t va,uintptr_t target) {
    uint32_t a,b;if(!rd(va,&a,4)||!rd(va,&b,4)||a!=b||(a&0xfc000000)!=0x94000000)return false;
    int64_t d=a&0x03ffffff;if(d&0x02000000)d-=0x04000000;
    return (int64_t)va+d*4==(int64_t)target;
}
static bool pins() {
    if(!checked) {
        checked=1;allowed=1;unsigned char b[64];
        for(const auto &p:delay_ui_pins98) {
            for(size_t o=0;o<p.size;o+=sizeof b) {
                size_t n=p.size-o;if(n>sizeof b)n=sizeof b;
                if(!rd(p.va+o,b,n)||!matching_pin(p.va+o,b,p.bytes+o,n)) {allowed=0;break;}
            }
            if(!allowed)break;
        }
        for(const auto &p:delay_shortcut_pins105) {
            if(!allowed)break;
            for(size_t o=0;o<p.size;o+=sizeof b) {
                size_t n=p.size-o;if(n>sizeof b)n=sizeof b;
                if(!rd(p.va+o,b,n)||memcmp(b,p.bytes+o,n)) {allowed=0;break;}
            }
        }
        for(const auto &p:delay_shortpress_pins107) {
            if(!allowed)break;
            for(size_t o=0;o<p.size;o+=sizeof b) {
                size_t n=p.size-o;if(n>sizeof b)n=sizeof b;
                if(!rd(p.va+o,b,n)||memcmp(b,p.bytes+o,n)) {allowed=0;break;}
            }
        }
        if(allowed&&(!bridge(0x4eeb50,hook_target(0))||!bridge(0x4f3bec,hook_target(1))||
                     !bridge(0x4e12f8,hook_target(2))||
                     !bridge(0x5651cc,hook_target(4))||!bridge(0x565290,hook_target(4))||
                     !bridge(0x5650dc,hook_target(5))))allowed=0;
    }
    return allowed!=0;
}
static bool on_ui() {
    uintptr_t q,m,v,back;
    if(!iq4_f4_native_current_02(&q)||!word(q,&v)||v!=0xb91f48||
       !word(q+0x1c8,&m)||!word(m,&v)||v!=0xb8f358||!word(m+8,&back)||back!=q||
       (queue&&(q!=queue||m!=manager)))return false;
    queue=q;manager=m;return true;
}
static bool property(uintptr_t dto,uintptr_t *raw) {
    uintptr_t v,meta;uint32_t count,id;
    return word(dto,&v)&&v==0xbb9f40&&word(dto+8,raw)&&pointer(*raw)&&
        word(dto+0x10,&meta)&&meta==0xf526f0&&rd(dto+0x18,&count,4)&&count==6&&
        rd(dto+0x1c,&id,4)&&id==0x382;
}
static Leaf *owned(void *p) {for(auto &l:leaves)if(p&&l.object==p)return &l;return nullptr;}
static bool bind(Leaf *l) {
    uintptr_t dto,raw,v;
    return l&&l->object&&word((uintptr_t)l->object,&v)&&v==(uintptr_t)&leaf_table[2]&&
        word((uintptr_t)l->object+0x18,&dto)&&dto==l->dto&&property(dto,&raw)&&raw==l->raw&&
        iq4_delay_bind_98((void*)raw)==1;
}
static bool in_stack() {
    if(!editor.dialog)return false;
    const uintptr_t h=manager+0x78;uintptr_t n;
    if(!word(h+8,&n))return true;
    for(unsigned i=0;n!=h&&i<32;++i) {
        uintptr_t value,next;if(!word(n+0x18,&value)||!word(n+8,&next))return true;
        if(value==(uintptr_t)editor.dialog)return true;n=next;
    }
    return n!=h;
}
static bool active() {
    if(!editor.valid||editor.busy||!editor.dialog||!on_ui())return false;
    /* Native normal stack: +68 wrapper, +78 sentinel, +10 last node;
     * 4e4e2c ->70bcc0 ->460394 and node+18 identify its top dialog. Refuse
     * late callbacks after close and while a native priority popup owns input. */
    uintptr_t n,v,priority,override_dialog;
    return word(manager+0x58,&priority)&&priority==manager+0x50&&
        word(manager+0xc8,&override_dialog)&&!override_dialog&&
        word(manager+0x88,&n)&&n!=manager+0x78&&
        word(n+0x18,&v)&&v==(uintptr_t)editor.dialog;
}
static char *value_text(char *out,int32_t n,uint32_t s) {
    if(!s)return iq4_l10n_copy_70(out,n,"Off");
    char b[16];unsigned i=0;if(s>=10)b[i++]=char('0'+s/10);b[i++]=char('0'+s%10);
    b[i++]=' ';b[i++]='s';b[i]=0;return iq4_l10n_copy_70(out,n,b);
}
static void text(void *p,const char *s) {native<void(*)(void*,const char*)>(0x457b10)(p,s);}
static void refresh() {
    value_text(editor.value,sizeof editor.value,editor.draft);text(editor.label,editor.value);
    iq4_l10n_copy_70(editor.action,sizeof editor.action,editor.feedback==Applied?"Applied":
        editor.feedback==Unavailable?"Unavailable":"Apply");text(editor.button_label,editor.action);
}
// Native shutter-mode changes can clear the delay while this page stays
// open. Follow the live setting until the user starts a new draft.
static void follow157(uint32_t seconds) {
    if(editor.edited||seconds==editor.draft)return;
    editor.draft=seconds;editor.feedback=Edit;
    editor.busy=1;
    try {refresh();} catch(...) {editor.valid=0;}
    editor.busy=0;
}
static void adjust(void *p,int32_t amount) {
    if(p!=&editor.adjust||!active())return;
    if(!editor.edited){
        uint32_t current;
        if(!bind(editor.leaf)||iq4_delay_get_98(&current)!=1||current>30)return;
        follow157(current);
        if(!active())return;
    }
    const int64_t sum=(int64_t)editor.draft+amount;
    const uint32_t next=sum<0?0:sum>30?30:(uint32_t)sum;
    if(next==editor.draft)return;
    editor.draft=next;editor.feedback=Edit;editor.edited=1;
    try {refresh();} catch(...) {editor.valid=0;}
}
static void up(void *p,int32_t n) {if(p==editor.stepper&&n>0)adjust(&editor.adjust,n);}
static void down(void *p,int32_t n) {if(p==editor.stepper&&n>0)adjust(&editor.adjust,-n);}
static void observer_dtor(void*) {}
static void apply(void *observer,void *sender,void *event,unsigned tag) {
    uint32_t kind;
    if(observer!=&editor.observer||sender!=editor.button||tag!=apply_tag||
       !rd((uintptr_t)event,&kind,4)||kind!=1||!active())return;
    editor.busy=1;
    try {
        uint32_t current;
        if(!bind(editor.leaf)||iq4_delay_get_98(&current)!=1||current>30)editor.feedback=Unavailable;
        else if(native<uint32_t(*)(void*)>(0x565be0)((void*)editor.leaf->dto)){
            // Native shutter-mode changes can disable and clear the setting
            // while this editor is still open. Do not restore its old draft.
            editor.draft=current;editor.edited=0;
            editor.feedback=Unavailable;
        }
        else if(!editor.edited&&current!=editor.draft){editor.draft=current;editor.feedback=Edit;}
        else if(!editor.edited&&editor.feedback!=Unavailable)editor.feedback=Applied;
        else if(iq4_delay_apply_98(editor.draft)==1){editor.feedback=Applied;editor.edited=0;}
        else {
            /* A native notification can throw after RAM changed. Do not claim
             * success: refresh the actual value if the backend can read it. */
            if(iq4_delay_get_98(&current)==1&&current<=30){editor.draft=current;editor.edited=0;}
            editor.feedback=Unavailable;
        }
        refresh();
    } catch(...) {editor.feedback=Unavailable;editor.valid=0;}
    editor.busy=0;
}
static const uintptr_t adjust_table[13]={0,0,0,0,0,0,0,0,0,0,0,0,(uintptr_t)adjust};
static const uintptr_t observer_table[3]={(uintptr_t)observer_dtor,(uintptr_t)observer_dtor,(uintptr_t)apply};
static void attach(void *parent,void *child,int32_t x,int32_t y,uint32_t flags=0) {
    native<void(*)(void*,void*,int32_t,int32_t,uint32_t,int32_t)>(0x4ab898)(parent,child,x,y,flags,0);
}
static bool allocate(size_t n,void **p) {return iq4_f4_menu_new_03(n,p)==1&&*p;}
static void label_ctor(void *p,int w,int h,void *font) {
    native<void(*)(void*,int32_t,int32_t,void*,uint32_t,uint32_t)>(0x4ad164)(p,w,h,font,1,1);
    native<void(*)(void*,uint32_t)>(0x457b58)(p,5);
}
static bool construct_editor() {
    if(editor.blocked)return false;
    if(editor.dialog)return true;
    /* One bounded attempt: constructors can throw with ambiguous native
     * intrusive ownership. Never retry leaking partial controls on each tap. */
    editor.blocked=1;
    void *dialog=nullptr,*stepper=nullptr,*label=nullptr,*button=nullptr,*button_label=nullptr;
    uintptr_t panel,font,images,center;
    if(!allocate(0x120,&dialog))return false;
    editor.adjust={adjust_table};editor.observer={observer_table};
    native<void(*)(void*,const char*,void*,uint32_t,void*,bool)>(0x545600)
        (dialog,"DelayCapture98",(void*)manager,0x382,&editor.adjust,true);
    native<void(*)(void*,uint32_t,int32_t,uint32_t,int32_t)>(0x545768)(dialog,5,1,10,1);
    if(!word((uintptr_t)dialog+0xd8,&panel)||!pointer(panel))return false;
    void *style=native<void*(*)(void*)>(0x4f6938)((void*)manager);
    if(!word((uintptr_t)style+0x10,&font)||!pointer(font)||
       !word((uintptr_t)style+8,&images)||!pointer(images)||!allocate(0xe8,&stepper)||
       !allocate(0xa8,&label)||!allocate(0xa0,&button)||!allocate(0xa8,&button_label))return false;
    native<void(*)(void*,int32_t,int32_t,void*,uint32_t,void*,void*)>(0x4d277c)
        (stepper,780,100,(void*)queue,4,(void*)font,(void*)images);
    native<void(*)(void*,uint32_t,int32_t,uint32_t,int32_t)>(0x4d2c90)(stepper,5,1,10,1);
    put(stepper,0,(uintptr_t)&stepper_table[2]);
    if(!word((uintptr_t)stepper+0x90,&center)||!pointer(center))return false;
    label_ctor(label,556,100,(void*)font);attach((void*)center,label,0,0,15);
    attach((void*)panel,stepper,10,140);
    native<void(*)(void*,int32_t,int32_t,bool)>(0x4aee7c)(button,260,80,false);
    label_ctor(button_label,260,80,(void*)font);attach(button,button_label,0,0,15);
    native<void(*)(void*,void*,uint64_t,unsigned)>(0x4ac6a0)(button,&editor.observer,0x100,apply_tag);
    attach((void*)panel,button,270,290);
    editor.dialog=dialog;editor.stepper=stepper;editor.label=label;
    editor.button=button;editor.button_label=button_label;editor.blocked=0;return true;
}
static bool open_editor(void *p) {
    Leaf *l=owned(p);
    if(!l||editor.busy||!on_ui()||in_stack())return false;
    try {
        uint32_t seconds;
        if(!bind(l)||iq4_delay_get_98(&seconds)!=1||seconds>30||!construct_editor())return false;
        editor.leaf=l;editor.draft=seconds;editor.feedback=Edit;editor.valid=1;editor.edited=0;
        refresh();native<void(*)(void*)>(0x4e12c8)(editor.dialog);
        return true;
    } catch(...) {editor.valid=0;return false;}
}
static uint32_t activate(void *p) {
    open_editor(p);
    return 0; // Native navigator stays behind this numeric dialog.
}
static void *no_children(void*) {return nullptr;}
static char *menu_value(void *p,char *out,int32_t n) {
    try {uint32_t seconds;Leaf *l=owned(p);
        if(on_ui()&&bind(l)&&iq4_delay_get_98(&seconds)==1&&seconds<=30){
            if(editor.leaf&&l->raw==editor.leaf->raw&&active())follow157(seconds);
            return value_text(out,n,seconds);
        }
    } catch(...) {}
    return iq4_l10n_copy_70(out,n,"Unavailable");
}
static void forget(void *p) {
    Leaf *l=owned(p);if(!l)return;
    if(editor.leaf==l) {editor.leaf=nullptr;editor.valid=0;}
    *l={};
}
static void complete_dtor(void *p) {forget(p);native<void(*)(void*)>(0x4e6640)(p);}
static void deleting_dtor(void *p) {forget(p);native<void(*)(void*)>(0x4e667c)(p);}
static bool tables() {
    if(tables_ready)return true;
    for(unsigned i=0;i<21;++i)if(!word(0xb8fd30+8*i,leaf_table+i))return false;
    for(unsigned i=0;i<47;++i)if(!word(0xb8c498+8*i,stepper_table+i))return false;
    leaf_table[2+0x20/8]=(uintptr_t)menu_value;
    leaf_table[2+0x40/8]=(uintptr_t)no_children;leaf_table[2+0x48/8]=(uintptr_t)no_children;
    leaf_table[2+0x50/8]=(uintptr_t)activate;
    leaf_table[2+0x80/8]=(uintptr_t)complete_dtor;leaf_table[2+0x88/8]=(uintptr_t)deleting_dtor;
    stepper_table[2]=0x4d3a04;stepper_table[3]=0x4d3a88;
    stepper_table[2+0x158/8]=(uintptr_t)up;stepper_table[2+0x160/8]=(uintptr_t)down;
    tables_ready=1;return true;
}
static void constructor(unsigned index,void *p,void *dto) {
    /* Preserve original construction, subscriptions, return/throw behavior. */
    native<void(*)(void*,void*)>(0x4e6560)(p,dto);
    try {
        uintptr_t v,stored,raw;
        if(index>=2||leaves[index].object||iq4_extensions_installation_stage_02()!=100||!pins()||
           !word((uintptr_t)p,&v)||v!=0xb8fd40||!word((uintptr_t)p+0x18,&stored)||stored!=(uintptr_t)dto||
           !property(stored,&raw)||iq4_delay_bind_98((void*)raw)!=1||!tables())return;
        leaves[index]={p,stored,raw};put(p,0,(uintptr_t)&leaf_table[2]);
    } catch(...) { /* An extension failure leaves the original leaf intact. */ }
}
}
extern "C" void iq4_delay_menu_ctor_lv_98(void *p,void *dto) {constructor(0,p,dto);}
extern "C" void iq4_delay_menu_ctor_camera_98(void *p,void *dto) {constructor(1,p,dto);}
extern "C" uint32_t iq4_delay_shortpress_107(void *dto) {
    /* This one call is the first guard in tag-8 short-press dispatch. In
     * stock, an enabled nonzero delay is cleared immediately; an enabled
     * zero delay restores control+848 before the Show calls can be reached.
     * Consume the supported setting's shortcut here, using the caller's
     * early-return predicate only locally. Never set the property disabled,
     * change seconds or touch the shortcut's cached restore value. */
    const uint32_t disabled=native<uint32_t(*)(void*)>(0x565be0)(dto);
    if(disabled)return disabled;
    try {
        uintptr_t current=0,type=0;
        // On the first tap there may be no cached manager yet. Identify
        // the UI queue and our DTO here. Opening the page separately checks
        // the full manager binding, including the back pointer.
        const bool known_owner=iq4_f4_native_current_02(&current)&&current&&
            (queue?current==queue:(word(current,&type)&&type==0xb91f48));
        if(dto&&pins()&&known_owner)for(auto &l:leaves) {
            if(l.object&&l.dto==(uintptr_t)dto) {
                // A manager read failure must not fall through to the native
                // clear/restore action. open_editor still checks the full UI.
                try{open_editor(l.object);}catch(...){}
                return 1; // Consume even if the owned editor is already open/unavailable.
            }
        }
    } catch(...) { /* Unknown identities keep the native shortcut behavior. */ }
    return disabled;
}
extern "C" void iq4_delay_shortcut_show_105(void *p) {
    try {
        uintptr_t v,back,navigator,root;
        /* 4fb364 -> 4e7350 binds root at (dialog+128)+18. Capture UI's
         * shortcut then calls Show directly, without MenuNavigator::Activate.
         * Preserve the original navigator and its binding for its owner;
         * only substitute the visible page for this exact supported leaf. */
        if(p&&pins()&&word((uintptr_t)p,&v)&&v==0xb931b0&&
           word((uintptr_t)p+0x128,&navigator)&&navigator==0xb90020&&
           word((uintptr_t)p+0x140,&root)&&owned((void*)root)) {
            // This registered leaf deliberately has no enum children. If
            // its manager cannot be read, leave the current page visible.
            try {
                if(!on_ui()||!word((uintptr_t)p+0xb0,&back))return;
                if(back==manager){open_editor((void*)root);return;}
            }catch(...){return;}
        }
    } catch(...) { /* Unrecognized native dialogs retain their own show. */ }
    native<void(*)(void*)>(0x4e12c8)(p);
}
