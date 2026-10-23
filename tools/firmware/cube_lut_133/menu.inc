/* Native LV Settings submenu. All filesystem work is queued to the existing
 * JPEG worker; menu callbacks only publish values or an import request. */
#include "menu_pins139.h"
static int lut_pins139(void){
#ifndef IQ4_F1_MENU_HOST
 for(unsigned i=0;i<sizeof lut_menu_pins139/sizeof *lut_menu_pins139;++i){
  const struct LutMenuPin139*p=lut_menu_pins139+i;if(__builtin_memcmp((const void*)p->va,p->data,p->size))return 0;}
#endif
 return 1;
}
static void *lut_root133,*lut_mode133,*lut_strength133,*lut_rows133[4],*lut_modes133[4],*lut_strengths133[5];
static void *lut_library139,*lut_cards139[2],*lut_empty139[2],*lut_entries139[2][IQ4_LUT_LIBRARY_MAX139];
static uint64_t lut_tokens139[2][IQ4_LUT_LIBRARY_MAX139];
static uintptr_t lut_menu_table133[24],lut_item_table133[22];
static unsigned lut_building133,lut_scanned139;
static void lut_refresh140(void){
 if(lut_building133||!lut_root133)return;
 /* Native menu changes recalculate scroll extent as well as repainting rows. */
 void*menus[]={lut_root133,lut_library139,lut_cards139[0],lut_cards139[1],lut_mode133,lut_strength133};
 for(unsigned i=0;i<sizeof menus/sizeof *menus;++i)if(menus[i])iq4_lut_ui_menu_changed_140(menus[i]);
}
static const char*const lut_mode_names133[]={"Off","Live View Only","JPEG Only","Live View + JPEG"};
static const char*const lut_row_names133[]={"Imported LUT","Refresh LUT Library","","Import Status"};
static const char*const lut_status_names133[]={"Not imported","Ready","Waiting for idle","Importing...","Card unavailable","Cannot read CUBE file","Invalid CUBE file","LUT memory busy","Cancelled","Scanning LUT Library","Saving LUT settings","Cannot confirm LUT save","Cannot restore LUT","Previous LUT recovered"};
static int lut_entry139(void*p,unsigned*card,unsigned*index){
 for(unsigned c=0;c<2;++c)for(unsigned i=0;i<IQ4_LUT_LIBRARY_MAX139;++i)if(p==lut_entries139[c][i]){*card=c;*index=i;return 1;}return 0;
}
static char*lut_name133(void*p,char*b,int32_t n){
 if(p==lut_root133)return text(b,n,"Color LUT");
 if(p==lut_mode133)return text(b,n,"Apply LUT");
 if(p==lut_strength133)return text(b,n,"LUT Strength");
 if(p==lut_library139)return text(b,n,"LUT Library");
 for(unsigned c=0;c<2;++c){if(p==lut_cards139[c])return text(b,n,c?"XQD LUT Library":"SD LUT Library");if(p==lut_empty139[c])return text(b,n,"No CUBE files found");}
 unsigned card,index;if(lut_entry139(p,&card,&index)){char name[128];lut_tokens139[card][index]=iq4_lut_library_item_139(card+10,index,name,sizeof name);return text(b,n,name);}
 for(unsigned i=0;i<4;++i){if(p==lut_rows133[i])return text(b,n,lut_row_names133[i]);if(p==lut_modes133[i])return text(b,n,lut_mode_names133[i]);}
 for(unsigned i=0;i<5;++i)if(p==lut_strengths133[i])return percentage(b,n,i*25);
 return text(b,n,"");
}
static char*lut_value133(void*p,char*b,int32_t n){
 unsigned mode=iq4_lut_mode_133();
 if(p==lut_root133&&!lut_scanned139&&!iq4_lut_import_pending_133())lut_scanned139=iq4_lut_library_refresh_139();
 if(p==lut_root133||p==lut_mode133)return text(b,n,mode<4?lut_mode_names133[mode]:"");
 if(p==lut_strength133)return percentage(b,n,iq4_lut_strength_133());
 if(p==lut_rows133[0]){char name[128];iq4_lut_selected_name_139(name,sizeof name);if(!*name)iq4_lut_title_133(name,sizeof name);return text(b,n,*name?name:"Not imported");}
 if(p==lut_rows133[3]||p==lut_rows133[1]){unsigned state=iq4_lut_status_133();return text(b,n,state<14?lut_status_names133[state]:"Unavailable");}
 unsigned card,index;if(lut_entry139(p,&card,&index))return text(b,n,iq4_lut_library_selected_139(card+10,index)?"Selected":"");
 for(unsigned i=0;i<4;++i)if(p==lut_modes133[i])return text(b,n,i==mode?"Selected":"");
 for(unsigned i=0;i<5;++i)if(p==lut_strengths133[i])return text(b,n,i*25==iq4_lut_strength_133()?"Selected":"");
 return text(b,n,"");
}
static uint32_t lut_activate133(void*p){
 if(p==lut_rows133[1])return iq4_lut_library_refresh_139();
 unsigned card,index;if(lut_entry139(p,&card,&index))return iq4_lut_library_select_item_139(card+10,lut_tokens139[card][index]);
 for(unsigned i=0;i<4;++i)if(p==lut_modes133[i])return iq4_lut_choose_mode_139(i);
 for(unsigned i=0;i<5;++i)if(p==lut_strengths133[i])return iq4_lut_choose_strength_139(i*25);
 return 0;
}
static uint32_t lut_visible139(void*p){
 unsigned card,index;if(lut_entry139(p,&card,&index))return index<iq4_lut_library_count_139(card+10);
 for(unsigned c=0;c<2;++c)if(p==lut_empty139[c])return !iq4_lut_library_count_139(c+10);return 1;
}
static uint32_t lut_enabled139(void*p){
 if(p==lut_rows133[0]||p==lut_rows133[3]||p==lut_empty139[0]||p==lut_empty139[1])return 0;
 return !iq4_lut_import_pending_133();
}
static void*lut_new133(int menu,unsigned title){
 void*p=native_new(menu?0x118:0x38);if(!p)return NULL;ctor(menu?0x4e5744:0x4e9d30,p);
 put(p,0,(uintptr_t)&(menu?lut_menu_table133:lut_item_table133)[2]);
 if(menu)iq4_l10n_title_bind_70(p,title);return p;
}
static void*lut_menu133(void){
 if(lut_building133||!lut_pins139())return NULL;if(lut_root133)return lut_root133;lut_building133=1;
 for(unsigned i=0;i<24;++i)lut_menu_table133[i]=word(0xb8f9a8+8*i);
 for(unsigned i=0;i<22;++i)lut_item_table133[i]=word(0xb90738+8*i);
 lut_menu_table133[5]=(uintptr_t)lut_name133;lut_menu_table133[6]=(uintptr_t)lut_value133;
 lut_item_table133[5]=(uintptr_t)lut_name133;lut_item_table133[6]=(uintptr_t)lut_value133;lut_item_table133[12]=(uintptr_t)lut_activate133;
 /* Native menu filtering calls +0x58 before counting/creating visible rows;
  * +0x60 is its separate enable predicate. Empty slots never take screen space. */
 lut_item_table133[2+0x58/8]=(uintptr_t)lut_visible139;lut_item_table133[2+0x60/8]=(uintptr_t)lut_enabled139;
 lut_root133=lut_new133(1,IQ4_L10N_LUT133);lut_mode133=lut_new133(1,IQ4_L10N_LUT_MODE133);lut_strength133=lut_new133(1,IQ4_L10N_LUT_STRENGTH133);
 if(!lut_root133||!lut_mode133||!lut_strength133)return NULL;
 for(unsigned i=0;i<4;++i){lut_rows133[i]=lut_new133(0,0);lut_modes133[i]=lut_new133(0,0);if(!lut_rows133[i]||!lut_modes133[i])return NULL;append(lut_mode133,lut_modes133[i]);}
 lut_library139=lut_new133(1,IQ4_L10N_LUT_LIBRARY139);if(!lut_library139)return NULL;
 append(lut_root133,lut_rows133[0]);append(lut_root133,lut_library139);append(lut_library139,lut_rows133[1]);
 for(unsigned c=0;c<2;++c){
  lut_cards139[c]=lut_new133(1,c?IQ4_L10N_LUT_XQD139:IQ4_L10N_LUT_SD139);lut_empty139[c]=lut_new133(0,0);
  if(!lut_cards139[c]||!lut_empty139[c])return NULL;append(lut_library139,lut_cards139[c]);append(lut_cards139[c],lut_empty139[c]);
  for(unsigned i=0;i<IQ4_LUT_LIBRARY_MAX139;++i){lut_entries139[c][i]=lut_new133(0,0);if(!lut_entries139[c][i])return NULL;append(lut_cards139[c],lut_entries139[c][i]);}}
 for(unsigned i=0;i<5;++i){lut_strengths133[i]=lut_new133(0,0);if(!lut_strengths133[i])return NULL;append(lut_strength133,lut_strengths133[i]);}
 append(lut_root133,lut_mode133);append(lut_root133,lut_strength133);append(lut_root133,lut_rows133[3]);
 if(!iq4_lut_ui_bind_140(lut_refresh140))return NULL;lut_building133=0;return lut_root133;
}
