#include "fixture.h"
#include <assert.h>
#include <stdio.h>
static unsigned checks;
#define CHECK(e) do{++checks;assert(e);}while(0)
static void window(uintptr_t va,const unsigned char *stock,size_t n,uintptr_t site,uint32_t old){
 unsigned char*p=(unsigned char*)malloc(n),*original=(unsigned char*)malloc(n);CHECK(p&&original);memcpy(p,stock,n);memcpy(original,stock,n);
 uintptr_t target=site+0x123400;size_t at=site-va;uint32_t branch=0x94048d00;
 CHECK(at+4<=n);CHECK(!iq4_display_pin_match_77(va,p,stock,n,site,old,target)); /* original branch rejected */
 memcpy(p+at,&branch,4);CHECK(iq4_display_pin_match_77(va,p,stock,n,site,old,target));
 for(size_t i=0;i<n;++i){p[i]^=1;CHECK(!iq4_display_pin_match_77(va,p,stock,n,site,old,target));p[i]^=1;}
 CHECK(!iq4_display_pin_match_77(va,p,stock,n,site,old,target+4));
 CHECK(!iq4_display_pin_match_77(va,p,stock,n,site,old,target+1));
 CHECK(!iq4_display_pin_match_77(va,p,stock,n,site,old,site+0x8000000));
 CHECK(!iq4_display_pin_match_77(va,p,stock,n,site,old,UINTPTR_MAX-3));
 original[at]^=1;CHECK(!iq4_display_pin_match_77(va,p,original,n,site,old,target));
 CHECK(!iq4_display_pin_match_77(site,p+at,stock+at,3,site,old,target));
 CHECK(!iq4_display_pin_match_77(site+1,p+at+1,stock+at+1,3,site,old,target));
 CHECK(!iq4_display_pin_match_77(UINTPTR_MAX-1,p,stock,4,site,old,target));
 CHECK(!iq4_display_pin_match_77(va,0,stock,n,site,old,target));
 CHECK(!iq4_display_pin_match_77(va,p,0,n,site,old,target));
 /* Signed backwards BL, exactly representable low endpoint and high endpoint. */
 branch=0x97ffffff;memcpy(p+at,&branch,4);CHECK(iq4_display_pin_match_77(va,p,stock,n,site,old,site-4));
 branch=0x95ffffff;memcpy(p+at,&branch,4);CHECK(iq4_display_pin_match_77(va,p,stock,n,site,old,site+0x7fffffc));
 free(original);free(p);
}
int main(void){
 CHECK(fixture_quick_77());CHECK(fixture_border_77());unsigned a=0,b=0,c=0;
 for(size_t i=0;i<sizeof ratio_quick_pins_01/sizeof ratio_quick_pins_01[0];++i){const struct RatioQuickPin01*p=&ratio_quick_pins_01[i];if(p->va<=0x4abf7c&&p->va+p->length>0x4abf7c){window(p->va,p->bytes,p->length,0x4abf7c,0xd63f0260);++a;}}
 for(size_t i=0;i<sizeof border_pins62/sizeof border_pins62[0];++i){const BorderPin62*p=&border_pins62[i];if(p->va<=0x51dea4&&p->va+p->length>0x51dea4){window(p->va,p->bytes,p->length,0x51dea4,0x97fce6f6);++b;}}
 for(size_t i=0;i<sizeof ratio_quick_pins_01/sizeof ratio_quick_pins_01[0];++i){
  const struct RatioQuickPin01*p=&ratio_quick_pins_01[i];
  if(p->va<=0x4e12f8&&p->va+p->length>0x4e12f8){
   window(p->va,p->bytes,p->length,0x4e12f8,0xd63f0040);++c;
   unsigned char actual[152];CHECK(p->length==sizeof actual);memcpy(actual,p->bytes,sizeof actual);
   uint32_t op=0x94000000u|((0x610000u-0x4e12f8u)/4);memcpy(actual+0x4e12f8-p->va,&op,4);
   op=0x94000000u|((0x620000u-0x4e1350u)/4);memcpy(actual+0x4e1350-p->va,&op,4);
   CHECK(iq4_display_quick_pin_targets_77(p->va,actual,p->bytes,p->length,0x600000,0x610000,0x620000));
   /* The prior implementation rejected our own mode gate and hid every icon. */
   CHECK(!iq4_display_pin_match_77(p->va,actual,p->bytes,p->length,0x4abf7c,0xd63f0260,0x600000));
   for(size_t j=0;j<sizeof actual;++j){actual[j]^=1;
    CHECK(!iq4_display_quick_pin_targets_77(p->va,actual,p->bytes,p->length,0x600000,0x610000,0x620000));actual[j]^=1;
   }
  }
 }
 CHECK(a==1&&b==1&&c==1);
 unsigned char bytes[4]={1,2,3,4},copy[4]={1,2,3,4};CHECK(iq4_display_pin_match_77(0x1000,copy,bytes,4,0x4abf7c,0xd63f0260,0x600000));copy[3]^=1;CHECK(!iq4_display_pin_match_77(0x1000,copy,bytes,4,0x4abf7c,0xd63f0260,0x600000));
 printf("PASS %u exact pin checks; every affected-window byte mutation rejected\n",checks);return 0;
}
