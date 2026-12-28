#include "backend.h"
#include "conversion.h"
#include "backup.h"
#include <assert.h>
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdexcept>
#include <utility>
#include "backend_pins.h"
#include "conversion_pins.h"

namespace {
struct Rgb {float r,g,b;};
/* The native constructor's complete WB-relevant prefix, including the enum
 * metadata and opaque nested event, rather than fields chosen by the gate. */
struct EnumUiDto {
    uintptr_t vt,raw,metadata;
    uint32_t count,id;
    unsigned char event[0xe0];
};
struct RgbUiDto {
    uintptr_t vt,raw;
    uint32_t id,padding;
    unsigned char event[0xc8];
};
struct UiWbPrefix {
    uintptr_t vt;
    EnumUiDto mode;
    unsigned char intervening[0x200];
    RgbUiDto active,custom1,custom2,custom3;
};
struct RawEnumDto {uintptr_t vt;unsigned char event[0xb8];uint32_t value;unsigned char rest[0x1c];};
struct RawRgbDto {uintptr_t vt;unsigned char event[0xb8];Rgb value;unsigned char rest[0x24];};
struct RawWbPrefix {uintptr_t vt;RawEnumDto mode;RawRgbDto active,custom1,custom2,custom3;};
static_assert(sizeof(EnumUiDto)==0x100&&offsetof(EnumUiDto,raw)==8&&
    offsetof(EnumUiDto,metadata)==0x10&&offsetof(EnumUiDto,count)==0x18&&offsetof(EnumUiDto,id)==0x1c,
    "597e08 exact enum DTO stores");
static_assert(sizeof(RgbUiDto)==0xe0&&offsetof(RgbUiDto,raw)==8&&offsetof(RgbUiDto,id)==0x10,
    "598234 exact RGB DTO stores");
static_assert(offsetof(UiWbPrefix,mode)==8&&offsetof(UiWbPrefix,active)==0x308&&
    offsetof(UiWbPrefix,custom1)==0x3e8&&offsetof(UiWbPrefix,custom2)==0x4c8&&
    offsetof(UiWbPrefix,custom3)==0x5a8&&sizeof(UiWbPrefix)==0x688,"595bf0 WB members");
static_assert(offsetof(RawEnumDto,value)==0xc0&&sizeof(RawEnumDto)==0xe0&&
    offsetof(RawRgbDto,value)==0xc0&&sizeof(RawRgbDto)==0xf0,"503768/52147c native value offsets");
static_assert(offsetof(RawWbPrefix,mode)==8&&offsetof(RawWbPrefix,active)==0xe8&&
    offsetof(RawWbPrefix,custom1)==0x1d8&&offsetof(RawWbPrefix,custom2)==0x2c8&&
    offsetof(RawWbPrefix,custom3)==0x3b8&&sizeof(RawWbPrefix)==0x4a8,"57ec34 raw WB members");
alignas(16) unsigned char ui[0x700],raw[0x600],processor[0x160],helper[0x40],queue[0x1d0],otherqueue[0x1d0],handler[0x40],handlerqueue[0x1a8],entries[2][0x88];
alignas(16) unsigned char existing_entries[2][4096][0x88];
struct Observer {uintptr_t *vt;uintptr_t queue;const char *name;void *extension;};
Observer *observers[2];void *events[2];unsigned observers_count,event_count,pending[2],stock_mode_pending,stock_rgb_pending,refreshes;
int notify_throws,completion_throws,bad_registration,wrong_worker;
uint64_t tick;
uintptr_t owner;
unsigned ui_ctors,processor_ctors,setters,backups,mode_calls,rgb_calls,chain_reads;
int bad_pin,fail_read,unstable_mode,unstable_rgb,throw_get,throw_current_once,throw_rollback,
    no_slot_event,reenter,forward_status,inverse_status,backup_status,backup_mutates,invalid_forward;
int reentrant_result;
Iq4ManualWbBackup84 saved;
char order[32];unsigned order_len;
template<class T> void put(unsigned char *p,size_t off,const T &v){memcpy(p+off,&v,sizeof v);}
template<class T> T get(const unsigned char *p,size_t off){T v;memcpy(&v,p+off,sizeof v);return v;}
uint32_t mode(){return get<uint32_t>(raw,offsetof(RawWbPrefix,mode)+offsetof(RawEnumDto,value));}
Rgb active(){return get<Rgb>(raw,offsetof(RawWbPrefix,active)+offsetof(RawRgbDto,value));}
Rgb c3(){return get<Rgb>(raw,offsetof(RawWbPrefix,custom3)+offsetof(RawRgbDto,value));}
bool equal(Rgb a,Rgb b){return !memcmp(&a,&b,sizeof a);}
void mark(char c){if(order_len<sizeof order)order[order_len++]=c;}
void ui_ctor(uintptr_t u,uintptr_t s){
    assert(u==(uintptr_t)ui&&s==(uintptr_t)raw);++ui_ctors;
    put(ui,0,uintptr_t(0xbb98e0));put(raw,0,uintptr_t(0xbb19d8));
    const EnumUiDto mode_dto{0xbbb8c8,(uintptr_t)raw+8,0xf51fb8,9,107,{}};
    put(ui,offsetof(UiWbPrefix,mode),mode_dto);
    put(raw,8,uintptr_t(0xbb3f58));
    struct CtorArgs {size_t member,raw;uint32_t id;};
    const CtorArgs args[]={{offsetof(UiWbPrefix,active),0xe8,117},
        {offsetof(UiWbPrefix,custom1),0x1d8,118},{offsetof(UiWbPrefix,custom2),0x2c8,119},
        {offsetof(UiWbPrefix,custom3),0x3b8,120}};
    for(const auto &arg:args){
        const RgbUiDto dto{0xbbb510,(uintptr_t)raw+arg.raw,arg.id,0,{}};
        put(ui,arg.member,dto);put(raw,arg.raw,uintptr_t(0xbb3db8));
    }
}
void processor_ctor(uintptr_t p,uintptr_t h){
    assert(p==(uintptr_t)processor&&h==(uintptr_t)helper);++processor_ctors;
    put(processor,0x158,h);put(processor,0x13c,1.0f);put(processor,0x140,1.0f);
}
void handler_ctor(uintptr_t h,uintptr_t q,uintptr_t m,uintptr_t a,uintptr_t c1,uintptr_t c2,uintptr_t c3){
    assert(h==(uintptr_t)handler&&q==(uintptr_t)handlerqueue&&m==(uintptr_t)raw+8&&a==(uintptr_t)ui+0x308);
    put(handler,0,uintptr_t(0xc04970));put(handler,8,q);put(handler,0x18,m);put(handler,0x20,a);
    put(handler,0x28,c1);put(handler,0x30,c2);put(handler,0x38,c3);
}
void event_ctor(void *p,const char *){assert(event_count<2);events[event_count++]=p;put((unsigned char *)p,0,uintptr_t(0xc237a0));}
void observer_ctor(void *p,const char *n,uintptr_t q){
    assert(observers_count<2);Observer *o=(Observer*)p;o->queue=q;o->name=n;observers[observers_count++]=o;
}
void subscribe(void *observer,void *event){
    unsigned i=((Observer*)observer)->queue==(uintptr_t)handlerqueue?0:1;
    unsigned char *entry=entries[i],*q=(unsigned char *)((Observer*)observer)->queue;
    uintptr_t node=(uintptr_t)entry+0x68,head=(uintptr_t)q+0x78,tail=get<uintptr_t>(q,0x88);
    put(entry,8,(uintptr_t)event);put(entry,0x30,(uintptr_t)q);put(entry,0x40,(uintptr_t)observer);
    put(entry,0x68,uintptr_t(0xc23cb8));put(entry,0x70,head);put(entry,0x78,tail);put(entry,0x80,(uintptr_t)entry);
    put((unsigned char*)tail,8,node);put(q,0x88,node);
}
void existing_chain(unsigned char *q,unsigned which,unsigned count,bool cycle){
    assert(count<=4096);if(!count)return;
    uintptr_t head=(uintptr_t)q+0x78;
    for(unsigned i=0;i<count;++i){
        unsigned char *entry=existing_entries[which][i];
        uintptr_t previous=i?(uintptr_t)existing_entries[which][i-1]+0x68:head;
        uintptr_t next=i+1<count?(uintptr_t)existing_entries[which][i+1]+0x68:head;
        put(entry,8,uintptr_t(0x10000+i*0x10));put(entry,0x30,(uintptr_t)q);
        put(entry,0x40,uintptr_t(0x20000+i*0x10));put(entry,0x68,uintptr_t(0xc23cb8));
        put(entry,0x70,next);put(entry,0x78,previous);put(entry,0x80,(uintptr_t)entry);
    }
    uintptr_t first=(uintptr_t)existing_entries[which][0]+0x68;
    uintptr_t last=(uintptr_t)existing_entries[which][count-1]+0x68;
    put(q,0x80,first);put(q,0x88,last);
    if(cycle){put((unsigned char*)last,8,first);put((unsigned char*)first,16,last);}
}
static bool preempt_ui157;
void drain(unsigned i);
void event_notify(void *event){
    unsigned i=event==events[0]?0:1;assert(event==events[i]);++pending[i];
    if(i==1&&preempt_ui157){
        preempt_ui157=false;const auto worker=owner;owner=(uintptr_t)queue;
        assert(iq4_manual_wb_status_84()==IQ4_MANUAL_WB_PENDING84);
        assert(iq4_manual_wb_apply_84(7000,-10)==IQ4_MANUAL_WB_BUSY_BACKEND84);
        drain(1);assert(!refreshes);owner=worker;
    }
    if((i==0&&notify_throws)||(i==1&&completion_throws))throw std::runtime_error("uncertain queued delivery");
}
void lock(uintptr_t p){assert(p==0xf553c0);}
int unlock(uintptr_t p){assert(p==0xf553c0);return 0;}
static bool propagating157;
void run_stock(){
    // Stock callbacks are delayed on the SettingsHandlers owner. Both read
    // the final property values when dispatched, not captured RGB payloads.
    if(stock_mode_pending){stock_mode_pending=0;uint32_t m=mode();if(m>=5&&m<=7)put(raw,0x1a8,get<Rgb>(raw,0x1d8+size_t(m-5)*0xf0+0xc0));}
    if(stock_rgb_pending){
        stock_rgb_pending=0;
        const auto target=iq4_manual_wb_active_mode_157((uintptr_t)raw+8,0x503768);
        assert(target==mode());
        if(target==7)put(raw,0x478,active());
        else if(target==5||target==6){
            propagating157=true;
            const auto value=active();
            iq4_manual_wb_slot_157((uintptr_t)ui+0x3e8+size_t(mode()-5)*0xe0,{value.r,value.g,value.b});
            propagating157=false;
        }
    }
}
void drain(unsigned i){
    assert(pending[i]);pending[i]=0;uintptr_t previous=owner;
    owner=wrong_worker?0:observers[i]->queue;
    if(i==0)run_stock(); // Any preexisting native notifications precede this request.
    auto callback=(void(*)(Observer*,void*))(uintptr_t)observers[i]->vt[2];callback(observers[i],events[i]);
    if(i==0)run_stock(); // Notifications created by the transaction see final RAM values.
    owner=previous;
}
uintptr_t current_thread(){return owner;}
uint32_t native_mode_get(uintptr_t p){
    assert(p==(uintptr_t)raw+8);
    uint32_t m=mode();return unstable_mode?m+((mode_calls++)&1):m;
}
static uint32_t preset157,at_step157;
void native_mode_set(uintptr_t p,uint32_t m){
    assert(p==(uintptr_t)raw+8);assert(m<=8);++setters;mark('M');put(raw,0xc8,m);
    stock_mode_pending=1;
    if(at_step157==1&&m==7){at_step157=0;native_mode_set(p,preset157);}
}
Rgb native_rgb_get(uintptr_t p){
    if(throw_get)throw std::runtime_error("synthetic getter exception");
    assert(p==(uintptr_t)ui+0x308||p==(uintptr_t)ui+0x3e8||p==(uintptr_t)ui+0x4c8||p==(uintptr_t)ui+0x5a8);
    uintptr_t property=get<uintptr_t>((const unsigned char *)p,8);
    Rgb v=get<Rgb>((const unsigned char *)property,0xc0);
    if(unstable_rgb)v.r+=float((rgb_calls++)&1)*0.25f;
    return v;
}
void native_rgb_set(uintptr_t p,Rgb v){
    if(propagating157){
        assert(mode()>=5&&mode()<=7&&p==(uintptr_t)ui+0x3e8+size_t(mode()-5)*0xe0);
        put(raw,0x1d8+size_t(mode()-5)*0xf0+0xc0,v);return;
    }
    if((at_step157==2&&p==(uintptr_t)ui+0x308)||(at_step157==3&&p==(uintptr_t)ui+0x5a8)){
        at_step157=0;native_mode_set((uintptr_t)raw+8,preset157);
    }
    assert(p==(uintptr_t)ui+0x308||p==(uintptr_t)ui+0x5a8);++setters;
    if(p==(uintptr_t)ui+0x5a8){mark('C');if(throw_rollback)throw std::runtime_error("restore failed");if(no_slot_event&&setters<=3)return;put(raw,0x478,v);return;}
    mark('A');put(raw,0x1a8,v);
    if(reenter){int32_t k=123,t=456;reentrant_result=iq4_manual_wb_get_84(&k,&t);assert(k==123&&t==456);}
    stock_rgb_pending=1;
    if(throw_current_once){throw_current_once=0;throw std::runtime_error("setter threw after mutation");}
}
bool in(uintptr_t p,size_t n,const unsigned char *base,size_t size){
    return p>=(uintptr_t)base&&p<=(uintptr_t)base+size&&n<=((uintptr_t)base+size-p);
}
void fixture(unsigned handler_nodes=0,unsigned ui_nodes=0,bool cycle=false){
    iq4_manual_wb_backend_reset_test_84();
    memset(ui,0,sizeof ui);memset(raw,0,sizeof raw);memset(processor,0,sizeof processor);memset(helper,0,sizeof helper);
    memset(&saved,0,sizeof saved);memset(order,0,sizeof order);order_len=0;
    memset(entries,0,sizeof entries);memset(existing_entries,0,sizeof existing_entries);
    observers_count=event_count=stock_mode_pending=stock_rgb_pending=refreshes=0;
    memset(pending,0,sizeof pending);notify_throws=completion_throws=bad_registration=wrong_worker=0;
    ui_ctors=processor_ctors=setters=backups=mode_calls=rgb_calls=chain_reads=0;
    bad_pin=fail_read=unstable_mode=unstable_rgb=throw_get=throw_current_once=throw_rollback=0;
    no_slot_event=reenter=backup_mutates=invalid_forward=0;forward_status=inverse_status=backup_status=1;
    reentrant_result=0;tick=1000000000ull;owner=(uintptr_t)queue;
    put(queue,0,uintptr_t(0xb91f48));put(otherqueue,0,uintptr_t(0xb91f48));
    put(handlerqueue,0,uintptr_t(0xc23b98));
    for(unsigned char *q:{queue,otherqueue,handlerqueue}){uintptr_t head=(uintptr_t)q+0x78;put(q,0x80,head);put(q,0x88,head);}
    existing_chain(handlerqueue,0,handler_nodes,cycle);existing_chain(queue,1,ui_nodes,cycle);
    put(raw,0xc8,uint32_t(1));put(raw,0x1a8,Rgb{1.1f,1.0f,1.2f});put(raw,0x478,Rgb{2.4f,1.0f,1.05f});
    put(raw,0x298,Rgb{1.5f,1.0f,1.1f});put(raw,0x388,Rgb{1.6f,1.0f,1.2f});
    iq4_manual_wb_bind_84((uintptr_t)ui,(uintptr_t)raw);
    iq4_manual_wb_processor_84((uintptr_t)processor,(uintptr_t)helper);
    iq4_manual_wb_handler_84((uintptr_t)handler,(uintptr_t)handlerqueue,(uintptr_t)raw+8,(uintptr_t)ui+0x308,
                           (uintptr_t)ui+0x3e8,(uintptr_t)ui+0x4c8,(uintptr_t)ui+0x5a8);
    assert(ui_ctors==1&&processor_ctors==1);
}
int apply(int k=6500,int t=50){
    int status=iq4_manual_wb_apply_84(k,t);if(status!=2)return status;
    assert(iq4_manual_wb_status_84()==2);drain(0);status=iq4_manual_wb_status_84();
    if(pending[1])drain(1);return status;
}
}

