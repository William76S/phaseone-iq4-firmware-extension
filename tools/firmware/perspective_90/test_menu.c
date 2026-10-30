#define IQ4_F1_MENU_HOST
#include "../localization_70/ratio_menu.c"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "../cube_lut_133/test_support.h"
static unsigned photo_status;
static int32_t capture_pitch=INT32_MIN;
unsigned iq4_pc_photo_status_91(void){return photo_status;}
int32_t iq4_pc_photo_pitch_92(void){return capture_pitch;}
static unsigned enabled,focal,children;static Pc90View view;
static unsigned zoom_mode132;
unsigned iq4_digital_zoom_mode_132(void){return zoom_mode132;}
int iq4_digital_zoom_set_on_ui_132(unsigned value){if(value>=IQ4_ZOOM_COUNT132)return 0;zoom_mode132=value;return 1;}
unsigned iq4_pc_enabled_90(void){return enabled;}
unsigned iq4_pc_focal_90(void){return focal;}
void iq4_pc_enable_90(unsigned v){enabled=v;}
void iq4_pc_set_focal_90(unsigned v){focal=v;}
Pc90View iq4_pc_view_90(void){return view;}
uintptr_t iq4_f1_test_word(uintptr_t a){assert((a>=0xb8f9a8&&a<0xb8fa68)||(a>=0xb90738&&a<0xb907e8));return 0;}
void *iq4_f1_test_new(size_t n){return calloc(1,n);}
void iq4_f1_test_ctor(uintptr_t f,void*p,uint32_t v,void*a,void*b){assert(f==0x4e5744||f==0x4e9d30);assert(p&&v==UINT32_MAX&&!a&&!b);}
void iq4_f1_test_append(void*p,void*i){assert(p&&i);++children;}
enum Iq4RatioSettingsResult iq4_ratio_settings_load_01(struct Iq4RatioMaskSettings*v){*v=(struct Iq4RatioMaskSettings){0,65,1};return 0;}
enum Iq4RatioSettingsResult iq4_ratio_settings_save_01(const struct Iq4RatioMaskSettings*v){(void)v;return 0;}
static int chinese;
void iq4_lut_test_library_count_139(unsigned);
void iq4_lut_test_ui_complete_140(void);
unsigned iq4_lut_test_ui_count_140(void);
void*iq4_lut_test_ui_menu_140(unsigned);
int iq4_l10n_host_chinese_70(void){return chinese;}
int main(void){char b[128];void*r=iq4_pc_menu_root_90();assert(r&&r==iq4_pc_menu_root_90()&&children==26);
 assert(*(uint32_t*)((char*)r+0x14)==IQ4_L10N_PERSPECTIVE90);
 for(unsigned i=0;i<PC90_FOCAL_COUNT;++i){pc90_activate(pc90_lenses[i]);assert(focal==pc90_focals[i]);assert(!strcmp(pc90_value(pc90_lenses[i],b,sizeof b),"Selected"));}
 assert(!strcmp(pc90_name(pc90_lenses[14],b,sizeof b),"105 mm"));
 pc90_activate(pc90_lenses[14]);assert(focal==105);
 pc90_activate(pc90_rows[0]);assert(enabled);pc90_activate(pc90_rows[0]);assert(!enabled);
 chinese=1;assert(!strcmp(pc90_name(r,b,sizeof b),"透视校正"));assert(!strcmp(pc90_name(pc90_lens_menu,b,sizeof b),"镜头焦距"));
 view=(Pc90View){PC90_READY,-15,87,80};
 assert(!strcmp(pc90_value(pc90_rows[1],b,sizeof b),iq4_l10n_text_70("Unavailable")));
 capture_pitch=120;assert(!strcmp(pc90_value(pc90_rows[1],b,sizeof b),"12.0 deg"));
 view.pitch_tenths=-200;assert(!strcmp(pc90_value(pc90_rows[1],b,sizeof b),"12.0 deg"));
 capture_pitch=0;assert(!strcmp(pc90_value(pc90_rows[1],b,sizeof b),"0.0 deg"));
 assert(!strcmp(pc90_name(pc90_rows[1],b,sizeof b),"拍摄俯仰角"));
 void *mask=ensure_menu(0),*quick=ensure_menu(1);assert(mask&&quick&&mask!=quick);
 assert(zoom_menus132[0]&&zoom_menus132[1]&&zoom_menus132[0]!=zoom_menus132[1]);
 assert(*(uint32_t*)((char*)zoom_menus132[0]+0x14)==IQ4_L10N_DIGITAL_ZOOM132);
 assert(!strcmp(zoom_name132(zoom_menus132[0],b,sizeof b),"数码变焦"));
 assert(!own_items[0][0]&&!own_items[1][0]);
 for(unsigned k=0;k<2;++k)for(unsigned i=1;i<ITEMS;++i)assert(own_items[k][i]);
 assert(!strcmp(item_name(own_items[0][1],b,sizeof b),"XPan 65:24"));
 assert(zoom_activate132(zoom_items132[0][2])==1&&zoom_mode132==2);
 iq4_f1_mode_set_on_ui_01(3);iq4_f1_toggle_on_ui_01();assert(!iq4_f1_mode_get_01()&&zoom_mode132==2);
 assert(!strcmp(menu_value(own_menu[0],b,sizeof b),"关闭"));
 assert(!activate(NULL));
 iq4_f1_toggle_on_ui_01();assert(iq4_f1_mode_get_01()==3);iq4_f1_toggle_on_ui_01();
 assert(zoom_activate132(zoom_items132[1][3])==1&&!iq4_f1_mode_get_01()&&zoom_mode132==3);
 chinese=0;assert(!strcmp(zoom_name132(zoom_menus132[0],b,sizeof b),"Digital Zoom"));
 assert(!strcmp(zoom_value132(zoom_items132[0][3],b,sizeof b),"Selected"));
 void*lut=lut_menu133();assert(lut&&lut==lut_menu133());
 assert(*(uint32_t*)((char*)lut+0x14)==IQ4_L10N_LUT133);
 assert(!strcmp(lut_name133(lut,b,sizeof b),"Color LUT"));
 unsigned error=0;Iq4Cube133*model=iq4_cube_parse_133(lut_invert133,sizeof lut_invert133-1,&error);
 assert(model&&!error&&iq4_lut_install_133(model));assert(lut_activate133(lut_modes133[0])==1&&!iq4_lut_mode_133());
 assert(lut_activate133(lut_modes133[3])==1&&iq4_lut_mode_133()==3);
 assert(lut_activate133(lut_strengths133[2])==1&&iq4_lut_strength_133()==50);
 chinese=1;assert(!strcmp(lut_name133(lut,b,sizeof b),"色彩LUT"));
 assert(!strcmp(lut_value133(lut_mode133,b,sizeof b),"实时取景和JPEG"));
 assert(!strcmp(iq4_l10n_title_text_70(NULL,1275),"LUT强度"));
 assert(!strcmp(lut_name133(lut_library139,b,sizeof b),"LUT库"));
 assert(!strcmp(iq4_l10n_title_text_70(NULL,IQ4_L10N_LUT_XQD139),"XQD卡LUT库"));
 assert(lut_visible139(lut_empty139)&&!lut_visible139(lut_entries139[0]));
 iq4_lut_test_library_count_139(2);
 assert(!lut_visible139(lut_empty139)&&lut_visible139(lut_entries139[0])&&!lut_visible139(lut_entries139[2]));
 assert(!strcmp(lut_name133(lut_entries139[0],b,sizeof b),"Amber.cube")&&lut_activate133(lut_entries139[0]));
 assert(!lut_enabled139(lut_empty139)&&!lut_enabled139(lut_rows133[0]));
 iq4_lut_test_ui_complete_140();assert(iq4_lut_test_ui_count_140()==4);
 void*refreshed[]={lut_root133,lut_library139,lut_mode133,lut_strength133};
 for(unsigned i=0;i<4;++i)assert(iq4_lut_test_ui_menu_140(i)==refreshed[i]);
 iq4_lut_set_mode_133(0);
 puts("PASS private popup menu, native titles, all focal choices, enabled state and bilingual bounded status");return 0;}
