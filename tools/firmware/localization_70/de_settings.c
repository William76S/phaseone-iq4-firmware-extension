#include "localization.h"
extern void iq4_capacity_ui_refresh_70(void);
#include "../double_exposure_74/core.h"
#include <stddef.h>
#include <string.h>
#ifndef IQ4_DE_SETTINGS_HOST75
#include "../f4_native_menu_03/code_pins.h"
#include "../melody_99/shared_pins.h"
#include "../f4_quick_control_62/event_pin.h"
#endif

/* Native process-lifetime SubMenu/EventMenuItem clones. Every list node and
 * navigator stays factory-owned. This popup only borrows the resident root. */
enum { STATUS, SAVE, ITEMS };
static const unsigned opacity_values[] = {0,10,20,25,30,40,50,60,70,75,80,90,100};
enum { OPACITY_ITEMS = sizeof opacity_values / sizeof opacity_values[0] };
static void *menu, *opacity_menu, *items[ITEMS], *opacity_items[OPACITY_ITEMS];
static uintptr_t menu_table[24], item_table[22];
static unsigned building, ready, failed;
static const char *const names[ITEMS] = {"Status", "Save Composite JPEG"};

#ifdef IQ4_DE_SETTINGS_HOST75
extern uintptr_t settings_test_word(uintptr_t);
extern int settings_test_pins(void);
extern int settings_test_new(size_t,void**);
extern int settings_test_ctor(uintptr_t,void*);
extern int settings_test_append(void*,void*);
extern void settings_test_notify(void*);
static uintptr_t word(uintptr_t p) {return settings_test_word(p);}
static int pins(void) {return settings_test_pins();}
#define allocate settings_test_new
#define construct settings_test_ctor
#define append settings_test_append
static void notify(void *p) {settings_test_notify(p);}
#else
extern int iq4_f4_menu_new_03(size_t,void**);
extern int iq4_f4_menu_ctor_03(uintptr_t,void*);
extern int iq4_f4_menu_append_03(void*,void*);
extern int iq4_f4_native_event_notify_02(void*);
static uintptr_t word(uintptr_t p) {uintptr_t v;memcpy(&v,(void*)p,8);return v;}
static int pins(void) {
    if(memcmp((void*)0x70f2f8,event_pin62,sizeof event_pin62))return 0;
    for(size_t i=0;i<sizeof iq4_f4_menu_pins_03/sizeof *iq4_f4_menu_pins_03;++i) {
        const Iq4F4MenuPin03 *p=&iq4_f4_menu_pins_03[i];
        if(!iq4_ui_melody_pin_99(p->va,(void*)p->va,p->bytes,p->length))return 0;
    }
    return 1;
}
#define allocate iq4_f4_menu_new_03
#define construct iq4_f4_menu_ctor_03
#define append iq4_f4_menu_append_03
static void notify(void *p) {(void)iq4_f4_native_event_notify_02(p);}
#endif

