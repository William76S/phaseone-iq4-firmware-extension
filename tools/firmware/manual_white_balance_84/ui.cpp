#include "ui.h"
#include "backend.h"
#include "conversion.h"
#include "ui_pins.h"
#include "shortcut_pins_136.h"
#include "../delay_capture_98/tool_pin_compat_107.h"
#include "../delay_capture_98/tool_ui_107.h"
#include "../low_latency_preparation_96/timer_ui.h"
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
struct Rect { uintptr_t vtable; int32_t x,y,width,height; };
struct Color { uint8_t alpha,r,g,b; };
static_assert(sizeof(Rect)==24 && sizeof(Color)==4,"native display ABI");
enum { Temperature, Tint, Apply, Restore, Items, Trees=3, ShortcutTree=2 };
enum Status { Unavailable, Edit, Applying, Applied, Failed, WriteBlocked157 };
enum { PickTemperature, PickTint, PickSource, PickStatus, PickItems };
enum { StepAxes=2, StepChoices=3 };
struct Tree { void *parent,*original,*menu,*items[Items],*pick_menu,*pick_items[PickItems];
    void *step_menu,*step_axes[StepAxes],*step_items[StepAxes][StepChoices]; unsigned ready,blocked; };
/* Editor preferences shared by both native WB trees; default to the original
 * 100 K / 1 tint interaction at each application start. No camera WB write. */
static unsigned selected_step[StepAxes]={2,2};
static const int32_t step_values[StepAxes][StepChoices]={{10,50,100},{1,5,10}};
struct Adjust { const uintptr_t *vtable; unsigned axis; };
struct Numeric { void *dialog,*label,*control; Adjust adjust; char value[40]; unsigned blocked; };
static Tree trees[Trees];
static Numeric numeric[2];
static Iq4ManualWbValues84 draft;
static uintptr_t queue,manager,menu_table[24],item_table[22],pick_menu_table[24],pick_item_table[22],icon_table[46],stepper_table[47],step_menu_table[24],step_item_table[22];
static unsigned building,tables_ready,icon_ready,draft_valid,draft_dirty;
static Status status=Unavailable;

#ifdef IQ4_MANUAL_WB_UI_HOST84
extern "C" int ui84_host_read(uintptr_t,void*,size_t);
extern "C" void ui84_host_append(void*,void*);
extern "C" void ui84_host_numeric_ctor(void*,const char*,void*,uint32_t,void*,bool);
extern "C" void ui84_host_repeat(void*,uint32_t,int32_t,uint32_t,int32_t);
extern "C" void *ui84_host_style(void*);
extern "C" void ui84_host_text_ctor(void*,int32_t,int32_t,void*,uint32_t,uint32_t);
extern "C" void ui84_host_text(void*,const char*);
extern "C" void ui84_host_font_id(void*,uint32_t);
extern "C" void ui84_host_title(void*,const char*);
extern "C" void ui84_host_title_id(void*,uint32_t);
extern "C" void ui84_host_stepper_ctor(void*,int32_t,int32_t,void*,uint32_t,void*,void*);
extern "C" void ui84_host_stepper_repeat(void*,uint32_t,int32_t,uint32_t,int32_t);
extern "C" void ui84_host_autosave_ctor(void*,void*,uint32_t,const void*,uint32_t,bool);
extern "C" uint32_t ui84_host_enum_get(void*);
extern "C" void ui84_host_attach(void*,void*,int32_t,int32_t,uint32_t,int32_t);
extern "C" void ui84_host_show(void*);
extern "C" void ui84_host_icon_update(void*);
extern "C" void ui84_host_grid_ctor(void*,void*,uint32_t,void*,void*,bool);
extern "C" uintptr_t ui84_host_capture_show_target(void);
extern "C" uintptr_t ui84_host_delay_label_target_107(void);
extern "C" uintptr_t ui84_host_standby_image_target_108(void);
extern "C" uint32_t ui84_host_index(void*);
extern "C" Rect ui84_host_icon_draw(void*,void*,const Rect*,const Rect*);
extern "C" void ui84_host_fill(void*,const Rect*,const Rect*,const Color*);
extern "C" void ui84_host_notify(void*);
extern "C" void ui84_host_gesture(void*,void*);
extern "C" void ui84_host_gesture_mask(void*,uint64_t);
extern "C" void ui84_host_popup_ctor(void*,void*,void*,uint32_t,bool);
extern "C" void ui84_host_popup_set(void*,void*);
static void stock_gesture(void*p,void*e){ui84_host_gesture(p,e);}
static void stock_gesture_mask(void*p,uint64_t mask){ui84_host_gesture_mask(p,mask);}
/* Popup ctor w3 is its pixel width (stock WB: 0x4ee83c), not a title ID.
 * The Manual WB title comes from the submenu passed to popup_set. */
