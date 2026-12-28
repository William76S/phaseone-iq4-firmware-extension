/* Host UI protocol fixture. No camera or firmware address is dereferenced. */
#define IQ4_MANUAL_WB_UI_HOST84
#include "ui.cpp"
#include "../../../analysis/firmware/manual_white_balance/ui/runtime_pin_grid_fix/linked_user_fixture.h"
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
static unsigned grid_constructs,gesture_calls,popup_constructs;
static bool bad_shortcut_pins;
static std::vector<void*> notified;
static bool current_ok=true,throw_append=false,bad_pins=false;
static unsigned bridge_failure;
static unsigned delay_label_variant_107=1;
static unsigned standby_image_variant_108=1;
static int get_result=1,apply_result=1,available_result=1,backend_status=1;
static int pick_result;static Iq4WbReadout88 pick_value={5355,-3};static uint32_t pick_origin=1;
static int32_t camera_k=5500,camera_t=-20,last_k,last_t;
static void *host_q,*host_m,*host_style,*host_font,*host_images;
static unsigned steppers,autosave_count,enum_reads;
static const Rect *last_clip;
static std::vector<Rect> painted;
static std::vector<Color> painted_inks;
struct Presentation {void *dto;uint32_t index;};
static std::vector<Presentation> presentations;
static void *make(size_t n) {void *p=calloc(1,n);assert(p);blocks.push_back({(uintptr_t)p,n});return p;}
static void memory(void *p,size_t off,uintptr_t v) {memcpy((char*)p+off,&v,8);}
static void u32(void *p,size_t off,uint32_t v) {memcpy((char*)p+off,&v,4);}
static uintptr_t at(void *p,size_t off=0) {uintptr_t v;memcpy(&v,(char*)p+off,8);return v;}
static uint32_t val32(void *p,size_t off) {uint32_t v;memcpy(&v,(char*)p+off,4);return v;}
extern "C" int ui84_host_read(uintptr_t p,void *out,size_t n) {
    for(const auto &b:blocks)if(p>=b.address&&p+n>=p&&p+n<=b.address+b.bytes) {memcpy(out,(void*)p,n);return 1;}
    /* This fixture comes from the final patched 7.0.12 User, not ui_pins.h.
     * The old all-stock pins rejected this registered show instruction. */
    if(p>=0x4e12c8&&p+n<=0x4e12c8+sizeof ui84_fixture_show_window) {
        unsigned char actual[sizeof ui84_fixture_show_window];memcpy(actual,ui84_fixture_show_window,sizeof actual);
        if(bridge_failure==1) {const unsigned char old[]={0x40,0x00,0x3f,0xd6};memcpy(actual+0x30,old,4);}
        if(bridge_failure==2)actual[0x30]^=1; /* Valid BL; incorrect registered target. */
        if(bridge_failure==3)actual[0x33]^=0x80; /* B instead of BL. */
        if(bridge_failure==4)actual[0x2f]^=1; /* A stock neighbour remains strict. */
        memcpy(out,actual+(p-0x4e12c8),n);return 1;
    }
    for(const auto &b:manual_wb_ui_pins84)if(p>=b.va&&p+n>=p&&p+n<=b.va+b.size) {
        memcpy(out,b.bytes+(p-b.va),n);
        if(p<=0x4ad4ec&&p+n>=0x4ad4f0&&delay_label_variant_107) {
            uint32_t code=0x14000000u|((uint32_t)((ui84_host_delay_label_target_107()-0x4ad4ec)/4)&0x03ffffffu);
            if(delay_label_variant_107==2)code^=1;
            if(delay_label_variant_107==3)code^=0x80000000u;
            memcpy((char*)out+(0x4ad4ec-p),&code,4);
            if(delay_label_variant_107==4)((char*)out)[0x4ad4ec-p-1]^=1;
        }
        if(p<=0x4addf0&&p+n>=0x4addf4&&standby_image_variant_108) {
            uint32_t code=0x14000000u|((uint32_t)((ui84_host_standby_image_target_108()-0x4addf0)/4)&0x03ffffffu);
            if(standby_image_variant_108==2)code^=1;
            if(standby_image_variant_108==3)code^=0x80000000u;
            memcpy((char*)out+(0x4addf0-p),&code,4);
            /* This hook is at the beginning of the64-byte pin chunk. Change
             * a following neighbour rather than underflowing this read. */
            if(standby_image_variant_108==4)((char*)out)[0x4addf0-p+4]^=1;
        }
        if(bad_pins&&p==manual_wb_ui_pins84[0].va)((char*)out)[0]^=1;return 1;}
    for(const auto&b:wb_shortcut_pins136)if(p>=b.va&&p+n>=p&&p+n<=b.va+b.size) {
        memcpy(out,b.bytes+p-b.va,n);if(bad_shortcut_pins&&p==wb_shortcut_pins136[0].va)((char*)out)[0]^=1;return 1;
    }
    return 0;
}
extern "C" uintptr_t ui84_host_delay_label_target_107(void) { return 0x1700100; }
extern "C" uintptr_t ui84_host_standby_image_target_108(void) { return 0x1700200; }
static void list_append(void *p,void *c) {
    const uintptr_t h=(uintptr_t)p+0x28;void *node=make(0x28);memory(node,0,0xb8f958);
    uintptr_t last=at(p,0x38);memory(node,8,h);memory(node,16,last);memory(node,24,(uintptr_t)c);
    memory((void*)last,8,(uintptr_t)node);memory(p,0x38,(uintptr_t)node);
}
extern "C" void ui84_host_append(void *p,void *c) {++stock_appends;if(throw_append)throw std::runtime_error("native append");list_append(p,c);}
extern "C" uint32_t iq4_extensions_installation_stage_02(void) {return stage;}
extern "C" int iq4_f4_native_current_02(uintptr_t *q) {if(!current_ok)return 0;*q=(uintptr_t)host_q;return 1;}
extern "C" int iq4_f4_menu_new_03(size_t n,void **p) {++allocations;if(fail_allocation==allocations)return 0;*p=make(n);return 1;}
extern "C" int iq4_f4_menu_ctor_03(uintptr_t f,void *p) {
    if(f==0x4e5744) {memory(p,0,0xb8f9b8);memory(p,0x18,0xb8faa0);memory(p,0x20,0xc22908);
        memory(p,0x28,0xc22960);memory(p,0x30,(uintptr_t)p+0x28);memory(p,0x38,(uintptr_t)p+0x28);}
    else if(f==0x4e9d30)memory(p,0,0xb90748);else return 0;
    return 1;
}
static void *reject_parent157;
static int reject_child157;
extern "C" int iq4_f4_menu_append_03(void *p,void *c) {
    ++own_appends;
    const bool fail=p==reject_parent157&&c==(abs(reject_child157)==1?trees[1].menu:trees[1].pick_menu);
    if(!fail||reject_child157<0)list_append(p,c);
    return !fail;
}
extern "C" void iq4_l10n_title_bind_70(void *p,uint32_t id) {u32(p,0x14,id);}
extern "C" const char *iq4_l10n_text_70(const char *s) {return s;}
extern "C" char *iq4_l10n_copy_70(char *out,int32_t n,const char *s) {if(n>0){size_t c=strlen(s);if(c>=(size_t)n)c=n-1;memcpy(out,s,c);out[c]=0;}return out;}
extern "C" char *iq4_l10n_literal_157(char *out,int32_t n,const char *s) {return iq4_l10n_copy_70(out,n,s);}
extern "C" int iq4_manual_wb_last_pick_88(Iq4WbReadout88 *out,uint32_t *origin) {if(pick_result==1){*out=pick_value;*origin=pick_origin;}return pick_result;}
extern "C" int iq4_manual_wb_get_84(int32_t *k,int32_t *t) {if(get_result==1){*k=camera_k;*t=camera_t;}return get_result;}
extern "C" int iq4_manual_wb_available_84(void) {return available_result;}
extern "C" int iq4_manual_wb_status_84(void) {return backend_status;}
extern "C" int iq4_manual_wb_apply_84(int32_t k,int32_t t) {++backend_applies;last_k=k;last_t=t;if(apply_result==1){camera_k=k;camera_t=t;}if(apply_result==2)backend_status=2;return apply_result;}
extern "C" int iq4_manual_wb_values_valid_84(const Iq4ManualWbValues84 *v) {return v&&v->kelvin>=2500&&v->kelvin<=10000&&v->kelvin%10==0&&v->tint_tenths>=-300&&v->tint_tenths<=300;}
extern "C" void ui84_host_numeric_ctor(void *p,const char *name,void *m,uint32_t id,void *a,bool b) {
    assert(!strcmp(name,"ManualWB84")&&m==host_m&&id==1260&&b);++constructs;
    memory(p,0,0xba5f60);memory(p,0xb0,(uintptr_t)m);memory(p,0xd8,(uintptr_t)make(0xa0));memory(p,0x108,(uintptr_t)a);void *title=make(0xa8);memory(p,0xe0,(uintptr_t)title);u32(title,0x88,id);
}
extern "C" void ui84_host_repeat(void*,uint32_t t1,int32_t s1,uint32_t t2,int32_t s2) {assert(t1==5&&s1==1&&t2==10&&s2==1);}
extern "C" void *ui84_host_style(void *m) {assert(m==host_m);return host_style;}
extern "C" void ui84_host_text_ctor(void *p,int32_t w,int32_t h,void *font,uint32_t a,uint32_t b) {assert(w==556&&h==100&&font==host_font&&a==1&&b==1);memory(p,0,0xb846f0);u32(p,0x38,w);u32(p,0x3c,h);u32(p,0x88,UINT32_MAX);}
extern "C" void ui84_host_text(void *p,const char *s) {memory(p,0x80,(uintptr_t)s);}
extern "C" void ui84_host_font_id(void *p,uint32_t id) {u32(p,0x9c,id);}
extern "C" void ui84_host_title_id(void *p,uint32_t id) {u32((void*)at(p,0xe0),0x88,id);}
extern "C" void ui84_host_title(void *p,const char *s) {
    assert(val32((void*)at(p,0xe0),0x88)==UINT32_MAX); // ID would override literal.
    assert(!strcmp(s,"Temperature")||!strcmp(s,"Tint"));memory((void*)at(p,0xe0),0x80,(uintptr_t)s);
}
extern "C" void ui84_host_stepper_ctor(void *p,int32_t w,int32_t h,void *q,uint32_t n,void *font,void *images) {
    assert(w==780&&h==100&&q==host_q&&n==4&&font==host_font&&images==host_images);++steppers;
    memory(p,0,0xb8c4a8);u32(p,0x38,w);u32(p,0x3c,h);memory(p,0x80,0xb8c620);memory(p,0x88,0xb8c648);
    void *center=make(0x80);memory(center,8,(uintptr_t)p);u32(center,0x30,112);u32(center,0x38,556);u32(center,0x3c,100);memory(p,0x90,(uintptr_t)center);
    for(unsigned i=0;i<2;++i) {void *button=make(0xc8);memory(button,8,(uintptr_t)p);u32(button,0x88,i?1383:1384);memory(p,0x98+8*i,(uintptr_t)button);}
}
extern "C" void ui84_host_stepper_repeat(void*,uint32_t t1,int32_t n1,uint32_t t2,int32_t n2) {assert(t1==5&&n1==1&&t2==10&&n2==1);}
extern "C" void ui84_host_autosave_ctor(void *p,void *raw,uint32_t id,const void *meta,uint32_t count,bool flag) {
    ++autosave_count;memory(p,0,0xbbb8c8);memory(p,8,(uintptr_t)raw);memory(p,0x10,(uintptr_t)meta);u32(p,0x18,count);u32(p,0x1c,id);u32(p,0x20,flag);
}
extern "C" uint32_t ui84_host_enum_get(void *raw) {++enum_reads;return val32(raw,0xc0);}
extern "C" void ui84_host_attach(void *p,void *c,int32_t x,int32_t y,uint32_t flags,int32_t inset) {assert(inset==0);memory(c,8,(uintptr_t)p);u32(c,0x30,x);u32(c,0x34,y);u32(c,0x44,flags);}
extern "C" void ui84_host_show(void *p) {
    ++shows;uintptr_t h=(uintptr_t)host_m+0x78;void *node=make(0x20);
    memory(node,8,h);memory(node,16,h);memory(node,24,(uintptr_t)p);memory(host_m,0x80,(uintptr_t)node);memory(host_m,0x88,(uintptr_t)node);
}
extern "C" void ui84_host_gesture(void*,void*) {++gesture_calls;}
extern "C" void ui84_host_gesture_mask(void*p,uint64_t mask) {memcpy((char*)p+0x72,&mask,8);}
extern "C" void ui84_host_popup_ctor(void*p,void*m,void*root,uint32_t width,bool modal) {
    assert(m==host_m&&!root&&width==750&&!modal);++popup_constructs;memory(p,0,0xb931b0);memory(p,0xb0,(uintptr_t)m);
}
extern "C" void ui84_host_popup_set(void*p,void*root) {memory(p,0x108,(uintptr_t)root);}
extern "C" void ui84_host_icon_update(void*) {++icon_updates;}
extern "C" uintptr_t ui84_host_capture_show_target(void) {return ui84_fixture_show_target;}
extern "C" uint32_t ui84_host_index(void *p) {for(auto v:presentations)if(v.dto==p)return v.index;assert(false);return 0;}
static void set_index(void *p,uint32_t index) {for(auto &v:presentations)if(v.dto==p){v.index=index;return;}assert(false);}
extern "C" Rect ui84_host_icon_draw(void*,void*,const Rect *d,const Rect*) {++stock_draws;return *d;}
extern "C" void ui84_host_fill(void*,const Rect *r,const Rect *clip,const Color *ink) {++fills;last_clip=clip;painted.push_back(*r);painted_inks.push_back(*ink);}
extern "C" void ui84_host_grid_ctor(void *p,void *dto,uint32_t index,void *s,void *map,bool secondary) {
    assert(s==host_style&&map==(void*)0xb91718);++grid_constructs;
    memory(p,0,0xb96820);memory(p,0x80,(uintptr_t)dto);u32(p,0x88,index);
    void *panel=make(0xa0),*child=make(0xa0),*label=make(0xa8);
    memory(panel,0,0xb84aa0);memory(panel,8,(uintptr_t)p);memory(p,0x90,(uintptr_t)panel);
    memory(child,0,0xb848f0);memory(child,8,(uintptr_t)panel);memory(p,0xa0,(uintptr_t)child);
    memory(p,0x98,(uintptr_t)label);memory(label,8,(uintptr_t)p);
    unsigned char mapping[11*8];assert(ui84_host_read(0xb91718,mapping,sizeof mapping));
    unsigned char metadata[9*24];assert(ui84_host_read(0xf51fb8,metadata,sizeof metadata));
    assert(index<9);uint32_t label_id;memcpy(&label_id,metadata+index*24,4);
    for(unsigned i=0;i<11;++i) {uint32_t id,image;memcpy(&id,mapping+8*i,4);memcpy(&image,mapping+8*i+4,4);
        if(id==label_id){u32(child,0x88,image);break;}}
    Color ink={255,224,224,224},background={255,32,32,32};
    memcpy((char*)child+0x8c,&ink,4);memcpy((char*)child+0x90,&background,4);
    if(secondary) {void *secondary_icon=make(0xa0);memory(secondary_icon,0,0xb848f0);u32(secondary_icon,0x88,0x26);
        memory(secondary_icon,8,(uintptr_t)panel);memory(p,0xa8,(uintptr_t)secondary_icon);}
}
extern "C" void ui84_host_notify(void *p) {++notifications;notified.push_back(p);}
static void setup() {
    host_q=make(0xa00);host_m=make(0x858);host_style=make(0x200);host_font=make(8);host_images=make(8);
    memory(host_m,0x58,(uintptr_t)host_m+0x50);memory(host_m,0x60,(uintptr_t)host_m+0x50);
    memory(host_q,0,0xb91f48);memory(host_q,0x1c8,(uintptr_t)host_m);memory(host_m,0,0xb8f358);memory(host_m,8,(uintptr_t)host_q);
    memory(host_m,0x80,(uintptr_t)host_m+0x78);memory(host_m,0x88,(uintptr_t)host_m+0x78);memory(host_style,0x10,(uintptr_t)host_font);memory(host_style,8,(uintptr_t)host_images);
}
static void *property() {void *p=make(0x48);memory(p,0,0xbbb8c8);memory(p,8,(uintptr_t)make(0x100));
    memory(p,0x10,0xf51fb8);u32(p,0x18,9);u32(p,0x1c,107);presentations.push_back({p,8});return p;}
