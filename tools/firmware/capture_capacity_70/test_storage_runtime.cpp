/* Execute the existing complete 77 native/runtime fixtures against the
 * observational runtime70; all camera/storage/codec services remain fixtures. */
#include "../double_exposure_replay_native_77/test_runtime.cpp"
#include "capacity.h"
static unsigned sample_calls;
extern "C" void iq4_capacity_observe_jpeg_70(uint32_t bytes){
 assert(bytes==24u); /* existing ordinary encoder fixture */
 ++sample_calls;uintptr_t a=0,b=0,c=0;
 assert(iq4_capacity_storage_binding_70(&a,&b,&c)==1&&a==viewmodel&&b==group[0]&&c==group[1]);
}
struct CapacityObservationCheck70 {~CapacityObservationCheck70(){
 if(!scenario)return;
 const bool none=is("ordinary_encode_fail")||is("ordinary_write_fail")||is("native_exception");
 const unsigned expected=none?0u:ordinary_encodes;
 assert(sample_calls==expected);
 printf("PASS runtime70 capacity samples=%u; failed/derived publications do not become ordinary samples\n",sample_calls);
}} capacity_observation_check_70;
