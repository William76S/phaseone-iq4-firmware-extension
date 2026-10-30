/* SPDX-License-Identifier: GPL-2.0-only
 * Persist the complete choice before publishing its atomic capture snapshot. */
#include "settings.h"
namespace {
uint32_t glow_choice151=0x50,glow_loaded151,glow_busy151;
bool glow_lock151(){uint32_t n=0;return __atomic_compare_exchange_n(&glow_busy151,&n,1,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
void glow_unlock151(){__atomic_store_n(&glow_busy151,0,__ATOMIC_RELEASE);}
bool glow_load_locked151(){
 if(__atomic_load_n(&glow_loaded151,__ATOMIC_ACQUIRE))return true;
 uint32_t saved=0x50;const int rc=iq4_glow_store_load_151(&saved);
 if(rc==IQ4_GLOW_STORE_IO151)return false;
 __atomic_store_n(&glow_choice151,rc==IQ4_GLOW_STORE_OK151&&iq4_glow_valid_142(saved)?saved:0x50,__ATOMIC_RELEASE);
 __atomic_store_n(&glow_loaded151,1,__ATOMIC_RELEASE);return true;
}
}
extern "C" void iq4_glow_restore_151(){if(glow_lock151()){glow_load_locked151();glow_unlock151();}}
extern "C" uint32_t iq4_glow_settings_142(){return __atomic_load_n(&glow_choice151,__ATOMIC_ACQUIRE);}
extern "C" uint32_t iq4_glow_capture_142(){const auto s=iq4_glow_settings_142();return s&3?s:0;}
extern "C" int iq4_glow_set_142(uint32_t field,uint32_t choice){
 if(field>3||choice>2||!glow_lock151())return 0;
 if(!glow_load_locked151()){glow_unlock151();return 0;}
 const uint32_t mask=3u<<(2*field),next=(iq4_glow_settings_142()&~mask)|(choice<<(2*field));
 const int rc=iq4_glow_store_save_151(next);
 if(rc==IQ4_GLOW_STORE_OK151){__atomic_store_n(&glow_choice151,next,__ATOMIC_RELEASE);__atomic_store_n(&glow_loaded151,1,__ATOMIC_RELEASE);}
 glow_unlock151();return rc==IQ4_GLOW_STORE_OK151;
}
