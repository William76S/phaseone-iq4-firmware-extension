#include "localization.h"
#include "../f4_quick_control_62/ui.h"
#include "../f4_video_clean_77/selection.h"
#include <stddef.h>
#include <string.h>
#ifndef IQ4_F4_SETTINGS_HOST62
#include "../f4_native_menu_03/code_pins.h"
#include "../melody_99/shared_pins.h"
#include "../f4_quick_control_62/event_pin.h"
#endif
/* Borrowed process-lifetime native menu. Native popup owns only its navigator.
 * All constructors and list nodes remain original. No Start/Stop menu items. */
enum { STATUS, SIZE, CARD, CODEC, ITEMS };
static void *menu,*items[ITEMS];
static uintptr_t menu_table[24],item_table[22];
static unsigned building,ready,failed;
static const char*const names[ITEMS]={"Status","Video Size","Card","Codec"};
#ifdef IQ4_F4_SETTINGS_HOST62
extern uintptr_t settings_test_word(uintptr_t);
extern int settings_test_pins(void);
extern int settings_test_new(size_t,void**);
extern int settings_test_ctor(uintptr_t,void*);
extern int settings_test_append(void*,void*);
extern void settings_test_notify(void*);
static uintptr_t word(uintptr_t a){return settings_test_word(a);}
static int pins(void){return settings_test_pins();}
#define allocate settings_test_new
#define construct settings_test_ctor
#define append settings_test_append
static void notify(void*p){settings_test_notify(p);}
#else
extern int iq4_f4_menu_new_03(size_t,void**);
extern int iq4_f4_menu_ctor_03(uintptr_t,void*);
extern int iq4_f4_menu_append_03(void*,void*);
static uintptr_t word(uintptr_t a){uintptr_t v;memcpy(&v,(void*)a,8);return v;}
static int pins(void){if(memcmp((void*)0x70f2f8,event_pin62,sizeof event_pin62))return 0;for(size_t i=0;i<sizeof iq4_f4_menu_pins_03/sizeof*iq4_f4_menu_pins_03;++i){const Iq4F4MenuPin03*p=&iq4_f4_menu_pins_03[i];if(!iq4_ui_melody_pin_99(p->va,(void*)p->va,p->bytes,p->length))return 0;}return 1;}
#define allocate iq4_f4_menu_new_03
#define construct iq4_f4_menu_ctor_03
#define append iq4_f4_menu_append_03
extern int iq4_f4_native_event_notify_02(void*);
static void notify(void*p){(void)iq4_f4_native_event_notify_02(p);}
#endif
static void put(void*p,uintptr_t v){memcpy(p,&v,8);}
static char *text(char *b,int32_t n,const char *s) { return iq4_l10n_copy_70(b,n,s); }
static unsigned index_of(void*p){for(unsigned i=0;i<ITEMS;++i)if(p&&p==items[i])return i;return ITEMS;}
static int view(Iq4F4UiView03*v){memset(v,0,sizeof*v);return iq4_f4_view_on_ui_62(v)==1&&v->phase<=IQ4_F4_UI_HOLD;}
static const char*phase(unsigned p){
 static const char*const s[]={"Unavailable","Ready","Preparing","Recording","Saving","Recording failed","Restart required"};
 if((p==IQ4_F4_UI_UNAVAILABLE||p==IQ4_F4_UI_IDLE)&&!iq4_f4_mode_enabled_62())return "Off";
 return p<7?s[p]:"Unavailable";
}
static char*status(char*b,int32_t n,const Iq4F4UiView03*v){return text(b,n,v?phase(v->phase):"Open Live View");}
static char*menu_name(void*p,char*b,int32_t n){(void)p;return text(b,n,"Video Settings");}
static char*menu_value(void*p,char*b,int32_t n){(void)p;Iq4F4UiView03 v;return status(b,n,view(&v)?&v:NULL);}
static char*item_name(void*p,char*b,int32_t n){unsigned i=index_of(p);return text(b,n,i<ITEMS?names[i]:"");}
static char*item_value(void*p,char*b,int32_t n){unsigned i=index_of(p);Iq4F4UiView03 v;int valid=view(&v);
 if(i==STATUS)return status(b,n,valid?&v:NULL);
 if(i==SIZE)return text(b,n,iq4_f4_size_choice_on_ui_77()?"764p":"480p");
 if(i==CARD)return text(b,n,!valid?"XQD":v.destination_fs_id==11?"XQD":v.destination_fs_id==10?"SD":"No card");
 return text(b,n,i==CODEC?"H.264 / 24 Mbps":"");
}
static uint32_t activate(void*p){unsigned i=index_of(p);Iq4F4UiView03 v;
 if((i!=CARD&&i!=SIZE)||!view(&v)||v.card_request_held||
    (v.phase!=IQ4_F4_UI_IDLE&&v.phase!=IQ4_F4_UI_UNAVAILABLE&&v.phase!=IQ4_F4_UI_ERROR))return 0;
 int changed=i==SIZE?iq4_f4_size_set_on_ui_77(!iq4_f4_size_choice_on_ui_77()):iq4_f4_set_card_next_on_ui_62()==IQ4_F4_UI_COMPLETE;
 if(changed)iq4_f4_settings_refresh_on_ui_62();return 0;
}
void*iq4_f4_settings_root_on_ui_62(void){if(ready)return menu;if(failed||building||!pins())return NULL;building=1;
 for(unsigned i=0;i<24;++i)menu_table[i]=word(0xb8f9a8+8*i);
 for(unsigned i=0;i<22;++i)item_table[i]=word(0xb90738+8*i);
 menu_table[5]=(uintptr_t)menu_name;menu_table[6]=(uintptr_t)menu_value;
 item_table[5]=(uintptr_t)item_name;item_table[6]=(uintptr_t)item_value;item_table[12]=(uintptr_t)activate;
 if(!allocate(0x118,&menu)||!menu||!construct(0x4e5744,menu))goto fail;put(menu,(uintptr_t)&menu_table[2]);iq4_l10n_title_bind_70(menu,IQ4_L10N_VIDEO70);
 for(unsigned i=0;i<ITEMS;++i){if(!allocate(0x38,&items[i])||!items[i]||!construct(0x4e9d30,items[i]))goto fail;put(items[i],(uintptr_t)&item_table[2]);if(!append(menu,items[i]))goto fail;}
 ready=1;building=0;return menu;
 fail:failed=1;building=0;return NULL; /* Partial native graphs retained, never mistaken for complete menus. */
}
void iq4_f4_settings_refresh_on_ui_62(void){if(ready)notify((char*)menu+0x60);}