static void popup_ctor(void*p){ui84_host_popup_ctor(p,(void*)manager,nullptr,750u,false);}
static void popup_set(void*p,void*root){ui84_host_popup_set(p,root);}
static int read(uintptr_t p,void *out,size_t n) { return ui84_host_read(p,out,n); }
static void stock_append(void *p,void *c) { ui84_host_append(p,c); }
static void numeric_ctor(void *p,void *a) { ui84_host_numeric_ctor(p,"ManualWB84",(void*)manager,IQ4_L10N_MANUAL_WB84,a,true); }
static void repeat(void *p) { ui84_host_repeat(p,5,1,10,1); }
static void *style(void *p) { return ui84_host_style(p); }
static void text_ctor(void *p,void *font) { ui84_host_text_ctor(p,556,100,font,1,1);ui84_host_font_id(p,5); }
static void set_text(void *p,const char *s) { ui84_host_text(p,s); }
static void title(void *p,const char *s) { ui84_host_title_id(p,UINT32_MAX);ui84_host_title(p,s); }
static void stepper_ctor(void *p,void *font,void *images) { ui84_host_stepper_ctor(p,780,100,(void*)queue,4,font,images);ui84_host_stepper_repeat(p,5,1,10,1); }
static void autosave_ctor(void *p,void *raw,uint32_t id,const void *meta,uint32_t count,bool flag) {ui84_host_autosave_ctor(p,raw,id,meta,count,flag);}
static uint32_t enum_get(void *p) {return ui84_host_enum_get(p);}
static void attach(void *p,void *c,int32_t x,int32_t y,uint32_t flags) { ui84_host_attach(p,c,x,y,flags,0); }
static void show(void *p) { ui84_host_show(p); }
static void icon_update(void *p) { ui84_host_icon_update(p); }
static void grid_ctor(void *p,void *dto,uint32_t i,void *s,void *m,bool secondary) { ui84_host_grid_ctor(p,dto,i,s,m,secondary); }
static uintptr_t capture_show_target() { return ui84_host_capture_show_target(); }
static uintptr_t delay_label_target_107() { return ui84_host_delay_label_target_107(); }
static uintptr_t standby_image_target_108() { return ui84_host_standby_image_target_108(); }
static uint32_t current_index(void *p) { return ui84_host_index(p); }
static Rect stock_icon_draw(void *p,void *s,const Rect *d,const Rect *c) { return ui84_host_icon_draw(p,s,d,c); }
static void fill(void *s,const Rect *r,const Rect *c,const Color *ink) { ui84_host_fill(s,r,c,ink); }
static void notify(void *p) { ui84_host_notify(p); }
#else
static void stock_gesture(void*p,void*e){((void(*)(void*,void*))0x4ac590)(p,e);}
static void stock_gesture_mask(void*p,uint64_t mask){((void(*)(void*,uint64_t))0x4ac700)(p,mask);}
/* Popup ctor w3 is its pixel width (stock WB: 0x4ee83c), not a title ID.
 * The Manual WB title comes from the submenu passed to popup_set. */
static void popup_ctor(void*p){((void(*)(void*,void*,void*,uint32_t,bool))0x4fad38)(p,(void*)manager,nullptr,750u,false);}
static void popup_set(void*p,void*root){((void(*)(void*,void*))0x4fb364)(p,root);}
static int read(uintptr_t p,void *out,size_t n) { return iq4_native_self_read_01(0,p,out,n); }
static void stock_append(void *p,void *c) { ((void(*)(void*,void*))0x4e58b8)(p,c); }
static void numeric_ctor(void *p,void *a) { ((void(*)(void*,const char*,void*,uint32_t,void*,bool))0x545600)(p,"ManualWB84",(void*)manager,IQ4_L10N_MANUAL_WB84,a,true); }
static void repeat(void *p) { ((void(*)(void*,uint32_t,int32_t,uint32_t,int32_t))0x545768)(p,5,1,10,1); }
static void *style(void *p) { return ((void*(*)(void*))0x4f6938)(p); }
static void text_ctor(void *p,void *font) { ((void(*)(void*,int32_t,int32_t,void*,uint32_t,uint32_t))0x4ad164)(p,556,100,font,1,1);((void(*)(void*,uint32_t))0x457b58)(p,5); }
static void set_text(void *p,const char *s) { ((void(*)(void*,const char*))0x457b10)(p,s); }
static void title(void *p,const char *s) { ((void(*)(void*,uint32_t))0x4fa688)(p,UINT32_MAX);((void(*)(void*,const char*))0x4fa65c)(p,s); }
static void stepper_ctor(void *p,void *font,void *images) {
    ((void(*)(void*,int32_t,int32_t,void*,uint32_t,void*,void*))0x4d277c)(p,780,100,(void*)queue,4,font,images);
    ((void(*)(void*,uint32_t,int32_t,uint32_t,int32_t))0x4d2c90)(p,5,1,10,1);
}
static void autosave_ctor(void *p,void *raw,uint32_t id,const void *meta,uint32_t count,bool flag) {
    ((void(*)(void*,void*,uint32_t,const void*,uint32_t,bool))0x597e08)(p,raw,id,meta,count,flag);
}
static uint32_t enum_get(void *p) {return ((uint32_t(*)(void*))0x503768)(p);}
static void attach(void *p,void *c,int32_t x,int32_t y,uint32_t flags) { ((void(*)(void*,void*,int32_t,int32_t,uint32_t,int32_t))0x4ab898)(p,c,x,y,flags,0); }
static void show(void *p) { ((void(*)(void*))0x4e12c8)(p); }
static void icon_update(void *p) { ((void(*)(void*))0x4b8440)(p); }
static void grid_ctor(void *p,void *dto,uint32_t i,void *s,void *m,bool secondary) { ((void(*)(void*,void*,uint32_t,void*,void*,bool))0x507c68)(p,dto,i,s,m,secondary); }
static uintptr_t capture_show_target() { return (uintptr_t)&iq4_capture_mode_show_79; }
static uintptr_t delay_label_target_107() { return (uintptr_t)&iq4_delay_tool_label_wrapper_107; }
static uintptr_t standby_image_target_108() { return (uintptr_t)&iq4_standby_image_draw_wrapper_108; }
static uint32_t current_index(void *p) { return ((uint32_t(*)(void*))0x5aef54)(p); }
static Rect stock_icon_draw(void *p,void *s,const Rect *d,const Rect *c) { return ((Rect(*)(void*,void*,const Rect*,const Rect*))0x4add30)(p,s,d,c); }
static void fill(void *s,const Rect *r,const Rect *c,const Color *ink) { ((void(*)(void*,const Rect*,const Rect*,const Color*))0x46f370)(s,r,c,ink); }
static void notify(void *p) { ((void(*)(void*))0x70f2f8)(p); }
#endif