static unsigned deny_replay_rgb157,deny_lv_property157,deny_helper157;
extern "C" int iq4_native_self_read_01(void *,uintptr_t address,void *out,size_t n){
    if(deny_helper157&&address==(uintptr_t)processor+0x158&&n==8&&!--deny_helper157)return 0;
    if(deny_lv_property157&&address==(uintptr_t)raw+0x4a8&&n==sizeof(uintptr_t)&&!--deny_lv_property157)return 0;
    if(deny_replay_rgb157&&address==(uintptr_t)processor+0x94&&n==sizeof(Iq4ManualWbRgb84)&&!--deny_replay_rgb157)return 0;
    if(fail_read)return 0;
    if(address==0xf553d0&&n==4){uint32_t kind=1;memcpy(out,&kind,n);return 1;}
    if(address==0xf553a8&&n==8){uintptr_t engine=0xf56000;memcpy(out,&engine,n);return 1;}
    for(const auto &pin:iq4_manual_wb_backend_pins_84){
        if(address>=pin.va&&address<=pin.va+pin.length&&n<=pin.va+pin.length-address){
            memcpy(out,pin.bytes+address-pin.va,n);if(bad_pin&&address==iq4_manual_wb_backend_pins_84[0].va&&n)((unsigned char *)out)[0]^=1;return 1;
        }
    }
    for(const auto &pin:iq4_manual_wb_conversion_pins84){
        if(address==pin.address&&n==4){memcpy(out,&pin.word,4);return 1;}
    }
    if(in(address,n,ui,sizeof ui)||in(address,n,raw,sizeof raw)||in(address,n,processor,sizeof processor)||
       in(address,n,helper,sizeof helper)||in(address,n,queue,sizeof queue)||in(address,n,otherqueue,sizeof otherqueue)||
       in(address,n,handler,sizeof handler)||in(address,n,handlerqueue,sizeof handlerqueue)||in(address,n,(unsigned char*)entries,sizeof entries)||
       in(address,n,(unsigned char*)existing_entries,sizeof existing_entries)){
        if(in(address,n,(unsigned char*)existing_entries,sizeof existing_entries))++chain_reads;
        memcpy(out,(const void *)address,n);return 1;
    }
    for(unsigned i=0;i<event_count;++i)if(in(address,n,(const unsigned char*)events[i],0xb8)){memcpy(out,(const void*)address,n);return 1;}
    return 0;
}
static Iq4ManualWbRgb84 pick_get(uintptr_t);
static uintptr_t pick_handle(uintptr_t);
extern "C" uintptr_t iq4_manual_wb_backend_test_target_84(uintptr_t address){
    switch(address){
    case 0x52147c:return (uintptr_t)&pick_get;
    case 0x48dbd4:return (uintptr_t)&pick_handle;
    case 0x595bf0:return (uintptr_t)&ui_ctor;
    case 0x7e1fe4:return (uintptr_t)&processor_ctor;
    case 0x503768:return (uintptr_t)&native_mode_get;
    case 0x50385c:return (uintptr_t)&native_mode_set;
    case 0x6a8c84:return (uintptr_t)&native_rgb_get;
    case 0x6a8ce8:return (uintptr_t)&native_rgb_set;
    case 0x710b0c:return (uintptr_t)&current_thread;
    case 0x6a8734:return (uintptr_t)&handler_ctor;
    case 0x70f12c:return (uintptr_t)&event_ctor;
    case 0x70fe3c:return (uintptr_t)&observer_ctor;
    case 0x70fed8:return (uintptr_t)&subscribe;
    case 0x70f2f8:return (uintptr_t)&event_notify;
    case 0x71242c:return (uintptr_t)&lock;
    case 0x40a730:return (uintptr_t)&unlock;
    default:assert(!"unexpected native method");return 0;
    }
}
extern "C" uint64_t iq4_manual_wb_backend_test_clock_84(void){return tick;}
extern "C" void iq4_manual_wb_refresh_ui_84(void){assert(owner==(uintptr_t)queue);++refreshes;}
extern "C" int iq4_manual_wb_values_valid_84(const Iq4ManualWbValues84 *v){
    return v&&v->kelvin>=2500&&v->kelvin<=10000&&v->kelvin%10==0&&v->tint_tenths>=-300&&v->tint_tenths<=300?1:0;
}
extern "C" int iq4_manual_wb_forward_84(uintptr_t ctx,int32_t k,int32_t t,float out[3]){
    assert(ctx==(uintptr_t)processor);
    if(forward_status!=1)return forward_status;
    float rgb[3]={float(k)/2500,1,float(t)/1000+1};
    if(invalid_forward==1)rgb[0]=NAN;
    if(invalid_forward==2)rgb[1]=0;
    if(invalid_forward==3)rgb[2]=8.001f;
    memcpy(out,rgb,sizeof rgb);return 1;
}
extern "C" int iq4_manual_wb_inverse_84(uintptr_t ctx,const float rgb[3],int32_t *k,int32_t *t){
    assert(ctx==(uintptr_t)processor);if(inverse_status!=1)return inverse_status;
    *k=int32_t(roundf(rgb[0]*250))*10;*t=int32_t(roundf((rgb[2]-1)*1000));return 1;
}
extern "C" int iq4_manual_wb_backup_84(const Iq4ManualWbBackup84 *b){
    ++backups;mark('B');saved=*b;
    if(backup_mutates)put(raw,0x478,Rgb{3.0f,1.0f,1.0f});
    return backup_status;
}

