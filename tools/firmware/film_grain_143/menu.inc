/* SPDX-License-Identifier: GPL-2.0-only; native Film Settings submenu adapter. */
static void *grain_root143,*grain_pages143[2],*grain_items143[2][4];
static uintptr_t grain_menu_table143[24],grain_item_table143[22];
static const char *const grain_titles143[]={"Grain Strength","Grain Size"};
static const char *const grain_options143[2][4]={{"Off","Weak","Medium","Strong"},{"Fine","Coarse",0,0}};
static int grain_find143(void*p,unsigned*f,unsigned*c){
 for(unsigned i=0;i<2;++i)for(unsigned j=0;j<(i?2u:4u);++j)if(p==grain_items143[i][j]){*f=i;*c=j;return 1;}return 0;
}
static char *grain_name143(void*p,char*b,int32_t n){
 if(p==grain_root143)return text(b,n,"Film Grain");
 for(unsigned i=0;i<2;++i)if(p==grain_pages143[i])return text(b,n,grain_titles143[i]);
 unsigned f,c;return text(b,n,grain_find143(p,&f,&c)?grain_options143[f][c]:"");
}
static char *grain_value143(void*p,char*b,int32_t n){
 const uint32_t s=iq4_grain_settings_143();
 void *error=__atomic_load_n(&grain_error157,__ATOMIC_ACQUIRE);
 if(error){
  unsigned field,choice;
  if(p==grain_root143||(grain_find143(error,&field,&choice)&&
     (p==grain_pages143[field]||(p==error&&choice!=(field?((s>>2)&1):(s&3))))))
   return text(b,n,"Save unconfirmed");
 }
 if(p==grain_root143)return text(b,n,grain_options143[0][s&3]);
 for(unsigned i=0;i<2;++i)if(p==grain_pages143[i])return text(b,n,grain_options143[i][i?((s>>2)&1):(s&3)]);
 unsigned f,c;return text(b,n,grain_find143(p,&f,&c)&&((f?((s>>2)&1):(s&3))==c)?"Selected":"");
}
static uint32_t grain_activate143(void*p){
 unsigned f,c;
 if(!p||film_held151||!film_on_ui151()||!grain_find143(p,&f,&c))return 0;
 const int saved=iq4_grain_set_143(f,c);
 __atomic_store_n(&grain_error157,saved?NULL:p,__ATOMIC_RELEASE);
 return saved;
}
static int grain_construct143(void*parent){
 iq4_grain_restore_143();
 memcpy(grain_menu_table143,film_menu_table151,sizeof film_menu_table151);memcpy(grain_item_table143,film_item_table151,sizeof film_item_table151);
 grain_menu_table143[5]=(uintptr_t)grain_name143;grain_menu_table143[6]=(uintptr_t)grain_value143;
 grain_item_table143[5]=(uintptr_t)grain_name143;grain_item_table143[6]=(uintptr_t)grain_value143;
 grain_item_table143[12]=(uintptr_t)grain_activate143;
 if(!construct(&grain_root143,0x118,0x4e5744,grain_menu_table143))return 0;
 iq4_l10n_title_bind_70(grain_root143,IQ4_L10N_GRAIN143);
 for(unsigned f=0;f<2;++f){
  if(!construct(&grain_pages143[f],0x118,0x4e5744,grain_menu_table143))return 0;
  iq4_l10n_title_bind_70(grain_pages143[f],IQ4_L10N_GRAIN_STRENGTH143+f);
  for(unsigned c=0;c<(f?2u:4u);++c)if(!construct(&grain_items143[f][c],0x38,0x4e9d30,grain_item_table143)||!iq4_f4_menu_append_03(grain_pages143[f],grain_items143[f][c]))return 0;
  if(!iq4_f4_menu_append_03(grain_root143,grain_pages143[f]))return 0;
 }
 return iq4_f4_menu_append_03(parent,grain_root143);
}