static int rd(uintptr_t p,void *out,size_t n) {
    return p>=4096 && n && n<=4096 && p<=UINTPTR_MAX-n && read(p,out,n)==1;
}
static int word(uintptr_t p,uintptr_t *out) { uintptr_t again; return rd(p,out,8)&&rd(p,&again,8)&&again==*out; }
static bool pointer(const void *p) { return (uintptr_t)p>=4096&&!((uintptr_t)p&7); }
template<class T> static void put(void *p,size_t o,T v) { memcpy((char*)p+o,&v,sizeof v); }
static bool show_bridge() {
    /* UiDialog::show includes an existing exact BL replacement. Its neighbours
     * stay stock-pinned; this instruction must name the registered wrapper. */
    uint32_t instruction,again;
    if(!rd(0x4e12f8,&instruction,4)||!rd(0x4e12f8,&again,4)||instruction!=again||
       (instruction&0xfc000000u)!=0x94000000u)return false;
    int64_t displacement=instruction&0x03ffffffu;
    if(displacement&0x02000000)displacement-=0x04000000;
    return 0x4e12f8+displacement*4==(int64_t)capture_show_target();
}
static bool pins() {
    static unsigned checked,allowed;
    if(!checked) {
        checked=1;allowed=1;unsigned char bytes[64];
        for(const auto &p:manual_wb_ui_pins84) {
            for(size_t o=0;o<p.size;o+=sizeof bytes) {
                size_t n=p.size-o;if(n>sizeof bytes)n=sizeof bytes;
                const uintptr_t va=p.va+o;
                /* The complete icon draw window includes the separately
                 * dispatched standby image layer. Keep every other byte
                 * exact, including partial instructions and neighbours. */
                const bool image=va<0x4addf4&&n<=UINTPTR_MAX-va&&va+n>0x4addf0;
                if(!rd(va,bytes,n)||!iq4_delay_tool_pin_compat_107(va,bytes,p.bytes+o,n,
                    image?0x4addf0:0x4ad4ec,image?0xf94027e0:0xf9410fe0,
                    image?standby_image_target_108():delay_label_target_107(),0x14000000u)) { allowed=0;break; }
            }
            if(!allowed)break;
        }
        if(allowed&&!show_bridge())allowed=0;
    }
    return allowed!=0;
}
static bool capture_ui() {
    uintptr_t q,v,m,back;
    if(!iq4_f4_native_current_02(&q)||!word(q,&v)||v!=0xb91f48||
       !word(q+0x1c8,&m)||!word(m,&v)||v!=0xb8f358||!word(m+8,&back)||back!=q)return false;
    if(queue && (queue!=q||manager!=m))return false;
    queue=q;manager=m;return true;
}
static bool on_ui() { return queue&&capture_ui(); }
static bool wb_property(uintptr_t dto) {
    uintptr_t v,meta;uint32_t count,id;
    return word(dto,&v)&&v==0xbbb8c8&&word(dto+0x10,&meta)&&meta==0xf51fb8&&
        rd(dto+0x18,&count,4)&&count==9&&rd(dto+0x1c,&id,4)&&id==107;
}
static bool wb_tree(void *p,void *original) {
    uintptr_t v,node,child,dto;uint32_t id;
    if(!pointer(p)||!pointer(original)||!word((uintptr_t)p,&v)||v!=0xb8f9b8||
       !rd((uintptr_t)p+0x14,&id,4)||id!=107||!word((uintptr_t)original,&v)||v!=0xb8fd40||
       !word((uintptr_t)p+0x18,&v)||v!=0xb8faa0||!word((uintptr_t)p+0x20,&v)||v!=0xc22908||
       !word((uintptr_t)p+0x28,&v)||v!=0xc22960)return false;
    /* The first native leaf is the WhiteBalance DTO in both constructor paths.
     * The hooked third child belongs to a separate native preset setting. */
    if(!word((uintptr_t)p+0x30,&node)||node==(uintptr_t)p+0x28||
       !word(node,&v)||v!=0xb8f958||!word(node+0x18,&child)||
       !word(child,&v)||v!=0xb8fd40||!word(child+0x18,&dto))return false;
    return wb_property(dto);
}
static char *copy(char *out,int32_t n,const char *s) { return iq4_l10n_copy_70(out,n,s); }
static const char *state_text() {
    switch(status) { case Edit:return "Edit values";case Applying:return "Applying...";case Applied:return "Applied";case Failed:return "Could not apply white balance";case WriteBlocked157:return "Restart required";default:return "Unavailable"; }
}
static char *number(char *out,int32_t n,int32_t value,const char *suffix) {
    char reversed[12],forward[32];unsigned c=0,i=0;int64_t v=value;
    if(v<0){forward[i++]='-';v=-v;}
    do {reversed[c++]=(char)('0'+v%10);v/=10;} while(v);
    while(c)forward[i++]=reversed[--c];
    while(suffix&&*suffix&&i+1<sizeof forward)forward[i++]=*suffix++;
    // These labels contain only digits, sign, decimal point and K.
    // Keep the bounded copy without rereading the language on every step.
    forward[i]=0;return iq4_l10n_literal_157(out,n,forward);
}
static char *tint_number(char *out,int32_t n,int32_t tenths) {
    // Preserve the minus sign for -0.x without floating point printf support.
    char digits[32],fraction[3]={'.',char('0'+(tenths<0?
        -int64_t(tenths):tenths)%10),0};
    if(tenths<0&&tenths>-10) {
        digits[0]='-';number(digits+1,sizeof digits-1,0,fraction);
    } else number(digits,sizeof digits,tenths/10,fraction);
    return iq4_l10n_literal_157(out,n,digits);
}
static void poll_result() {
    if(status!=Applying||!on_ui())return;
    const int result=iq4_manual_wb_status_84();
    if(result==IQ4_MANUAL_WB_PENDING84||result==IQ4_MANUAL_WB_POLL_UNAVAILABLE157)return;
    if(result==1) {
        int32_t k,t;
        /* Only the submitted values were verified by this transaction.
         * A subsequent edit of Custom 3 is a new, unconfirmed draft. */
        draft_dirty=0;status=Applied;
        if(iq4_manual_wb_get_84(&k,&t)==1) {
            const Iq4ManualWbValues84 values={k,t};
            if(iq4_manual_wb_values_valid_84(&values)){
                if(k!=draft.kelvin||t!=draft.tint_tenths)status=Edit;
                draft=values;
            }
        }
    } else status=result==IQ4_MANUAL_WB_UNKNOWN_BACKEND84?WriteBlocked157:Failed;
}
static bool refresh_draft() {
    poll_result();
    if(status==WriteBlocked157)return false;
    if(status==Applying)return draft_valid!=0;
    if(draft_dirty)return draft_valid!=0;
    int32_t k,t;
    if(!on_ui()) {status=Unavailable;draft_valid=0;return false;}
    // A transient read failure must never seed a dirty 5000 K draft.
    // Only a repeatable range rejection permits an editable default.
    const int first=iq4_manual_wb_get_84(&k,&t);
    const int result=first==1?1:iq4_manual_wb_get_84(&k,&t);
    if(result!=1){
        if(first!=result||(result!=IQ4_MANUAL_WB_VALUE_BACKEND84&&result!=IQ4_MANUAL_WB_CONVERSION_BACKEND84)||
           iq4_manual_wb_available_84()!=1) {status=Unavailable;draft_valid=0;return false;}
        /* Original C3 may contain an undecodable factory sentinel. This is an
         * unapplied starting draft, never presented as the current camera WB. */
        draft={5000,0};draft_valid=1;draft_dirty=1;status=Edit;return true;
    }
    const Iq4ManualWbValues84 v={k,t};
    if(!iq4_manual_wb_values_valid_84(&v)) {status=Unavailable;draft_valid=0;return false;}
    if(status==Applied&&(k!=draft.kelvin||t!=draft.tint_tenths))status=Edit;
    draft=v;draft_valid=1;if(status!=Applied&&status!=Failed)status=Edit;return true;
}
static unsigned item_axis(void *p) {
    for(const auto &tree:trees)if(!tree.blocked)for(unsigned i=0;i<Items;++i)if(p&&p==tree.items[i])return i;
    return Items;
}
static char *menu_name(void*,char *out,int32_t n) {return copy(out,n,"Manual");}
static char *menu_value(void*,char *out,int32_t n) {refresh_draft();return copy(out,n,state_text());}
static char *item_name(void *p,char *out,int32_t n) {
    const char *const labels[Items]={"Temperature","Tint","Apply","Restore to default"};unsigned a=item_axis(p);
    return copy(out,n,a<Items?labels[a]:"");
}
static char *item_value(void *p,char *out,int32_t n) {
    unsigned a=item_axis(p);if(a>=Items)return copy(out,n,"");
    if(a<Apply&&numeric[a].blocked)return copy(out,n,"Unavailable");
    poll_result();
    if(a==Apply)return copy(out,n,state_text());
    if(status==WriteBlocked157)return copy(out,n,"Unavailable");
    if(a==Restore)return copy(out,n,"5000 K / 0");
    if(!draft_valid&&!refresh_draft())return copy(out,n,"Unavailable");
    return a==Temperature?number(out,n,draft.kelvin," K"):tint_number(out,n,draft.tint_tenths);
}
static char *pick_name(void*,char *out,int32_t n) {return copy(out,n,"Pick: Get current values");}
static const char *pick_status(int result) {
    return result==1?"Approximate values":result==0?"No sample yet":"Unavailable";
}
static char *pick_summary(void*,char *out,int32_t n) {
    Iq4WbReadout88 value;uint32_t origin;
    return copy(out,n,pick_status(iq4_manual_wb_last_pick_88(&value,&origin)));
}
static unsigned pick_axis(void *p) {
    for(const auto &tree:trees)for(unsigned i=0;i<PickItems;++i)
        if(p&&p==tree.pick_items[i])return i;
    return PickItems;
}
static char *pick_item_name(void *p,char *out,int32_t n) {
    const char *const names[]={"Temperature","Tint","Last pick source","Status"};
    const unsigned axis=pick_axis(p);return copy(out,n,axis<PickItems?names[axis]:"");
}
static char *pick_item_value(void *p,char *out,int32_t n) {
    const unsigned axis=pick_axis(p);if(axis>=PickItems)return copy(out,n,"");
    Iq4WbReadout88 value;uint32_t origin;
    const int result=iq4_manual_wb_last_pick_88(&value,&origin);
    if(axis==PickStatus)return copy(out,n,pick_status(result));
    if(result!=1)return copy(out,n,"--");
    if(axis==PickSource)return copy(out,n,origin==1?"Live View":"Playback");
    if(axis==PickTemperature)return number(out,n,value.kelvin," K");
    return tint_number(out,n,value.tint_tenths);
}
static uint32_t pick_no_action(void*) {return 0;}
static uint32_t pick_read_only(void*) {return 1;} // Legible values; tap is inert.
static void refresh_numeric(unsigned axis) {
    Numeric &v=numeric[axis];if(!v.label)return;
    if(axis==Temperature)number(v.value,sizeof v.value,draft.kelvin," K");
    else tint_number(v.value,sizeof v.value,draft.tint_tenths);
    set_text(v.label,v.value);
}
static void adjust(void *p,int32_t amount) {
    Adjust *a=(Adjust*)p;
    if((p!=&numeric[0].adjust&&p!=&numeric[1].adjust)||a->axis>1||!draft_valid||status==Applying||
       status==WriteBlocked157||!on_ui())return;
    // Numeric controls are resident. A queued arrow or key can outlive
    // the popup or arrive while the other axis is on top.
    uintptr_t tail,dialog,again,priority,override_dialog;
    if(!word(manager+0x58,&priority)||priority!=manager+0x50||
       !word(manager+0xc8,&override_dialog)||override_dialog)return;
    if(!numeric[a->axis].dialog||!word(manager+0x88,&tail)||tail==manager+0x78||
       tail>UINTPTR_MAX-32||!word(tail+24,&dialog)||dialog!=(uintptr_t)numeric[a->axis].dialog||
       !word(manager+0x88,&again)||again!=tail)return;
    int64_t v=a->axis==Temperature?draft.kelvin:draft.tint_tenths;
    v+=(int64_t)amount*step_values[a->axis][selected_step[a->axis]];
    const int32_t lo=a->axis==Temperature?IQ4_MANUAL_WB_MIN_K84:IQ4_MANUAL_WB_MIN_TINT84;
    const int32_t hi=a->axis==Temperature?IQ4_MANUAL_WB_MAX_K84:IQ4_MANUAL_WB_MAX_TINT84;
    if(v<lo)v=lo;if(v>hi)v=hi;
    int32_t &value=a->axis==Temperature?draft.kelvin:draft.tint_tenths;
    if(value==(int32_t)v)return;
    value=(int32_t)v;draft_dirty=1;status=Edit;refresh_numeric(a->axis);
}
/* The numeric dialog routes physical keys only. Its constructor does not
 * create touchscreen controls. Derive the native arrow stepper, retaining its
 * two button observers, hit testing, hold timer and widget layout. */
