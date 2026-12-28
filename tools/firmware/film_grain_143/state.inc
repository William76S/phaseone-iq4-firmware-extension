/* SPDX-License-Identifier: GPL-2.0-only
 * A small independent persisted choice. Rendering/capture never does file I/O.
 * Failure leaves the live setting alone. No static C++ initialization. */
#include "settings.h"
namespace {
// Lock-owned baseline for a first edit after a failed startup read. A save
// may report failure after rename, so don't reread that rejected choice
// on the next menu open or merge it into an unrelated field.
uint32_t grain_baseline157;
bool grain_have_baseline157;
uint32_t grain_choice143,grain_loaded143,grain_busy143,grain_sequence143;
bool grain_lock143(){uint32_t n=0;return __atomic_compare_exchange_n(&grain_busy143,&n,1,false,__ATOMIC_ACQUIRE,__ATOMIC_RELAXED);}
void grain_unlock143(){__atomic_store_n(&grain_busy143,0,__ATOMIC_RELEASE);}
bool grain_load_locked143(uint32_t&value){
 if(__atomic_load_n(&grain_loaded143,__ATOMIC_ACQUIRE)){
  value=__atomic_load_n(&grain_choice143,__ATOMIC_ACQUIRE);return true;
 }
 if(grain_have_baseline157){value=grain_baseline157;return true;}
 uint32_t saved=0;const int r=iq4_grain_store_load_143(&saved);
 // A transient read failure can be retried on the next menu open; unknown
 // records remain Off and are never overwritten by the store.
 if(r==IQ4_GRAIN_STORE_IO143)return false;
 value=r==IQ4_GRAIN_STORE_OK143&&saved<8?saved:0;return true;
}
void grain_publish143(uint32_t value){
 grain_have_baseline157=false;
 __atomic_store_n(&grain_choice143,value,__ATOMIC_RELEASE);
 __atomic_store_n(&grain_loaded143,1,__ATOMIC_RELEASE);
}
}
extern "C" void iq4_grain_restore_143(){
 if(grain_lock143()){uint32_t v;if(grain_load_locked143(v))grain_publish143(v);grain_unlock143();}
}
extern "C" uint32_t iq4_grain_settings_143(){return __atomic_load_n(&grain_choice143,__ATOMIC_ACQUIRE);}
extern "C" int iq4_grain_set_143(uint32_t field,uint32_t choice){
 if(field>1||choice>(field?1u:3u)||!grain_lock143())return 0;
 uint32_t saved;if(!grain_load_locked143(saved)){grain_unlock143();return 0;}
 const uint32_t mask=field?4u:3u,shift=field?2u:0u;
 const uint32_t next=(saved&~mask)|(choice<<shift);
 const int r=iq4_grain_store_save_143(next);
 if(r==IQ4_GRAIN_STORE_OK143)grain_publish143(next);
 else if(!__atomic_load_n(&grain_loaded143,__ATOMIC_ACQUIRE)){
  grain_baseline157=saved;grain_have_baseline157=true;
 }
 grain_unlock143();return r==IQ4_GRAIN_STORE_OK143;
}
extern "C" uint64_t iq4_grain_capture_143(uint32_t number){
 const uint32_t cfg=iq4_grain_settings_143();if(!(cfg&3))return 0;
 const uint32_t n=__atomic_add_fetch(&grain_sequence143,1u,__ATOMIC_RELAXED);
 const uint32_t seed=mix(number^mix(n+0x5bd1e995u));
 return (uint64_t(seed)<<32)|cfg;
}
