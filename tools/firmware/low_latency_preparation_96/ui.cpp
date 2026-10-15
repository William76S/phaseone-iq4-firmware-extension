#include "ui_pins.h"
#include "runtime.h"
#include "../standby_trace_99/trace.h"
#include "../localization_70/localization.h"
#include "../f4_native_menu_03/native_calls.h"
#include "../f4_native_source_02/native_calls.h"
#include "../native_runtime_01/self_read.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>

extern "C" uint32_t iq4_extensions_installation_stage_02(void);
extern "C" unsigned iq4_standby_mode_96(void);
extern "C" void iq4_standby_set_mode_96(unsigned);
extern "C" void iq4_standby_camera_append_96(void*,void*);

namespace {
static void *parent_bound,*mode_menu,*mode_items[2];
static uintptr_t queue,manager,menu_table[24],item_table[22];
static unsigned building,held;
static const char *const modes[2]={"Original","Always On"};
#ifdef IQ4_STANDBY_UI_HOST96
extern "C" int ui96_host_read(uintptr_t,void*,size_t);
extern "C" void ui96_host_append(void*,void*);
static int read(uintptr_t p,void *out,size_t n) {return ui96_host_read(p,out,n);}
static void original_append(void *p,void *c) {ui96_host_append(p,c);}
static uintptr_t bridge_target() {return 0xa00000;}
#else
static int read(uintptr_t p,void *out,size_t n) {return iq4_native_self_read_01(0,p,out,n);}
static void original_append(void *p,void *c) {((void(*)(void*,void*))0x4e58b8)(p,c);}
static uintptr_t bridge_target() {return (uintptr_t)&iq4_standby_camera_append_96;}
#endif
static int rd(uintptr_t p,void *out,size_t n) {
    return p>=4096&&n&&n<=4096&&p<=UINTPTR_MAX-n&&read(p,out,n)==1;
}
static bool word(uintptr_t p,uintptr_t *out) {
    uintptr_t again;return rd(p,out,8)&&rd(p,&again,8)&&*out==again;
}
static bool pointer(const void *p) {return (uintptr_t)p>=4096&&!((uintptr_t)p&7);}
static void put(void *p,size_t off,uintptr_t v) {memcpy((char*)p+off,&v,8);}
static char *copy(char *b,int32_t n,const char *s) {return iq4_l10n_copy_70(b,n,s);}
static bool pins() {
    unsigned char bytes[64];
    for(const auto &p:standby_ui_pins96)for(size_t at=0;at<p.size;at+=sizeof bytes) {
        size_t n=p.size-at;if(n>sizeof bytes)n=sizeof bytes;
        if(!rd(p.va+at,bytes,n)||memcmp(bytes,p.bytes+at,n))return false;
    }
    /* The one changed instruction must be this exact registered BL, not just
     * any branch into the extension region. All neighbours remain stock. */
    uint32_t code,again;
    if(!rd(0x4f30b0,&code,4)||!rd(0x4f30b0,&again,4)||code!=again||
       (code&0xfc000000u)!=0x94000000u)return false;
    int64_t displacement=code&0x03ffffffu;
    if(displacement&0x02000000)displacement-=0x04000000;
    return 0x4f30b0+displacement*4==(int64_t)bridge_target();
}
static bool capture_ui() {
    uintptr_t q,v,m,back;
    if(!iq4_f4_native_current_02(&q)||!word(q,&v)||v!=0xb91f48||
       !word(q+0x1c8,&m)||!word(m,&v)||v!=0xb8f358||
       !word(m+8,&back)||back!=q)return false;
    if(queue&&(queue!=q||manager!=m))return false;
    queue=q;manager=m;return true;
}
static bool on_ui() {return queue&&capture_ui();}
static int present(void *parent,void *item) {
    const uintptr_t head=(uintptr_t)parent+0x28;
    uintptr_t v,p,tail,prev=head,next,back,value;
    unsigned count=0,found=0;
    if(!word((uintptr_t)parent+0x18,&v)||v!=0xb8faa0||
       !word((uintptr_t)parent+0x20,&v)||v!=0xc22908||
       !word(head,&v)||v!=0xc22960||!word(head+8,&p)||!word(head+16,&tail))return -1;
    while(p!=head) {
        if(!p||(p&7)||++count>64||!word(p,&v)||v!=0xb8f958||
           !word(p+8,&next)||!word(p+16,&back)||back!=prev||
           !word(p+24,&value))return -1;
        if(item&&value==(uintptr_t)item)++found;
        prev=p;p=next;
    }
    return tail==prev&&found<=1?(int)found:-1;
}
static bool camera_tree(void *parent,void *original) {
    uintptr_t v,node,leaf;uint32_t title;
    if(!pointer(parent)||!pointer(original)||!word((uintptr_t)parent,&v)||v!=0xb8f9b8||
       !rd((uintptr_t)parent+0x14,&title,4)||title!=0x179||present(parent,original)!=1||
       !word((uintptr_t)parent+0x30,&node)||node==(uintptr_t)parent+0x28||
       !word(node+24,&leaf)||!word(leaf,&v)||v!=0xb8fd40)return false;
    return true;
}
static unsigned index(void *p) {
    for(unsigned i=0;i<2;++i)if(p&&p==mode_items[i])return i;
    return 2;
}
static char *menu_name(void*,char *b,int32_t n) {return copy(b,n,"Standby Mode");}
static char *menu_value(void*,char *b,int32_t n) {
    const unsigned m=iq4_standby_mode_96();
    if(m==1&&!iq4_standby_active_103())return copy(b,n,"Paused in LV");
    return copy(b,n,m<2?modes[m]:"Unavailable");
}
static char *item_name(void *p,char *b,int32_t n) {
    const unsigned i=index(p);return copy(b,n,i<2?modes[i]:"");
}
static char *item_value(void *p,char *b,int32_t n) {
    const unsigned i=index(p);return copy(b,n,i<2&&iq4_standby_mode_96()==i?"Selected":"");
}
static uint32_t enabled(void *p) {return !held&&index(p)<2&&on_ui();}
static uint32_t activate(void *p) {
    if(!enabled(p))return 0;
    const unsigned wanted=index(p);
    /* The native UI owns no mode copy. The backend handles admission/cancel;
     * rejected selections cannot leave a fictitious checkmark behind. */
    iq4_standby_set_mode_96(wanted);
    return iq4_standby_mode_96()==wanted?1:0;
}
static bool construct(void **out,size_t bytes,uintptr_t ctor,uintptr_t *table) {
    if(!iq4_f4_menu_new_03(bytes,out)||!*out||!iq4_f4_menu_ctor_03(ctor,*out))return false;
    put(*out,0,(uintptr_t)&table[2]);return true;
}
static void add(void *parent,void *original) {
    if(parent_bound||held||building||iq4_extensions_installation_stage_02()!=100||
       !pins()||!camera_tree(parent,original)||!capture_ui())return;
    building=1;
    // Keep internal observation preparation outside the sync interrupt thread.
    // No diagnostic page or observation counters are exposed in this menu.
    (void)iq4_standby_trace_prepare_99();
    for(unsigned i=0;i<24;++i)if(!word(0xb8f9a8+8*i,menu_table+i))goto fail;
    for(unsigned i=0;i<22;++i)if(!word(0xb90738+8*i,item_table+i))goto fail;
    menu_table[5]=(uintptr_t)menu_name;menu_table[6]=(uintptr_t)menu_value;
    item_table[5]=(uintptr_t)item_name;item_table[6]=(uintptr_t)item_value;
    item_table[12]=(uintptr_t)activate;item_table[14]=(uintptr_t)enabled;
    if(!construct(&mode_menu,0x118,0x4e5744,menu_table))goto fail;
    iq4_l10n_title_bind_70(mode_menu,IQ4_L10N_STANDBY96);
    for(unsigned i=0;i<2;++i)if(!construct(mode_items+i,0x38,0x4e9d30,item_table)||
        !iq4_f4_menu_append_03(mode_menu,mode_items[i]))goto fail;
    if(!iq4_f4_menu_append_03(parent,mode_menu)||present(parent,mode_menu)!=1)goto fail;
    parent_bound=parent;building=0;return;
fail:
    /* A failed detached tree stays resident: guessed intrusive destruction
     * would risk double-freeing children already owned by its native list. */
    held=1;building=0;
}
}

/* Only the technical-camera factory's final append is redirected here.
 * XF/other Camera variants and the original child's exception ABI are intact. */
extern "C" void iq4_standby_camera_append_96(void *parent,void *original) {
    original_append(parent,original);
    add(parent,original);
}