static void stepper_change(void *p,int32_t count,bool increase) {
    if(count<=0)return;
    for(auto &v:numeric)if(v.control==p) {
        adjust(&v.adjust,increase?count:-count);return;
    }
}
static void stepper_up(void *p,int32_t n) {stepper_change(p,n,true);}
static void stepper_down(void *p,int32_t n) {stepper_change(p,n,false);}
static bool stepper_vtable() {
    if(stepper_table[2])return true;
    for(unsigned i=0;i<47;++i)if(!word(0xb8c498+8*i,stepper_table+i))return false;
    /* Base has pure/empty destructor slots, but provides these exact complete
     * and deleting destructors for its 0xe8-byte object. */
    stepper_table[2]=0x4d3a04;stepper_table[3]=0x4d3a88;
    stepper_table[2+0x158/8]=(uintptr_t)stepper_up;
    stepper_table[2+0x160/8]=(uintptr_t)stepper_down;
    return true;
}
static const uintptr_t adjustment_table[13]={0,0,0,0,0,0,0,0,0,0,0,0,(uintptr_t)adjust};
static bool in_stack(void *dialog) {
    const uintptr_t h=manager+0x78;uintptr_t node;
    if(!word(h+8,&node))return true;
    for(unsigned n=0;node!=h&&n<32;++n) {
        uintptr_t value,next;if(!word(node+24,&value)||!word(node+8,&next))return true;
        if(value==(uintptr_t)dialog)return true;node=next;
    }
    return node!=h;
}
static bool open_numeric(unsigned axis) {
    if(axis>1||status==Applying||!on_ui()||(!draft_dirty&&!refresh_draft())||!draft_valid)return false;
    for(const auto &v:numeric)if(v.dialog&&in_stack(v.dialog))return false;
    Numeric &v=numeric[axis];if(v.blocked)return false;
    try {
        if(!v.dialog) {
            /* A constructor failure has ambiguous intrusive ownership. Hold
             * this axis after one attempt, preventing repeated resident leaks. */
            const Status previous=status;v.blocked=1;status=Unavailable;
            void *dialog=nullptr,*label=nullptr,*control=nullptr;uintptr_t panel,font,images,center;
            if(!iq4_f4_menu_new_03(0x120,&dialog)||!dialog)return false;
            v.adjust={adjustment_table,axis};numeric_ctor(dialog,&v.adjust);repeat(dialog);
            if(!word((uintptr_t)dialog+0xd8,&panel)||!pointer((void*)panel))return false;
            void *s=style((void*)manager);
            if(!word((uintptr_t)s+0x10,&font)||!pointer((void*)font)||
               !word((uintptr_t)s+8,&images)||!pointer((void*)images)||!stepper_vtable()||
               !iq4_f4_menu_new_03(0xe8,&control)||!control||
               !iq4_f4_menu_new_03(0xa8,&label)||!label)return false;
            stepper_ctor(control,(void*)font,(void*)images);
            put(control,0,(uintptr_t)&stepper_table[2]);
            if(!word((uintptr_t)control+0x90,&center)||!pointer((void*)center))return false;
            text_ctor(label,(void*)font);attach((void*)center,label,0,0,15);
            attach((void*)panel,control,10,140,0);
            v.dialog=dialog;v.label=label;v.control=control;
            v.blocked=0;status=previous;
        }
        title(v.dialog,iq4_l10n_text_70(axis==Temperature?"Temperature":"Tint"));
        refresh_numeric(axis);show(v.dialog);return true;
    } catch(...) { status=Unavailable;return false; }
}
static uint32_t activate(void *p) {
    const unsigned axis=item_axis(p);if(axis>=Items||!on_ui())return 0;
    poll_result();if(status==Applying||status==WriteBlocked157)return 0;
    if(axis<Apply) {open_numeric(axis);return 0;}
    if(!draft_valid&&!refresh_draft())return 0;
    if(axis==Restore) {
        draft={5000,0};draft_valid=1;draft_dirty=1;status=Edit;
        refresh_numeric(Temperature);refresh_numeric(Tint);
        iq4_manual_wb_refresh_ui_84();return 0;
    }
    if(!iq4_manual_wb_values_valid_84(&draft)) {status=Failed;return 0;}
    /* Exactly one backend request per Apply activation. Arrow/hold callbacks
     * never call a native property setter or storage writer. */
    const int result=iq4_manual_wb_apply_84(draft.kelvin,draft.tint_tenths);
    if(result==IQ4_MANUAL_WB_PENDING84)status=Applying;
    else if(result==1) {draft_dirty=0;status=Applied;}
    else status=result==IQ4_MANUAL_WB_UNKNOWN_BACKEND84?WriteBlocked157:Failed;
    return 0; /* Retain the manual page so the native popup redraws feedback. */
}
static uint32_t enabled(void *p) {
    const unsigned axis=item_axis(p);
    if(axis>=Items||(axis<Apply&&numeric[axis].blocked)||!on_ui())return 0;
    poll_result();
    return status!=Applying&&status!=WriteBlocked157&&(draft_valid||refresh_draft())?1u:0u;
}
static unsigned step_axis(void *p) {
    for(const auto &tree:trees)if(!tree.blocked)for(unsigned a=0;a<StepAxes;++a)
        if(p&&p==tree.step_axes[a])return a;
    return StepAxes;
}
static bool step_choice(void *p,unsigned &axis,unsigned &choice) {
    for(const auto &tree:trees)if(!tree.blocked)for(unsigned a=0;a<StepAxes;++a)
        for(unsigned c=0;c<StepChoices;++c)if(p&&p==tree.step_items[a][c]) {
            axis=a;choice=c;return true;
        }
    return false;
}
static char *step_number(char *out,int32_t n,unsigned a,unsigned c) {
    return a==Temperature?number(out,n,step_values[a][c]," K"):
        tint_number(out,n,step_values[a][c]);
}
static char *step_menu_name(void *p,char *out,int32_t n) {
    const unsigned a=step_axis(p);
    return copy(out,n,a==Temperature?"Temperature":a==Tint?"Tint":"Step");
}
static char *step_menu_value(void *p,char *out,int32_t n) {
    const unsigned a=step_axis(p);
    return a<StepAxes?step_number(out,n,a,selected_step[a]):copy(out,n,"");
}
static char *step_item_name(void *p,char *out,int32_t n) {
    unsigned a,c;return step_choice(p,a,c)?step_number(out,n,a,c):copy(out,n,"");
}
static char *step_item_value(void *p,char *out,int32_t n) {
    unsigned a,c;return copy(out,n,step_choice(p,a,c)&&selected_step[a]==c?"Selected":"");
}
static uint32_t step_enabled(void *p) {
    unsigned a,c;
    return step_choice(p,a,c)&&on_ui()&&status!=Applying&&status!=WriteBlocked157;
}
static uint32_t select_step(void *p) {
    unsigned a,c;
    if(!step_enabled(p)||!step_choice(p,a,c))return 0;
    selected_step[a]=c; // Changing increment never changes or applies the draft.
    return 1; // Native navigator returns to the Step menu.
}
static bool tables() {
    if(tables_ready)return true;
    for(unsigned i=0;i<24;++i)if(!word(0xb8f9a8+8*i,menu_table+i))return false;
    for(unsigned i=0;i<22;++i)if(!word(0xb90738+8*i,item_table+i))return false;
    menu_table[5]=(uintptr_t)menu_name;menu_table[6]=(uintptr_t)menu_value;
    item_table[5]=(uintptr_t)item_name;item_table[6]=(uintptr_t)item_value;item_table[12]=(uintptr_t)activate;
    item_table[2+0x60/8]=(uintptr_t)enabled;
    memcpy(pick_menu_table,menu_table,sizeof menu_table);
    memcpy(pick_item_table,item_table,sizeof item_table);
    pick_menu_table[5]=(uintptr_t)pick_name;pick_menu_table[6]=(uintptr_t)pick_summary;
    pick_item_table[5]=(uintptr_t)pick_item_name;pick_item_table[6]=(uintptr_t)pick_item_value;
    pick_item_table[12]=(uintptr_t)pick_no_action;
    pick_item_table[2+0x60/8]=(uintptr_t)pick_read_only;
    memcpy(step_menu_table,menu_table,sizeof menu_table);
    memcpy(step_item_table,item_table,sizeof item_table);
    step_menu_table[5]=(uintptr_t)step_menu_name;step_menu_table[6]=(uintptr_t)step_menu_value;
    step_item_table[5]=(uintptr_t)step_item_name;step_item_table[6]=(uintptr_t)step_item_value;
    step_item_table[12]=(uintptr_t)select_step;step_item_table[2+0x60/8]=(uintptr_t)step_enabled;
    tables_ready=1;return true;
}
static bool construct(void **out,size_t bytes,uintptr_t ctor,uintptr_t *table) {
    if(!iq4_f4_menu_new_03(bytes,out)||!*out||!iq4_f4_menu_ctor_03(ctor,*out))return false;
    put(*out,0,(uintptr_t)&table[2]);return true;
}
static bool build_tree(unsigned index) {
    if(index>=Trees||building)return false;
    Tree &t=trees[index];
    if(t.ready)return true;
    if(t.blocked)return false;
    building=1;
    if(!tables()||!construct(&t.menu,0x118,0x4e5744,menu_table))goto fail;
    iq4_l10n_title_bind_70(t.menu,IQ4_L10N_MANUAL_WB84);
    for(unsigned i=0;i<Restore;++i)if(!construct(t.items+i,0x38,0x4e9d30,item_table)||
        !iq4_f4_menu_append_03(t.menu,t.items[i]))goto fail;
    if(!construct(&t.step_menu,0x118,0x4e5744,step_menu_table))goto fail;
    iq4_l10n_title_bind_70(t.step_menu,IQ4_L10N_WB_STEP89);
    for(unsigned a=0;a<StepAxes;++a) {
        if(!construct(t.step_axes+a,0x118,0x4e5744,step_menu_table))goto fail;
        iq4_l10n_title_bind_70(t.step_axes[a],a==Temperature?IQ4_L10N_WB_K_STEP89:IQ4_L10N_WB_TINT_STEP89);
        for(unsigned c=0;c<StepChoices;++c)
            if(!construct(&t.step_items[a][c],0x38,0x4e9d30,step_item_table)||
               !iq4_f4_menu_append_03(t.step_axes[a],t.step_items[a][c]))goto fail;
        if(!iq4_f4_menu_append_03(t.step_menu,t.step_axes[a]))goto fail;
    }
    if(!iq4_f4_menu_append_03(t.menu,t.step_menu))goto fail;
    if(!construct(t.items+Restore,0x38,0x4e9d30,item_table)||
       !iq4_f4_menu_append_03(t.menu,t.items[Restore]))goto fail;
    /* The long-press popup borrows only the editor. The picker is a
     * sibling submenu only in the Live View and IQ Settings trees. */
    if(index!=ShortcutTree){
        if(!construct(&t.pick_menu,0x118,0x4e5744,pick_menu_table))goto fail;
        iq4_l10n_title_bind_70(t.pick_menu,IQ4_L10N_WB_PICK88);
        for(unsigned i=0;i<PickItems;++i)if(!construct(t.pick_items+i,0x38,0x4e9d30,pick_item_table)||
            !iq4_f4_menu_append_03(t.pick_menu,t.pick_items[i]))goto fail;
    }
    t.ready=1;building=0;return true;
fail:
    /* No partially built submenu is attached. Objects whose native intrusive
     * ownership cannot be proven after an allocation exception remain resident. */
    t.blocked=1;building=0;return false;
}
static void append(unsigned index,uintptr_t pc,void *parent,void *original) {
    stock_append(parent,original);
    if(index>=ShortcutTree||pc!=(index==0?0x4ee924u:0x4f0e74u)||building||iq4_extensions_installation_stage_02()!=100||
       !pins()||!wb_tree(parent,original)||!capture_ui())return;
    Tree &t=trees[index];if(t.parent||!build_tree(index))return;
    /* A native append can fail after taking ownership. Keep the objects
     * resident, refuse duplicate attachment and isolate this parent. */
    if(!iq4_f4_menu_append_03(parent,t.menu)){
        t.ready=0;t.blocked=1;return;
    }
    t.parent=parent;t.original=original;
    /* The independent read-only picker must not disable an editor that
     * has already been attached, even if its own append is uncertain. */
    (void)iq4_f4_menu_append_03(parent,t.pick_menu);
}

