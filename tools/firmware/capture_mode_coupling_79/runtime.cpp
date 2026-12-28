#include "policy.h"
#include "../native_runtime_01/self_read.h"
#include "../stock_storage_router_55/plan.h"
#include "../localization_70/localization.h"
#include "../low_latency_preparation_96/runtime.h"
#include "../f4_native_source_05/native_calls.h"
#include <stddef.h>
#include <string.h>
/* Freestanding native allocator ABI: linked to the original _Znwm/_ZdlPv
 * aliases, without a dependency on host C++ standard-library headers. */
void *operator new(size_t);
void operator delete(void *) noexcept;

extern "C" int iq4_capacity_storage_binding_70(uintptr_t *,uintptr_t *,uintptr_t *);
extern "C" int iq4_stock_storage_capture_format_55(uint32_t *);
extern "C" void iq4_standby_cm_event_96(void *,void *,uintptr_t);
#ifndef IQ4_MODE_COUPLING_HOST79
#include "../melody_99/runtime.h"
#include "../melody_99/ui.h"
#endif
namespace {
constexpr uintptr_t manager_vt=0xb8f358,frame_vt=0xba1d98,dual_vt=0xba2608;
static uintptr_t ui_manager;
/* The native group is constructed once by main and outlives its dialogs.
 * Retain that group only, not a borrowed UI control or list iterator. */
static uintptr_t frame_group;
[[maybe_unused]] static unsigned checked;
#ifdef IQ4_MODE_COUPLING_HOST79
extern "C" uintptr_t iq4_mode_test_call_79(uintptr_t,uintptr_t);
extern "C" int iq4_mode_test_pins_79(void);
extern "C" void iq4_mode_test_delegate_79(void *,void *,uintptr_t);
extern "C" void iq4_mode_test_ui_call_79(uintptr_t,void *,uintptr_t,uintptr_t,uintptr_t);
extern "C" void iq4_mode_test_frame_start_79(void *);
extern "C" void iq4_mode_test_capture_event_79(void *,void *,uintptr_t);
extern "C" void iq4_mode_test_bool_set_79(void *,int);
static uintptr_t call(uintptr_t f,uintptr_t p){return iq4_mode_test_call_79(f,p);}
static int pins(){return iq4_mode_test_pins_79();}
#else
#include "pins.h"
#include "route_pins_123.h"
#include "../melody_99/shared_pins.h"
static uintptr_t call(uintptr_t f,uintptr_t p){return ((uintptr_t(*)(uintptr_t))f)(p);}
static int pins(){
    if(__atomic_load_n(&checked,__ATOMIC_ACQUIRE))return 1;
    unsigned char data[32];
    for(const auto &p:ModeCouplingPins79)for(size_t i=0;i<p.bytes;i+=sizeof data){
        size_t n=p.bytes-i;if(n>sizeof data)n=sizeof data;
        if(iq4_native_self_read_01(nullptr,p.va+i,data,n)!=1||
           !iq4_ui_melody_pin_99(p.va+i,data,p.data+i,n))return 0;
    }
    for(const auto &p:CaptureRoutePins123)for(size_t i=0;i<p.bytes;i+=sizeof data){
        size_t n=p.bytes-i;if(n>sizeof data)n=sizeof data;
        if(iq4_native_self_read_01(nullptr,p.va+i,data,n)!=1||
           memcmp(data,p.data+i,n))return 0;
    }
    __atomic_store_n(&checked,1,__ATOMIC_RELEASE);return 1;
}
#endif
static int read(uintptr_t p,void *out,size_t n){
    unsigned char again[8];
    return p>=4096&&n&&n<=8&&p<=UINTPTR_MAX-n&&
        iq4_native_self_read_01(nullptr,p,out,n)==1&&
        iq4_native_self_read_01(nullptr,p,again,n)==1&&!memcmp(out,again,n);
}
static int word(uintptr_t p,uintptr_t *out){return read(p,out,sizeof *out);}
static int object(uintptr_t p,uintptr_t expected){uintptr_t vt;return word(p,&vt)&&vt==expected;}
static int group(uintptr_t vm,unsigned card,uintptr_t p){
    uintptr_t ref;uint8_t flag;
    return p<=UINTPTR_MAX-0x13f4&&word(vm+(card?0x1c0:0x1c8),&ref)&&
        ref>=8&&ref-8==p&&object(p,0xbca228)&&
        read(p+0x13f3,&flag,1)&&flag==(card?2:4)&&object(p+0x468,0x9f18e0);
}
struct Snapshot {uintptr_t vm,g[2];uint32_t format,presence,mode;};
static int snapshot(Snapshot *s){
    if(!iq4_capacity_storage_binding_70(&s->vm,s->g,s->g+1)||
        s->vm>UINTPTR_MAX-0x1e0||!object(s->vm,0xbbd068)||
        !group(s->vm,0,s->g[0])||!group(s->vm,1,s->g[1])||
        !iq4_stock_storage_capture_format_55(&s->format)||s->format>2)return 0;
    const uintptr_t mode=call(0x495448,s->vm+0x1d8);if(mode>5)return 0;
    s->mode=(uint32_t)mode;s->presence=0;
    for(unsigned i=0;i!=2;++i){uintptr_t present=call(0x41497c,s->g[i]+0x468);
        if(present>1)return 0;s->presence|=(uint32_t)present<<i;}
    return 1;
}
static int raw_dialog(uintptr_t p){
    uintptr_t vt;if(!word(p,&vt))return -1;
    return vt==frame_vt||vt==dual_vt;
}
static int matches_header(uintptr_t p, uintptr_t vt, uintptr_t type, uintptr_t name) {
    uintptr_t fields[3];
    if(p<4096 || p>UINTPTR_MAX-sizeof fields)return 0;
    for(unsigned pass=0; pass<2; ++pass)
        if(iq4_native_self_read_01(nullptr,p,fields,sizeof fields)!=1||
           fields[0]!=vt||fields[1]!=type||fields[2]!=name)return 0;
    return 1;
}
static int named_bool(uintptr_t p,uintptr_t name){
    return p<=UINTPTR_MAX-0xd0&&matches_header(p,0x9f18e0,0x9f1988,name);
}
static int frame_binding(uintptr_t p){
    return p>=4096&&p<=UINTPTR_MAX-0xa58&&object(p,0xbf8660)&&
        named_bool(p+8,0xbf83e8)&&named_bool(p+0xe0,0xbf8400)&&
        named_bool(p+0x290,0xbf8438)&&named_bool(p+0x980,0xbf8510);
}
struct RawFormat {uintptr_t manager,root,config,property;uint32_t value;};
static int raw_format_snapshot(RawFormat *s){
    s->manager=__atomic_load_n(&ui_manager,__ATOMIC_ACQUIRE);
    if(!object(s->manager,manager_vt)||s->manager>UINTPTR_MAX-0x798||
       !word(s->manager+0x790,&s->root)||s->root>UINTPTR_MAX-0x40||
       !word(s->root+0x38,&s->config)||s->config>UINTPTR_MAX-0x660||
       !word(s->config+0x658,&s->property)||s->property>UINTPTR_MAX-0xc8||
       !matches_header(s->property,0xbb3738,0xbb37e0,0xbb1338))return 0;
    const uintptr_t value=call(0x59144c,s->property);
    if(value<1||value>5)return 0;s->value=(uint32_t)value;return 1;
}
/* CaptureFormat enum5 is Sensor+ (native table c05630 -> operation2).
 * Native Dual OnShow otherwise replaces it with enum2, full-size IIQ14. */
static int sensor_plus(){
    RawFormat a={},b={};return pins()&&raw_format_snapshot(&a)&&
        raw_format_snapshot(&b)&&a.manager==b.manager&&a.root==b.root&&
        a.config==b.config&&a.property==b.property&&a.value==b.value&&a.value==5;
}
/* Inspect resident dialog-manager lists, never retain a borrowed dialog.
 * A settings popup may cover a RAW mode, so checking only the top page would
 * permit changing the output beneath an already configured sequence. */
static int active_raw(uintptr_t manager){
    if(!manager)return 0;
    if(manager>UINTPTR_MAX-0x798||!object(manager,manager_vt))return -1;
    const size_t lists[2]={0x50,0x78};
    for(const size_t offset:lists){
        uintptr_t head=manager+offset,node;if(!word(head+8,&node))return -1;
        unsigned count=0;
        while(node!=head){uintptr_t dialog,next;
            if(++count>32||node>UINTPTR_MAX-32||!word(node+24,&dialog)||
                !word(node+8,&next))return -1;
            const int raw=raw_dialog(dialog);if(raw)return raw;
            node=next;
        }
    }
    /* Modal/override pages have separate manager slots. They normally contain
     * original maintenance dialogs, which are passed through unconditionally. */
    const size_t overlays[2]={0xc8,0xd8};
    for(const size_t offset:overlays){uintptr_t dialog;
        if(!word(manager+offset,&dialog))return -1;
        if(dialog){const int raw=raw_dialog(dialog);if(raw)return raw;}
    }
    return 0;
}
struct Warning {void *dialog,*button,*manager;};
struct Observer {const uintptr_t *vtable;Warning *owner;};
static Warning warning;static Observer observer;
constexpr unsigned close_tag=0x4a503739;
static void ui_call(uintptr_t fn,void *p,uintptr_t a=0,uintptr_t b=0,uintptr_t c=0){
#ifdef IQ4_MODE_COUPLING_HOST79
    iq4_mode_test_ui_call_79(fn,p,a,b,c);
#else
    switch(fn){
    case 0x522788:((void(*)(void*,void*,void*))fn)(p,(void*)a,(void*)b);break;
    case 0x522f3c:case 0x522ffc:case 0x522ee8:((void(*)(void*,int32_t))fn)(p,(int32_t)a);break;
    case 0x4ac144:((void(*)(void*,bool))fn)(p,a!=0);break;
    case 0x4ab984:((void(*)(void*,int32_t,int32_t,uint32_t,int32_t))fn)(p,(int32_t)a,(int32_t)b,(uint32_t)c,0);break;
    case 0x4ac6a0:((void(*)(void*,void*,uint64_t,unsigned))fn)(p,(void*)a,b,(unsigned)c);break;
    case 0x522e44:((void(*)(void*,const char*))fn)(p,(const char*)a);break;
    case 0x4e28f8:((void(*)(void*,void*))fn)(p,(void*)a);break;
    case 0x4e1320:((void(*)(void*))fn)(p);break;
    }
#endif
}
static void no_dtor(void*){}
static void close_notification(void *o,void *sender,void *event,unsigned tag){
    Observer *s=(Observer*)o;uint32_t kind;
    if(!s||s->owner!=&warning||sender!=warning.button||tag!=close_tag||
        !read((uintptr_t)event,&kind,sizeof kind)||kind!=1)return;
    ui_call(0x4e1320,warning.dialog);
}
static const uintptr_t observer_vt[3]={(uintptr_t)no_dtor,(uintptr_t)no_dtor,(uintptr_t)close_notification};
static int warning_in_stack(void *manager,void *dialog){
    uintptr_t head=(uintptr_t)manager+0x78,node;
    if(!word(head+8,&node))return -1;
    for(unsigned n=0;node!=head;++n){uintptr_t p,next;
        if(n>=32||node>UINTPTR_MAX-32||!word(node+24,&p)||!word(node+8,&next))return -1;
        if(p==(uintptr_t)dialog)return 1;node=next;
    }return 0;
}
/* MessageDialog inherits the no-op key handler. Only this resident warning
 * gains the normal upper-left Back key, matching CommonDialog's key 0.
 * The receiver is the secondary interface at +0x80, not the primary widget.
 * Leave hold/repeat handlers and both original destructor thunks intact. */
static uintptr_t warning_keys[7];
static uint32_t warning_short_key(void *receiver,unsigned key,void *){
    uintptr_t tail,dialog;
    if(!warning.dialog||receiver!=(char*)warning.dialog+0x80||key!=0||
        !warning.manager||!object((uintptr_t)warning.manager,manager_vt))return 0;
    const uintptr_t head=(uintptr_t)warning.manager+0x78;
    if(!word(head+16,&tail)||tail==head||tail>UINTPTR_MAX-32||
        !word(tail+24,&dialog)||dialog!=(uintptr_t)warning.dialog)return 0;
    ui_call(0x4e1320,warning.dialog);return 1;
}
static int bind_warning_keys(void *p){
    if(!object((uintptr_t)p+0x80,0xb9b790))return 0;
    for(unsigned i=0;i!=7;++i)
        if(!word(0xb9b780+i*8,warning_keys+i))return 0;
    warning_keys[2]=(uintptr_t)warning_short_key;
    const uintptr_t vt=(uintptr_t)(warning_keys+2);
    memcpy((char*)p+0x80,&vt,sizeof vt);return 1;
}
static int warning_layout(void *p,uintptr_t *button){
    uintptr_t panel,label,footer;uint32_t width,height;
    /* UiDialog's original constructor uses an 800 x 480 logical canvas.
     * Its native renderer projects these coordinates into the display clip.
     * MessageDialog reserves a left icon/button column and bottom-anchors
     * its right-hand text. Hiding the icon alone does not remove that layout.
     * Reposition the existing children; never attach intrusive nodes twice. */
    if(!object((uintptr_t)p,0xb9b598)||
        !read((uintptr_t)p+0x38,&width,4)||width!=800||
        !read((uintptr_t)p+0x3c,&height,4)||height!=480||
        !word((uintptr_t)p+0xd8,&panel)||!object(panel,0xb84aa0)||
        !word((uintptr_t)p+0xe0,&label)||!object(label,0xb846f0)||
        !word((uintptr_t)p+0x100,&footer)||!object(footer,0xb846f0)||
        !word((uintptr_t)p+0xf8,button)||!object(*button,0xb8c7b0))return 0;
    /* Keep the original 612 x 440 panel, 612 x 292 label and 128 x 128
     * confirmation hit target. Flags 3 stretch left/right, leaving the
     * label's original height intact, instead of stock flags 11 (bottom). */
    ui_call(0x4ab984,(void*)panel,94,20,0);
    ui_call(0x4ab984,(void*)label,0,64,3);
    ui_call(0x4ab984,(void*)*button,336,332,0);
    ui_call(0x522ee8,p,0);       // This explanation has no factory error number.
    ui_call(0x4ac144,(void*)footer,0);
    return 1;
}
static void warn(void *manager,const char *text){
    if(!manager||!object((uintptr_t)manager,manager_vt))return;
    /* One resident original dialog, reused across rejected clicks. Native
     * dialog trees are intrusive and resident; do not allocate per click. */
    if(!warning.dialog){
        void *p=::operator new(0x218);
        try{ui_call(0x522788,p,0,(uintptr_t)manager);}
        catch(...){::operator delete(p);throw;}
        warning={p,nullptr,manager};
    }
    if(warning.manager!=manager)return;
    if(!warning.button){
        void *p=warning.dialog;
        ui_call(0x522f3c,p,(uintptr_t)(int32_t)-1);
        ui_call(0x522ffc,p,(uintptr_t)(int32_t)-1);
        uintptr_t button;
        if(!warning_layout(p,&button)||!bind_warning_keys(p))return;
        warning.button=(void*)button;observer={observer_vt,&warning};
        ui_call(0x4ac6a0,warning.button,(uintptr_t)&observer,0x100,close_tag);
    }
    if(warning.manager!=manager||!warning.button)return;
    ui_call(0x522e44,warning.dialog,(uintptr_t)iq4_l10n_text_70(text));
    if(warning_in_stack(manager,warning.dialog)==0)
        ui_call(0x4e28f8,manager,(uintptr_t)warning.dialog);
}
/* One native event marshals rejected model starts onto the original UI
 * queue. Registration happens only from the RAW tool's original show edge;
 * a capture worker only posts this event, never constructs or shows UI. */
struct NativeObserver {const uintptr_t *vt;uintptr_t queue;const char *name;void *extension;};
struct UiWake {
    alignas(16) unsigned char event[0xb8];NativeObserver observer;uintptr_t table[5];
    uintptr_t queue,manager;uint64_t tid;uint32_t attempted,ready,blocked;
};
static UiWake wake;
static int ui_owner(uintptr_t manager,uintptr_t *queue){
    uintptr_t q,m,back;
    if(!iq4_f4_native_current_02(&q)||q>UINTPTR_MAX-0x1d0||
        manager>UINTPTR_MAX-0x798||!object(q,0xb91f48)||
        !object(manager,manager_vt)||!word(q+0x1c8,&m)||m!=manager||
        !word(manager+8,&back)||back!=q)return 0;
    *queue=q;return 1;
}
static int wake_on_ui(){
    uintptr_t q;
    return wake.tid&&iq4_f4_native_tid_02()==wake.tid&&
        ui_owner(wake.manager,&q)&&q==wake.queue;
}
/* Same original registration mutex and triple layout as the native queue.
 * Retain the event and observer for the process lifetime on uncertain attach. */
static int wake_registered(){
    uintptr_t p,tail,prev,next,back,vt,entry,event,queue,observer,engine;
    uint32_t kind;unsigned count=0,found=0;int result=-1,rc;
    if(!wake_on_ui()||!object((uintptr_t)wake.event,0xc237a0)||
        !read(0xf553d0,&kind,4)||kind!=1||
        !word(0xf553a8,&engine)||!engine)return -1;
    // An unknown mutex state is terminal for this resident binding.
    // Short reads with a verified unlock can still be retried.
    if(!iq4_f4_native_queue_lock_05(0xf553c0)){wake.attempted=1;return -1;}
    const uintptr_t head=wake.queue+0x78;prev=head;
    if(!word(head+8,&p)||!word(head+16,&tail))goto done;
    while(p!=head){
        if(++count>4096||p>UINTPTR_MAX-32||!word(p,&vt)||vt!=0xc23cb8||
            !word(p+8,&next)||!word(p+16,&back)||back!=prev||
            !word(p+24,&entry)||entry>UINTPTR_MAX-0x88||p!=entry+0x68||
            !word(next+16,&back)||back!=p||!word(entry+8,&event)||
            !word(entry+0x30,&queue)||queue!=wake.queue||!word(entry+0x40,&observer))goto done;
        if(event==(uintptr_t)wake.event&&observer==(uintptr_t)&wake.observer&&++found>1)goto done;
        prev=p;p=next;
    }
    if(prev==tail)result=found?1:0;
done:
    if(!iq4_f4_native_mutex_unlock_02(0xf553c0,&rc)||rc){wake.attempted=1;return -1;}
    return result;
}
static void wake_no_dtor(NativeObserver*){}
enum WarningReason {JpegOnly=1,SensorPlus=2,RemoteFailed=3};
static const char *warning_text(unsigned reason){
    if(reason==SensorPlus)return "Sensor+ cannot use Dual EXP.\nPlease select a full-size\nIIQ format first.";
    if(reason==RemoteFailed)return "Frame Averaging request\ncould not be confirmed.\nPlease check the camera.";
    return "JPEG Only cannot use\nthis mode. Please select\nIIQ or IIQ+JPEG.";
}
static void wake_notified(NativeObserver *observer,void *event){
    if(observer!=&wake.observer||event!=wake.event||
        !__atomic_load_n(&wake.ready,__ATOMIC_ACQUIRE)||!wake_on_ui())return;
    const unsigned reason=__atomic_exchange_n(&wake.blocked,0,__ATOMIC_ACQ_REL);
    if(!reason)return;
    try{warn((void*)wake.manager,warning_text(reason));}
    catch(...){/* The capture remains refused if the native warning fails. */}
}
static void bind_wake(void *manager){
    if(__atomic_load_n(&wake.ready,__ATOMIC_ACQUIRE))return;
    if(wake.attempted){
        // A transient queue read can fail before or after subscription.
        // Never construct or subscribe a resident observer a second time.
        if(wake.attempted<2||wake.manager!=(uintptr_t)manager||!wake_on_ui())return;
        const int registered=wake_registered();
        if(registered==1){__atomic_store_n(&wake.ready,1,__ATOMIC_RELEASE);return;}
        if(registered||wake.attempted!=2)return;
        wake.attempted=3;
        if(iq4_f4_native_subscribe_02(&wake.observer,(uintptr_t)wake.event)&&wake_registered()==1)
            __atomic_store_n(&wake.ready,1,__ATOMIC_RELEASE);
        return;
    }
    uintptr_t q;const uint64_t tid=iq4_f4_native_tid_02();
    if(!tid||!pins()||!ui_owner((uintptr_t)manager,&q))return;
    wake.attempted=1;wake.queue=q;wake.manager=(uintptr_t)manager;wake.tid=tid;
    if(!iq4_f4_native_event_construct_02(wake.event,"IQ4CaptureOutputWarning79")||
        !iq4_f4_native_construct_observer_02(&wake.observer,"IQ4CaptureOutputPolicy79",q)||
        wake.observer.queue!=q)return;
    wake.table[0]=0;wake.table[1]=0xc23ab0;
    wake.table[2]=(uintptr_t)wake_no_dtor;wake.table[3]=(uintptr_t)wake_no_dtor;
    wake.table[4]=(uintptr_t)wake_notified;wake.observer.vt=wake.table+2;wake.observer.extension=&wake;
    wake.attempted=2;
    if(wake_registered()!=0)return;
    wake.attempted=3;
    if(!iq4_f4_native_subscribe_02(&wake.observer,(uintptr_t)wake.event)||
        wake_registered()!=1)return;
    __atomic_store_n(&wake.ready,1,__ATOMIC_RELEASE);
}
static void post_warning(unsigned reason=JpegOnly){
    __atomic_store_n(&wake.blocked,reason,__ATOMIC_RELEASE);
    if(__atomic_load_n(&wake.ready,__ATOMIC_ACQUIRE))
        (void)iq4_f4_native_event_notify_02(wake.event);
}
struct DualSnapshot {uintptr_t manager,root,group,sensor,mode;};
static int dual_snapshot(DualSnapshot *s,bool require_sensor_mode=true){
    s->manager=__atomic_load_n(&ui_manager,__ATOMIC_ACQUIRE);
    return object(s->manager,manager_vt)&&word(s->manager+0x790,&s->root)&&
        s->root<=UINTPTR_MAX-0x2a8&&word(s->root+0x2a0,&s->group)&&
        s->group<=UINTPTR_MAX-0x1d0&&object(s->group,0xbffb50)&&
        object(s->group+0xe0,0x9f18e0)&&call(0x41497c,s->group+0xe0)==1&&
        (!require_sensor_mode||(
        word(s->root+0x28,&s->sensor)&&s->sensor<=UINTPTR_MAX-0xef8&&
        word(s->sensor+0xef0,&s->mode)&&s->mode<=UINTPTR_MAX-0xe0&&object(s->mode,0xbb33f8)&&
        call(0x58fb7c,s->mode)==3));
}
static int dual_active(bool require_sensor_mode=true){
    DualSnapshot a={},b={};
    return dual_snapshot(&a,require_sensor_mode)&&dual_snapshot(&b,require_sensor_mode)&&!memcmp(&a,&b,sizeof a);
}
static void bool_set(void *p,bool value){
#ifdef IQ4_MODE_COUPLING_HOST79
    iq4_mode_test_bool_set_79(p,value);
#else
    ((void(*)(void*,bool))0x4149b0)(p,value);
#endif
}
static void bool_set_false(void *p){bool_set(p,false);}
#ifndef IQ4_MODE_COUPLING_HOST79
static void delegate(void *m,void *d,uintptr_t f){((void(*)(void*,void*))f)(m,d);}
#else
static void delegate(void *m,void *d,uintptr_t f){iq4_mode_test_delegate_79(m,d,f);}
#endif
}

