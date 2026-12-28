#include <stdint.h>
#include <stdlib.h>
extern "C" unsigned iq4_de_test_video74(){return 0;}
static int eligible157=1;
extern "C" void de_storage_ready157(int value){eligible157=value;}
extern "C" int iq4_de_storage_eligible_on_ui_74(){return eligible157;}
extern "C" int iq4_stock_storage_effective_output_79(uint32_t*f,uint32_t*p,uint32_t*s){
    *f=2;*p=2;*s=1;return 1;
}
extern "C" int iq4_de_test_identity74(uintptr_t,uint32_t){return 1;}
extern "C" void iq4_de_test_yield74(){}
extern "C" void *iq4_de_test_alloc74(size_t n){return malloc(n);}
extern "C" void iq4_de_test_free74(void*p){free(p);}
