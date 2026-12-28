#include "policy.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <vector>
#include <stdexcept>

namespace {
struct Region {uintptr_t p;size_t n;};
static std::vector<Region> regions;
static unsigned char vm[0x400],sd[0x1400],xqd[0x1400],manager[0x800];
static unsigned char frame[0x500],dual[0x500],blackref[0x500],popup[0x500];
static unsigned char button[0xc8],event[16];
static unsigned char message_panel[0xa0],message_label[0xa8],message_footer[0xa8];
static unsigned char queue[0xa00],other_queue[0xa00],registration[0x88],frame_handler[0x200];
static unsigned char cm[0x9000],core[0x700],dual_group[0x200],sensor_group[0x1000],sensor_mode[0x200];
static unsigned char fa_group[0xb00],remote_group[0x200],config_group[0x700],raw_format[0x200];
static unsigned fa_requests=0,remote_clears=0,raw_reads=0,raw_flip=0,throw_raw=0;
static uint32_t format,mode,presence=2;
static unsigned pin_ok=1,bound=1,reads=0,flip=0,delegates=0,throw_delegate=0,throw_getter=0;
static unsigned format_bound=1,throw_format=0,fail_format_read=0;
static unsigned ui_ctors=0,shows=0,closes=0,hidden=0,binds=0,zh=0;
static unsigned standby_selection=0;
static void *message,*observer;static const char *text;static unsigned observer_tag;
static void *native_event,*native_observer;static uintptr_t current_queue=(uintptr_t)queue;
static uint64_t tid=1;static unsigned posts=0,starts=0,throw_start=0,locks=0;
static unsigned cm_events=0,cm_starts=0,bool_sets=0,throw_bool_after_store=0,throw_cm=0;
template<class T>static void put(void *p,size_t o,T v){memcpy((char*)p+o,&v,sizeof v);}
template<class T>static T get(void *p,size_t o=0){T v;memcpy(&v,(char*)p+o,sizeof v);return v;}
static void bounds(void *p,int x,int y,int w,int h,unsigned flags=0){
    put(p,0x30,x);put(p,0x34,y);put(p,0x38,w);put(p,0x3c,h);put(p,0x44,flags);
}
static void expect_layout(){
    assert(get<int>(message,0x38)==800&&get<int>(message,0x3c)==480);
    assert(get<int>(message_panel,0x30)==94&&get<int>(message_panel,0x34)==20);
    assert(get<int>(message_panel,0x38)==612&&get<int>(message_panel,0x3c)==440);
    assert(get<int>(message_panel,0x44)==0);
    assert(get<int>(message_label,0x30)==0&&get<int>(message_label,0x34)==64);
    assert(get<int>(message_label,0x38)==612&&get<int>(message_label,0x3c)==292);
    assert(get<int>(message_label,0x44)==3); // Horizontal fill, no bottom anchoring.
    assert(get<int>(button,0x30)==336&&get<int>(button,0x34)==332);
    assert(get<int>(button,0x38)==128&&get<int>(button,0x3c)==128&&get<int>(button,0x44)==0);
    assert(94+612<=800&&20+440<=480&&64+292<=440&&332+128<=480);
    assert(94+612/2==400&&336+128/2==400); // Same original logical screen centre.
    assert(!get<unsigned char>(message_footer,0x6f)&&!get<unsigned char>(message,0x108));
    assert(text&&strlen(text)<256&&strchr(text,'\n'));
    unsigned lines=1;for(const char *p=text;*p;++p)lines+=*p=='\n';
    assert(lines>=2&&lines<=3);
}
static void empty_list(size_t offset){void *h=manager+offset;put(h,16,(uintptr_t)h);put(h,8,(uintptr_t)h);}
static void append(void *dialog){
    void *head=manager+0x78,*node=(char*)dialog+0x88;
    uintptr_t tail=get<uintptr_t>(head,16);
    put(node,16,tail);put(node,8,(uintptr_t)head);put(node,24,(uintptr_t)dialog);
    put((void*)tail,8,(uintptr_t)node);put(head,16,(uintptr_t)node);
}
static void remove(void *dialog){
    void *node=(char*)dialog+0x88;uintptr_t prev=get<uintptr_t>(node,16),next=get<uintptr_t>(node,8);
    put((void*)prev,8,next);put((void*)next,16,prev);put(node,16,(uintptr_t)node);put(node,8,(uintptr_t)node);
}
static void tap(){
    assert(observer);put(event,0,(uint32_t)1);
    uintptr_t *table=get<uintptr_t*>(observer);
    ((void(*)(void*,void*,void*,unsigned))table[2])(observer,button,event,observer_tag);
}
static unsigned short_key(unsigned key,void *receiver=nullptr){
    uintptr_t *table=get<uintptr_t*>(message,0x80);
    assert(table[-2]==(uintptr_t)-128&&table[-1]==0xb9b818);
    assert(table[1]==0x4c1264&&table[2]==0x4c1288);
    assert(table[3]==0x4f8fb0&&table[4]==0x4f8ff0);
    return ((unsigned(*)(void*,unsigned,void*))table[0])(
        receiver?receiver:(char*)message+0x80,key,event);
}
static void reset_queries(){reads=flip=throw_getter=throw_format=fail_format_read=0;}
static void expect_unknown(int intent=-1){uint32_t f=42,p=43,m=44;
    assert(!iq4_stock_storage_effective_output_79(&f,&p,&m));assert(f==42&&p==43&&m==44);
    assert(iq4_stock_storage_jpeg_only_79()==intent);
}
static void pump(){assert(native_observer&&native_event);
    uintptr_t *vt=get<uintptr_t*>(native_observer);
    ((void(*)(void*,void*))vt[2])(native_observer,native_event);
}
}
static unsigned subscriptions157;
static unsigned event_failure157;
static uintptr_t unreadable_page157;
extern "C" int iq4_native_self_read_01(void*,uintptr_t p,void*out,size_t n){
    if(event_failure157&&native_event&&p==(uintptr_t)native_event&&!--event_failure157)return 0;
    if(p==unreadable_page157&&p){unreadable_page157=0;return 0;}
    static const uintptr_t stock_keys[]={ (uintptr_t)-128,0xb9b818,
        0x4c1248,0x4c1264,0x4c1288,0x4f8fb0,0x4f8ff0 };
    if(p>=0xb9b780&&p+n<=0xb9b7b8){memcpy(out,(const char*)stock_keys+p-0xb9b780,n);return 1;}
    if(p==0xf553d0&&n==4){uint32_t kind=1;memcpy(out,&kind,n);return 1;}
    if(p==0xf553a8&&n==8){uintptr_t engine=0x123000;memcpy(out,&engine,n);return 1;}
    for(const auto &r:regions)if(p>=r.p&&n<=r.n&&p-r.p<=r.n-n){memcpy(out,(void*)p,n);return 1;}return 0;
}
extern "C" int iq4_stock_storage_capture_format_55(uint32_t*out){
    if(throw_format)throw std::runtime_error("capture format fixture");
    if(!format_bound)return 0;++reads;if(reads==fail_format_read)return 0;*out=format;
    if(flip==1&&!(reads%2))*out=(format+1)%3;return 1;
}
extern "C" int iq4_capacity_storage_binding_70(uintptr_t*a,uintptr_t*b,uintptr_t*c){
    if(!bound)return 0;*a=(uintptr_t)vm;*b=(uintptr_t)sd;*c=(uintptr_t)xqd;return 1;
}
extern "C" uintptr_t iq4_mode_test_call_79(uintptr_t fn,uintptr_t p){
    if(throw_getter)throw std::runtime_error("original getter fixture");
    if(fn==0x495448){assert(p==(uintptr_t)vm+0x1d8);return mode+(flip==2&&reads>1);}
    if(fn==0x41497c){
        uint32_t present=presence;if(flip==3&&reads>1)present^=2;
        if(p==(uintptr_t)sd+0x468)return present&1;
        if(p==(uintptr_t)xqd+0x468)return !!(present&2);
        if(p==(uintptr_t)dual_group+0xe0)return get<uint8_t>(dual_group,0x1a0);
        if(p==(uintptr_t)cm+0x8c0)return get<uint8_t>(cm,0x980);
        if(p==(uintptr_t)remote_group+0xe0)return get<uint8_t>(remote_group,0x1a0);
        for(unsigned o:{8u,0xe0u})if(p==(uintptr_t)fa_group+o)return get<uint8_t>(fa_group,o+0xc0);
    }
    if(fn==0x58fb7c){assert(p==(uintptr_t)sensor_mode);return get<uint32_t>(sensor_mode,0xc0);}
    if(fn==0x59144c){assert(p==(uintptr_t)raw_format);++raw_reads;
        if(throw_raw)throw std::runtime_error("raw getter fixture");
        return get<uint32_t>(raw_format,0xc0)+(raw_flip&&raw_reads%2==0);}
    assert(!"unexpected native call");return 0;
}
extern "C" int iq4_mode_test_pins_79(){return pin_ok;}
extern "C" unsigned iq4_standby_mode_96(){return standby_selection?1u:0u;}
extern "C" uint64_t iq4_f4_native_tid_02(){return tid;}
extern "C" int iq4_f4_native_current_02(uintptr_t *out){*out=current_queue;return 1;}
extern "C" int iq4_f4_native_event_construct_02(void *p,const char *name){
    assert(tid==1&&!native_event&&strstr(name,"Warning79"));native_event=p;
    regions.push_back({(uintptr_t)p,0xb8});put(p,0,(uintptr_t)0xc237a0);return 1;
}
extern "C" int iq4_f4_native_construct_observer_02(void *p,const char *name,uintptr_t q){
    assert(tid==1&&q==(uintptr_t)queue&&!native_observer&&strstr(name,"Policy79"));
    native_observer=p;regions.push_back({(uintptr_t)p,32});put(p,8,q);put(p,16,(uintptr_t)name);return 1;
}
extern "C" int iq4_f4_native_subscribe_02(void *p,uintptr_t e){
    assert(tid==1&&p==native_observer&&e==(uintptr_t)native_event);
    ++subscriptions157;void *head=queue+0x78,*node=registration+0x68;
    put(registration,8,e);put(registration,0x30,(uintptr_t)queue);put(registration,0x40,(uintptr_t)p);
    put(node,0,(uintptr_t)0xc23cb8);put(node,8,(uintptr_t)head);put(node,16,(uintptr_t)head);
    put(node,24,(uintptr_t)registration);put(head,8,(uintptr_t)node);put(head,16,(uintptr_t)node);return 1;
}
static unsigned unlocks157,lock_error157,unlock_error157;
extern "C" int iq4_f4_native_queue_lock_05(uintptr_t p){assert(tid==1&&p==0xf553c0);return ++locks!=lock_error157;}
extern "C" int iq4_f4_native_mutex_unlock_02(uintptr_t p,int *out){assert(tid==1&&p==0xf553c0);*out=++unlocks157==unlock_error157;return 1;}
extern "C" int iq4_f4_native_event_notify_02(void *p){assert(p==native_event);++posts;return 1;}
extern "C" void iq4_mode_test_frame_start_79(void *p){
    assert(p==frame_handler);++starts;if(throw_start)throw std::runtime_error("original start fixture");
    put(p,0x158,(uint32_t)1);
}
extern "C" void iq4_mode_test_bool_set_79(void *p,int value){
    if(p==cm+0x8c0){assert(value==0);++bool_sets;put(cm,0x980,(uint8_t)0);}
    else if(p==remote_group+0xe0){assert(value==0);++remote_clears;put(remote_group,0x1a0,(uint8_t)0);}
    else if(p==fa_group+0x980){assert(value==1);++fa_requests;put(fa_group,0xa40,(uint8_t)1);}
    else assert(!"unexpected native bool target");
    if(throw_bool_after_store)throw std::runtime_error("native notify after stored false");
}
extern "C" void iq4_mode_test_capture_event_79(void *p,void *e,uintptr_t original){
    assert(p==cm&&e==event&&(original==0x79cb08||original==0x12345));++cm_events;
    if(throw_cm)throw std::runtime_error("native CM delegate fixture");
    /* A node-ready notification can transition false -> ready and start in
     * this same native callback, without a separate Start event. */
    put(cm,0x8a8,(uint8_t)1);if(get<uint8_t>(cm,0x980))++cm_starts;
}
extern "C" const char *iq4_l10n_text_70(const char *s){
    static const struct {const char *en,*cn;} catalog[]={
#define L70(en,cn) {en,cn},
#include "../localization_70/catalog.def"
#undef L70
    };
    for(const auto &entry:catalog)if(!strcmp(s,entry.en))return zh?entry.cn:entry.en;
    assert(!"warning missing from actual translation catalog");return s;
}
extern "C" void iq4_mode_test_delegate_79(void *m,void*d,uintptr_t original){
    assert(m==manager);assert(original==0x4e28f8||original==0x12345);++delegates;
    if(throw_delegate)throw std::runtime_error("original show fixture");append(d);
}
extern "C" void iq4_mode_test_ui_call_79(uintptr_t fn,void*p,uintptr_t a,uintptr_t b,uintptr_t c){
    assert(tid==1);
    switch(fn){
    case 0x522788:
        assert(!a&&b==(uintptr_t)manager&&!message);++ui_ctors;message=p;
        regions.push_back({(uintptr_t)p,0x218});put(p,0,(uintptr_t)0xb9b598);
        put(p,0x80,(uintptr_t)0xb9b790);
        put(p,0xd8,(uintptr_t)message_panel);put(p,0xe0,(uintptr_t)message_label);
        put(p,0x100,(uintptr_t)message_footer);put(p,0xf8,(uintptr_t)button);
        bounds(p,0,0,800,480);bounds(message_panel,168,20,612,440);
        bounds(message_label,0,0,612,292,11);bounds(button,20,332,128,128);
        put(message_panel,0,(uintptr_t)0xb84aa0);put(message_label,0,(uintptr_t)0xb846f0);
        put(message_footer,0,(uintptr_t)0xb846f0);put(button,0,(uintptr_t)0xb8c7b0);
        put(message_footer,0x6f,(unsigned char)1);put(p,0x108,(unsigned char)'#');return;
    case 0x522f3c:case 0x522ffc:
        assert(p==message&&(int32_t)a==-1);++hidden;return;
    case 0x4ac6a0:
        assert(p==button&&b==0x100);observer=(void*)a;observer_tag=(unsigned)c;++binds;return;
    case 0x522e44:assert(p==message);text=(const char*)a;return;
    case 0x522ee8:assert(p==message&&a==0);put(p,0x108,(unsigned char)0);return;
    case 0x4ac144:assert(p==message_footer&&a==0);put(p,0x6f,(unsigned char)0);return;
    case 0x4ab984:
        assert(p==message_panel||p==message_label||p==button);
        put(p,0x30,(int32_t)a);put(p,0x34,(int32_t)b);put(p,0x44,(uint32_t)c);return;
    case 0x4e28f8:assert(p==manager&&a==(uintptr_t)message);++shows;append(message);return;
    case 0x4e1320:assert(p==message);++closes;remove(message);return;
    }assert(!"unexpected native UI call");
}
int main(int argc,char**argv){
    for(const auto &r:{Region{(uintptr_t)vm,sizeof vm},Region{(uintptr_t)sd,sizeof sd},
        Region{(uintptr_t)xqd,sizeof xqd},Region{(uintptr_t)manager,sizeof manager},
        Region{(uintptr_t)frame,sizeof frame},Region{(uintptr_t)dual,sizeof dual},
        Region{(uintptr_t)blackref,sizeof blackref},Region{(uintptr_t)popup,sizeof popup},
        Region{(uintptr_t)button,sizeof button},Region{(uintptr_t)event,sizeof event},
        Region{(uintptr_t)message_panel,sizeof message_panel},Region{(uintptr_t)message_label,sizeof message_label},
        Region{(uintptr_t)message_footer,sizeof message_footer},
        Region{(uintptr_t)queue,sizeof queue},Region{(uintptr_t)other_queue,sizeof other_queue},
        Region{(uintptr_t)registration,sizeof registration},Region{(uintptr_t)frame_handler,sizeof frame_handler},
        Region{(uintptr_t)cm,sizeof cm},Region{(uintptr_t)core,sizeof core},
        Region{(uintptr_t)dual_group,sizeof dual_group},Region{(uintptr_t)sensor_group,sizeof sensor_group},
        Region{(uintptr_t)sensor_mode,sizeof sensor_mode}})regions.push_back(r);
    put(vm,0,(uintptr_t)0xbbd068);put(vm,0x1c8,(uintptr_t)sd+8);put(vm,0x1c0,(uintptr_t)xqd+8);
    put(sd,0,(uintptr_t)0xbca228);put(xqd,0,(uintptr_t)0xbca228);
    sd[0x13f3]=4;xqd[0x13f3]=2;put(sd,0x468,(uintptr_t)0x9f18e0);put(xqd,0x468,(uintptr_t)0x9f18e0);
    put(manager,0,(uintptr_t)0xb8f358);empty_list(0x50);empty_list(0x78);
    put(queue,0,(uintptr_t)0xb91f48);put(queue,0x1c8,(uintptr_t)manager);put(manager,8,(uintptr_t)queue);
    put(queue,0x80,(uintptr_t)queue+0x78);put(queue,0x88,(uintptr_t)queue+0x78);
    put(other_queue,0,(uintptr_t)0xb91f48);put(other_queue,0x1c8,(uintptr_t)manager);
    put(frame_handler,0,(uintptr_t)0xd74a78);
    put(manager,0x790,(uintptr_t)core);put(core,0x2a0,(uintptr_t)dual_group);
    put(core,0x28,(uintptr_t)sensor_group);put(sensor_group,0xef0,(uintptr_t)sensor_mode);
    put(dual_group,0,(uintptr_t)0xbffb50);put(dual_group,0xe0,(uintptr_t)0x9f18e0);
    put(sensor_mode,0,(uintptr_t)0xbb33f8);put(sensor_mode,0xc0,(uint32_t)3);
    put(cm,0,(uintptr_t)0xd73008);put(cm,0x8c0,(uintptr_t)0x9f18e0);
    put(frame,0,(uintptr_t)0xba1d98);put(dual,0,(uintptr_t)0xba2608);
    put(blackref,0,(uintptr_t)0xbaf318);put(popup,0,(uintptr_t)0xb9aa00);
    unsigned plans=0;
    for(format=0;format!=3;++format)for(mode=0;mode!=6;++mode)for(presence=1;presence!=4;++presence){
        uint32_t f=99,p=99,m=99;reset_queries();
        assert(iq4_stock_storage_effective_output_79(&f,&p,&m)==1);
        assert(f==format&&p==presence&&m==mode);assert(iq4_stock_storage_jpeg_only_79()==(format==1));++plans;
    }
    /* Capture-format intent survives missing cards and route failures;
     * effective_output still refuses to invent a destination in these cases. */
    format=1;mode=0;presence=0;expect_unknown(1);presence=2;
    format=3;expect_unknown();format=1;mode=6;expect_unknown(1);mode=0;
    bound=0;expect_unknown(1);bound=1;pin_ok=0;expect_unknown();pin_ok=1;
    format_bound=0;expect_unknown();format_bound=1;
    for(flip=1;flip!=4;++flip){reads=0;uint32_t f=99,p=99,m=99;assert(!iq4_stock_storage_effective_output_79(&f,&p,&m));assert(f==99&&p==99&&m==99);}
    reset_queries();flip=1;assert(iq4_stock_storage_jpeg_only_79()==-1);
    for(unsigned failure:{1u,2u}){reset_queries();fail_format_read=failure;assert(iq4_stock_storage_jpeg_only_79()==-1);}
    reset_queries();throw_format=1;assert(iq4_stock_storage_jpeg_only_79()==-1);
    reset_queries();throw_getter=1;expect_unknown(1);throw_getter=0;
    put(xqd,0x468,(uintptr_t)1);expect_unknown(1);put(xqd,0x468,(uintptr_t)0x9f18e0);
    assert(!iq4_stock_storage_effective_output_79(nullptr,&presence,&mode));
    assert(iq4_capture_format_allowed_79(1));
    if (argc==2){
        const int k=*argv[1]-'0';
        if(!strcmp(argv[1],"lock1"))lock_error157=1;
        if(!strcmp(argv[1],"lock2"))lock_error157=2;
        if(!strcmp(argv[1],"unlock1"))unlock_error157=1;
        if(!strcmp(argv[1],"unlock2"))unlock_error157=2;
        if(k==5||k==6)event_failure157=(unsigned)k-4;
        unreadable_page157=k==1?(uintptr_t)message_label:k==2?0xb9b788:k==3?0xf553d0:k==4?(uintptr_t)registration+0x68:0;
        format=1; iq4_capture_mode_show_79(manager,frame,0x4e28f8);
        assert(!delegates&&!unreadable_page157&&!event_failure157);
        if(shows)tap();
        unsigned before=shows;
        iq4_capture_mode_show_79(manager,dual,0x4e28f8);
        assert(!delegates);unsigned user=shows-before;if(user)tap();
        format=0;iq4_capture_mode_show_79(manager,frame,0x4e28f8);assert(delegates==1);remove(frame);
        format_bound=0;iq4_capture_mode_show_79(manager,frame,0x4e28f8);assert(delegates==2);
        format_bound=1;format=1;
        before=shows;tid=2;iq4_capture_frame_start_79(frame_handler);
        assert(!starts&&!get<uint32_t>(frame_handler,0x158)&&shows==before);
        tid=1;if(posts)pump();
        unsigned worker=shows-before;if(worker)tap();
        remove(frame);assert(iq4_capture_format_allowed_79(1));
        format=0;iq4_capture_mode_show_79(manager,frame,0x4e28f8);
        tid=2;iq4_capture_frame_start_79(frame_handler);
        assert(starts==1&&get<uint32_t>(frame_handler,0x158)==1&&delegates==3);
        assert(user==1&&ui_ctors==1&&binds==1);
        const unsigned failed=lock_error157+unlock_error157;
        if(failed){
            assert(locks==failed&&unlocks157==failed-(lock_error157!=0));
            assert(subscriptions157==failed-1&&!posts&&!worker);
        }else assert(subscriptions157==1&&posts==1&&worker==1);
        return 0;
    }
    iq4_capture_mode_show_79(manager,frame,0x4e28f8);
    assert(!delegates&&ui_ctors==1&&shows==1&&hidden==2&&binds==1);
    assert(strstr(text,"IIQ")&&strstr(text,"Please select"));expect_layout();iq4_capture_mode_show_79(manager,dual,0x4e28f8);
    assert(!delegates&&ui_ctors==1&&shows==1);
    assert(!short_key(1)&&!short_key(2)&&!short_key(3));
    assert(!short_key(0,frame+0x80)&&closes==0);
    append(popup);assert(!short_key(0)&&closes==0);remove(popup);
    assert(short_key(0)==1&&closes==1);assert(!short_key(0)&&closes==1);
    zh=1;iq4_capture_mode_show_79(manager,dual,0x4e28f8);assert(shows==2&&strstr(text,"此模式"));expect_layout();tap();
    /* Original Black Ref/unknown dialogs, including their thrown exceptions,
     * stay on their native path even when only JPEG is requested. */
    iq4_capture_mode_show_79(manager,blackref,0x4e28f8);assert(delegates==1);remove(blackref);
    throw_delegate=1;try{iq4_capture_mode_show_79(manager,blackref,0x4e28f8);assert(false);}catch(const std::runtime_error&){}throw_delegate=0;assert(delegates==2);
    iq4_capture_mode_show_79(manager,dual,0x12345);assert(delegates==3);remove(dual);
    presence=0;iq4_capture_mode_show_79(manager,dual,0x4e28f8);assert(delegates==3);tap();presence=2;
    for(uint32_t f:{0u,2u}){
        format=f;iq4_capture_mode_show_79(manager,frame,0x4e28f8);append(popup);
        assert(!iq4_capture_format_allowed_79(1));assert(strstr(text,"退出RAW"));expect_layout();
        assert(iq4_capture_format_allowed_79(0)&&iq4_capture_format_allowed_79(2));tap();
        remove(popup);remove(frame);assert(iq4_capture_format_allowed_79(1));
        iq4_capture_mode_show_79(manager,dual,0x4e28f8);
        assert(!iq4_capture_format_allowed_79(1));tap();remove(dual);
    }
    zh=0;format=0;iq4_capture_mode_show_79(manager,frame,0x4e28f8);
    assert(!iq4_capture_format_allowed_79(1));assert(strstr(text,"Close the RAW"));expect_layout();tap();remove(frame);zh=1;
    /* A malformed list never authorizes switching a hidden active mode to
     * JPEG Only. Other formats and native Black Ref remain usable. */
    put(manager,0x80,(uintptr_t)0);assert(!iq4_capture_format_allowed_79(1));
    assert(iq4_capture_format_allowed_79(0)&&iq4_capture_format_allowed_79(2));empty_list(0x78);
    assert(!iq4_capture_format_allowed_79(3));
    for(void*page:{(void*)frame,(void*)dual}){
        iq4_capture_mode_show_79(manager,page,0x4e28f8);append(popup);
        unreadable_page157=(uintptr_t)page;
        assert(!iq4_capture_format_allowed_79(1)&&!unreadable_page157);tap();
        assert(!iq4_capture_format_allowed_79(1));tap();
        remove(popup);remove(page);assert(iq4_capture_format_allowed_79(1));
    }
    /* Opening with genuinely unknown format preserves factory behavior.
     * Once format is available, a worker Start must be refused before any
     * native sequence side effect and its warning marshalled onto the UI. */
    format=1;format_bound=0;iq4_capture_mode_show_79(manager,frame,0x4e28f8);format_bound=1;
    assert(native_event&&native_observer&&locks==2);unsigned before=shows;
    tid=2;put(frame_handler,0x158,(uint32_t)0);iq4_capture_frame_start_79(frame_handler);
    assert(starts==0&&posts==1&&shows==before&&get<uint32_t>(frame_handler,0x158)==0);
    pump();assert(shows==before);tid=1;current_queue=(uintptr_t)other_queue;
    pump();assert(shows==before);current_queue=(uintptr_t)queue;pump();assert(shows==before+1);tap();
    /* Repeated starts coalesce their UI warning and remain idle. */
    tid=2;iq4_capture_frame_start_79(frame_handler);iq4_capture_frame_start_79(frame_handler);
    assert(starts==0&&posts==3);tid=1;pump();pump();assert(shows==before+2);tap();remove(frame);
    for(uint32_t f:{0u,2u}){format=f;put(frame_handler,0x158,(uint32_t)0);
        iq4_capture_frame_start_79(frame_handler);assert(get<uint32_t>(frame_handler,0x158)==1);}
    assert(starts==2);format=1;presence=0;put(frame_handler,0x158,(uint32_t)0);
    iq4_capture_frame_start_79(frame_handler);assert(starts==2);pump();tap();presence=2;
    put(frame_handler,0x158,(uint32_t)1);iq4_capture_frame_start_79(frame_handler);assert(starts==3);
    put(frame_handler,0x158,(uint32_t)0);format=0;throw_start=1;
    try{iq4_capture_frame_start_79(frame_handler);assert(false);}catch(const std::runtime_error&){}throw_start=0;
    assert(starts==4);
    format=1;put(dual_group,0x1a0,(uint8_t)1);put(cm,0x980,(uint8_t)1);put(cm,0x8a8,(uint8_t)0);
    unsigned before_posts=posts;tid=2;iq4_capture_manager_event_79(cm,event,0x79cb08);
    assert(bool_sets==1&&cm_events==1&&cm_starts==0&&posts==before_posts+1);
    assert(get<uint8_t>(cm,0x980)==0&&get<uint8_t>(cm,0x8a8)==1);tid=1;pump();tap();
    /* All events, including a Black Ref/pool-ready event, keep the original
     * CM processing. A true CM start is blocked only for active native Dual. */
    for(unsigned kind=0;kind!=6;++kind){put(cm,0x980,(uint8_t)1);
        if(kind==0)put(dual_group,0x1a0,(uint8_t)0);
        if(kind==1)put(sensor_mode,0xc0,(uint32_t)0);
        if(kind==2)format=0;if(kind==3)format=2;if(kind==4)format_bound=0;
        iq4_capture_manager_event_79(cm,event,kind==5?0x12345:0x79cb08);
        assert(get<uint8_t>(cm,0x980)==1);put(dual_group,0x1a0,(uint8_t)1);
        put(sensor_mode,0xc0,(uint32_t)3);format=1;format_bound=1;
    }
    assert(bool_sets==1&&cm_events==7&&cm_starts==6);
    put(cm,0x980,(uint8_t)0);iq4_capture_manager_event_79(cm,event,0x79cb08);
    assert(bool_sets==1&&cm_events==8&&cm_starts==6);
    /* The native setter stores false before an observer notification can
     * throw; the original callback still runs and must not start capture. */
    put(cm,0x980,(uint8_t)1);throw_bool_after_store=1;
    iq4_capture_manager_event_79(cm,event,0x79cb08);throw_bool_after_store=0;
    assert(bool_sets==2&&cm_events==9&&cm_starts==6);pump();tap();
    format=0;throw_cm=1;try{iq4_capture_manager_event_79(cm,event,0x79cb08);assert(false);}catch(const std::runtime_error&){}throw_cm=0;
    assert(cm_events==10);
    /* Selected Always On (active or LV-paused) refuses entry before native
     * OnShow can change the sensor mode, independent of card/output format. */
    const unsigned saved_bool_sets=bool_sets,saved_starts=starts;
    unsigned standby_cases=0;
    for(standby_selection=1;standby_selection<=2;++standby_selection)
    for(zh=0;zh<=1;++zh)for(format=0;format<=2;++format)
    for(bound=0;bound<=1;++bound)for(void *dialog:{(void*)dual,(void*)frame}){
        const unsigned before_delegate=delegates,before_show=shows,selected=standby_selection;
        iq4_capture_mode_show_79(manager,dialog,0x4e28f8);
        assert(delegates==before_delegate&&shows==before_show+1&&standby_selection==selected);
        assert(strstr(text,zh?"总是待命":"Always On"));expect_layout();
        iq4_capture_mode_show_79(manager,dialog,0x4e28f8);
        assert(delegates==before_delegate&&shows==before_show+1);assert(short_key(0));++standby_cases;
    }
    assert(bool_sets==saved_bool_sets&&starts==saved_starts&&ui_ctors==1);
    standby_selection=1;bound=1;zh=0;format=0;
    unsigned prior=delegates;
    iq4_capture_mode_show_79(manager,blackref,0x4e28f8);remove(blackref);
    iq4_capture_mode_show_79(manager,popup,0x4e28f8);remove(popup);
    iq4_capture_mode_show_79(manager,dual,0x12345);remove(dual);
    assert(delegates==prior+3&&standby_selection==1);
    pin_ok=0;prior=shows;const unsigned kept=delegates;
    iq4_capture_mode_show_79(manager,dual,0x4e28f8);
    assert(shows==prior&&delegates==kept&&standby_selection==1);pin_ok=1;
    current_queue=(uintptr_t)other_queue;tid=2;
    iq4_capture_mode_show_79(manager,dual,0x4e28f8);
    assert(shows==prior&&delegates==kept&&standby_selection==1);
    current_queue=(uintptr_t)queue;tid=1;
    standby_selection=0;
    iq4_capture_mode_show_79(manager,dual,0x4e28f8);remove(dual);
    assert(delegates==kept+1);
    /* No card and no validated card route: the selected format still gates
     * both tools at entry and at native worker start. Black Ref and an
     * already-running Frame sequence keep their original dispatch. */
    unsigned no_card_cases=0;presence=0;bound=0;format_bound=1;reset_queries();
    for(format=0;format<=2;++format)for(zh=0;zh<=1;++zh){
        expect_unknown(format==1);
        for(void *dialog:{(void*)dual,(void*)frame}){
            const unsigned d=delegates,w=shows;
            iq4_capture_mode_show_79(manager,dialog,0x4e28f8);
            assert(delegates==d+(format!=1)&&shows==w+(format==1));
            if(format==1){assert(strstr(text,zh?"仅JPEG":"JPEG Only"));expect_layout();tap();}
            else remove(dialog);
            ++no_card_cases;
        }
        const unsigned d=delegates,w=shows;
        iq4_capture_mode_show_79(manager,blackref,0x4e28f8);
        assert(delegates==d+1&&shows==w);remove(blackref);++no_card_cases;
        const unsigned s=starts,p=posts;
        put(frame_handler,0x158,(uint32_t)0);tid=2;iq4_capture_frame_start_79(frame_handler);tid=1;
        assert(starts==s+(format!=1)&&posts==p+(format==1));
        assert(get<uint32_t>(frame_handler,0x158)==(format!=1));
        if(format==1){pump();tap();}++no_card_cases;
        const unsigned e=cm_events,c=cm_starts,b=bool_sets,posted=posts;
        put(dual_group,0x1a0,(uint8_t)1);put(sensor_mode,0xc0,(uint32_t)3);put(cm,0x980,(uint8_t)1);
        tid=2;iq4_capture_manager_event_79(cm,event,0x79cb08);tid=1;
        assert(cm_events==e+1&&cm_starts==c+(format!=1)&&bool_sets==b+(format==1));
        assert(posts==posted+(format==1)&&get<uint8_t>(cm,0x980)==(format!=1));
        if(format==1){pump();tap();}++no_card_cases;
        /* A maintenance event with no active native Dual must not have its
         * pending capture cleared merely because JPEG Only is selected. */
        const unsigned maintenance_events=cm_events,maintenance_starts=cm_starts,cleared=bool_sets;
        put(dual_group,0x1a0,(uint8_t)0);put(cm,0x980,(uint8_t)1);
        iq4_capture_manager_event_79(cm,event,0x79cb08);
        assert(cm_events==maintenance_events+1&&cm_starts==maintenance_starts+1&&bool_sets==cleared);
        ++no_card_cases;
    }
    /* Host transport fixtures below model input delivery only, not sensor
     * acquisition/RAW accumulation. The native helper/setup is also checked
     * independently against the original AArch64 instructions. */
    for(const auto&r:{Region{(uintptr_t)fa_group,sizeof fa_group},Region{(uintptr_t)remote_group,sizeof remote_group},
        Region{(uintptr_t)config_group,sizeof config_group},Region{(uintptr_t)raw_format,sizeof raw_format}})regions.push_back(r);
    put(fa_group,0,(uintptr_t)0xbf8660);
    const unsigned fa_offsets[]={8,0xe0,0x290,0x980};
    const uintptr_t fa_names[]={0xbf83e8,0xbf8400,0xbf8438,0xbf8510};
    for(unsigned k=0;k<4;++k){put(fa_group,fa_offsets[k],(uintptr_t)0x9f18e0);
        put(fa_group,fa_offsets[k]+8,(uintptr_t)0x9f1988);put(fa_group,fa_offsets[k]+0x10,fa_names[k]);}
    put(remote_group,0,(uintptr_t)0xbd5758);put(remote_group,0xe0,(uintptr_t)0x9f18e0);
    put(remote_group,0xe8,(uintptr_t)0x9f1988);put(remote_group,0xf0,(uintptr_t)0xbd4d58);
    put(frame,0x410,(uintptr_t)fa_group);put(core,0x38,(uintptr_t)config_group);
    put(config_group,0x658,(uintptr_t)raw_format);put(raw_format,0,(uintptr_t)0xbb3738);
    put(raw_format,8,(uintptr_t)0xbb37e0);put(raw_format,0x10,(uintptr_t)0xbb1338);
    format=0;format_bound=1;bound=1;presence=2;zh=0;put(dual_group,0x1a0,(uint8_t)0);
    put(raw_format,0xc0,(uint32_t)4);put(sensor_mode,0xc0,(uint32_t)0);
    // Main screen, before FA is opened: an ordinary remote shot stays ordinary.
    put(remote_group,0x1a0,(uint8_t)1);
    assert(iq4_capture_remote_value_123(remote_group+0xe0)==1&&!fa_requests&&!remote_clears);
    iq4_capture_mode_show_79(manager,frame,0x4e28f8);remove(frame);
    put(fa_group,0xc8,(uint8_t)1);put(fa_group,0x1a0,(uint8_t)0);
    // C1 CMD+K and the back 12pin remote both reach this same native input.
    for(unsigned transport=0;transport<2;++transport){
        const unsigned f=fa_requests,c=remote_clears;
        put(remote_group,0x1a0,(uint8_t)1);put(fa_group,0xa40,(uint8_t)0);
        tid=2;assert(iq4_capture_remote_value_123(remote_group+0xe0)==0);tid=1;
        assert(fa_requests==f+1&&remote_clears==c+1&&get<uint8_t>(fa_group,0xa40)==1);
        assert(!get<uint8_t>(remote_group,0x1a0));
        // A coalesced stale input sees false; it cannot request a second sequence.
        assert(iq4_capture_remote_value_123(remote_group+0xe0)==0&&fa_requests==f+1);
        // Once native setup has published InProgress, every individual frame
        // passes through, without restarting or clearing the native sequence.
        put(fa_group,0x1a0,(uint8_t)1);
        for(unsigned frame_no=0;frame_no<8;++frame_no){put(remote_group,0x1a0,(uint8_t)1);
            assert(iq4_capture_remote_value_123(remote_group+0xe0)==1);
            assert(fa_requests==f+1&&remote_clears==c+1);}
        put(fa_group,0x1a0,(uint8_t)0);put(fa_group,0xa40,(uint8_t)0);
    }
    // Native Close clears Active, regardless of remembered frame-count settings.
    put(fa_group,0xc8,(uint8_t)0);const unsigned saved_requests=fa_requests;
    assert(iq4_capture_remote_value_123(remote_group+0xe0)==1&&fa_requests==saved_requests);
    // Unknown identity, maintenance/foreign property and selected Always On
    // remain native. No capture-manager pending bit is touched by this bridge.
    put(fa_group,0xc8,(uint8_t)1);standby_selection=1;
    assert(iq4_capture_remote_value_123(remote_group+0xe0)==1);standby_selection=0;
    put(remote_group,0xf0,(uintptr_t)0);assert(iq4_capture_remote_value_123(remote_group+0xe0)==1);
    put(remote_group,0xf0,(uintptr_t)0xbd4d58);
    put(fa_group,0,(uintptr_t)0);assert(iq4_capture_remote_value_123(remote_group+0xe0)==1);
    put(fa_group,0,(uintptr_t)0xbf8660);pin_ok=0;
    assert(iq4_capture_remote_value_123(remote_group+0xe0)==1);pin_ok=1;
    const unsigned old_cm_sets=bool_sets;
    format=1;put(remote_group,0x1a0,(uint8_t)1);
    assert(iq4_capture_remote_value_123(remote_group+0xe0)==0&&fa_requests==saved_requests);
    pump();assert(strstr(text,"JPEG Only"));tap();assert(bool_sets==old_cm_sets);format=0;
    // A notify failure after storing false must not fall back to a normal shot.
    put(remote_group,0x1a0,(uint8_t)1);throw_bool_after_store=1;
    assert(iq4_capture_remote_value_123(remote_group+0xe0)==0&&!get<uint8_t>(remote_group,0x1a0));
    throw_bool_after_store=0;assert(fa_requests==saved_requests);pump();assert(strstr(text,"confirmed"));tap();
    // Sensor+ is refused before native Dual OnShow can change RAW format/op.
    put(fa_group,0xc8,(uint8_t)0);put(raw_format,0xc0,(uint32_t)5);
    put(sensor_mode,0xc0,(uint32_t)2);
    for(zh=0;zh<2;++zh){const unsigned d=delegates,w=shows;
        iq4_capture_mode_show_79(manager,dual,0x4e28f8);
        assert(delegates==d&&shows==w+1&&strstr(text,"Sensor+"));expect_layout();tap();
        assert(get<uint32_t>(raw_format,0xc0)==5&&get<uint32_t>(sensor_mode,0xc0)==2);
        // FA itself remains allowed with Sensor+; the guard is Dual-only.
        iq4_capture_mode_show_79(manager,frame,0x4e28f8);remove(frame);assert(delegates==d+1);
        iq4_capture_mode_show_79(manager,blackref,0x4e28f8);remove(blackref);assert(delegates==d+2);
    }
    for(unsigned raw=1;raw<=4;++raw){put(raw_format,0xc0,(uint32_t)raw);const unsigned d=delegates;
        iq4_capture_mode_show_79(manager,dual,0x4e28f8);remove(dual);assert(delegates==d+1);}
    // A tethered late format change is caught even when it also changed the
    // operation to Sensor+ (2), so testing only native operation3 is insufficient.
    zh=0;put(raw_format,0xc0,(uint32_t)5);put(dual_group,0x1a0,(uint8_t)1);
    put(remote_group,0x1a0,(uint8_t)1);const unsigned late_clears=remote_clears;
    tid=2;assert(iq4_capture_remote_value_123(remote_group+0xe0)==0);tid=1;
    assert(remote_clears==late_clears+1&&fa_requests==saved_requests);pump();assert(strstr(text,"Sensor+"));tap();
    // Ordinary Sensor+ and independent maintenance retain their original route.
    put(dual_group,0x1a0,(uint8_t)0);put(remote_group,0x1a0,(uint8_t)1);
    assert(iq4_capture_remote_value_123(remote_group+0xe0)==1);
    // Torn/unknown CaptureFormat is not falsely identified as Sensor+.
    for(unsigned kind=0;kind<3;++kind){const unsigned d=delegates;
        raw_reads=0;raw_flip=kind==0;throw_raw=kind==1;
        if(kind==2)put(raw_format,0x10,(uintptr_t)0);
        iq4_capture_mode_show_79(manager,dual,0x4e28f8);remove(dual);assert(delegates==d+1);
        raw_flip=throw_raw=0;put(raw_format,0x10,(uintptr_t)0xbb1338);
    }
    throw_getter=1;try{iq4_capture_remote_value_123(remote_group+0xe0);assert(false);}catch(const std::runtime_error&){}
    throw_getter=0;
    printf("PASS external FA routing: C1/12pin shared input, repeated/stale request, 8 internal-frame passthroughs each, main/closed/AlwaysOn/foreign/unknown preservation, JPEG Only, native notification failure; native Sensor+ enum5 Dual entry/late remote refusal and bilingual warning, no RAW format write\n");
    printf("PASS no-card output intent: %u bilingual entry/worker/Black Ref cases; stable format reads, unavailable/torn/exception intent remains unknown; actual card routing unchanged\n",no_card_cases);
    printf("PASS Always On entry guard: %u active/LV-paused/output/card/language cases; repeated taps, short dismissal, Original recovery, unknown/Black Ref delegates and failed warning pins\n",standby_cases);
    printf("PASS mode/output runtime: %u card/primary/archive/overflow plans; torn/unknown snapshots; native Frame/Dual mode and format gates; late-ready Frame idle start; Dual pending/node-ready consume gate; every CM event retained; safe native UI event warning; ordinary Black Ref dispatch and exceptions\n",plans);
    return 0;
}