extern "C" int iq4_stock_storage_effective_output_79(uint32_t *format,uint32_t *presence,uint32_t *sd_mode){
    if(!format||!presence||!sd_mode)return 0;
    try{
        Snapshot a={},b={};if(!pins()||!snapshot(&a)||!snapshot(&b)||
            a.vm!=b.vm||a.g[0]!=b.g[0]||a.g[1]!=b.g[1]||a.format!=b.format||
            a.mode!=b.mode||a.presence!=b.presence||!a.presence)return 0;
        /* Current storage UI has one shared format policy. Native routing
         * decides primary/backup cards; each uses that same final format.
         * This is a prospective plan, not synthesized catalog RAW flags. */
        uint32_t raw=(a.presence&2)?2u:4u;
        if(a.presence==3&&(a.mode==3||a.mode==5))raw=a.mode==5?4u:6u;
        Iq4StoragePlan55 plan={};
        if(!iq4_storage_plan_55(a.format,a.mode,a.presence,raw,&plan)||
            (a.format&&!plan.jpeg_mask))return 0;
        *format=plan.format;*presence=a.presence;*sd_mode=a.mode;return 1;
    }catch(...){return 0;}
}
extern "C" int iq4_stock_storage_jpeg_only_79(void){
    /* Mode compatibility follows the shared capture-format intent, including
     * tethered capture without cards. Destination availability belongs to
     * effective_output_79 and must not make JPEG Only permit RAW-only tools. */
    try{
        uint32_t first,second;
        if(!pins()||!iq4_stock_storage_capture_format_55(&first)||first>2||
            !iq4_stock_storage_capture_format_55(&second)||second>2||first!=second)return -1;
        return first==1;
    }catch(...){return -1;}
}
extern "C" int iq4_capture_format_allowed_79(uint32_t format){
    if(format>2)return 0;if(format!=1)return 1;
    try{
        uintptr_t manager=__atomic_load_n(&ui_manager,__ATOMIC_ACQUIRE);
        if(active_raw(manager)==0)return 1;
        if(manager&&pins())warn((void*)manager,"Close the RAW capture mode\nbefore selecting JPEG Only.");
    }catch(...){/* Keep the current output format if the native state is unclear. */}
    return 0;
}
extern "C" void iq4_capture_mode_show_79(void *manager,void *dialog,uintptr_t original){
#ifndef IQ4_MODE_COUPLING_HOST79
    iq4_melody_ui_before_show_99(manager,dialog);
#endif
    /* Ordinary dialogs, Black Ref and all unrecognised factory maintenance
     * flows keep their original delegate, including its exception behavior. */
    if(object((uintptr_t)manager,manager_vt))
        __atomic_store_n(&ui_manager,(uintptr_t)manager,__ATOMIC_RELEASE);
    if(raw_dialog((uintptr_t)dialog)!=1||!object((uintptr_t)manager,manager_vt)||
        original!=0x4e28f8){delegate(manager,dialog,original);return;}
    /* Native Dual OnShow changes sensor mode before capture. Refuse at this
     * Show boundary, including the selected mode's temporary LV pause;
     * neither cancel nor rewrite the user's Always On selection. */
    if(iq4_standby_mode_96()){
        try{uintptr_t queue;
            if(pins()&&ui_owner((uintptr_t)manager,&queue))
                warn(manager,"Always On cannot use\nthis mode. Please select\nOriginal first.");}
        catch(...){/* Refuse entry even if the warning cannot be displayed. */}
        return;
    }
    try{bind_wake(manager);}catch(...){/* Failed attachment cannot authorise a mode. */}
    int only=-1;
    try{only=iq4_stock_storage_jpeg_only_79();}
    catch(...){only=-1;}
    if(only!=1){
        bool unsupported=false;
        try{unsupported=object((uintptr_t)dialog,dual_vt)&&sensor_plus();}
        catch(...){/* Unknown RAW format retains native entry behavior. */}
        if(unsupported){
            try{warn(manager,warning_text(SensorPlus));}catch(...){}
            return; // Never enter Dual merely because its warning failed.
        }
        try{
            uintptr_t group=0;
            if(object((uintptr_t)dialog,frame_vt)&&
                word((uintptr_t)dialog+0x410,&group)&&frame_binding(group))
                __atomic_store_n(&frame_group,group,__ATOMIC_RELEASE);
        }catch(...){/* Unbound group cannot redirect an external request. */}
        delegate(manager,dialog,original);return;
    }
    try{warn(manager,"JPEG Only cannot use\nthis mode. Please select\nIIQ or IIQ+JPEG.");}
    catch(...){/* Refuse this RAW mode even if a warning cannot be allocated. */}
}
extern "C" int iq4_capture_remote_value_123(void *property){
    /* The original getter executes first, preserving its exception behavior.
     * This one call site is before every XI ordinary-capture branch, for XF
     * as well as TechCam. It never handles DbDoBlackCapture or PC sync. */
    const int value=(int)call(0x41497c,(uintptr_t)property);
    if(value!=1)return value;
    bool consumed=false;unsigned failure=RemoteFailed;
    try{
        const uintptr_t p=(uintptr_t)property;
        if(!pins()||p<4096+0xe0||!object(p-0xe0,0xbd5758)||
            !named_bool(p,0xbd4d58))return value;
        if(dual_active(false)&&sensor_plus()){
            failure=SensorPlus;consumed=true;bool_set_false(property);post_warning(SensorPlus);return 0;
        }
        const uintptr_t group=__atomic_load_n(&frame_group,__ATOMIC_ACQUIRE);
        if(iq4_standby_mode_96()||!frame_binding(group)||
            call(0x41497c,group+8)!=1||call(0x41497c,group+0xe0)!=0)return value;
        /* Re-read active/InProgress immediately before consuming input. FA
         * sets InProgress before it emits its first internal RemoteCapture;
         * those frames must pass through, never restart the sequence. */
        if(__atomic_load_n(&frame_group,__ATOMIC_ACQUIRE)!=group||
            call(0x41497c,group+8)!=1||call(0x41497c,group+0xe0)!=0)return value;
        consumed=true;bool_set_false(property);
        if(iq4_stock_storage_jpeg_only_79()==1){post_warning();return 0;}
        /* Reuse the factory FA command, including its camera wake/ready
         * helper, Start handler, frame count, accumulation, stop and restore.
         * Do not set FrameAveragingMode or touch a capture-manager request. */
        bool_set((void*)(group+0x980),true);return 0;
    }catch(...){
        /* A setter stores before its notification may throw. Once consumed,
         * never fall back to a stray ordinary single-frame exposure. */
        if(consumed){post_warning(failure);return 0;}
        return value;
    }
}
extern "C" void iq4_capture_frame_start_79(void *handler){
    uint32_t state;
    if(object((uintptr_t)handler,0xd74a78)&&
        read((uintptr_t)handler+0x158,&state,4)&&state==0&&
        iq4_stock_storage_jpeg_only_79()==1){post_warning();return;}
#ifdef IQ4_MODE_COUPLING_HOST79
    iq4_mode_test_frame_start_79(handler);
#else
    ((void(*)(void*))0x79fe98)(handler);
#endif
}
extern "C" void iq4_capture_manager_event_79(void *manager,void *event,uintptr_t original){
    /* CM can become ready and start in the SAME callback. Checking only the
     * entry ready bit or only the Start event would miss node-ready events.
     * Clear only a pending Dual start, then preserve all original processing.
     * This dispatch is before the CM's original sequence/card locks. */
    int refuse=0;
    try{
        const uintptr_t cm=(uintptr_t)manager;
        if(original==0x79cb08&&object(cm,0xd73008)&&cm<=UINTPTR_MAX-0x9a0&&
            object(cm+0x8c0,0x9f18e0)&&call(0x41497c,cm+0x8c0)==1&&
            dual_active()&&iq4_stock_storage_jpeg_only_79()==1){
            refuse=1;bool_set_false((void*)(cm+0x8c0));post_warning();
        }
    }catch(...){
        /* The original setter stores false before notifying its observers.
         * Preserve the CM event if that subsequent native notification throws. */
        if(refuse)post_warning();
    }
#ifdef IQ4_MODE_COUPLING_HOST79
    iq4_mode_test_capture_event_79(manager,event,original);
#else
    /* A melody shares only the tone peripheral; it must yield when native
     * capture preparation is pending or the camera is no longer ready.
     * Reads use the existing checked bool DTO ABI; never change a capture DTO. */
    auto stop_for_capture=[&](){
        if(original!=0x79cb08||!iq4_melody_interruptible_157())return;
        try{
            const uintptr_t cm=(uintptr_t)manager;
            if(!pins()||!object(cm,0xd73008)||cm>UINTPTR_MAX-0x8e0){
                iq4_melody_interrupt_99();return;
            }
            if(!object(cm+0x8c0,0x9f18e0)||!object(cm+0x7e8,0x9f18e0)){
                iq4_melody_interrupt_99();return;
            }
            if(call(0x41497c,cm+0x8c0)==1||call(0x41497c,cm+0x7e8)!=1)
                iq4_melody_interrupt_99();
        }catch(...){iq4_melody_interrupt_99();}
    };
    stop_for_capture();
    try{iq4_standby_cm_event_96(manager,event,original);}
    catch(...){iq4_melody_interrupt_99();throw;}
    stop_for_capture();
#endif
}
