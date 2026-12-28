/* Offline native-control fixture: no firmware address is dereferenced. */
#define IQ4_DELAY_UI_HOST98
#include "ui.cpp"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdexcept>
#include <string>
#include <vector>

struct Block {uintptr_t p;size_t n;};
struct Label {void *p;std::string text;};
static std::vector<Block> blocks;
static std::vector<Label> labels;
static void *q,*m,*style_data,*font,*images,*bound,*observer,*observed;
static void *last_shown;
static unsigned ctors,dtors,shows,allocations,fail_allocation,applies,repeats;
static bool thread_ok=true,pins_ok=true,shortcut_pins_ok=true,bind_ok=true,get_ok=true,apply_ok=true;
static bool shortpress_pins_ok=true,native_disabled=false,throw_disabled=false;
static unsigned disabled_calls;
static bool throw_ctor,throw_apply,chinese;
static unsigned hook_failure;
static unsigned delay_label_variant_107=1;
static void *make(size_t n) {void *p=calloc(1,n);assert(p);blocks.push_back({(uintptr_t)p,n});return p;}
template<class T> static T at(void *p,size_t o=0) {T v;memcpy(&v,(char*)p+o,sizeof v);return v;}
static void mem(void *p,size_t o,uintptr_t v) {put(p,o,v);}
static void u32(void *p,size_t o,uint32_t v) {put(p,o,v);}
static uint32_t branch_word(uintptr_t p,uintptr_t target) {return 0x94000000|((uint32_t)((target-p)/4)&0x03ffffff);}
extern "C" uintptr_t delay98_ui_hook_target(unsigned i) {return 0xa00000+0x100*i;}
extern "C" int delay98_ui_read(uintptr_t p,void *out,size_t n) {
    const uintptr_t sites[]={0x4eeb50,0x4f3bec,0x4e12f8,0x4e1350,0x5651cc,0x565290,0x5650dc};
    const unsigned targets[]={0,1,2,3,4,4,5};
    for(unsigned i=0;i<7;++i)if(p==sites[i]&&n==4) {
        uint32_t b=branch_word(p,delay98_ui_hook_target(targets[i]));if(hook_failure==i+1)b^=1;
        memcpy(out,&b,4);return 1;
    }
    for(auto b:blocks)if(p>=b.p&&p+n>=p&&p+n<=b.p+b.n) {memcpy(out,(void*)p,n);return 1;}
    for(const auto &b:delay_ui_pins98)if(p>=b.va&&p+n>=p&&p+n<=b.va+b.size) {
        memcpy(out,b.bytes+p-b.va,n);
        if(p<=0x4e1350&&p+n>=0x4e1354){
            uint32_t code=branch_word(0x4e1350,delay98_ui_hook_target(3));
            if(hook_failure==4)code^=1;
            memcpy((char*)out+0x4e1350-p,&code,4);
        }
        if(p<=0x4ad4ec&&p+n>=0x4ad4f0&&delay_label_variant_107) {
            uint32_t code=branch_word(0x4ad4ec,delay98_ui_hook_target(6))&~0x80000000u;
            if(delay_label_variant_107==2)code^=1;
            if(delay_label_variant_107==3)code^=0x80000000u;
            memcpy((char*)out+0x4ad4ec-p,&code,4);
            if(delay_label_variant_107==4)((char*)out)[0x4ad4ec-p-1]^=1;
        }
        if(!pins_ok&&p==delay_ui_pins98[0].va)((char*)out)[0]^=1;return 1;
    }
    for(const auto &b:delay_shortcut_pins105)if(p>=b.va&&p+n>=p&&p+n<=b.va+b.size) {
        memcpy(out,b.bytes+p-b.va,n);
        if(!shortcut_pins_ok&&p==delay_shortcut_pins105[0].va)((char*)out)[0]^=1;
        return 1;
    }
    for(const auto &b:delay_shortpress_pins107)if(p>=b.va&&p+n>=p&&p+n<=b.va+b.size) {
        memcpy(out,b.bytes+p-b.va,n);
        if(!shortpress_pins_ok&&p==delay_shortpress_pins107[0].va)((char*)out)[0]^=1;
        return 1;
    }
    return 0;
}
extern "C" uint32_t iq4_extensions_installation_stage_02() {return 100;}
extern "C" int iq4_f4_native_current_02(uintptr_t *out) {if(!thread_ok)return 0;*out=(uintptr_t)q;return 1;}
extern "C" int iq4_f4_menu_new_03(size_t n,void **out) {
    if(++allocations==fail_allocation)return 0;*out=make(n);return 1;
}
extern "C" const char *iq4_l10n_text_70(const char *s) {
    if(chinese) {
        if(!strcmp(s,"Off"))return "关闭";
        if(!strcmp(s,"Apply"))return "应用";
        if(!strcmp(s,"Applied"))return "已应用";
        if(!strcmp(s,"Unavailable"))return "不可用";
    }
    return s;
}
extern "C" char *iq4_l10n_copy_70(char *out,int32_t n,const char *s) {
    s=iq4_l10n_text_70(s);if(n>0) {size_t c=strlen(s);if(c>=(size_t)n)c=n-1;memcpy(out,s,c);out[c]=0;}return out;
}
extern "C" int iq4_delay_bind_98(void *raw) {if(!bind_ok)return 0;bound=raw;return 1;}
extern "C" int iq4_delay_get_98(uint32_t *s) {
    if(!get_ok||!bound||!thread_ok)return 0;*s=at<uint32_t>(bound,0xc0);return *s<=30;
}
extern "C" int iq4_delay_apply_98(uint32_t s) {
    ++applies;assert(bound&&s<=30&&thread_ok);if(throw_apply){u32(bound,0xc0,s);return 0;}
    if(!apply_ok)return 0;u32(bound,0xc0,s);return 1;
}
static void leaf_ctor(void *p,void *dto) {
    ++ctors;if(throw_ctor)throw std::runtime_error("native ctor");
    mem(p,0,0xb8fd40);mem(p,0x18,(uintptr_t)dto);mem(p,0x20,0xc22908);
    mem(p,0x28,0xc22960);mem(p,0x30,(uintptr_t)p+0x28);mem(p,0x38,(uintptr_t)p+0x28);
    u32(p,0x40,0x12345678); // Existing intrusive child/observer data is retained.
}
static void leaf_dtor(void *p) {++dtors;mem(p,0,0xb8fd40);}
static void numeric_ctor(void *p,const char *name,void *manager_arg,uint32_t id,void *a,bool b) {
    assert(!strcmp(name,"DelayCapture98")&&manager_arg==m&&id==0x382&&b);
    mem(p,0,0xba5f60);mem(p,0xb0,(uintptr_t)m);mem(p,0xd8,(uintptr_t)make(0x80));
    mem(p,0x108,(uintptr_t)a);u32(p,0x100,id);
}
static void repeat(void*,uint32_t a,int32_t b,uint32_t c,int32_t d) {
    assert(a==5&&b==1&&c==10&&d==1);++repeats;
}
static void *get_style(void *p) {assert(p==m);return style_data;}
static void stepper_ctor(void *p,int32_t w,int32_t h,void *queue_arg,uint32_t id,void *f,void *im) {
    assert(w==780&&h==100&&queue_arg==q&&id==4&&f==font&&im==images);
    mem(p,0,0xb8c4a8);mem(p,0x80,0xb8c620);mem(p,0x88,0xb8c648);
    mem(p,0x90,(uintptr_t)make(0x80));u32(p,0x38,w);u32(p,0x3c,h);
}
static void text_ctor(void *p,int32_t w,int32_t h,void *f,uint32_t x,uint32_t y) {
    assert(f==font&&x==1&&y==1);mem(p,0,0xb846f0);u32(p,0x38,w);u32(p,0x3c,h);
}
static void font_id(void *p,uint32_t id) {assert(id==5);u32(p,0x9c,id);}
static void set_text(void *p,const char *s) {
    for(auto &l:labels)if(l.p==p){l.text=s;return;}labels.push_back({p,s});
}
static std::string text_of(void *p) {for(auto &l:labels)if(l.p==p)return l.text;return "";}
static void button_ctor(void *p,int32_t w,int32_t h,bool b) {
    assert(w==260&&h==80&&!b);mem(p,0,0xb84c38);mem(p,0x80,0xb84de0);u32(p,0x38,w);u32(p,0x3c,h);
}
static void observer_bind(void *p,void *o,uint64_t mask,unsigned tag) {
    assert(mask==0x100&&tag==apply_tag);observed=p;observer=o;
}
static void add(void *p,void *c,int32_t x,int32_t y,uint32_t flags,int32_t inset) {
    assert(inset==0);mem(c,8,(uintptr_t)p);u32(c,0x30,x);u32(c,0x34,y);u32(c,0x44,flags);
}
static void show(void *p) {
    ++shows;last_shown=p;void *node=(char*)p+0x88;mem(node,8,(uintptr_t)m+0x78);mem(node,16,(uintptr_t)m+0x78);
    mem(node,24,(uintptr_t)p);mem(m,0x80,(uintptr_t)node);mem(m,0x88,(uintptr_t)node);
}
static uint32_t disabled(void*) {
    ++disabled_calls;if(throw_disabled)throw std::runtime_error("native disabled");
    return native_disabled?1:0;
}
extern "C" uintptr_t delay98_ui_target(uintptr_t p) {
    switch(p) {
    case 0x4e6560:return (uintptr_t)leaf_ctor;
    case 0x4e6640:case 0x4e667c:return (uintptr_t)leaf_dtor;
    case 0x545600:return (uintptr_t)numeric_ctor;
    case 0x545768:case 0x4d2c90:return (uintptr_t)repeat;
    case 0x4f6938:return (uintptr_t)get_style;
    case 0x4d277c:return (uintptr_t)stepper_ctor;
    case 0x4ad164:return (uintptr_t)text_ctor;
    case 0x457b58:return (uintptr_t)font_id;
    case 0x457b10:return (uintptr_t)set_text;
    case 0x4aee7c:return (uintptr_t)button_ctor;
    case 0x4ac6a0:return (uintptr_t)observer_bind;
    case 0x4ab898:return (uintptr_t)add;
    case 0x4e12c8:return (uintptr_t)show;
    case 0x565be0:return (uintptr_t)disabled;
    default:assert(false);return 0;
    }
}
static void reset() {
    for(auto b:blocks)free((void*)b.p);blocks.clear();labels.clear();
    for(auto &l:leaves)l={};editor={};queue=manager=0;checked=allowed=tables_ready=0;
    memset(leaf_table,0,sizeof leaf_table);memset(stepper_table,0,sizeof stepper_table);
    ctors=dtors=shows=allocations=fail_allocation=applies=repeats=hook_failure=0;
    delay_label_variant_107=1;
    thread_ok=pins_ok=shortcut_pins_ok=bind_ok=get_ok=apply_ok=true;throw_ctor=throw_apply=chinese=false;
    shortpress_pins_ok=true;native_disabled=throw_disabled=false;disabled_calls=0;
    bound=observer=observed=last_shown=nullptr;
    q=make(0xa00);m=make(0x858);style_data=make(0x200);font=make(8);images=make(8);
    mem(q,0,0xb91f48);mem(q,0x1c8,(uintptr_t)m);mem(m,0,0xb8f358);mem(m,8,(uintptr_t)q);
    mem(m,0x58,(uintptr_t)m+0x50);mem(m,0x60,(uintptr_t)m+0x50);
    mem(m,0x80,(uintptr_t)m+0x78);mem(m,0x88,(uintptr_t)m+0x78);
    mem(style_data,8,(uintptr_t)images);mem(style_data,0x10,(uintptr_t)font);
}
static void *make_leaf(unsigned index,uint32_t seconds=0,bool valid=true) {
    void *dto=make(0x48),*raw=make(0x100),*p=make(0x48);
    mem(dto,0,0xbb9f40);mem(dto,8,(uintptr_t)raw);mem(dto,0x10,0xf526f0);
    u32(dto,0x18,valid?6:5);u32(dto,0x1c,0x382);u32(raw,0xc0,seconds);
    (index?iq4_delay_menu_ctor_camera_98:iq4_delay_menu_ctor_lv_98)(p,dto);return p;
}
template<class T> static T slot(void *p,unsigned offset) {return at<T>((void*)at<uintptr_t>(p),offset);}
static void open(void *p) {assert(slot<uint32_t(*)(void*)>(p,0x50)(p)==0);}
static std::string menu_text(void *p) {char b[64];slot<char*(*)(void*,char*,int32_t)>(p,0x20)(p,b,sizeof b);return b;}
static void step(int32_t n) {
    void *a=(void*)at<uintptr_t>(editor.dialog,0x108);slot<void(*)(void*,int32_t)>(a,0x60)(a,n);
}
static void touch(bool increase,int32_t count=1) {
    slot<void(*)(void*,int32_t)>(editor.stepper,increase?0x158:0x160)(editor.stepper,count);
}
static void tap(uint32_t kind=1) {
    void *e=make(16);u32(e,0,kind);
    slot<void(*)(void*,void*,void*,unsigned)>(observer,16)(observer,observed,e,apply_tag);
}
static void close_page() {mem(m,0x80,(uintptr_t)m+0x78);mem(m,0x88,(uintptr_t)m+0x78);}
static void *make_shortcut(void *leaf) {
    /* Native capture-screen control embeds MenuDialog at +390. The real
     * 4fb364 -> 4e7350 binding stores its root at +128+18, then shows
     * directly; neither short nor long press calls leaf activation. */
    void *dialog=make(0x4b8);
    mem(dialog,0,0xb931b0);mem(dialog,0xb0,(uintptr_t)m);
    mem(dialog,0x128,0xb90020);mem(dialog,0x140,(uintptr_t)leaf);
    return dialog;
}
static void shortcut_tests() {
    for(unsigned seconds:{0u,9u,30u})for(bool warm:{false,true}){
        reset();auto *page=make_shortcut(make_leaf(0,seconds));
        if(warm){iq4_delay_shortcut_show_105(page);assert(last_shown==editor.dialog);close_page();}
        const unsigned shown=shows;const size_t extent=blocks[0].n;
        blocks[0].n=0x1c8;
        iq4_delay_shortcut_show_105(page);
        assert(shows==shown&&!applies);
        blocks[0].n=extent;
        iq4_delay_shortcut_show_105(page);
        assert(last_shown==editor.dialog&&editor.draft==seconds&&!applies);
        close_page();
    }
    reset();void *lv=make_leaf(0,0),*camera=make_leaf(1,9),*shortcut=make_shortcut(lv);
    assert(!slot<void*(*)(void*)>(lv,0x40)(lv));
    show(shortcut); // Previous direct shortcut shows this childless enum page.
    assert(shows==1&&last_shown==shortcut&&!editor.dialog&&!allocations);
    close_page();iq4_delay_shortcut_show_105(shortcut); // Short tap / long press share this exact route.
    assert(shows==2&&last_shown==editor.dialog&&editor.valid&&editor.leaf==&leaves[0]);
    assert(text_of(editor.label)=="Off"&&text_of(editor.button_label)=="Apply");
    assert(at<uintptr_t>(shortcut,0x140)==(uintptr_t)lv); // Retain native ownership/navigation.
    unsigned allocated=allocations;touch(true,6);tap();assert(menu_text(lv)=="6 s"&&applies==1);
    iq4_delay_shortcut_show_105(shortcut);assert(shows==2&&allocations==allocated); // No duplicate page.
    close_page();open(camera);assert(last_shown==editor.dialog&&editor.draft==9&&allocations==allocated);
    close_page();iq4_delay_shortcut_show_105(shortcut);
    assert(last_shown==editor.dialog&&editor.draft==6&&allocations==allocated);
    touch(true);close_page();iq4_delay_shortcut_show_105(shortcut);assert(editor.draft==6&&applies==1);
    close_page();chinese=true;u32((void*)leaves[0].raw,0xc0,0);iq4_delay_shortcut_show_105(shortcut);
    assert(text_of(editor.label)=="关闭"&&text_of(editor.button_label)=="应用");
    close_page();void *stock=make(0x48);mem(stock,0,0xb8fd40);mem(shortcut,0x140,(uintptr_t)stock);
    iq4_delay_shortcut_show_105(shortcut);assert(last_shown==shortcut); // Unmodified factory leaf.
    close_page();mem(shortcut,0x140,(uintptr_t)lv);mem(shortcut,0x128,0xb90028);
    iq4_delay_shortcut_show_105(shortcut);assert(last_shown==shortcut); // Other navigator ABI.
    close_page();mem(shortcut,0x128,0xb90020);mem(shortcut,0xb0,(uintptr_t)make(0x858));
    iq4_delay_shortcut_show_105(shortcut);assert(last_shown==shortcut); // Other native owner.
    reset();lv=make_leaf(0,31);shortcut=make_shortcut(lv);
    iq4_delay_shortcut_show_105(shortcut);assert(!shows&&!allocations); // Invalid native value: no empty page.
    reset();lv=make_leaf(0);shortcut=make_shortcut(lv);bind_ok=false;
    iq4_delay_shortcut_show_105(shortcut);assert(!shows&&!allocations); // Lost binding: no stale write/page.
    reset();pins_ok=false;lv=make_leaf(0);shortcut=make_shortcut(lv);
    assert(at<uintptr_t>(lv)==0xb8fd40);
    iq4_delay_shortcut_show_105(shortcut);assert(last_shown==shortcut); // Original children remain original.
    reset();shortcut_pins_ok=false;lv=make_leaf(0);shortcut=make_shortcut(lv);
    assert(at<uintptr_t>(lv)==0xb8fd40);
    iq4_delay_shortcut_show_105(shortcut);assert(last_shown==shortcut); // New ABI windows fail closed too.
}
static void shortpress_tests() {
    for(unsigned seconds:{0u,8u}){
        reset();make_leaf(0,seconds);make_leaf(1,seconds);
        auto *dto=(void*)leaves[0].dto;
        assert(!queue&&blocks[0].p==(uintptr_t)q);
        const auto extent=blocks[0].n;blocks[0].n=0x1c8;
        assert(iq4_delay_shortpress_107(dto)==1&&!shows&&!applies);
        assert(at<uint32_t>((void*)leaves[0].raw,0xc0)==seconds);
        blocks[0].n=extent;
        assert(iq4_delay_shortpress_107(dto)==1&&shows==1&&editor.draft==seconds&&!applies);
    }
    for(uint32_t seconds: {0U,1U,8U,30U}) {
        reset();void *lv=make_leaf(0,seconds),*camera=make_leaf(1,seconds);
        void *dto=(void*)leaves[0].dto;
        assert(iq4_delay_shortpress_107(dto)==1&&disabled_calls==1&&shows==1);
        assert(last_shown==editor.dialog&&editor.draft==seconds&&applies==0);
        assert(at<uint32_t>((void*)leaves[0].raw,0xc0)==seconds);
        unsigned count=shows;assert(iq4_delay_shortpress_107(dto)==1&&shows==count);
        touch(true);close_page(); // Discard the unapplied draft.
        const size_t extent=blocks[0].n;
        assert(blocks[0].p==(uintptr_t)q&&extent>0x1c8);blocks[0].n=0x1c8;
        assert(iq4_delay_shortpress_107(dto)==1&&shows==count&&!applies);
        blocks[0].n=extent;
        assert(iq4_delay_shortpress_107(dto)==1&&editor.draft==seconds&&applies==0);
        close_page();assert(iq4_delay_shortpress_107((void*)leaves[1].dto)==1);
        assert(editor.leaf==&leaves[1]&&editor.draft==seconds&&applies==0);
        (void)lv;(void)camera;
    }
    reset();make_leaf(0,7);void *dto=(void*)leaves[0].dto;
    native_disabled=true;assert(iq4_delay_shortpress_107(dto)==1&&!shows&&!applies);
    native_disabled=false;void *foreign=make(0x48);
    assert(iq4_delay_shortpress_107(foreign)==0&&!shows&&!applies);
    thread_ok=false;assert(iq4_delay_shortpress_107(dto)==0&&!shows&&!applies);
    thread_ok=true;bind_ok=false;assert(iq4_delay_shortpress_107(dto)==1&&!shows&&!applies);
    // An owned failed binding is consumed: it must not fall through to clear 7s.
    bind_ok=true;fail_allocation=1;assert(iq4_delay_shortpress_107(dto)==1&&!shows&&!applies);
    throw_disabled=true;bool threw=false;
    try {iq4_delay_shortpress_107(dto);}catch(const std::runtime_error&){threw=true;}
    assert(threw); // Original predicate exceptions still propagate.
    reset();shortpress_pins_ok=false;void *p=make_leaf(0,7);
    assert(at<uintptr_t>(p)==0xb8fd40);
    assert(iq4_delay_shortpress_107((void*)at<uintptr_t>(p,0x18))==0);
}
int main() {
    for(unsigned variant=0;variant!=5;++variant) {
        reset();delay_label_variant_107=variant;void *leaf=make_leaf(0,7);
        assert((at<uintptr_t>(leaf)!=0xb8fd40)==(variant<2));
        assert(applies==0);
    }
    reset();void *lv=make_leaf(0),*camera=make_leaf(1,8);assert(ctors==2&&allocations==0);
    assert(at<uint32_t>(lv,0x40)==0x12345678&&at<uintptr_t>(lv,0x20)==0xc22908);
    assert(!slot<void*(*)(void*)>(lv,0x40)(lv)&&!slot<void*(*)(void*)>(camera,0x48)(camera));
    assert(leaf_table[2]==0x4e549c&&leaf_table[2+0x60/8]==0x4e5674); // Native name/enable paths.
    assert(menu_text(lv)=="Off"&&menu_text(camera)=="8 s");
    open(lv);assert(shows==1&&applies==0&&repeats==2&&text_of(editor.label)=="Off");
    assert(at<uintptr_t>(editor.dialog)==0xba5f60&&at<uint32_t>(editor.dialog,0x100)==0x382);
    assert(at<uintptr_t>(editor.button,8)==at<uintptr_t>(editor.stepper,8)); // Same content panel.
    assert(at<uint32_t>(editor.button,0x30)==270&&at<uint32_t>(editor.button,0x34)==290);
    assert(at<uint32_t>(editor.label,0x9c)==5&&at<uint32_t>(editor.button_label,0x9c)==5);
    touch(true);assert(editor.draft==1&&applies==0);touch(false);assert(editor.draft==0);
    touch(false);step(INT32_MAX);assert(editor.draft==30);touch(true);assert(editor.draft==30);
    step(INT32_MIN);assert(editor.draft==0);touch(true,3);assert(editor.draft==3&&applies==0);
    tap(32);assert(applies==0);tap();assert(applies==1&&text_of(editor.button_label)=="Applied");
    tap();assert(applies==1);touch(true);assert(text_of(editor.button_label)=="Apply");
    assert(menu_text(camera)=="8 s");tap();assert(applies==2&&menu_text(lv)=="4 s"); // Rebind exact modal raw.
    touch(true);close_page();step(3);tap();assert(applies==2);
    unsigned allocated=allocations;open(lv);assert(editor.draft==4&&allocations==allocated&&shows==2);
    close_page();open(camera);assert(editor.draft==8&&allocations==allocated);touch(true);
    apply_ok=false;tap();assert(applies==3&&editor.draft==8&&text_of(editor.button_label)=="Unavailable");
    apply_ok=true;touch(true);throw_apply=true;tap();assert(applies==4&&editor.draft==9&&text_of(editor.button_label)=="Unavailable");
    throw_apply=false;tap();assert(applies==5&&text_of(editor.button_label)=="Applied");
    thread_ok=false;touch(true);tap();assert(applies==5&&editor.draft==9);thread_ok=true;
    mem(m,0xc8,(uintptr_t)make(8));touch(true);tap();assert(applies==5);mem(m,0xc8,0);
    // Native mode cleared the setting and re-enabled it while the dialog
    // was open. With or without menu repaint, a retap cannot restore 9 s.
    u32((void*)leaves[1].raw,0xc0,0);tap();
    assert(applies==5&&!editor.draft&&text_of(editor.label)=="Off");
    u32((void*)leaves[1].raw,0xc0,9);assert(menu_text(camera)=="9 s"&&editor.draft==9);
    u32((void*)leaves[1].raw,0xc0,0);assert(menu_text(camera)=="Off");
    assert(text_of(editor.label)=="Off"&&text_of(editor.button_label)=="Apply");tap();assert(applies==5);
    u32((void*)leaves[1].raw,0xc0,2);touch(true);assert(editor.draft==3);
    u32((void*)leaves[1].raw,0xc0,5);assert(menu_text(camera)=="5 s"&&editor.draft==3);
    native_disabled=true;u32((void*)leaves[1].raw,0xc0,0);tap();
    assert(applies==5&&!editor.draft&&text_of(editor.button_label)=="Unavailable");native_disabled=false;
    close_page();chinese=true;u32((void*)leaves[0].raw,0xc0,0);open(lv);
    assert(text_of(editor.label)=="关闭"&&text_of(editor.button_label)=="应用");
    slot<void(*)(void*)>(lv,0x80)(lv);tap();assert(dtors==1&&applies==5&&!editor.valid);
    shortcut_tests();
    shortpress_tests();
    reset();void *invalid=make_leaf(0,0,false);assert(at<uintptr_t>(invalid)==0xb8fd40);
    reset();bind_ok=false;invalid=make_leaf(0);assert(at<uintptr_t>(invalid)==0xb8fd40);
    reset();pins_ok=false;invalid=make_leaf(0);assert(at<uintptr_t>(invalid)==0xb8fd40);
    for(unsigned i=1;i<=7;++i) {reset();hook_failure=i;invalid=make_leaf(0);assert(at<uintptr_t>(invalid)==0xb8fd40);}
    reset();lv=make_leaf(0,31);open(lv);assert(!shows&&!allocations&&menu_text(lv)=="Unavailable");
    reset();lv=make_leaf(0);fail_allocation=3;open(lv);assert(!shows&&editor.blocked);
    allocated=allocations;open(lv);assert(allocations==allocated&&!shows);
    reset();throw_ctor=true;bool threw=false;try {make_leaf(0);}catch(const std::runtime_error&){threw=true;}
    assert(threw&&ctors==1);for(auto b:blocks)free((void*)b.p);blocks.clear();
    puts("delay_capture_ui: shared editor, short-press keeps configured seconds, draft/apply/reopen/failure/pins PASS");
}
