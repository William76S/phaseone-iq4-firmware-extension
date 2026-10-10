#ifndef IQ4_DISPLAY_PINS_COMPAT77_H
#define IQ4_DISPLAY_PINS_COMPAT77_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#ifdef __cplusplus
extern "C" {
#endif
void iq4_ratio_grid_dispatch_wrapper_77(void);
void iq4_ratio_grid_bounds_wrapper_77(void);
#ifdef __cplusplus
}
#endif
/* The stock window stays immutable. Only the exact original instruction at
 * the declared site may be replaced by BL to this build's linked wrapper.
 * No range is skipped, and an unpatched / foreign branch is not accepted. */
static inline int iq4_display_pin_match_77(uintptr_t va,const void *actual,
 const unsigned char *stock,size_t n,uintptr_t site,uint32_t old,uintptr_t target){
 if(!actual||!stock||!n||n>UINTPTR_MAX-va||site>UINTPTR_MAX-4)return 0;
 if(va>=site+4||va+n<=site)return memcmp(actual,stock,n)==0;
 if(site<va||site-va>n||n-(site-va)<4||(site&3)||(target&3)||!target)return 0;
 uint64_t magnitude=target>=site?(uint64_t)(target-site):(uint64_t)(site-target);
 if((target>=site&&magnitude>=0x08000000u)||(target<site&&magnitude>0x08000000u))return 0;
 int64_t delta=target>=site?(int64_t)magnitude:-(int64_t)magnitude;
 uint32_t branch=0x94000000u|((uint32_t)(delta/4)&0x03ffffffu);
 size_t at=(size_t)(site-va);uint32_t original,linked;
 memcpy(&original,stock+at,4);memcpy(&linked,(const unsigned char*)actual+at,4);
 if(original!=old||linked!=branch)return 0;
 return memcmp(actual,stock,at)==0&&memcmp((const unsigned char*)actual+at+4,stock+at+4,n-at-4)==0;
}
static inline int iq4_display_quick_pin_77(uintptr_t va,const void *actual,const unsigned char *stock,size_t n){
 return iq4_display_pin_match_77(va,actual,stock,n,0x4abf7c,0xd63f0260,(uintptr_t)&iq4_ratio_grid_dispatch_wrapper_77);
}
static inline int iq4_display_border_pin_77(uintptr_t va,const void *actual,const unsigned char *stock,size_t n){
 return iq4_display_pin_match_77(va,actual,stock,n,0x51dea4,0x97fce6f6,(uintptr_t)&iq4_ratio_grid_bounds_wrapper_77);
}
#endif
