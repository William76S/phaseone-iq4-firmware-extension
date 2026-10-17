#include "localization.h"
#include "../jpeg_4k_rollback_61/size.h"
#include "../f4_native_menu_03/native_calls.h"
#include "../f4_native_source_02/native_calls.h"
#include "../native_runtime_01/self_read.h"
#include "../stock_jpeg_half_status_menu_55/pins.h"
#include "../jpeg_crop_112/settings.h"
#include <string.h>
extern uint32_t iq4_extensions_installation_stage_02(void);
extern uint32_t iq4_tether_status_97(void);
enum { SIZE_CHOICES=2 };
static void *size_menu,*size_items[SIZE_CHOICES],*tether_item,*saved_original;
static void *crop_menu,*crop_items[IQ4_JPEG_CROP_CHOICES112];
static uintptr_t saved_parent,queue,manager,menu_table[24],item_table[22];
static unsigned building,held;
static const char *const labels[SIZE_CHOICES]={"4K","24MP"};
static const uint32_t choices[SIZE_CHOICES]={0,2};
static const char *const crop_labels[IQ4_JPEG_CROP_CHOICES112]={
    "Off","XPan 65:24","16:9","3:2","1:1","5:4","7:6","21:9","17:6","Follow Ratio Mask"};
static int rd(uintptr_t p,void *out,size_t n) {
    return p>=4096&&n&&n<=4096&&p<=UINTPTR_MAX-n&&
        iq4_native_self_read_01(0,p,out,n)==1;
}
static int word(uintptr_t p,uintptr_t *out) {
    uintptr_t again;
    return rd(p,out,8)&&rd(p,&again,8)&&again==*out;
}
static int pins(void) {
    unsigned char b[64];
    for(unsigned i=0;i<sizeof MenuPins01/sizeof *MenuPins01;++i) {
        const struct MenuPin01 *p=MenuPins01+i;
        for(size_t j=0;j<p->bytes;j+=sizeof b) {
            size_t n=p->bytes-j;if(n>sizeof b)n=sizeof b;
            if(!rd(p->va+j,b,n)||memcmp(b,p->data+j,n))return 0;
        }
    }
    return 1;
}
static void put(void *p,size_t offset,uintptr_t value) {
    memcpy((char *)p+offset,&value,8);
}
static char *text(char *b,int32_t n,const char *s) { return iq4_l10n_copy_70(b,n,s); }
static unsigned index_of(void *p) {
    for(unsigned i=0;i<SIZE_CHOICES;++i)if(p&&p==size_items[i])return i;
    return SIZE_CHOICES;
}
static unsigned crop_index(void *p) {
    for(unsigned i=0;i<IQ4_JPEG_CROP_CHOICES112;++i)if(p&&p==crop_items[i])return i;
    return IQ4_JPEG_CROP_CHOICES112;
}
static unsigned choice_index(uint32_t choice) {
    for(unsigned i=0;i<SIZE_CHOICES;++i)if(choice==choices[i])return i;
    return SIZE_CHOICES;
}
static int on_ui(void) {
    uintptr_t q,v,m,back;
    return queue&&iq4_f4_native_current_02(&q)&&q==queue&&word(q,&v)&&v==0xb91f48&&
        word(q+0x1c8,&m)&&m==manager&&word(m,&v)&&v==0xb8f358&&
        word(m+8,&back)&&back==q;
}
static char *menu_name(void *p,char *b,int32_t n) {
    if(p==crop_menu)return text(b,n,"JPEG Crop");
    return text(b,n,p==size_menu?"JPEG Size":"");
}
static char *menu_value(void *p,char *b,int32_t n) {
    if(p==crop_menu){uint32_t choice;
        return text(b,n,iq4_jpeg_crop_get_112(&choice)&&choice<IQ4_JPEG_CROP_CHOICES112?
            crop_labels[choice]:"Unavailable");}
    uint32_t choice;unsigned index=SIZE_CHOICES;
    if(p==size_menu&&iq4_stock_jpeg_extended_size_get_02(&choice))index=choice_index(choice);
    return text(b,n,index<SIZE_CHOICES?labels[index]:"");
}
static char *item_name(void *p,char *b,int32_t n) {
    const unsigned crop=crop_index(p);
    if(crop<IQ4_JPEG_CROP_CHOICES112)return text(b,n,crop_labels[crop]);
    if(p&&p==tether_item)return text(b,n,"Tether Transfer");
    unsigned i=index_of(p);return text(b,n,i<SIZE_CHOICES?labels[i]:"");
}
static char *item_value(void *p,char *b,int32_t n) {
    const unsigned crop=crop_index(p);
    if(crop<IQ4_JPEG_CROP_CHOICES112){uint32_t choice;
        return text(b,n,iq4_jpeg_crop_get_112(&choice)&&choice==crop?"Selected":"");}
    if(p&&p==tether_item){
        static const char *const state[]={"No transfer yet","Rendering JPEG","Sending IIQ",
            "Sending JPEG","Host received","Transfer failed","Waiting for renderer"};
        const uint32_t value=iq4_tether_status_97();
        return text(b,n,value<sizeof state/sizeof *state?state[value]:"Transfer failed");
    }
    unsigned i=index_of(p);uint32_t choice;
    return text(b,n,i<SIZE_CHOICES&&iq4_stock_jpeg_extended_size_get_02(&choice)&&
        choice==choices[i]?"Selected":"");
}
static uint32_t activate(void *p) {
    const unsigned crop=crop_index(p);
    if(crop<IQ4_JPEG_CROP_CHOICES112){
        if(held||!on_ui())return 0;
        /* The shared storage policy admits/saves this independent choice;
         * a failed save leaves the existing selection and checkmark intact. */
        return iq4_jpeg_crop_set_112(crop)==1?1u:0u;
    }
    unsigned i=index_of(p);
    if(i>=SIZE_CHOICES||held||!on_ui())return 0;
    /* Core owns busy/admission and the sole nativeSize=1 choice. A rejection stays in this menu and never publishes a fake value. */
    return iq4_stock_jpeg_extended_size_set_02(choices[i])==1?1u:0u;
}
static int construct(void **out,size_t bytes,uintptr_t ctor,uintptr_t *table) {
    if(!iq4_f4_menu_new_03(bytes,out)||!*out||!iq4_f4_menu_ctor_03(ctor,*out))return 0;
    put(*out,0,(uintptr_t)&table[2]);return 1;
}

