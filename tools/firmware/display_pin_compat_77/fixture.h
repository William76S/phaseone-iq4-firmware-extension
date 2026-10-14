#ifndef IQ4_PIN_FIXTURE77_H
#define IQ4_PIN_FIXTURE77_H
#include "pins_compat.h"
#ifndef __cplusplus
typedef struct RatioQuickPin01 RatioQuickPin01;
#endif
#include "../../../src/display/ratio_mask_quick_button_pins.h"
#include "../f4_quick_control_62/border_pins.h"
#include <stdlib.h>
static inline int fixture_pin_77(uintptr_t va,const unsigned char *stock,size_t n,uintptr_t site,uint32_t old){
 unsigned char *p=(unsigned char*)malloc(n);if(!p)return 0;memcpy(p,stock,n);
 uintptr_t target=site+0x00123400;
 if(va<=site&&n>=4&&site-va<=n-4){uint32_t op=0x94000000u|((uint32_t)((target-site)/4)&0x03ffffffu);memcpy(p+(site-va),&op,4);}
 int ok=iq4_display_pin_match_77(va,p,stock,n,site,old,target);free(p);return ok;
}
static inline int fixture_quick_77(void){
 for(size_t i=0;i<sizeof ratio_quick_pins_01/sizeof ratio_quick_pins_01[0];++i){
  const struct RatioQuickPin01*p=&ratio_quick_pins_01[i];
  unsigned char *b=(unsigned char*)malloc(p->length);if(!b)return 0;memcpy(b,p->bytes,p->length);
  const uintptr_t sites[3]={0x4abf7c,0x4e12f8,0x4e1350},targets[3]={0x600000,0x610000,0x620000};
  for(unsigned j=0;j<3;++j)if(p->va<=sites[j]&&sites[j]-p->va+4<=p->length){
   uint32_t op=0x94000000u|((uint32_t)((targets[j]-sites[j])/4)&0x03ffffffu);memcpy(b+sites[j]-p->va,&op,4);
  }
  int ok=iq4_display_quick_pin_targets_77(p->va,b,p->bytes,p->length,targets[0],targets[1],targets[2]);free(b);if(!ok)return 0;
 }return 1;
}
static inline int fixture_border_77(void){
 for(size_t i=0;i<sizeof border_pins62/sizeof border_pins62[0];++i){const BorderPin62*p=&border_pins62[i];if(!fixture_pin_77(p->va,p->bytes,p->length,0x51dea4,0x97fce6f6))return 0;}return 1;
}
#endif
