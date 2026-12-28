/* Included after the existing native menu helpers. Each navigator owns its
 * own submenu/list nodes; all leaves share only the atomic viewfinder choice. */
#include "../f4_quick_control_62/ui.h"
static void *zoom_menus132[MENUS],*zoom_items132[MENUS][IQ4_ZOOM_COUNT132];
static uintptr_t zoom_menu_table132[24],zoom_item_table132[22];
static const char *const zoom_names132[]={"Native Format","44 x 33","135 (36 x 24)","APS-C (23.5 x 15.6)"};
static unsigned zoom_index132(void*p){
 for(unsigned k=0;k<MENUS;++k)for(unsigned i=0;i<IQ4_ZOOM_COUNT132;++i)if(p&&p==zoom_items132[k][i])return i;
 return IQ4_ZOOM_COUNT132;
}
static char *zoom_name132(void*p,char*b,int32_t n){
 unsigned i=zoom_index132(p);return text(b,n,i<IQ4_ZOOM_COUNT132?zoom_names132[i]:"Digital Zoom");
}
static char *zoom_value132(void*p,char*b,int32_t n){
 if(iq4_f4_mode_enabled_62())return text(b,n,zoom_index132(p)<IQ4_ZOOM_COUNT132?"":"Unavailable");
 unsigned i=zoom_index132(p),mode=iq4_digital_zoom_mode_132();
 /* Retain a suspended choice for retry without claiming its crop is live. */
 if(mode&&iq4_digital_zoom_active_132()!=mode)
  return text(b,n,i>=IQ4_ZOOM_COUNT132||i==mode?"Unavailable":"");
 return text(b,n,i<IQ4_ZOOM_COUNT132?(i==mode?"Selected":""):(mode<IQ4_ZOOM_COUNT132?zoom_names132[mode]:"Unavailable"));
}
static uint32_t zoom_activate132(void*p){
 if(iq4_f4_mode_enabled_62())return 0;
 unsigned i=zoom_index132(p);return i<IQ4_ZOOM_COUNT132?(uint32_t)iq4_digital_zoom_set_on_ui_132(i):0;
}
static uint32_t zoom_enabled157(void*p){(void)p;return !iq4_f4_mode_enabled_62();}
static void *zoom_menu132(unsigned k){
 if(k>=MENUS)return NULL;if(zoom_menus132[k])return zoom_menus132[k];
 for(unsigned i=0;i<24;++i)zoom_menu_table132[i]=word(0xb8f9a8+8*i);
 for(unsigned i=0;i<22;++i)zoom_item_table132[i]=word(0xb90738+8*i);
 zoom_menu_table132[5]=(uintptr_t)zoom_name132;zoom_menu_table132[6]=(uintptr_t)zoom_value132;
 zoom_item_table132[5]=(uintptr_t)zoom_name132;zoom_item_table132[6]=(uintptr_t)zoom_value132;
 zoom_item_table132[12]=(uintptr_t)zoom_activate132;
 zoom_menu_table132[2+0x60/8]=(uintptr_t)zoom_enabled157;
 zoom_item_table132[2+0x60/8]=(uintptr_t)zoom_enabled157;
 void *menu=native_new(0x118);if(!menu)return NULL;
 ctor(0x4e5744,menu);put(menu,0,(uintptr_t)&zoom_menu_table132[2]);
 iq4_l10n_title_bind_70(menu,IQ4_L10N_DIGITAL_ZOOM132);
 for(unsigned i=0;i<IQ4_ZOOM_COUNT132;++i){
  void*item=native_new(0x38);if(!item)return NULL;
  ctor(0x4e9d30,item);put(item,0,(uintptr_t)&zoom_item_table132[2]);zoom_items132[k][i]=item;append(menu,item);
 }
 zoom_menus132[k]=menu;return menu;
}
