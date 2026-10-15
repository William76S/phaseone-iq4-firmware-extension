#define IQ4_F1_MENU_HOST
#include "../localization_70/ratio_menu.c"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static unsigned photo_status;
static int32_t capture_pitch=INT32_MIN;
unsigned iq4_pc_photo_status_91(void){return photo_status;}
int32_t iq4_pc_photo_pitch_92(void){return capture_pitch;}
static unsigned enabled,focal,children;static Pc90View view;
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
int iq4_l10n_host_chinese_70(void){return chinese;}
int main(void){char b[128];void*r=iq4_pc_menu_root_90();assert(r&&r==iq4_pc_menu_root_90()&&children==28);
 assert(*(uint32_t*)((char*)r+0x14)==IQ4_L10N_PERSPECTIVE90);
 for(unsigned i=0;i<PC90_FOCAL_COUNT;++i){pc90_activate(pc90_lenses[i]);assert(focal==pc90_focals[i]);assert(!strcmp(pc90_value(pc90_lenses[i],b,sizeof b),"Selected"));}
 assert(!strcmp(pc90_name(pc90_lenses[14],b,sizeof b),"105 mm"));
 pc90_activate(pc90_lenses[14]);assert(focal==105);
 pc90_activate(pc90_rows[0]);assert(enabled);pc90_activate(pc90_rows[0]);assert(!enabled);
 chinese=1;assert(!strcmp(pc90_name(r,b,sizeof b),"透视校正"));assert(!strcmp(pc90_name(pc90_lens_menu,b,sizeof b),"镜头焦距"));
 view=(Pc90View){PC90_READY,-15,87,80};
 assert(!strcmp(pc90_value(pc90_rows[3],b,sizeof b),iq4_l10n_text_70("Unavailable")));
 capture_pitch=120;assert(!strcmp(pc90_value(pc90_rows[3],b,sizeof b),"12.0 deg"));
 view.pitch_tenths=-200;assert(!strcmp(pc90_value(pc90_rows[3],b,sizeof b),"12.0 deg"));
 capture_pitch=0;assert(!strcmp(pc90_value(pc90_rows[3],b,sizeof b),"0.0 deg"));
 assert(!strcmp(pc90_name(pc90_rows[3],b,sizeof b),"拍摄俯仰角"));
 for(unsigned i=0;i<=PC90_READY;++i){view.status=i;pc90_value(pc90_rows[1],b,32);assert(strlen(b)<32&&strlen(b)==strlen(iq4_l10n_text_70(pc90_status_text(i))));}
 for(unsigned i=0;i<=PC104_UNCORRECTED_SAVED;++i){photo_status=i;pc90_value(pc90_rows[2],b,sizeof b);assert(b[0]);}
 photo_status=PC92_LEVEL_SAVED;assert(!strcmp(pc90_value(pc90_rows[2],b,sizeof b),"零俯仰：已保存原图"));
 photo_status=PC104_UNCORRECTED_SAVED;assert(!strcmp(pc90_value(pc90_rows[2],b,sizeof b),"超出范围：已保存普通JPEG"));
 chinese=0;assert(!strcmp(pc90_value(pc90_rows[2],b,sizeof b),"Outside Range: Original JPEG Saved"));
 puts("PASS private popup menu, native titles, all focal choices, enabled state and bilingual bounded status");return 0;}