#include "shortcut_136.inc"

static bool k_icon(void *p) {
    uintptr_t parent,dto,v,child,cell,panel;uint32_t index,image;
    if(!word((uintptr_t)p+8,&parent)||!word(parent,&v))return false;
    if(v==0xb86c20||v==(uintptr_t)&shortcut_control_table136[2]) {
        return word(parent+0xc8,&child)&&child==(uintptr_t)p&&word(parent+0xb8,&dto)&&
            wb_property(dto)&&current_index((void*)dto)==8;
    }
    /* Grid icons are below a native panel, not the enum current-value control.
     * Selection may be another WB mode: the cell's own index identifies C3. */
    return v==0xb84aa0&&word(parent+8,&cell)&&word(cell,&v)&&(v==0xb96820||v==(uintptr_t)&shortcut_grid_table136[2])&&
        word(cell+0x90,&panel)&&panel==parent&&word(cell+0xa0,&child)&&child==(uintptr_t)p&&
        word(cell+0x80,&dto)&&wb_property(dto)&&rd(cell+0x88,&index,4)&&index==8&&
        rd((uintptr_t)p+0x88,&image,4)&&image==0x2a7;
}
static Rect icon_draw(void *p,void *surface,const Rect *dest,const Rect *clip) {
    if(!dest||!clip||dest->width<12||dest->height<16||!on_ui()||!k_icon(p))
        return stock_icon_draw(p,surface,dest,clip);
    /* Reuse the native widget foreground colour and clipped Rectangle fill.
     * No firmware resource/image number is assigned to the new K glyph. */
    Color ink,background;uint8_t transparent,guard,visible;
    if(!rd((uintptr_t)p+0x8c,&ink,sizeof ink)||!rd((uintptr_t)p+0x90,&background,sizeof background)||
       !rd((uintptr_t)p+0x40,&transparent,1)||!rd((uintptr_t)p+0x9c,&guard,1)||
       !rd((uintptr_t)p+0x9d,&visible,1))return stock_icon_draw(p,surface,dest,clip);
    /* Match the native icon draw's visibility and background branches. Drawing
     * the original bitmap first would leave C3 visible below the new glyph. */
    if(guard&&!visible)return {0xb73b98,0,0,0,0};
    if(!transparent)fill(surface,dest,clip,&background);
    const int32_t h=dest->height<32?dest->height-4:28,w=h*3/4,stroke=h>=24?3:2;
    const int32_t x=dest->x+(dest->width-w)/2,y=dest->y+(dest->height-h)/2;
    Rect stem={0xb73b98,x,y,stroke,h};fill(surface,&stem,clip,&ink);
    const int32_t half=h/2;
    for(int32_t row=0;row<h;++row) {
        const int32_t dx=(row<half?half-1-row:row-half)*(w-stroke)/(half?half:1);
        Rect r={0xb73b98,x+stroke+dx,y+row,stroke,1};fill(surface,&r,clip,&ink);
    }
    return *dest;
}
static bool derive_icon(uintptr_t child) {
    if(!icon_ready) {
        for(unsigned i=0;i<46;++i)if(!word(0xb848e0+8*i,icon_table+i))return false;
        icon_table[2+0xa0/8]=(uintptr_t)icon_draw;icon_ready=1;
    }
    put((void*)child,0,(uintptr_t)&icon_table[2]);return true;
}
}
extern "C" void iq4_manual_wb_append_lv_84(void *p,void *o) { append(0,0x4ee924,p,o); }
extern "C" void iq4_manual_wb_append_iq_84(void *p,void *o) { append(1,0x4f0e74,p,o); }
extern "C" void iq4_manual_wb_icon_init_84(void *p) {
    icon_update(p); /* The original constructor calls this exactly once. */
    uintptr_t v,dto,child;
    if(iq4_extensions_installation_stage_02()!=100||!pins()||!pointer(p)||
       !word((uintptr_t)p,&v)||v!=0xb86c20||!word((uintptr_t)p+0xb8,&dto)||!wb_property(dto)||
       !word((uintptr_t)p+0xc8,&child)||!word(child,&v)||v!=0xb848f0||!capture_ui())return;
    derive_icon(child);
    derive_shortcut136(p,false);
}