static void *parent(void **original) {
    void *p=make(0x118);assert(iq4_f4_menu_ctor_03(0x4e5744,p));u32(p,0x14,107);
    void *first=make(0x48);memory(first,0,0xb8fd40);memory(first,0x18,(uintptr_t)property());list_append(p,first);
    /* Both constructors append WB then Pick autosave before the hooked third
     * Pick autosave as leaf. Its DTO is a different native setting. */
    void *second=make(0x48);memory(second,0,0xb8fd40);memory(second,0x18,(uintptr_t)make(0x48));list_append(p,second);
    *original=make(0x48);memory(*original,0,0xb8fd40);memory(*original,0x18,(uintptr_t)make(0x48));return p;
}
static unsigned children(void *p) {unsigned n=0;uintptr_t node=at(p,0x30),head=(uintptr_t)p+0x28;
    while(node!=head&&n<8){++n;node=at((void*)node,8);}assert(node==head);return n;}
static std::string text_value(void *p,bool name=false) {char b[128];uintptr_t table=at(p);auto f=(char*(*)(void*,char*,int32_t))at((void*)table,name?0x18:0x20);f(p,b,sizeof b);return b;}
static uint32_t action(void *p) {return ((uint32_t(*)(void*))at((void*)at(p),0x50))(p);}
static void close_dialogs() {memory(host_m,0x80,(uintptr_t)host_m+0x78);memory(host_m,0x88,(uintptr_t)host_m+0x78);}
static void numeric_step(unsigned axis,int32_t amount) {assert(numeric[axis].dialog);void *a=(void*)at(numeric[axis].dialog,0x108);auto f=(void(*)(void*,int32_t))at((void*)at(a),0x60);f(a,amount);}
static void picker_protocol() {
    void *dto=make(0x48),*raw=make(0xe0);
    iq4_manual_wb_autosave_ctor_86(dto,raw,125,(void*)0xf54490,3,false);
    assert(autosave_count==1&&val32(dto,0x18)==2&&at(dto,8)==(uintptr_t)raw);
    assert(val32(dto,0x1c)==125&&at(dto,0x10)==0xf54490);
    for(unsigned v=0;v<10;++v) {u32(raw,0xc0,v);assert(iq4_manual_wb_picker_target_86(raw)==(v==7?0:v));assert(val32(raw,0xc0)==v);}
    assert(enum_reads==10); // Read only, no C1/C2 migration or native setters.
    iq4_manual_wb_autosave_ctor_86(dto,raw,107,(void*)0xf51fb8,9,false);
    assert(val32(dto,0x18)==9); // WB mode list still contains Manual.
}
static void protocol() {
    picker_protocol();
    void *o0,*o1;void *p0=parent(&o0),*p1=parent(&o1);
    iq4_manual_wb_append_lv_84(p0,o0);iq4_manual_wb_append_iq_84(p1,o1);
    assert(stock_appends==2&&own_appends==38&&trees[0].menu&&trees[1].menu&&trees[0].menu!=trees[1].menu);
    assert(children(p0)==5&&children(p1)==5); /* Three native rows, Manual and last-pick readout. */
    assert(at((void*)at(p0,0x38),0x18)==(uintptr_t)trees[0].pick_menu);
    assert(val32(trees[0].menu,0x14)==1260&&text_value(trees[0].menu,true)=="Manual");
    assert(trees[0].pick_menu!=trees[1].pick_menu&&val32(trees[0].pick_menu,0x14)==1261);
    assert(text_value(trees[0].pick_menu,true)=="Pick: Get current values");
    assert(text_value(trees[0].pick_menu)=="No sample yet");
    assert(text_value(trees[0].pick_items[PickTemperature])=="--");
    pick_result=1;
    assert(text_value(trees[1].pick_items[PickTemperature])=="5355 K");
    assert(text_value(trees[0].pick_items[PickTint])=="-0.3");
    assert(text_value(trees[1].pick_items[PickSource])=="Live View");
    assert(text_value(trees[1].pick_items[PickStatus])=="Approximate values");
    for(auto &tree:trees)if(tree.ready)for(void *item:tree.pick_items)assert(action(item)==0);
    assert(!backend_applies&&!shows);pick_origin=2;
    assert(text_value(trees[0].pick_items[PickSource])=="Playback");
    pick_result=-4;assert(text_value(trees[0].pick_menu)=="Unavailable");
    assert(text_value(trees[1].pick_items[PickTemperature])=="--");pick_result=0;
    assert(text_value(trees[0].menu)=="Edit values");assert(backend_applies==0);
    assert(text_value(trees[1].items[Temperature])=="5500 K"&&text_value(trees[0].items[Tint])=="-2.0");
    assert(action(trees[0].items[Temperature])==0&&shows==1&&constructs==1);
    assert(backend_applies==0&&at(numeric[0].label,0x80)==(uintptr_t)numeric[0].value);
    assert(steppers==1&&val32(numeric[0].label,0x9c)==5); // Font 0 cannot draw.
    assert(val32(numeric[0].label,0x88)==UINT32_MAX&&val32(numeric[0].label,0x44)==15);
    assert(at(numeric[0].label,8)==at(numeric[0].control,0x90));
    assert(at(numeric[0].control,8)==at(numeric[0].dialog,0xd8));
    assert(val32(numeric[0].control,0x30)==10&&val32(numeric[0].control,0x34)==140);
    auto up=(void(*)(void*,int32_t))at((void*)at(numeric[0].control),0x158);
    auto down=(void(*)(void*,int32_t))at((void*)at(numeric[0].control),0x160);
    up(numeric[0].control,1);assert(draft.kelvin==5600&&backend_applies==0);
    down(numeric[0].control,1);assert(draft.kelvin==5500);
    down(numeric[0].control,INT32_MIN);assert(draft.kelvin==5500);
    numeric_step(0,1);assert(draft.kelvin==5600&&backend_applies==0);
    memory(host_m,0x58,(uintptr_t)host_q);
    up(numeric[0].control,1);numeric_step(0,1);assert(draft.kelvin==5600);
    memory(host_m,0x58,(uintptr_t)host_m+0x50);memory(host_m,0xc8,(uintptr_t)host_q);
    up(numeric[0].control,1);numeric_step(0,1);assert(draft.kelvin==5600);
    memory(host_m,0xc8,0);
    assert(text_value(trees[1].items[Temperature])=="5600 K");
    numeric_step(0,INT32_MAX);assert(draft.kelvin==10000);numeric_step(0,INT32_MIN);assert(draft.kelvin==2500);
    const auto before=blocks.size();action(trees[0].items[Temperature]);assert(shows==1&&blocks.size()==before);close_dialogs();
    up(numeric[0].control,1);numeric_step(0,1);assert(draft.kelvin==2500);
    action(trees[1].items[Tint]);numeric_step(1,INT32_MAX);assert(draft.tint_tenths==300);numeric_step(1,INT32_MIN);assert(draft.tint_tenths==-300);
    up(numeric[0].control,1);assert(draft.kelvin==2500);
    numeric_step(1,1);assert(draft.tint_tenths==-290&&backend_applies==0);
    close_dialogs();numeric_step(1,1);assert(draft.tint_tenths==-290);
    action(trees[1].items[Apply]);assert(backend_applies==1&&last_k==2500&&last_t==-290);
    assert(text_value(trees[0].items[Apply])=="Applied");
    // Both native entry trees share choices, but never share owned widgets.
    for(unsigned a=0;a<StepAxes;++a) {
        assert(trees[0].step_axes[a]!=trees[1].step_axes[a]);
        assert(children(trees[0].step_axes[a])==3);
        assert(text_value(trees[1].step_items[a][2])=="Selected");
    }
    assert(children(trees[0].menu)==5&&children(trees[0].step_menu)==2);
    assert(val32(trees[0].step_menu,0x14)==1262);
    assert(val32(trees[0].step_axes[0],0x14)==1263&&val32(trees[1].step_axes[1],0x14)==1264);
    const auto before_step_applies=backend_applies;
    for(unsigned a=0;a<StepAxes;++a)for(unsigned c=0;c<StepChoices;++c) {
        const auto old=draft;
        assert(action(trees[0].step_items[a][c])==1);
        assert(draft.kelvin==old.kelvin&&draft.tint_tenths==old.tint_tenths);
        assert(text_value(trees[1].step_items[a][c])=="Selected");
        draft={5500,0};draft_dirty=1;status=Edit;
        action(trees[0].items[a]);
        numeric_step(a,1);
        assert(a==0?draft.kelvin==5500+step_values[a][c]:draft.tint_tenths==step_values[a][c]);
        numeric_step(a,-2);
        assert(a==0?draft.kelvin==5500-step_values[a][c]:draft.tint_tenths==-step_values[a][c]);
        if(a==1&&c==0)assert(text_value(trees[1].items[Tint])=="-0.1");
        numeric_step(a,INT32_MAX);
        assert(a==0?draft.kelvin==10000:draft.tint_tenths==300);
        numeric_step(a,INT32_MIN);
        assert(a==0?draft.kelvin==2500:draft.tint_tenths==-300);
        close_dialogs();
    }
    assert(backend_applies==before_step_applies);
    // Swapping increment does not snap a 5510 K / -0.1 draft to a coarse grid.
    draft={5510,-1};draft_dirty=1;status=Applying;
    assert(action(trees[0].step_items[0][0])==0&&selected_step[0]==2);
    status=Edit;current_ok=false;
    assert(action(trees[0].step_items[0][0])==0&&selected_step[0]==2);
    current_ok=true;action(trees[0].step_items[0][0]);
    assert(draft.kelvin==5510&&draft.tint_tenths==-1&&selected_step[0]==0);
    selected_step[0]=selected_step[1]=2;draft={2500,-290};
    apply_result=IQ4_MANUAL_WB_RATE_BACKEND84;action(trees[0].items[Apply]);assert(backend_applies==2);
    assert(text_value(trees[0].menu)=="Could not apply white balance");
    const auto count=backend_applies;current_ok=false;action(trees[1].items[Apply]);numeric_step(1,1);assert(backend_applies==count&&draft.tint_tenths==-290);current_ok=true;
    unsigned app=own_appends;iq4_manual_wb_append_lv_84(p0,o0);assert(stock_appends==3&&own_appends==app);
    throw_append=true;bool threw=false;try{iq4_manual_wb_append_iq_84(p1,o1);}catch(const std::runtime_error&){threw=true;}assert(threw);throw_append=false;
    for(int failure:{-1,-2,-3,-5,-8,-9}){
        draft_dirty=0;get_result=failure;available_result=1;
        assert(!refresh_draft()&&!draft_dirty&&!draft_valid&&status==Unavailable);
        action(trees[0].items[Apply]);assert(backend_applies==count&&!draft_dirty);
    }
    draft_dirty=0;get_result=-4;available_result=1;assert(refresh_draft()&&draft_dirty&&draft.kelvin==5000&&draft.tint_tenths==0&&status==Edit);assert(backend_applies==count);
    draft_dirty=0;available_result=-4;assert(!refresh_draft()&&!draft_valid&&status==Unavailable);action(trees[0].items[Temperature]);assert(backend_applies==count);
    draft_dirty=0;get_result=1;available_result=1;assert(refresh_draft());
    draft.kelvin=5001;draft_valid=1;draft_dirty=1;
    action(trees[0].items[Apply]);assert(backend_applies==count&&status==Failed);
    draft_dirty=0;assert(refresh_draft());
    apply_result=IQ4_MANUAL_WB_PENDING84;action(trees[0].items[Apply]);assert(backend_applies==count+1&&status==Applying);
    backend_status=IQ4_MANUAL_WB_POLL_UNAVAILABLE157;
    assert(text_value(trees[1].items[Apply])=="Applying..."&&!enabled(trees[0].items[Apply]));
    action(trees[1].items[Apply]);assert(backend_applies==count+1&&status==Applying);
    backend_status=IQ4_MANUAL_WB_PENDING84;
    assert(text_value(trees[1].items[Apply])=="Applying...");
    assert(((uint32_t(*)(void*))at((void*)at(trees[0].items[Apply]),0x60))(trees[0].items[Apply])==0);
    const auto pending_k=draft.kelvin,pending_t=draft.tint_tenths;const auto pending_shows=shows;
    action(trees[1].items[Apply]);action(trees[0].items[Temperature]);numeric_step(0,1);
    assert(backend_applies==count+1&&shows==pending_shows&&draft.kelvin==pending_k&&draft.tint_tenths==pending_t);
    current_ok=false;iq4_manual_wb_refresh_ui_84();assert(status==Applying&&notifications==0);current_ok=true;
    iq4_manual_wb_refresh_ui_84();assert(status==Applying&&notifications==2);
    backend_status=1;camera_k=last_k;camera_t=last_t;iq4_manual_wb_refresh_ui_84();assert(status==Applied&&notifications==4);
    assert(notified[0]==(char*)trees[0].menu+0x60&&notified[1]==(char*)trees[1].menu+0x60);
    assert(text_value(trees[0].menu)=="Applied");
    camera_k=6000;camera_t=50;assert(refresh_draft()&&status==Edit&&draft.kelvin==6000&&draft.tint_tenths==50);
    draft={5000,0};draft_dirty=1;status=Applying;backend_status=1;
    poll_result();assert(status==Edit&&!draft_dirty&&draft.kelvin==6000&&draft.tint_tenths==50);
    action(trees[1].items[Apply]);assert(status==Applying);backend_status=-8;iq4_manual_wb_refresh_ui_84();
    assert(status==Failed&&text_value(trees[1].items[Apply])=="Could not apply white balance"&&notifications==6);
}
static void icon_protocol() {
    void *control=make(0xd0),*child=make(0xa0),*dto=property();memory(control,0,0xb86c20);memory(control,0xb8,(uintptr_t)dto);memory(control,0xc8,(uintptr_t)child);
    memory(child,0,0xb848f0);memory(child,8,(uintptr_t)control);Color ink={255,224,224,224};memcpy((char*)child+0x8c,&ink,4);
    *((char*)child+0x40)=1;
    iq4_manual_wb_icon_init_84(control);assert(icon_updates==1&&at(child)==(uintptr_t)&icon_table[2]);
    for(unsigned i=0;i<46;++i)if(i!=2+0xa0/8){uintptr_t original;assert(ui84_host_read(0xb848e0+8*i,&original,8));assert(icon_table[i]==original);}
    Rect d={0xb73b98,10,20,40,40},c={0xb73b98,12,22,36,36};
    auto draw=(Rect(*)(void*,void*,const Rect*,const Rect*))at((void*)at(child),0xa0);
    auto out=draw(child,nullptr,&d,&c);assert(out.width==40&&fills==29&&last_clip==&c&&stock_draws==0);
    for(const auto &colour:painted_inks)assert(colour.alpha==255&&colour.r==224&&colour.g==224&&colour.b==224);
    for(const auto &r:painted)assert(r.vtable==0xb73b98&&r.x>=d.x&&r.y>=d.y&&r.x+r.width<=d.x+d.width&&r.y+r.height<=d.y+d.height);
    for(uint32_t index=0;index<9;++index)if(index!=8){set_index(dto,index);draw(child,nullptr,&d,&c);}
    assert(stock_draws==8);set_index(dto,8);current_ok=false;draw(child,nullptr,&d,&c);assert(stock_draws==9);current_ok=true;
    void *foreign=make(0xd0),*foreign_child=make(0xa0);memory(foreign,0,0xb86c20);memory(foreign,0xb8,(uintptr_t)property());u32((void*)at(foreign,0xb8),0x1c,108);memory(foreign,0xc8,(uintptr_t)foreign_child);memory(foreign_child,0,0xb848f0);
    iq4_manual_wb_icon_init_84(foreign);assert(icon_updates==2&&at(foreign_child)==0xb848f0);
}
static void grid_protocol() {
    void *dto=property();set_index(dto,0); /* K cell exists even when WB is Auto. */
    void *c3=nullptr;
    for(uint32_t index=0;index<9;++index) {
        void *cell=make(0xb0);iq4_manual_wb_grid_ctor_84(cell,dto,index,host_style,(void*)0xb91718,true);
        void *child=(void*)at(cell,0xa0);
        assert(at(cell)==(index==8?(uintptr_t)&shortcut_grid_table136[2]:0xb96820)&&val32(cell,0x88)==index&&at(cell,0x80)==(uintptr_t)dto);
        assert(at(child,8)==at(cell,0x90)&&at((void*)at(child,8),8)==(uintptr_t)cell);
        assert(at((void*)at(cell,0xa8))==0xb848f0); /* Native secondary indicator untouched. */
        assert(at((void*)at(cell,0x98),8)==(uintptr_t)cell); /* Name label remains native. */
        if(index==8){c3=cell;assert(at(child)==(uintptr_t)&icon_table[2]&&val32(child,0x88)==0x2a7);}
        else assert(at(child)==0xb848f0);
    }
    assert(grid_constructs==9&&c3&&backend_applies>0);
    void *child=(void*)at(c3,0xa0);auto draw=(Rect(*)(void*,void*,const Rect*,const Rect*))at((void*)at(child),0xa0);
    Rect d={0xb73b98,10,20,80,80},clip={0xb73b98,12,22,76,76};
    painted.clear();painted_inks.clear();unsigned previous=fills,stock=stock_draws,applies=backend_applies;
    Rect result=draw(child,nullptr,&d,&clip);
    assert(result.width==80&&fills==previous+30&&stock_draws==stock&&backend_applies==applies);
    assert(painted[0].width==d.width&&painted[0].height==d.height&&painted_inks[0].r==32);
    for(unsigned i=1;i<painted.size();++i)assert(painted_inks[i].r==224&&painted[i].x>=d.x&&painted[i].y>=d.y);
    assert(last_clip==&clip);
    *((char*)child+0x9c)=1;*((char*)child+0x9d)=0;previous=fills;
    result=draw(child,nullptr,&d,&clip);assert(!result.width&&!result.height&&fills==previous&&stock_draws==stock);
    *((char*)child+0x9d)=1;*((char*)child+0x40)=1;
    draw(child,nullptr,&d,&clip);assert(fills==previous+29&&stock_draws==stock);
    u32(c3,0x88,7);draw(child,nullptr,&d,&clip);assert(stock_draws==++stock);u32(c3,0x88,8);
    u32(child,0x88,0x2a6);draw(child,nullptr,&d,&clip);assert(stock_draws==++stock);u32(child,0x88,0x2a7);
    memory((void*)at(c3,0x90),8,0);draw(child,nullptr,&d,&clip);assert(stock_draws==++stock);
    void *foreign=property();u32(foreign,0x1c,108);void *cell=make(0xb0);
    iq4_manual_wb_grid_ctor_84(cell,foreign,8,host_style,(void*)0xb91718,false);
    assert(grid_constructs==10&&at((void*)at(cell,0xa0))==0xb848f0&&backend_applies==applies);
}
static void shortcut_protocol(bool rejected=false,bool allocation_failure=false) {
    bad_shortcut_pins=rejected;
    void*dto=property(),*control=make(0xd0),*child=make(0xa0);
    memory(control,0,0xb86c20);memory(control,0xb8,(uintptr_t)dto);memory(control,0xc8,(uintptr_t)child);
    memory(child,0,0xb848f0);memory(child,8,(uintptr_t)control);
    void*observer=make(24);memory(control,0x60,(uintptr_t)observer);u32(control,0x68,987);
    iq4_manual_wb_icon_init_84(control);assert(!backend_applies);
    if(rejected){assert(at(control)==0xb86c20&&at(child)==(uintptr_t)&icon_table[2]);return;}
    assert(at(control)==(uintptr_t)&shortcut_control_table136[2]);
    for(unsigned i=0;i<55;++i)if(i!=2+0x108/8&&i!=2+0x120/8){uintptr_t v;assert(ui84_host_read(0xb86c10+8*i,&v,8)&&v==shortcut_control_table136[i]);}
    auto dispatch=(void(*)(void*,void*))at((void*)at(control),0x108);
    auto mask=(void(*)(void*,uint64_t))at((void*)at(control),0x120);
    mask(control,0x101);uint64_t accepted=0;memcpy(&accepted,(char*)control+0x72,8);assert(accepted==0x100000101ULL);
    assert(at(control,0x60)==(uintptr_t)observer&&val32(control,0x68)==987);
    void*event=make(16),*session=make(0xc8);memory(event,8,(uintptr_t)session);u32(session,0xc4,123);
    u32(event,0,1);dispatch(control,event);assert(gesture_calls==1&&!shows);
    u32(event,0,32);set_index(dto,0);dispatch(control,event);assert(gesture_calls==2&&!shows);
    set_index(dto,8);current_ok=false;dispatch(control,event);assert(gesture_calls==3&&!shows);current_ok=true;
    if(allocation_failure)fail_allocation=allocations+1;
    dispatch(control,event);
    if(allocation_failure){assert(!shows&&!backend_applies);const auto n=allocations;dispatch(control,event);assert(allocations==n);return;}
    assert(shows==1&&popup_constructs==1&&trees[ShortcutTree].ready&&at(shortcut_popup136,0x108)==(uintptr_t)trees[ShortcutTree].menu);
    assert(!trees[0].ready&&!trees[1].ready&&!backend_applies); // Cold shortcut needs no earlier menu visit.
    dispatch(control,event);assert(shows==1);close_dialogs();dispatch(control,event);assert(shows==1); // Repeat of same hold never reopens.
    u32(session,0xc4,124);dispatch(control,event);assert(shows==2&&popup_constructs==1);close_dialogs();
    void*cell=make(0xb0);set_index(dto,0);iq4_manual_wb_grid_ctor_84(cell,dto,8,host_style,(void*)0xb91718,false);
    auto grid=(void(*)(void*,void*))at((void*)at(cell),0x108);
    grid(cell,event);assert(shows==3&&!backend_applies);close_dialogs();
    u32(event,0,1);grid(cell,event);assert(gesture_calls==4);u32(event,0,32);
    void*o,*p=parent(&o);iq4_manual_wb_append_lv_84(p,o);
    assert(trees[0].menu!=trees[ShortcutTree].menu&&trees[0].items[Restore]!=trees[ShortcutTree].items[Restore]);
    draft={7300,-17};draft_valid=draft_dirty=1;status=Edit;selected_step[0]=0;selected_step[1]=1;
    assert(text_value(trees[ShortcutTree].items[Restore],true)=="Restore to default");
    action(trees[ShortcutTree].items[Restore]);assert(draft.kelvin==5000&&draft.tint_tenths==0&&draft_dirty&&status==Edit&&!backend_applies);
    assert(selected_step[0]==0&&selected_step[1]==1&&camera_k==5500&&camera_t==-20);
    assert(text_value(trees[0].items[Temperature])=="5000 K"&&text_value(trees[0].items[Tint])=="0.0");
    action(trees[0].items[Apply]);assert(backend_applies==1&&last_k==5000&&last_t==0);
    draft={6800,33};draft_dirty=1;status=Applying;backend_status=2;
    action(trees[ShortcutTree].items[Restore]);assert(draft.kelvin==6800&&draft.tint_tenths==33&&backend_applies==1);
    status=Edit;current_ok=false;action(trees[ShortcutTree].items[Restore]);assert(draft.kelvin==6800&&backend_applies==1);current_ok=true;
    puts("PASS WB shortcuts: native taps/other presets, cold K hold, shared drafts, repeated holds, observer/mask preservation, reset draft only, pending and thread guards");
}
static void shortcut_isolation157(unsigned fail){
    void *o0,*o1;void *p0=parent(&o0),*p1=parent(&o1);
    iq4_manual_wb_append_lv_84(p0,o0);iq4_manual_wb_append_iq_84(p1,o1);
    assert(trees[0].ready&&trees[1].ready);
    assert(enabled(trees[0].items[Apply])&&enabled(trees[1].items[Apply]));
    void*dto=property(),*control=make(0xd0),*child=make(0xa0);
    memory(control,0,0xb86c20);memory(control,0xb8,(uintptr_t)dto);memory(control,0xc8,(uintptr_t)child);
    memory(child,0,0xb848f0);memory(child,8,(uintptr_t)control);
    iq4_manual_wb_icon_init_84(control);
    auto dispatch=(void(*)(void*,void*))at((void*)at(control),0x108);
    void*event=make(16),*session=make(0xc8);memory(event,8,(uintptr_t)session);u32(session,0xc4,123);
    u32(event,0,32);
    unsigned n=allocations;
    if(fail)fail_allocation=n+fail;
    dispatch(control,event);
    assert(!backend_applies);assert(!shortcut_building136);
    if(fail&&fail<=15)assert(!shows&&gesture_calls==1);else {assert(shows==1&&!gesture_calls);close_dialogs();}
    fail_allocation=0;
    unsigned lv=enabled(trees[0].items[Apply]),iq=enabled(trees[1].items[Apply]);
    action(trees[0].items[Apply]);action(trees[1].items[Apply]);
    assert(trees[0].ready&&trees[1].ready&&lv&&iq&&backend_applies==2&&!trees[ShortcutTree].pick_menu);
    assert(allocations-n==(fail&&fail<=15?fail:15));
    if(fail&&fail<=15) {
        unsigned previous=allocations;
        dispatch(control,event);
        assert(allocations==previous&&gesture_calls==2);
    }
}
int main(int argc,char **argv) {
    setup();
    const unsigned char old_show[]={0x40,0x00,0x3f,0xd6};
    assert(memcmp(ui84_fixture_show_window+0x30,old_show,4)!=0);
    if(argc>1) {
        if(!strncmp(argv[1],"attach-",7)){
            void *o0,*o1;void *p0=parent(&o0),*p1=parent(&o1);
            iq4_manual_wb_append_lv_84(p0,o0);
            reject_parent157=p1;reject_child157=atoi(argv[1]+7);
            const bool editor=abs(reject_child157)==1;
            iq4_manual_wb_append_iq_84(p1,o1);
            assert(trees[0].ready&&trees[1].ready==!editor&&trees[1].blocked==editor);
            const unsigned before=own_appends;
            void *o;void *p=parent(&o);iq4_manual_wb_append_iq_84(p,o);
            assert(before==own_appends&&children(p)==3&&stock_appends==3);
            assert(enabled(trees[0].items[Apply])&&!!enabled(trees[1].items[Apply])==!editor);
            action(trees[0].items[Apply]);assert(backend_applies==1);
            if(editor){action(trees[1].items[Apply]);assert(backend_applies==1);}
            assert(shortcut_open136());
            for(auto b:blocks)free((void*)b.address);
            return 0;
        }
        if(!strcmp(argv[1],"uncertain")||!strcmp(argv[1],"uncertain-async")){
            void *o0,*o1;void *p0=parent(&o0),*p1=parent(&o1);
            iq4_manual_wb_append_lv_84(p0,o0);iq4_manual_wb_append_iq_84(p1,o1);
            action(trees[0].items[Restore]);
            const bool pending=!strcmp(argv[1],"uncertain-async");
            apply_result=pending?IQ4_MANUAL_WB_PENDING84:IQ4_MANUAL_WB_UNKNOWN_BACKEND84;
            action(trees[0].items[Apply]);
            if(pending){assert(status==Applying);backend_status=IQ4_MANUAL_WB_UNKNOWN_BACKEND84;}
            for(unsigned i=0;i<2;++i){
                auto &t=trees[i];assert(text_value(t.menu)=="Restart required");
                for(void *row:t.items){assert(!enabled(row));action(row);}
                assert(text_value(t.items[Apply])=="Restart required"&&!step_enabled(t.step_items[0][0]));
            }
            assert(backend_applies==1&&!shows&&trees[0].ready&&trees[1].ready);
            for(auto b:blocks)free((void*)b.address);
            return 0;
        }
        if(!strncmp(argv[1],"popup-fault-",12)){
            shortcut_isolation157((unsigned)atoi(argv[1]+12));
            for(auto b:blocks)free((void*)b.address);
            return 0;
        }
        if(!strncmp(argv[1],"shortcuts",9)) {
            shortcut_protocol(!strcmp(argv[1],"shortcuts-pins"),!strcmp(argv[1],"shortcuts-allocation"));
            for(auto b:blocks)free((void*)b.address);return 0;
        }
        void *o,*p=parent(&o);
        if(!strncmp(argv[1],"standby-image-",14)) {
            if(!strcmp(argv[1],"standby-image-stock"))standby_image_variant_108=0;
            else if(!strcmp(argv[1],"standby-image-linked"))standby_image_variant_108=1;
            else if(!strcmp(argv[1],"standby-image-target"))standby_image_variant_108=2;
            else if(!strcmp(argv[1],"standby-image-kind"))standby_image_variant_108=3;
            else if(!strcmp(argv[1],"standby-image-neighbor"))standby_image_variant_108=4;
            else return 2;
            iq4_manual_wb_append_lv_84(p,o);
            assert(stock_appends==1&&backend_applies==0);
            assert((trees[0].parent==p)==(standby_image_variant_108<2));
            assert((own_appends!=0)==(standby_image_variant_108<2));
            puts("Manual WB exact standby-image hook compatibility passed");
            for(auto b:blocks)free((void*)b.address);return 0;
        }
        if(!strncmp(argv[1],"delay-label-",12)) {
            if(!strcmp(argv[1],"delay-label-stock"))delay_label_variant_107=0;
            else if(!strcmp(argv[1],"delay-label-linked"))delay_label_variant_107=1;
            else if(!strcmp(argv[1],"delay-label-target"))delay_label_variant_107=2;
            else if(!strcmp(argv[1],"delay-label-kind"))delay_label_variant_107=3;
            else if(!strcmp(argv[1],"delay-label-neighbor"))delay_label_variant_107=4;
            else return 2;
            iq4_manual_wb_append_lv_84(p,o);
            assert(stock_appends==1&&backend_applies==0);
            assert((trees[0].parent==p)==(delay_label_variant_107<2));
            assert((own_appends!=0)==(delay_label_variant_107<2));
            puts("Manual WB exact delay-label hook compatibility passed");
            for(auto b:blocks)free((void*)b.address);return 0;
        }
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
        else if(!strcmp(argv[1],"bridge-stock"))bridge_failure=1;
        else if(!strcmp(argv[1],"bridge-wrong"))bridge_failure=2;
        else if(!strcmp(argv[1],"bridge-kind"))bridge_failure=3;
        else if(!strcmp(argv[1],"show-neighbor"))bridge_failure=4;
        else if(!strcmp(argv[1],"allocation"))fail_allocation=1;
        else if(!strcmp(argv[1],"foreign"))u32(p,0x14,108);
        else if(!strcmp(argv[1],"legacy-list-layout"))memory(p,0x28,at(p,0x30));
        else if(!strcmp(argv[1],"dto-old-id-offset")) {void *first=(void*)at((void*)at(p,0x30),0x18),*dto=(void*)at(first,0x18);
            u32(dto,0x18,107);u32(dto,0x1c,0);}
        else if(!strcmp(argv[1],"manager-uninitialized"))memory(host_q,0x1c8,0);
        else if(!strcmp(argv[1],"manager-wrong-back"))memory(host_m,8,(uintptr_t)host_m);
        else if(!strcmp(argv[1],"thread"))current_ok=false;
        else if(!strcmp(argv[1],"stage"))stage=99;
        else return 2;
        iq4_manual_wb_append_lv_84(p,o);assert(stock_appends==1&&own_appends==0&&trees[0].parent==nullptr&&backend_applies==0);
        if(bad_pins||bridge_failure||!current_ok||stage!=100||!at(host_q,0x1c8)||at(host_m,8)!=(uintptr_t)host_q) {
            void *dto=property(),*control=make(0xd0),*child=make(0xa0),*cell=make(0xb0);
            memory(control,0,0xb86c20);memory(control,0xb8,(uintptr_t)dto);memory(control,0xc8,(uintptr_t)child);
            memory(child,0,0xb848f0);memory(child,8,(uintptr_t)control);
            iq4_manual_wb_icon_init_84(control);assert(icon_updates==1&&at(child)==0xb848f0);
            iq4_manual_wb_grid_ctor_84(cell,dto,8,host_style,(void*)0xb91718,true);
            assert(grid_constructs==1&&at((void*)at(cell,0xa0))==0xb848f0&&backend_applies==0);
            if(bridge_failure==2){uint32_t actual;assert(ui84_host_read(0x4e12f8,&actual,4));
                assert((actual&0xfc000000u)==0x94000000u&&!show_bridge());}
        }
    } else {assert(show_bridge());protocol();icon_protocol();grid_protocol();}
    puts("Manual WB UI host protocol passed");for(auto b:blocks)free((void*)b.address);return 0;
}
