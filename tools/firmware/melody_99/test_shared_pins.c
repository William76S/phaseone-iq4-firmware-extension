#include "shared_pins.h"
#include "../f4_native_menu_03/code_pins.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
int main(void){
 const Iq4UiPinHook99 hooks[]={{0x4e1350,0x621000,0xd63f0040},
  {0x4e7550,0x622000,0x940002b0},{0x4e7600,0x622000,0x94000284}};
 unsigned affected=0,mutations=0;
 for(size_t k=0;k<sizeof iq4_f4_menu_pins_03/sizeof *iq4_f4_menu_pins_03;++k){
  const Iq4F4MenuPin03 *p=&iq4_f4_menu_pins_03[k];
  unsigned char *actual=(unsigned char*)malloc(p->length);assert(actual);
  memcpy(actual,p->bytes,p->length);unsigned changes=0;
  for(size_t h=0;h<3;++h)if(p->va<=hooks[h].site&&hooks[h].site-p->va+4<=p->length){
   uint32_t branch=0x94000000u|((uint32_t)((hooks[h].target-hooks[h].site)/4)&0x03ffffffu);
   memcpy(actual+hooks[h].site-p->va,&branch,4);++changes;
  }
  assert(iq4_ui_pin_targets_99(p->va,actual,p->bytes,p->length,hooks,3));
  if(changes){
   ++affected;
   assert(!iq4_ui_pin_targets_99(p->va,p->bytes,p->bytes,p->length,hooks,3));
   for(size_t i=0;i<p->length;++i){actual[i]^=1;
    assert(!iq4_ui_pin_targets_99(p->va,actual,p->bytes,p->length,hooks,3));
    actual[i]^=1;++mutations;
   }
  }
  free(actual);
 }
 assert(affected==2&&mutations==260);
 unsigned char original[4],linked[4];uint32_t old=hooks[0].original;
 uint32_t branch=0x94000000u|((uint32_t)((hooks[0].target-hooks[0].site)/4)&0x03ffffffu);
 memcpy(original,&old,4);memcpy(linked,&branch,4);
 assert(!iq4_ui_pin_targets_99(hooks[0].site+1,linked+1,original+1,3,hooks,3));
 assert(!iq4_ui_pin_targets_99(hooks[0].site,linked,original,3,hooks,3));
 assert(!iq4_ui_pin_targets_99(UINTPTR_MAX-1,linked,original,4,hooks,3));
 puts("PASS shared native close/pop windows: exact linked branches, 260 foreign-byte mutations and partial windows rejected");
 return 0;
}
