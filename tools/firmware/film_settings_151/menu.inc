/* Included in jpeg_menu.c to reuse checked native construction/append ports.
 * Built detached, then attached only by the LV Settings hook. */
static void *film_root151;
static uintptr_t film_queue151,film_manager151,film_menu_table151[24],film_item_table151[22];
static unsigned film_building151,film_held151,film_ready151;
static int film_on_ui151(void){
 uintptr_t q,v,m,back;
 return film_queue151&&iq4_f4_native_current_02(&q)&&q==film_queue151&&word(q,&v)&&v==0xb91f48&&
  word(q+0x1c8,&m)&&m==film_manager151&&word(m,&v)&&v==0xb8f358&&word(m+8,&back)&&back==q;
}
static char *film_name151(void*p,char*b,int32_t n){return text(b,n,p==film_root151?"Film Settings":"");}
/* A menu save can fail after rename. Keep the live checkmark and report
 * each failed choice until that effect's complete record is saved again. */
static void *grain_error157,*glow_error157;
static char *film_value151(void*p,char*b,int32_t n){
 return text(b,n,p==film_root151&&(__atomic_load_n(&grain_error157,__ATOMIC_ACQUIRE)||
  __atomic_load_n(&glow_error157,__ATOMIC_ACQUIRE))?"Save unconfirmed":"");
}
static int glow_construct142(void*);
static int grain_construct143(void*);
void *iq4_film_menu_root_151(void){
 uintptr_t q,v,m,back;
 if(film_held151||film_building151||iq4_extensions_installation_stage_02()!=100||!pins()||
  !iq4_f4_native_current_02(&q)||!word(q,&v)||v!=0xb91f48||!word(q+0x1c8,&m)||
  !word(m,&v)||v!=0xb8f358||!word(m+8,&back)||back!=q)return NULL;
 if(film_queue151&&(q!=film_queue151||m!=film_manager151))return NULL;
 film_queue151=q;film_manager151=m;
 iq4_grain_restore_143();iq4_glow_restore_151();
 if(film_ready151)return film_root151;
 film_building151=1;
 for(unsigned i=0;i<24;++i)if(!word(0xb8f9a8+8*i,film_menu_table151+i))goto film_fail;
 for(unsigned i=0;i<22;++i)if(!word(0xb90738+8*i,film_item_table151+i))goto film_fail;
 film_menu_table151[5]=(uintptr_t)film_name151;film_menu_table151[6]=(uintptr_t)film_value151;
 if(!construct(&film_root151,0x118,0x4e5744,film_menu_table151))goto film_fail;
 iq4_l10n_title_bind_70(film_root151,IQ4_L10N_FILM_SETTINGS151);
 if(!grain_construct143(film_root151)||!glow_construct142(film_root151))goto film_fail;
 film_building151=0;film_ready151=1;return film_root151;
film_fail:
 film_held151=1;film_building151=0;return NULL;
}