static unsigned lv_pick_reads,replay_pick_reads,readout_calls;
static Iq4ManualWbRgb84 captured;
static int readout_status=1;
static Iq4ManualWbRgb84 pick_get(uintptr_t p){++lv_pick_reads;Iq4ManualWbRgb84 r;memcpy(&r,(void*)(p+0xc0),sizeof r);return r;}
static uintptr_t pick_handle(uintptr_t p){++replay_pick_reads;return get<uintptr_t>((unsigned char*)p,8);}
extern "C" int iq4_manual_wb_readout_88(uintptr_t ctx,const Iq4ManualWbRgb84 *rgb,Iq4WbReadout88 *out){
    assert(ctx==(uintptr_t)processor);++readout_calls;captured=*rgb;
    if(readout_status==1)*out={5355,-64};return readout_status;
}
static void picker_tests(){
    fixture();Iq4WbReadout88 value={111,222};uint32_t origin=99;
    assert(iq4_manual_wb_last_pick_88(&value,&origin)==0&&value.kelvin==111&&origin==99);
    put(raw,0x4a8,uintptr_t(0xbb3db8));Iq4ManualWbRgb84 sample{1.25f,1,2.75f};put(raw,0x568,sample);
    unsigned char before[sizeof raw];memcpy(before,raw,sizeof raw);
    auto r=iq4_manual_wb_pick_lv_88((uintptr_t)raw+0x4a8);
    assert(!memcmp(&r,&sample,sizeof r)&&lv_pick_reads==1&&readout_calls==1);
    assert(!memcmp(raw,before,sizeof raw)&&!setters&&!backups&&!pending[0]&&!pending[1]);
    assert(iq4_manual_wb_last_pick_88(&value,&origin)==1&&value.kelvin==5355&&value.tint_tenths==-64&&origin==1);
    // Manual application and unrelated preset getters cannot overwrite provenance.
    assert(apply()==1);unsigned reads=readout_calls;
    iq4_manual_wb_pick_lv_88((uintptr_t)raw+0x3b8);
    assert(readout_calls==reads&&iq4_manual_wb_last_pick_88(&value,&origin)==1&&origin==1);
    // Replay uses its held result, not the camera's current WB or selected C3.
    put(processor,8,(uintptr_t)helper);put(processor,0x90,uint8_t(1));put(processor,0x94,sample);
    put(raw,0x580,(uintptr_t)processor);memcpy(before,raw,sizeof raw);
    for(unsigned skip:{1u,2u}){
        deny_replay_rgb157=skip;value={111,222};origin=99;
        assert(iq4_manual_wb_pick_replay_88((uintptr_t)raw+0x578)==(uintptr_t)processor&&!deny_replay_rgb157);
        assert(iq4_manual_wb_last_pick_88(&value,&origin)==IQ4_MANUAL_WB_NATIVE_BACKEND84);
        assert(origin==99&&value.kelvin==111&&readout_calls==reads);
    }
    assert(iq4_manual_wb_pick_replay_88((uintptr_t)raw+0x578)==(uintptr_t)processor);
    assert(replay_pick_reads==3&&readout_calls==reads+1&&!memcmp(&captured,&sample,sizeof sample));
    assert(iq4_manual_wb_last_pick_88(&value,&origin)==1&&origin==2&&!memcmp(raw,before,sizeof raw));
    for(bool replay:{false,true})for(unsigned drop:{1u,2u}){
        deny_helper157=drop;value={111,222};origin=99;
        if(replay)assert(iq4_manual_wb_pick_replay_88((uintptr_t)raw+0x578)==(uintptr_t)processor);
        else (void)iq4_manual_wb_pick_lv_88((uintptr_t)raw+0x4a8);
        assert(!deny_helper157&&readout_calls==reads+1);
        assert(iq4_manual_wb_last_pick_88(&value,&origin)==IQ4_MANUAL_WB_CONVERSION_BACKEND84);
        assert(value.kelvin==111&&value.tint_tenths==222&&origin==99);
        (void)iq4_manual_wb_pick_lv_88((uintptr_t)raw+0x4a8);++reads;
        assert(iq4_manual_wb_last_pick_88(&value,&origin)==1&&origin==1);
    }
    put(processor,0x90,uint8_t(0));iq4_manual_wb_pick_replay_88((uintptr_t)raw+0x578);assert(readout_calls==reads+1);
    for(unsigned skip:{1u,2u}){
        deny_lv_property157=skip;value={111,222};origin=99;
        const auto result=iq4_manual_wb_pick_lv_88((uintptr_t)raw+0x4a8);
        assert(!deny_lv_property157&&!memcmp(&result,&sample,sizeof sample));
        assert(iq4_manual_wb_last_pick_88(&value,&origin)==IQ4_MANUAL_WB_NATIVE_BACKEND84);
        assert(origin==99&&value.kelvin==111&&value.tint_tenths==222);
        iq4_manual_wb_pick_lv_88((uintptr_t)raw+0x4a8);
        assert(iq4_manual_wb_last_pick_88(&value,&origin)==1&&origin==1);
    }
    readout_status=-1;iq4_manual_wb_pick_lv_88((uintptr_t)raw+0x4a8);
    value={111,222};origin=99;assert(iq4_manual_wb_last_pick_88(&value,&origin)<0&&value.kelvin==111&&origin==99);
    readout_status=1;owner=(uintptr_t)otherqueue;reads=readout_calls;
    iq4_manual_wb_pick_lv_88((uintptr_t)raw+0x4a8);assert(readout_calls==reads);
    assert(iq4_manual_wb_last_pick_88(&value,&origin)==IQ4_MANUAL_WB_THREAD_BACKEND84);
    fixture();assert(iq4_manual_wb_last_pick_88(&value,&origin)==0); // restart clears provenance.
}
int main(){
    picker_tests();iq4_manual_wb_backend_reset_test_84();
    int32_t k=123,t=456;
    assert(iq4_manual_wb_get_84(&k,&t)==IQ4_MANUAL_WB_UNBOUND_BACKEND84&&k==123&&t==456);
    fixture();Rgb original_active=active(),original_c3=c3();
    const EnumUiDto dto=get<EnumUiDto>(ui,offsetof(UiWbPrefix,mode));
    assert(dto.metadata==0xf51fb8&&dto.count==9&&dto.id==107&&get<uint32_t>(ui,0x18)==0xf51fb8);
    assert(iq4_manual_wb_get_84(&k,&t)==1&&k==6000&&t==50&&setters==0&&backups==0);
    assert(apply()==1&&mode()==7&&equal(active(),c3()));
    assert(saved.mode==1&&!memcmp(saved.active,&original_active,12)&&!memcmp(saved.custom3,&original_c3,12));
    assert(order_len==4&&!memcmp(order,"BMAC",4)&&setters==3&&backups==1&&refreshes==1);
    assert(apply()==IQ4_MANUAL_WB_RATE_BACKEND84&&setters==3);
    tick+=500000000ull;assert(apply(7000,-100)==1&&setters==6);

    // Fine values survive the worker request and exact RGB-backed readback.
    fixture();assert(apply(5510,-1)==1);inverse_status=-1;
    assert(iq4_manual_wb_get_84(&k,&t)==1&&k==5510&&t==-1);
    // An external C3 edit invalidates the exact-draft cache; never stale values.
    put(raw,0x478,Rgb{2.4f,1.0f,1.05f});
    assert(iq4_manual_wb_get_84(&k,&t)==IQ4_MANUAL_WB_CONVERSION_BACKEND84);
    inverse_status=1;assert(iq4_manual_wb_get_84(&k,&t)==1&&k==6000&&t==50);

    fixture();for(auto invalid:{std::pair<int,int>(2499,0),{10100,0},{6551,0},{6500,-301},{6500,301}}){
        assert(apply(invalid.first,invalid.second)==IQ4_MANUAL_WB_VALUE_BACKEND84);}
    assert(!setters&&!backups);
    for(int result:{0,-1,-2,-3}){fixture();forward_status=result;assert(apply()==IQ4_MANUAL_WB_CONVERSION_BACKEND84&&!setters&&!backups);}
    for(int result:{0,-1,-2,-3}){fixture();inverse_status=result;k=123;t=456;
        const int expected=result==-1||result==-3?IQ4_MANUAL_WB_CONVERSION_BACKEND84:IQ4_MANUAL_WB_NATIVE_BACKEND84;
        assert(iq4_manual_wb_get_84(&k,&t)==expected&&k==123&&t==456&&!setters);}
    for(int bad:{1,2,3}){fixture();invalid_forward=bad;assert(apply()==IQ4_MANUAL_WB_VALUE_BACKEND84&&!setters&&!backups);}
    fixture();put(raw,0x478,Rgb{NAN,1,1});assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&!setters&&!backups);
    fixture();put(raw,0x478,Rgb{9,1,1});assert(apply()==1&&saved.custom3[0]==9); // Original private value is preserved, not policy-clamped.
    fixture();put(raw,0x478,Rgb{9,1,1});assert(iq4_manual_wb_get_84(&k,&t)==IQ4_MANUAL_WB_VALUE_BACKEND84);
    assert(iq4_manual_wb_available_84()==1&&!setters&&!backups);
    fixture();inverse_status=-1;assert(iq4_manual_wb_available_84()==1&&!setters&&!backups);
    forward_status=-1;assert(iq4_manual_wb_available_84()==IQ4_MANUAL_WB_CONVERSION_BACKEND84&&!setters&&!backups);

    fixture();backup_status=-1;assert(apply()==IQ4_MANUAL_WB_BACKUP_BACKEND84&&!setters&&backups==1);
    backup_status=1;assert(apply()==1); // Failed preflight does not poison reentry guard or rate gate.
    fixture();backup_mutates=1;assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&!setters&&backups==1);
    fixture();unstable_mode=1;assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&!setters&&!backups);
    fixture();unstable_rgb=1;assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&!setters&&!backups);
    fixture();throw_get=1;assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&!setters&&!backups);

    fixture();owner=0;assert(apply()==IQ4_MANUAL_WB_THREAD_BACKEND84&&!setters&&!backups);
    fixture();put(queue,0,uintptr_t(0xdeadbeef));assert(apply()==IQ4_MANUAL_WB_THREAD_BACKEND84&&!setters);
    fixture();assert(iq4_manual_wb_get_84(&k,&t)==1);owner=(uintptr_t)otherqueue;
    assert(apply()==IQ4_MANUAL_WB_THREAD_BACKEND84&&!setters);
    fixture();bad_pin=1;assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters);
    fixture();fail_read=1;assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters);
    fixture();put(ui,0x5b0,(uintptr_t)raw+0x2c8);assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters);
    fixture();put(ui,0x18,uintptr_t(0xf51fb8+24));assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters);
    fixture();put(ui,0x20,uint32_t(8));assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters);
    fixture();put(ui,0x24,uint32_t(108));assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters);
    fixture();put(ui,0x10,(uintptr_t)raw+0xe8);assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters);
    fixture();put(ui,0x318,uint32_t(118));assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters);
    fixture();put(processor,0x158,(uintptr_t)helper+8);assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters);
    fixture();tick=0;assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&!setters&&!backups);

    fixture();original_active=active();original_c3=c3();no_slot_event=1;
    assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&mode()==1&&equal(active(),original_active)&&equal(c3(),original_c3));
    assert(order_len==7&&!memcmp(order,"BMACCMA",7));
    fixture();original_active=active();original_c3=c3();throw_current_once=1;
    assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&mode()==1&&equal(active(),original_active)&&equal(c3(),original_c3));
    fixture();put(raw,0xc8,uint32_t(7));put(raw,0x1a8,c3());original_active=active();throw_current_once=1;
    assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&mode()==7&&equal(active(),original_active)&&equal(c3(),original_active));
    for(uint32_t m:{5u,6u}){
        fixture();put(raw,0xc8,m);Rgb private_slot=get<Rgb>(raw,m==5?0x298:0x388);put(raw,0x1a8,private_slot);
        throw_current_once=1;assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&mode()==m&&equal(active(),private_slot));
        assert(equal(get<Rgb>(raw,m==5?0x298:0x388),private_slot));
        fixture();put(raw,0xc8,m);assert(apply()==IQ4_MANUAL_WB_NATIVE_BACKEND84&&!setters&&!backups);
    }
    // A more recent stock preset takes precedence at every write boundary.
    for(uint32_t preset:{2u,5u,6u})for(unsigned boundary=0;boundary<=4;++boundary){
        fixture();const auto previous_active=active(),previous_c3=c3();
        const auto c1=get<Rgb>(raw,0x298),c2=get<Rgb>(raw,0x388);
        preset157=preset;at_step157=boundary==4?3:boundary;
        if(boundary==4)throw_current_once=1; // C3 restore during rollback
        assert(iq4_manual_wb_apply_84(6500,50)==2);
        if(!boundary)native_mode_set((uintptr_t)raw+8,preset);
        drain(0);drain(1);
        assert(iq4_manual_wb_status_84()==IQ4_MANUAL_WB_NATIVE_BACKEND84);
        assert(!at_step157&&mode()==preset&&equal(c3(),previous_c3));
        assert(equal(get<Rgb>(raw,0x298),c1)&&equal(get<Rgb>(raw,0x388),c2));
        assert(equal(active(),preset==5?c1:preset==6?c2:previous_active));
        if(!boundary)assert(!backups&&setters==1);
    }
    // Original listeners may be delivered on opposite sides of a new preset.
    // A subsequent unrelated RGB edit, including the identical RGB, must pass.
    for(unsigned selected:{2u,5u,6u,7u})for(unsigned later:{5u,6u}){
        fixture();const auto c1=get<Rgb>(raw,0x298),c2=get<Rgb>(raw,0x388);
        assert(iq4_manual_wb_apply_84(6500,50)==2);
        owner=(uintptr_t)handlerqueue;pending[0]=0;
        ((void(*)(Observer*,void*))observers[0]->vt[2])(observers[0],events[0]);
        const Rgb manual=active();
        assert(stock_mode_pending&&stock_rgb_pending&&mode()==7);
        stock_rgb_pending=0;run_stock();
        native_mode_set((uintptr_t)raw+8,selected);
        stock_mode_pending=0;stock_rgb_pending=1;run_stock();
        assert(equal(c1,get<Rgb>(raw,0x298))&&equal(c2,get<Rgb>(raw,0x388)));
        stock_mode_pending=1;run_stock();
        native_mode_set((uintptr_t)raw+8,later);run_stock();
        native_rgb_set((uintptr_t)ui+0x308,manual);run_stock();
        assert(equal(get<Rgb>(raw,later==5?0x298:0x388),manual));
        owner=(uintptr_t)queue;drain(1);
    }
    fixture();throw_current_once=1;throw_rollback=1;
    assert(apply()==IQ4_MANUAL_WB_UNKNOWN_BACKEND84);unsigned previous=setters;
    tick+=1000000000ull;no_slot_event=throw_rollback=0;
    assert(apply()==IQ4_MANUAL_WB_UNKNOWN_BACKEND84&&setters==previous);
    fixture();reenter=1;assert(apply()==1&&reentrant_result==IQ4_MANUAL_WB_BUSY_BACKEND84);
    fixture();assert(iq4_manual_wb_apply_84(6500,5)==2&&!setters&&!backups&&pending[0]);
    fail_read=1;assert(iq4_manual_wb_status_84()==IQ4_MANUAL_WB_POLL_UNAVAILABLE157);
    fail_read=0;assert(iq4_manual_wb_status_84()==IQ4_MANUAL_WB_PENDING84);
    assert(iq4_manual_wb_apply_84(6500,5)==IQ4_MANUAL_WB_BUSY_BACKEND84&&!setters);
    drain(0);assert(iq4_manual_wb_status_84()==1&&pending[1]&&refreshes==0);drain(1);assert(refreshes==1);
    fail_read=1;assert(iq4_manual_wb_status_84()==IQ4_MANUAL_WB_POLL_UNAVAILABLE157);
    fail_read=0;assert(iq4_manual_wb_status_84()==1&&setters==3);
    fixture();notify_throws=1;assert(iq4_manual_wb_apply_84(6500,5)==IQ4_MANUAL_WB_UNKNOWN_BACKEND84&&!setters);
    notify_throws=0;drain(0);assert(iq4_manual_wb_status_84()==IQ4_MANUAL_WB_UNKNOWN_BACKEND84&&!setters);
    assert(apply()==IQ4_MANUAL_WB_UNKNOWN_BACKEND84&&!setters);
    fixture();completion_throws=1;assert(apply()==IQ4_MANUAL_WB_UNKNOWN_BACKEND84&&setters==3);
    assert(apply()==IQ4_MANUAL_WB_UNKNOWN_BACKEND84&&setters==3);
    for(unsigned uncertain:{0u,1u}){
        fixture();preempt_ui157=true;completion_throws=uncertain;
        assert(iq4_manual_wb_apply_84(6500,5)==IQ4_MANUAL_WB_PENDING84);
        drain(0);assert(!preempt_ui157&&pending[1]&&!pending[0]&&setters==3);
        assert(iq4_manual_wb_status_84()==(uncertain?IQ4_MANUAL_WB_UNKNOWN_BACKEND84:1));
        drain(1);assert(refreshes==1&&!pending[1]&&setters==3);
        tick+=500000000ull;
        if(uncertain)assert(apply()==IQ4_MANUAL_WB_UNKNOWN_BACKEND84&&setters==3);
        else assert(apply(7000,-10)==1&&setters==6);
    }
    fixture();wrong_worker=1;assert(apply()==IQ4_MANUAL_WB_THREAD_BACKEND84&&!setters&&!backups);
    // Each bridge may be the 4096th legitimate native subscription. A further
    // node and a nonterminating chain both refuse admission before WB setters.
    fixture(4095);assert(apply()==1&&setters==3&&refreshes==1);
    fixture(0,4095);assert(apply()==1&&setters==3&&refreshes==1);
    fixture(4096);assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters&&!backups&&chain_reads<4096u*100);
    fixture(0,4096);assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters&&!backups&&chain_reads<4096u*100);
    fixture(2,0,true);assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters&&!backups&&chain_reads<4096u*100);
    fixture(0,2,true);assert(apply()==IQ4_MANUAL_WB_IDENTITY_BACKEND84&&!setters&&!backups&&chain_reads<4096u*100);
    assert(iq4_manual_wb_get_84(nullptr,&t)==IQ4_MANUAL_WB_VALUE_BACKEND84);
    assert(iq4_manual_wb_get_84(&k,&k)==IQ4_MANUAL_WB_VALUE_BACKEND84);
    puts("backend84: synthetic native events, ABI dispatch, UI ownership, backup gate, rollback and fail-closed cases passed; no device access");
}
