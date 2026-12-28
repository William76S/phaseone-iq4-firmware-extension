/* SPDX-License-Identifier: GPL-2.0-only
 * Persist the complete choice before publishing its atomic capture snapshot. */
#include "settings.h"
namespace {
// Lock-owned baseline for a first edit after a failed startup read. A save
// may report failure after rename, so don't reread that rejected choice
// on the next menu open or merge it into an unrelated field.
uint32_t glow_baseline157;
bool glow_have_baseline157;
uint32_t glow_choice151=0x50,glow_loaded151,glow_busy151;
bool glow_lock151(){uint32_t n=0;return __atomic_compare_exchange_n(&glow_busy151,&n,1,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
void glow_unlock151(){__atomic_store_n(&glow_busy151,0,__ATOMIC_RELEASE);}
bool glow_load_locked151(uint32_t&value){
 if(__atomic_load_n(&glow_loaded151,__ATOMIC_ACQUIRE)){
  value=__atomic_load_n(&glow_choice151,__ATOMIC_ACQUIRE);return true;
 }
 if(glow_have_baseline157){value=glow_baseline157;return true;}
 uint32_t saved=0x50;const int rc=iq4_glow_store_load_151(&saved);
 if(rc==IQ4_GLOW_STORE_IO151)return false;
 value=rc==IQ4_GLOW_STORE_OK151&&iq4_glow_valid_142(saved)?saved:0x50;return true;
}
void glow_publish151(uint32_t value){
 glow_have_baseline157=false;
 __atomic_store_n(&glow_choice151,value,__ATOMIC_RELEASE);
 __atomic_store_n(&glow_loaded151,1,__ATOMIC_RELEASE);
}
}
extern "C" void iq4_glow_restore_151(){
 if(glow_lock151()){uint32_t v;if(glow_load_locked151(v))glow_publish151(v);glow_unlock151();}
}
extern "C" uint32_t iq4_glow_settings_142(){return __atomic_load_n(&glow_choice151,__ATOMIC_ACQUIRE);}
extern "C" uint32_t iq4_glow_capture_142(){const auto s=iq4_glow_settings_142();return s&3?s:0;}
extern "C" int iq4_glow_set_142(uint32_t field,uint32_t choice){
 if(field>3||choice>2||!glow_lock151())return 0;
 uint32_t saved;if(!glow_load_locked151(saved)){glow_unlock151();return 0;}
 const uint32_t mask=3u<<(2*field),next=(saved&~mask)|(choice<<(2*field));
 const int rc=iq4_glow_store_save_151(next);
 if(rc==IQ4_GLOW_STORE_OK151)glow_publish151(next);
 else if(!__atomic_load_n(&glow_loaded151,__ATOMIC_ACQUIRE)){
  glow_baseline157=saved;glow_have_baseline157=true;
 }
 glow_unlock151();return rc==IQ4_GLOW_STORE_OK151;
}
