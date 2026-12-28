/* SPDX-License-Identifier: GPL-2.0-only
 * IQ4 native menu adapter, included after jpeg_menu.c's checked constructors.
 * Child of LV Settings / Film Settings.
 */
static void*glow_root142,*glow_pages142[4],*glow_items142[4][3];
static uintptr_t glow_menu_table142[24],glow_item_table142[22];
static const char*const glow_titles142[]={"Glow Mode","Glow Strength","Glow Radius","Highlight Start"};
static const char*const glow_options142[4][3]={
 {"Off","Film Halation","Color Bloom"},{"Weak","Medium","Strong"},
 {"0.5x","1.0x","1.5x"},{"200 / 255","220 / 255","235 / 255"}};
static int glow_find142(void*p,unsigned*f,unsigned*c){
 for(unsigned i=0;i<4;++i)for(unsigned j=0;j<3;++j)if(p==glow_items142[i][j]){*f=i;*c=j;return 1;}return 0;
}
static char*glow_name142(void*p,char*b,int32_t n){
 if(p==glow_root142)return text(b,n,"JPEG Glow");
 for(unsigned i=0;i<4;++i)if(p==glow_pages142[i])return text(b,n,glow_titles142[i]);
 unsigned f,c;return text(b,n,glow_find142(p,&f,&c)?glow_options142[f][c]:"");
}
static char*glow_value142(void*p,char*b,int32_t n){
 const uint32_t s=iq4_glow_settings_142();
 void *error=__atomic_load_n(&glow_error157,__ATOMIC_ACQUIRE);
 if(error){
  unsigned field,choice;
  if(p==glow_root142||(glow_find142(error,&field,&choice)&&
     (p==glow_pages142[field]||(p==error&&choice!=((s>>(2*field))&3)))))
   return text(b,n,"Save unconfirmed");
 }
 if(p==glow_root142)return text(b,n,glow_options142[0][s&3]);
 for(unsigned i=0;i<4;++i)if(p==glow_pages142[i])return text(b,n,glow_options142[i][(s>>(2*i))&3]);
 unsigned f,c;return text(b,n,glow_find142(p,&f,&c)&&((s>>(2*f))&3)==c?"Selected":"");
}
static uint32_t glow_activate142(void*p){
 unsigned f,c;
 if(!p||film_held151||!film_on_ui151()||!glow_find142(p,&f,&c))return 0;
 const int saved=iq4_glow_set_142(f,c);
 __atomic_store_n(&glow_error157,saved?NULL:p,__ATOMIC_RELEASE);
 return saved;
}
static int glow_construct142(void*parent){
 memcpy(glow_menu_table142,film_menu_table151,sizeof film_menu_table151);
 memcpy(glow_item_table142,film_item_table151,sizeof film_item_table151);
 glow_menu_table142[5]=(uintptr_t)glow_name142;glow_menu_table142[6]=(uintptr_t)glow_value142;
 glow_item_table142[5]=(uintptr_t)glow_name142;glow_item_table142[6]=(uintptr_t)glow_value142;
 glow_item_table142[12]=(uintptr_t)glow_activate142;
 if(!construct(&glow_root142,0x118,0x4e5744,glow_menu_table142))return 0;
 iq4_l10n_title_bind_70(glow_root142,IQ4_L10N_GLOW142);
 for(unsigned i=0;i<4;++i){
  if(!construct(&glow_pages142[i],0x118,0x4e5744,glow_menu_table142))return 0;
  iq4_l10n_title_bind_70(glow_pages142[i],IQ4_L10N_GLOW_MODE142+i);
  for(unsigned c=0;c<3;++c){if(!construct(&glow_items142[i][c],0x38,0x4e9d30,glow_item_table142)||
    !iq4_f4_menu_append_03(glow_pages142[i],glow_items142[i][c]))return 0;}
  if(!iq4_f4_menu_append_03(glow_root142,glow_pages142[i]))return 0;
 }
 return iq4_f4_menu_append_03(parent,glow_root142);
}
