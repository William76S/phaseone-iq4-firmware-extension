#ifndef IQ4_DELAY_THRESHOLD_PIN_121_H
#define IQ4_DELAY_THRESHOLD_PIN_121_H
#include "../melody_99/shared_pins.h"
/* The initial threshold instruction is a B to this build's exact CMP-999
 * bridge. Check its whole instruction, then retain the existing strict BL
 * matcher for every surrounding byte/hook. No original/foreign B accepted. */
static inline int iq4_delay_shared_pin_121(uintptr_t va,const void *actual,
 const unsigned char *stock,size_t n,const Iq4UiPinHook99 *hooks,size_t count,
 uintptr_t threshold){
 const uintptr_t site=0x8f7dfc;
 if(!actual||!stock||!n||n>UINTPTR_MAX-va)return 0;
 if(va>=site+4||va+n<=site)return iq4_ui_pin_targets_99(va,actual,stock,n,hooks,count);
 if(site<va||site-va>n||n-(site-va)<4||(threshold&3)||!threshold)return 0;
 const size_t at=(size_t)(site-va);uint32_t original,linked;
 memcpy(&original,stock+at,4);memcpy(&linked,(const unsigned char*)actual+at,4);
 const int64_t delta=(int64_t)threshold-(int64_t)site;
 if(original!=0x710fa01fu||(delta&3)||delta<-(INT64_C(1)<<27)||delta>=(INT64_C(1)<<27)||
    linked!=(0x14000000u|((uint32_t)(delta/4)&0x03ffffffu)))return 0;
 return (!at||iq4_ui_pin_targets_99(va,actual,stock,at,hooks,count))&&
  (at+4==n||iq4_ui_pin_targets_99(site+4,(const unsigned char*)actual+at+4,
    stock+at+4,n-at-4,hooks,count));
}
#endif