extern "C" void iq4_manual_wb_grid_ctor_84(void *p,void *dto,uint32_t index,
                                           void *s,void *mapping,bool secondary) {
    grid_ctor(p,dto,index,s,mapping,secondary); /* Native ownership/throw ABI. */
    uintptr_t v,stored,child;uint32_t stored_index;
    if(index!=8||iq4_extensions_installation_stage_02()!=100||!pins()||!pointer(p)||
       !wb_property((uintptr_t)dto)||!word((uintptr_t)p,&v)||v!=0xb96820||
       !word((uintptr_t)p+0x80,&stored)||stored!=(uintptr_t)dto||
       !rd((uintptr_t)p+0x88,&stored_index,4)||stored_index!=8||
       !word((uintptr_t)p+0xa0,&child)||!word(child,&v)||v!=0xb848f0||
       !k_icon((void*)child)||!capture_ui())return;
    derive_icon(child);
    derive_shortcut136(p,true);
}

extern "C" void iq4_manual_wb_refresh_ui_84(void) {
    if(iq4_extensions_installation_stage_02()!=100||!pins()||!on_ui())return;
    poll_result();
    for(const auto &t:trees)if(t.ready&&t.menu) {
        try { notify((char*)t.menu+0x60); }
        catch(...) { /* Never unwind a queued callback; still refresh the other tree. */ }
    }
}

/* The auto-save destination is a different enum from the WB mode selector.
 * Keep C3/Manual available as a WB mode, but offer only C1/C2 to the picker. */
extern "C" void iq4_manual_wb_autosave_ctor_86(void *p,void *raw,uint32_t id,
                                              const void *meta,uint32_t count,bool flag) {
    const bool exact=id==125&&(uintptr_t)meta==0xf54490&&count==3;
    autosave_ctor(p,raw,id,meta,exact?2:count,flag);
}
extern "C" uint32_t iq4_manual_wb_picker_target_86(void *raw) {
    const uint32_t target=enum_get(raw);
    /* Both exact picker callsites use 0 as their no-write/default case. This
     * also protects a previously persisted C3 target before the user changes
     * it. Do not silently redirect a write into someone else's C1/C2 preset. */
    return target==7?0:target;
}