static void put(void *p,uintptr_t v) {memcpy(p,&v,8);}
static char *text(char *b,int32_t n,const char *s) { return iq4_l10n_copy_70(b,n,s); }
static char *percentage(char *b,int32_t n,unsigned value) {
    char digits[3];unsigned used=0,out=0;
    if(!b||n<=0)return(char*)"";
    do {digits[used++]=(char)('0'+value%10u);value/=10u;}while(value&&used<3);
    while(used&&out+1u<(unsigned)n)b[out++]=digits[--used];
    if(out+1u<(unsigned)n)b[out++]='%';b[out]=0;return b;
}
static unsigned index_of(void *p) {
    for(unsigned i=0;i<ITEMS;++i)if(p&&p==items[i])return i;return ITEMS;
}
static unsigned opacity_index(void *p) {
    for(unsigned i=0;i<OPACITY_ITEMS;++i)if(p&&p==opacity_items[i])return i;return OPACITY_ITEMS;
}
static int view(Iq4DeView74 *v) {
    memset(v,0,sizeof *v);
    return iq4_de_settings_view_157(v)==1&&v->enabled<=1&&v->phase<=IQ4_DE_HOLD74&&v->opacity<=100&&v->save<=1;
}
static const char *status(const Iq4DeView74 *v) {
    if(!v)return "Unavailable";
    if(v->error==1)return "Capture Interrupted";
    if(v->error==2)return "Reference Capacity Full";
    if(v->error==3)return "Capture Identity Changed";
    if(v->error==7)return "Memory Unavailable";
    if(v->error==8)return "Composite Mix Failed";
    if(v->error==4)return "Use Nice Preview";
    if(v->error==5)return iq4_de_storage_eligible_on_ui_74()==0?
        "Requires JPEG or Both":"Storage Unavailable";
    if(v->error==6)return "Source Not Ready";
    if(v->error==9)return "Composite Not Saved";
    if(v->error==10)return "Restart Required";
    if(v->error==11)return "Settings Not Saved";
    if(v->error==13)return "Video Enabled";
    if(v->error==14)return "Settings Unavailable";
    if(v->error==15)return "Save unconfirmed";
    if(v->error||v->phase==IQ4_DE_HOLD74)return "Error";
    if(!v->enabled||v->phase==IQ4_DE_OFF74)return "Off";
    if(v->phase==IQ4_DE_FIRST74)return "Waiting for First Shot";
    if(v->phase==IQ4_DE_REFERENCE74)return "Waiting for Second Shot";
    if(v->phase==IQ4_DE_SECOND74)return "Completing";
    return "Unavailable";
}
static char *menu_name(void *p,char *b,int32_t n) {
    return text(b,n,p==opacity_menu?"First Shot Opacity":"Double Exposure");
}
static char *menu_value(void *p,char *b,int32_t n) {
    Iq4DeView74 v;int valid=view(&v);
    if(p==opacity_menu)return valid&&v.error!=14?percentage(b,n,v.opacity):text(b,n,"Unavailable");
    return text(b,n,status(valid?&v:NULL));
}
static char *item_name(void *p,char *b,int32_t n) {
    unsigned i=opacity_index(p);
    if(i<OPACITY_ITEMS)return percentage(b,n,opacity_values[i]);
    i=index_of(p);return text(b,n,i<ITEMS?names[i]:"");
}
static char *item_value(void *p,char *b,int32_t n) {
    Iq4DeView74 v;int valid=view(&v);unsigned i=opacity_index(p);
    if(i<OPACITY_ITEMS)return text(b,n,valid&&v.error!=14&&v.opacity==opacity_values[i]?"Selected":"");
    i=index_of(p);
    if(i==STATUS)return text(b,n,status(valid?&v:NULL));
    if(!valid||v.error==14)return text(b,n,"Unavailable");
    if(i==SAVE) {
        int eligible=iq4_de_storage_eligible_on_ui_74();
        if(eligible==0)return text(b,n,v.save?"On (requires JPEG or Both)":"Requires JPEG or Both");
        if(eligible!=1)return text(b,n,v.save?"On (storage unavailable)":"Storage Unavailable");
        return text(b,n,v.save?"On":"Off");
    }
    return text(b,n,"");
}
static uint32_t activate(void *p) {
    Iq4DeView74 v;unsigned i=opacity_index(p);uint32_t key,value;
    if(i>=OPACITY_ITEMS&&index_of(p)==SAVE&&(!view(&v)||v.error==14)){
        /* Recover an unseen value first. Inverting a setting which was
         * displayed as unavailable reverses the meaning of this tap. */
        if(iq4_de_prepare_settings_on_ui_157())iq4_de_ui_refresh_on_ui_74();
        return 0;
    }
    if(!iq4_de_prepare_settings_on_ui_157()||!view(&v))return 0;
    if(i<OPACITY_ITEMS) {key=IQ4_DE_OPACITY74;value=opacity_values[i];}
    else {
        i=index_of(p);
        if(i==SAVE) {key=IQ4_DE_SAVE74;value=!v.save;}
        else return 0;
    }
    /* Core is the storage/phase authority, including a mode change between
     * drawing and activation. Do not create a second optimistic UI setting. */
    if(iq4_de_setting_on_ui_74(key,value)==1){iq4_de_ui_refresh_on_ui_74();if(key==IQ4_DE_SAVE74)iq4_capacity_ui_refresh_70();}
    return 0; /* Native selector stays open and rereads current values. */
}
void *iq4_de_settings_root_on_ui_74(void) {
    if(ready)return menu;if(failed||building||!pins())return NULL;building=1;
    for(unsigned i=0;i<24;++i)menu_table[i]=word(0xb8f9a8+8*i);
    for(unsigned i=0;i<22;++i)item_table[i]=word(0xb90738+8*i);
    menu_table[5]=(uintptr_t)menu_name;menu_table[6]=(uintptr_t)menu_value;
    item_table[5]=(uintptr_t)item_name;item_table[6]=(uintptr_t)item_value;item_table[12]=(uintptr_t)activate;
    if(!allocate(0x118,&menu)||!menu||!construct(0x4e5744,menu))goto fail;
    put(menu,(uintptr_t)&menu_table[2]);iq4_l10n_title_bind_70(menu,IQ4_L10N_DE70);
    for(unsigned i=0;i<ITEMS;++i) {
        if(!allocate(0x38,&items[i])||!items[i]||!construct(0x4e9d30,items[i]))goto fail;
        put(items[i],(uintptr_t)&item_table[2]);if(!append(menu,items[i]))goto fail;
    }
    if(!allocate(0x118,&opacity_menu)||!opacity_menu||!construct(0x4e5744,opacity_menu))goto fail;
    put(opacity_menu,(uintptr_t)&menu_table[2]);iq4_l10n_title_bind_70(opacity_menu,IQ4_L10N_DE_OPACITY70);
    for(unsigned i=0;i<OPACITY_ITEMS;++i) {
        if(!allocate(0x38,&opacity_items[i])||!opacity_items[i]||!construct(0x4e9d30,opacity_items[i]))goto fail;
        put(opacity_items[i],(uintptr_t)&item_table[2]);if(!append(opacity_menu,opacity_items[i]))goto fail;
    }
    if(!append(menu,opacity_menu))goto fail;
    ready=1;building=0;return menu;
fail:
    failed=1;building=0;return NULL; /* Retain partial factory graph; never retry/free it. */
}
void iq4_de_settings_refresh_on_ui_74(void) {
    if(ready) {notify((char*)menu+0x60);notify((char*)opacity_menu+0x60);}
}
