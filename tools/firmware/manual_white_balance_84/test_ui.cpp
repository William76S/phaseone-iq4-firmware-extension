/* Host UI protocol fixture. No camera or firmware address is dereferenced. */
#define IQ4_MANUAL_WB_UI_HOST84
#include "ui.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdexcept>
#include <vector>
#include <string>
#include <algorithm>

struct Block { uintptr_t address; size_t bytes; };
static std::vector<Block> blocks;
static unsigned stock_appends,own_appends,shows,constructs,backend_applies,icon_updates,stock_draws,fills;
static unsigned allocations,fail_allocation,stage=100,notifications;
static std::vector<void*> notified;
static bool current_ok=true,throw_append=false,bad_pins=false;
static int get_result=1,apply_result=1,available_result=1,backend_status=1;
static int32_t camera_k=5500,camera_t=-2,last_k,last_t;
static void *host_q,*host_m,*host_style,*host_font;
static const Rect *last_clip;
static std::vector<Rect> painted;
static void *make(size_t n) {void *p=calloc(1,n);assert(p);blocks.push_back({(uintptr_t)p,n});return p;}
static void memory(void *p,size_t off,uintptr_t v) {memcpy((char*)p+off,&v,8);}
static void u32(void *p,size_t off,uint32_t v) {memcpy((char*)p+off,&v,4);}
static uintptr_t at(void *p,size_t off=0) {uintptr_t v;memcpy(&v,(char*)p+off,8);return v;}
static uint32_t val32(void *p,size_t off) {uint32_t v;memcpy(&v,(char*)p+off,4);return v;}
extern "C" int ui84_host_read(uintptr_t p,void *out,size_t n) {
    for(const auto &b:blocks)if(p>=b.address&&p+n>=p&&p+n<=b.address+b.bytes) {memcpy(out,(void*)p,n);return 1;}
    for(const auto &b:manual_wb_ui_pins84)if(p>=b.va&&p+n>=p&&p+n<=b.va+b.size) {
        memcpy(out,b.bytes+(p-b.va),n);if(bad_pins&&p==manual_wb_ui_pins84[0].va)((char*)out)[0]^=1;return 1;}
    return 0;
}
static void list_append(void *p,void *c) {
    const uintptr_t h=(uintptr_t)p+0x28;void *node=make(0x20);memory(node,0,0xb8f958);
    uintptr_t last=at(p,0x38);memory(node,8,h);memory(node,16,last);memory(node,24,(uintptr_t)c);
    memory((void*)last,8,(uintptr_t)node);memory(p,0x38,(uintptr_t)node);
}
extern "C" void ui84_host_append(void *p,void *c) {++stock_appends;if(throw_append)throw std::runtime_error("native append");list_append(p,c);}
extern "C" uint32_t iq4_extensions_installation_stage_02(void) {return stage;}
extern "C" int iq4_f4_native_current_02(uintptr_t *q) {if(!current_ok)return 0;*q=(uintptr_t)host_q;return 1;}
extern "C" int iq4_f4_menu_new_03(size_t n,void **p) {++allocations;if(fail_allocation==allocations)return 0;*p=make(n);return 1;}
extern "C" int iq4_f4_menu_ctor_03(uintptr_t f,void *p) {
    if(f==0x4e5744) {memory(p,0,0xb8f9b8);memory(p,0x28,0xc22960);memory(p,0x30,(uintptr_t)p+0x28);memory(p,0x38,(uintptr_t)p+0x28);}
    else if(f==0x4e9d30)memory(p,0,0xb90748);else return 0;
    return 1;
}
extern "C" int iq4_f4_menu_append_03(void *p,void *c) {++own_appends;list_append(p,c);return 1;}
extern "C" void iq4_l10n_title_bind_70(void *p,uint32_t id) {u32(p,0x14,id);}
extern "C" const char *iq4_l10n_text_70(const char *s) {return s;}
extern "C" char *iq4_l10n_copy_70(char *out,int32_t n,const char *s) {if(n>0){size_t c=strlen(s);if(c>=(size_t)n)c=n-1;memcpy(out,s,c);out[c]=0;}return out;}
extern "C" int iq4_manual_wb_get_84(int32_t *k,int32_t *t) {if(get_result==1){*k=camera_k;*t=camera_t;}return get_result;}
extern "C" int iq4_manual_wb_available_84(void) {return available_result;}
extern "C" int iq4_manual_wb_status_84(void) {return backend_status;}
extern "C" int iq4_manual_wb_apply_84(int32_t k,int32_t t) {++backend_applies;last_k=k;last_t=t;if(apply_result==1){camera_k=k;camera_t=t;}if(apply_result==2)backend_status=2;return apply_result;}
extern "C" int iq4_manual_wb_values_valid_84(const Iq4ManualWbValues84 *v) {return v&&v->kelvin>=2500&&v->kelvin<=10000&&v->kelvin%100==0&&v->tint>=-30&&v->tint<=30;}
extern "C" void ui84_host_numeric_ctor(void *p,const char *name,void *m,uint32_t id,void *a,bool b) {
    assert(!strcmp(name,"ManualWB84")&&m==host_m&&id==1260&&b);++constructs;
    memory(p,0,0xba5f60);memory(p,0xb0,(uintptr_t)m);memory(p,0xd8,(uintptr_t)make(0xa0));memory(p,0x108,(uintptr_t)a);
}
extern "C" void ui84_host_repeat(void*,uint32_t t1,int32_t s1,uint32_t t2,int32_t s2) {assert(t1==5&&s1==1&&t2==10&&s2==1);}
extern "C" void *ui84_host_style(void *m) {assert(m==host_m);return host_style;}
extern "C" void ui84_host_text_ctor(void *p,int32_t w,int32_t h,void *font,uint32_t a,uint32_t b) {assert(w==10&&h==80&&font==host_font&&a==1&&b==1);memory(p,0,0xb846f0);}
extern "C" void ui84_host_text(void *p,const char *s) {memory(p,0x80,(uintptr_t)s);}
extern "C" void ui84_host_title(void*,const char *s) {assert(!strcmp(s,"Temperature")||!strcmp(s,"Tint"));}
extern "C" void ui84_host_attach(void *p,void *c,int32_t x,int32_t y,uint32_t flags,int32_t inset) {assert(x==0&&y==100&&flags==3&&inset==20);memory(c,8,(uintptr_t)p);}
extern "C" void ui84_host_show(void *p) {
    ++shows;uintptr_t h=(uintptr_t)host_m+0x78;void *node=make(0x20);
    memory(node,8,h);memory(node,16,h);memory(node,24,(uintptr_t)p);memory(host_m,0x80,(uintptr_t)node);memory(host_m,0x88,(uintptr_t)node);
}
extern "C" void ui84_host_icon_update(void*) {++icon_updates;}
extern "C" uint32_t ui84_host_index(void *p) {return val32(p,0x60);}
extern "C" Rect ui84_host_icon_draw(void*,void*,const Rect *d,const Rect*) {++stock_draws;return *d;}
extern "C" void ui84_host_fill(void*,const Rect *r,const Rect *clip,const Color *ink) {assert(ink->alpha==255&&ink->r==224);++fills;last_clip=clip;painted.push_back(*r);}
extern "C" void ui84_host_notify(void *p) {++notifications;notified.push_back(p);}
static void setup() {
    host_q=make(0x200);host_m=make(0x200);host_style=make(0x200);host_font=make(8);
    memory(host_q,0,0xb91f48);memory(host_q,0x1c8,(uintptr_t)host_m);memory(host_m,0,0xb8f358);memory(host_m,8,(uintptr_t)host_q);
    memory(host_m,0x80,(uintptr_t)host_m+0x78);memory(host_m,0x88,(uintptr_t)host_m+0x78);memory(host_style,0x10,(uintptr_t)host_font);
}
static void *property() {void *p=make(0x80);memory(p,0,0xbbb8c8);memory(p,0x10,0xf51fb8);u32(p,0x18,9);u32(p,0x1c,107);u32(p,0x60,8);return p;}
static void *parent(void **original) {
    void *p=make(0x118);assert(iq4_f4_menu_ctor_03(0x4e5744,p));u32(p,0x14,107);
    void *first=make(0x48);memory(first,0,0xb8fd40);memory(first,0x18,(uintptr_t)property());list_append(p,first);
    *original=make(0x48);memory(*original,0,0xb8fd40);return p;
}
static std::string text_value(void *p,bool name=false) {char b[128];uintptr_t table=at(p);auto f=(char*(*)(void*,char*,int32_t))at((void*)table,name?0x18:0x20);f(p,b,sizeof b);return b;}
static uint32_t action(void *p) {return ((uint32_t(*)(void*))at((void*)at(p),0x50))(p);}
static void close_dialogs() {memory(host_m,0x80,(uintptr_t)host_m+0x78);memory(host_m,0x88,(uintptr_t)host_m+0x78);}
static void numeric_step(unsigned axis,int32_t amount) {assert(numeric[axis].dialog);void *a=(void*)at(numeric[axis].dialog,0x108);auto f=(void(*)(void*,int32_t))at((void*)at(a),0x60);f(a,amount);}
static void protocol() {
    void *o0,*o1;void *p0=parent(&o0),*p1=parent(&o1);
    iq4_manual_wb_append_lv_84(p0,o0);iq4_manual_wb_append_iq_84(p1,o1);
    assert(stock_appends==2&&own_appends==8&&trees[0].menu&&trees[1].menu&&trees[0].menu!=trees[1].menu);
    assert(val32(trees[0].menu,0x14)==1260&&text_value(trees[0].menu,true)=="Manual");
    assert(text_value(trees[0].menu)=="Edit values");assert(backend_applies==0);
    assert(text_value(trees[1].items[Temperature])=="5500 K"&&text_value(trees[0].items[Tint])=="-2");
    assert(action(trees[0].items[Temperature])==0&&shows==1&&constructs==1);
    assert(backend_applies==0&&at(numeric[0].label,0x80)==(uintptr_t)numeric[0].value);
    numeric_step(0,1);assert(draft.kelvin==5600&&backend_applies==0);
    assert(text_value(trees[1].items[Temperature])=="5600 K");
    numeric_step(0,INT32_MAX);assert(draft.kelvin==10000);numeric_step(0,INT32_MIN);assert(draft.kelvin==2500);
    const auto before=blocks.size();action(trees[0].items[Temperature]);assert(shows==1&&blocks.size()==before);close_dialogs();
    action(trees[1].items[Tint]);numeric_step(1,INT32_MAX);assert(draft.tint==30);numeric_step(1,INT32_MIN);assert(draft.tint==-30);close_dialogs();
    numeric_step(1,1);assert(draft.tint==-29&&backend_applies==0);
    action(trees[1].items[Apply]);assert(backend_applies==1&&last_k==2500&&last_t==-29);
    assert(text_value(trees[0].items[Apply])=="Applied");
    apply_result=IQ4_MANUAL_WB_RATE_BACKEND84;action(trees[0].items[Apply]);assert(backend_applies==2);
    assert(text_value(trees[0].menu)=="Could not apply white balance");
    const auto count=backend_applies;current_ok=false;action(trees[1].items[Apply]);numeric_step(1,1);assert(backend_applies==count&&draft.tint==-29);current_ok=true;
    unsigned app=own_appends;iq4_manual_wb_append_lv_84(p0,o0);assert(stock_appends==3&&own_appends==app);
    throw_append=true;bool threw=false;try{iq4_manual_wb_append_iq_84(p1,o1);}catch(const std::runtime_error&){threw=true;}assert(threw);throw_append=false;
    draft_dirty=0;get_result=-4;available_result=1;assert(refresh_draft()&&draft_dirty&&draft.kelvin==5000&&draft.tint==0&&status==Edit);assert(backend_applies==count);
    draft_dirty=0;available_result=-4;assert(!refresh_draft()&&!draft_valid&&status==Unavailable);action(trees[0].items[Temperature]);assert(backend_applies==count);
    draft_dirty=0;get_result=1;available_result=1;assert(refresh_draft());
    draft.kelvin=5001;draft_valid=1;draft_dirty=1;
    action(trees[0].items[Apply]);assert(backend_applies==count&&status==Failed);
    draft_dirty=0;assert(refresh_draft());
    apply_result=IQ4_MANUAL_WB_PENDING84;action(trees[0].items[Apply]);assert(backend_applies==count+1&&status==Applying);
    assert(text_value(trees[1].items[Apply])=="Applying...");
    assert(((uint32_t(*)(void*))at((void*)at(trees[0].items[Apply]),0x60))(trees[0].items[Apply])==0);
    const auto pending_k=draft.kelvin,pending_t=draft.tint;const auto pending_shows=shows;
    action(trees[1].items[Apply]);action(trees[0].items[Temperature]);numeric_step(0,1);
    assert(backend_applies==count+1&&shows==pending_shows&&draft.kelvin==pending_k&&draft.tint==pending_t);
    current_ok=false;iq4_manual_wb_refresh_ui_84();assert(status==Applying&&notifications==0);current_ok=true;
    iq4_manual_wb_refresh_ui_84();assert(status==Applying&&notifications==2);
    backend_status=1;camera_k=last_k;camera_t=last_t;iq4_manual_wb_refresh_ui_84();assert(status==Applied&&notifications==4);
    assert(notified[0]==(char*)trees[0].menu+0x60&&notified[1]==(char*)trees[1].menu+0x60);
    assert(text_value(trees[0].menu)=="Applied");
    action(trees[1].items[Apply]);assert(status==Applying);backend_status=-8;iq4_manual_wb_refresh_ui_84();
    assert(status==Failed&&text_value(trees[1].items[Apply])=="Could not apply white balance"&&notifications==6);
}
static void icon_protocol() {
    void *control=make(0xd0),*child=make(0xa0),*dto=property();memory(control,0,0xb86c20);memory(control,0xb8,(uintptr_t)dto);memory(control,0xc8,(uintptr_t)child);
    memory(child,0,0xb848f0);memory(child,8,(uintptr_t)control);Color ink={255,224,224,224};memcpy((char*)child+0x8c,&ink,4);
    iq4_manual_wb_icon_init_84(control);assert(icon_updates==1&&at(child)==(uintptr_t)&icon_table[2]);
    for(unsigned i=0;i<46;++i)if(i!=2+0xa0/8){uintptr_t original;assert(ui84_host_read(0xb848e0+8*i,&original,8));assert(icon_table[i]==original);}
    Rect d={0xb73b98,10,20,40,40},c={0xb73b98,12,22,36,36};
    auto draw=(Rect(*)(void*,void*,const Rect*,const Rect*))at((void*)at(child),0xa0);
    auto out=draw(child,nullptr,&d,&c);assert(out.width==40&&fills==29&&last_clip==&c&&stock_draws==0);
    for(const auto &r:painted)assert(r.vtable==0xb73b98&&r.x>=d.x&&r.y>=d.y&&r.x+r.width<=d.x+d.width&&r.y+r.height<=d.y+d.height);
    for(uint32_t index=0;index<9;++index)if(index!=8){u32(dto,0x60,index);draw(child,nullptr,&d,&c);}
    assert(stock_draws==8);u32(dto,0x60,8);current_ok=false;draw(child,nullptr,&d,&c);assert(stock_draws==9);current_ok=true;
    void *foreign=make(0xd0),*foreign_child=make(0xa0);memory(foreign,0,0xb86c20);memory(foreign,0xb8,(uintptr_t)property());u32((void*)at(foreign,0xb8),0x1c,108);memory(foreign,0xc8,(uintptr_t)foreign_child);memory(foreign_child,0,0xb848f0);
    iq4_manual_wb_icon_init_84(foreign);assert(icon_updates==2&&at(foreign_child)==0xb848f0);
}
int main(int argc,char **argv) {
    setup();
    if(argc>1) {
        void *o,*p=parent(&o);
        if(!strcmp(argv[1],"numeric-allocation")) {
            iq4_manual_wb_append_lv_84(p,o);assert(trees[0].parent==p&&refresh_draft());
            fail_allocation=allocations+2;action(trees[0].items[Temperature]);
            assert(numeric[0].blocked&&status==Unavailable&&backend_applies==0&&shows==0);
            assert(text_value(trees[0].items[Temperature])=="Unavailable");
            assert(((uint32_t(*)(void*))at((void*)at(trees[0].items[Temperature]),0x60))(trees[0].items[Temperature])==0);
            const auto count=allocations;action(trees[0].items[Temperature]);assert(allocations==count);
            puts("Manual WB UI host numeric allocation failure passed");for(auto b:blocks)free((void*)b.address);return 0;
        }
        if(!strcmp(argv[1],"pins"))bad_pins=true;
        else if(!strcmp(argv[1],"allocation"))fail_allocation=1;
        else if(!strcmp(argv[1],"foreign"))u32(p,0x14,108);
        else if(!strcmp(argv[1],"thread"))current_ok=false;
        else if(!strcmp(argv[1],"stage"))stage=99;
        else return 2;
        iq4_manual_wb_append_lv_84(p,o);assert(stock_appends==1&&own_appends==0&&trees[0].parent==nullptr&&backend_applies==0);
    } else {protocol();icon_protocol();}
    puts("Manual WB UI host protocol passed");for(auto b:blocks)free((void*)b.address);return 0;
}