/* Replace the child at the existing Storage Setup JPEG Size append. The
 * original PropertyEnum/DTO/event are retained unchanged, never passed enum2.
 * The wrapper still performs the original append once using this return value,
 * then invokes the existing XQD Storage submenu attachment separately. */
void *iq4_stock_jpeg_size_child_02(void *root,void *original,uintptr_t pc) {
    uintptr_t parent=(uintptr_t)root,v,dto,q,m,back;uint32_t title;
    if(pc!=0x4f052c||!root||!original||parent<4096||(parent&7)||
        ((uintptr_t)original&7)||held||building||
        iq4_extensions_installation_stage_02()!=100||!pins()||
        !word(parent,&v)||v!=0xb8f9b8||!rd(parent+0x14,&title,4)||title!=389||
        !word((uintptr_t)original,&v)||v!=0xb8fd40||
        !word((uintptr_t)original+0x18,&dto)||!word(dto,&v)||v!=0xbbf3f8)return original;
    if(!iq4_f4_native_current_02(&q)||!word(q,&v)||v!=0xb91f48||
        !word(q+0x1c8,&m)||!word(m,&v)||v!=0xb8f358||
        !word(m+8,&back)||back!=q)return original;
    if(saved_parent)return saved_parent==parent&&saved_original==original&&
        q==queue&&m==manager?size_menu:original;
    queue=q;manager=m;building=1;
    for(unsigned i=0;i<24;++i)if(!word(0xb8f9a8+8*i,&menu_table[i]))goto fail;
    for(unsigned i=0;i<22;++i)if(!word(0xb90738+8*i,&item_table[i]))goto fail;
    menu_table[5]=(uintptr_t)menu_name;menu_table[6]=(uintptr_t)menu_value;
    item_table[5]=(uintptr_t)item_name;item_table[6]=(uintptr_t)item_value;
    item_table[12]=(uintptr_t)activate;
    if(!construct(&size_menu,0x118,0x4e5744,menu_table))goto fail;
    iq4_l10n_title_bind_70(size_menu,IQ4_L10N_JPEG_SIZE70);
    for(unsigned i=0;i<SIZE_CHOICES;++i)if(!construct(size_items+i,0x38,0x4e9d30,item_table))goto fail;
    if(!construct(&tether_item,0x38,0x4e9d30,item_table))goto fail;
    for(unsigned i=0;i<SIZE_CHOICES;++i)if(!iq4_f4_menu_append_03(size_menu,size_items[i]))goto fail;
    if(!iq4_f4_menu_append_03(size_menu,tether_item))goto fail;
    /* JPEG crop is stored independently. Follow resolves the current mask
     * only when capture is admitted; the menu never changes the LV mask. */
    if(!construct(&crop_menu,0x118,0x4e5744,menu_table))goto fail;
    iq4_l10n_title_bind_70(crop_menu,IQ4_L10N_JPEG_CROP112);
    for(unsigned i=0;i<IQ4_JPEG_CROP_CHOICES112;++i){
        if(!construct(crop_items+i,0x38,0x4e9d30,item_table)||
           !iq4_f4_menu_append_03(crop_menu,crop_items[i]))goto fail;
    }
    if(!iq4_f4_menu_append_03(size_menu,crop_menu))goto fail;
    saved_parent=parent;saved_original=original;building=0;return size_menu;
fail:
    held=1;return original; /* No partial replacement is attached or freed. */
}
