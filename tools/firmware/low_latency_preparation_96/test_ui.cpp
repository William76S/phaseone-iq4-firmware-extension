/* Host native-menu protocol fixture: no firmware/device address is executed. */
#define IQ4_STANDBY_UI_HOST96
#include "ui.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdexcept>
#include <vector>

struct Block {uintptr_t address;size_t size;};
static std::vector<Block> blocks;
static void *host_queue,*host_manager;
static unsigned stock_appends,extension_appends,allocations,fail_allocation,stage=100;
static unsigned backend_mode,backend_writes;
static iq4_standby_diagnostics96 diagnostic_sample;
static Iq4StandbyTrace99 trace_samples[IQ4_TRACE99_KIND_COUNT];
extern "C" int iq4_standby_trace_prepare_99(){return 1;}
extern "C" int iq4_standby_trace_available_99(){return 1;}
extern "C" int iq4_standby_diagnostics_96(iq4_standby_diagnostics96 *out){*out=diagnostic_sample;return 1;}
extern "C" int iq4_standby_trace_snapshot_99(unsigned k,Iq4StandbyTrace99 *out){if(k>=IQ4_TRACE99_KIND_COUNT)return 0;*out=trace_samples[k];return 1;}
static bool bad_pin,bad_branch,no_thread,throw_original,reject_mode;
static void *make(size_t n) {void *p=calloc(1,n);assert(p);blocks.push_back({(uintptr_t)p,n});return p;}
static void memory(void *p,size_t o,uintptr_t v) {memcpy((char*)p+o,&v,8);}
static uintptr_t value(void *p,size_t o=0) {uintptr_t v;memcpy(&v,(char*)p+o,8);return v;}
static void u32(void *p,size_t o,uint32_t v) {memcpy((char*)p+o,&v,4);}
static uint32_t value32(void *p,size_t o) {uint32_t v;memcpy(&v,(char*)p+o,4);return v;}
extern "C" int ui96_host_read(uintptr_t p,void *out,size_t n) {
    for(const auto &b:blocks)if(p>=b.address&&p+n>=p&&p+n<=b.address+b.size) {
        memcpy(out,(void*)p,n);return 1;
    }
    if(p==0x4f30b0&&n==4) {
        uint32_t instruction=0x94000000u|((0xa00000u-0x4f30b0u)/4u);
        if(bad_branch)++instruction;
        memcpy(out,&instruction,4);return 1;
    }
    for(const auto &b:standby_ui_pins96)if(p>=b.va&&p+n>=p&&p+n<=b.va+b.size) {
        memcpy(out,b.bytes+p-b.va,n);
        if(bad_pin&&p==standby_ui_pins96[0].va)((unsigned char*)out)[0]^=1;
        return 1;
    }
    return 0;
}
static void list_append(void *p,void *c) {
    const uintptr_t head=(uintptr_t)p+0x28,last=value(p,0x38);
    void *node=make(0x28);memory(node,0,0xb8f958);memory(node,8,head);
    memory(node,16,last);memory(node,24,(uintptr_t)c);
    memory((void*)last,8,(uintptr_t)node);memory(p,0x38,(uintptr_t)node);
}
extern "C" void ui96_host_append(void *p,void *c) {
    ++stock_appends;if(throw_original)throw std::runtime_error("original append");
    list_append(p,c);
}
extern "C" int iq4_f4_menu_new_03(size_t n,void **p) {
    if(++allocations==fail_allocation)return 0;*p=make(n);return 1;
}
extern "C" int iq4_f4_menu_ctor_03(uintptr_t ctor,void *p) {
    if(ctor==0x4e5744) {
        memory(p,0,0xb8f9b8);memory(p,0x18,0xb8faa0);memory(p,0x20,0xc22908);
        memory(p,0x28,0xc22960);memory(p,0x30,(uintptr_t)p+0x28);memory(p,0x38,(uintptr_t)p+0x28);
    } else if(ctor==0x4e9d30)memory(p,0,0xb90748);else return 0;
    return 1;
}
extern "C" int iq4_f4_menu_append_03(void *p,void *c) {++extension_appends;list_append(p,c);return 1;}
extern "C" uint32_t iq4_extensions_installation_stage_02(void) {return stage;}
extern "C" int iq4_f4_native_current_02(uintptr_t *q) {
    if(no_thread)return 0;*q=(uintptr_t)host_queue;return 1;
}
extern "C" void iq4_l10n_title_bind_70(void *p,uint32_t title) {u32(p,0x14,title);}
extern "C" char *iq4_l10n_copy_70(char *b,int32_t n,const char *s) {
    if(n>0) {size_t bytes=strlen(s);if(bytes>=(size_t)n)bytes=n-1;memcpy(b,s,bytes);b[bytes]=0;}return b;
}
extern "C" unsigned iq4_standby_mode_96(void) {return backend_mode?1u:0u;}
extern "C" unsigned iq4_standby_active_103(void) {return backend_mode==1;}
extern "C" void iq4_standby_set_mode_96(unsigned m) {++backend_writes;if(!reject_mode)backend_mode=m;}
static void reset() {
    for(const auto &b:blocks)free((void*)b.address);blocks.clear();
    parent_bound=mode_menu=diagnostic_menu=nullptr;mode_items[0]=mode_items[1]=nullptr;
    memset(diagnostic_items,0,sizeof diagnostic_items);diagnostic_sample={};memset(trace_samples,0,sizeof trace_samples);
    queue=manager=building=held=0;
    stock_appends=extension_appends=allocations=fail_allocation=backend_mode=backend_writes=0;
    stage=100;bad_pin=bad_branch=no_thread=throw_original=reject_mode=false;
    host_queue=make(0x200);host_manager=make(0x100);
    memory(host_queue,0,0xb91f48);memory(host_queue,0x1c8,(uintptr_t)host_manager);
    memory(host_manager,0,0xb8f358);memory(host_manager,8,(uintptr_t)host_queue);
}
static void *parent() {
    void *p=make(0x118);assert(iq4_f4_menu_ctor_03(0x4e5744,p));u32(p,0x14,0x179);
    void *leaf=make(0x48);memory(leaf,0,0xb8fd40);list_append(p,leaf);return p;
}
static void *original() {void *p=make(0x118);assert(iq4_f4_menu_ctor_03(0x4e5744,p));return p;}
static char *name(void *p,char *out) {
    return ((char*(*)(void*,char*,int32_t))((uintptr_t*)value(p))[3])(p,out,64);
}
static char *detail(void *p,char *out) {
    return ((char*(*)(void*,char*,int32_t))((uintptr_t*)value(p))[4])(p,out,64);
}
static uint32_t select(void *p) {return ((uint32_t(*)(void*))((uintptr_t*)value(p))[10])(p);}
int main() {
    reset();void *p=parent(),*o=original();iq4_standby_camera_append_96(p,o);
    assert(stock_appends==1&&extension_appends==18&&present(p,o)==1&&present(p,mode_menu)==1);
    assert(parent_bound==p&&value32(mode_menu,0x14)==1267&&backend_mode==0&&backend_writes==0);
    char b[64];assert(!strcmp(name(mode_menu,b),"Standby Mode"));
    assert(!strcmp(detail(mode_menu,b),"Original"));
    assert(!strcmp(name(mode_items[0],b),"Original")&&!strcmp(name(mode_items[1],b),"Always On"));
    assert(!strcmp(detail(mode_items[0],b),"Selected")&&!strcmp(detail(mode_items[1],b),""));
    assert(select(mode_items[1])==1&&backend_mode==1&&backend_writes==1);
    assert(!strcmp(detail(mode_menu,b),"Always On")&&!strcmp(detail(mode_items[1],b),"Selected"));
    backend_mode=2;
    assert(!strcmp(detail(mode_menu,b),"Paused in LV")&&!strcmp(detail(mode_items[1],b),"Selected"));
    assert(select(mode_items[0])==1&&backend_mode==0);
    assert(present(mode_menu,diagnostic_menu)==1&&value32(diagnostic_menu,0x14)==IQ4_L10N_STANDBY_TRACE99);
    assert(!strcmp(name(diagnostic_menu,b),"Sync Diagnostics"));
    assert(!strcmp(detail(diagnostic_items[3],b),"Not Measured"));
    diagnostic_sample.phase=2;diagnostic_sample.reject_reason=IQ4_STANDBY_REJECT_LV96;
    diagnostic_sample.timing_valid=8;diagnostic_sample.request_to_arm_ns=123456789;
    assert(!strcmp(detail(diagnostic_items[0],b),"Native Capture"));
    assert(!strcmp(detail(diagnostic_items[1],b),"Live View Active"));
    assert(!strcmp(detail(diagnostic_items[3],b),"123.456 ms"));
    trace_samples[IQ4_TRACE99_XTRIG_START].count=3;
    assert(!strcmp(detail(diagnostic_items[6],b),"3 / --"));
    assert(!strcmp(name(diagnostic_items[12],b),"Last Stop"));
    assert(!strcmp(name(diagnostic_items[13],b),"Stop Detail"));
    assert(!strcmp(detail(diagnostic_items[12],b),"No Stop Recorded"));
    assert(!strcmp(detail(diagnostic_items[13],b),"Not Measured"));
    const char *const stop_names[]={"No Stop Recorded","Native Abort","Environment Changed",
        "Missing Capture Receipt","Request Canceled","Capture Plan Rejected","Capture Plan Exception",
        "Capture Body Exception","Sync Wait Not Matched","Capture Body Canceled",
        "Unexpected Wait Event","Power Shutdown","Thermal Shutdown"};
    for(unsigned reason=0;reason<sizeof stop_names/sizeof *stop_names;++reason){
        diagnostic_sample.stop_reason=reason;
        assert(!strcmp(detail(diagnostic_items[12],b),stop_names[reason]));
    }
    diagnostic_sample.stop_reason=IQ4_STANDBY_STOP_PLAN96;
    diagnostic_sample.stop_phase=2;diagnostic_sample.stop_field=7;diagnostic_sample.stop_detail=4;
    assert(!strcmp(detail(diagnostic_items[13],b),"2 / 7 / 4"));
    diagnostic_sample.phase=0;diagnostic_sample.reject_reason=IQ4_STANDBY_REJECT_NONE96;
    assert(!strcmp(detail(diagnostic_items[12],b),"Capture Plan Rejected"));
    assert(!strcmp(detail(diagnostic_items[13],b),"2 / 7 / 4"));
    diagnostic_sample.stop_reason=99;assert(!strcmp(detail(diagnostic_items[12],b),"Unavailable"));
    unsigned unchanged=backend_writes;
    for(auto item:diagnostic_items)assert(select(item)==0);
    assert(backend_writes==unchanged);
    reject_mode=true;assert(select(mode_items[1])==0&&backend_mode==0);
    assert(!strcmp(detail(mode_items[0],b),"Selected"));
    no_thread=true;unsigned writes=backend_writes;assert(select(mode_items[1])==0&&backend_writes==writes);no_thread=false;
    iq4_standby_camera_append_96(p,o);assert(stock_appends==2&&extension_appends==18);
    void *another=parent();iq4_standby_camera_append_96(another,original());assert(extension_appends==18&&parent_bound==p);
    throw_original=true;bool threw=false;
    try {iq4_standby_camera_append_96(p,o);}catch(const std::runtime_error&){threw=true;}
    assert(threw&&extension_appends==18);
    for(unsigned failure=0;failure<7;++failure) {
        reset();p=parent();o=original();
        switch(failure) {
        case 0:u32(p,0x14,0x42c);break; // Another native Camera variant.
        case 1:bad_pin=true;break;
        case 2:bad_branch=true;break;
        case 3:no_thread=true;break;
        case 4:stage=99;break;
        case 5:memory(host_manager,8,0);break;
        case 6:memory(p,0x38,0);break; // Broken intrusive list: no guessed append.
        }
        /* Avoid passing the intentionally malformed list to the stock fixture
         * writer: it cannot model native exception handling for corruption. */
        if(failure==6) {add(p,o);assert(extension_appends==0);continue;}
        iq4_standby_camera_append_96(p,o);
        assert(stock_appends==1&&extension_appends==0&&!parent_bound&&!backend_writes);
    }
    for(unsigned failure=1;failure<=18;++failure) {
        reset();p=parent();o=original();fail_allocation=failure;
        iq4_standby_camera_append_96(p,o);
        assert(held&&!building&&!parent_bound&&present(p,mode_menu)==0&&present(p,o)==1);
        assert(!backend_writes);
    }
    reset();puts("standby UI native ownership, dispatch, pins, admission and failure cases pass");
}
