#ifndef IQ4_MELODY_SHARED_PINS_99_H
#define IQ4_MELODY_SHARED_PINS_99_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#ifdef __cplusplus
extern "C" {
#endif
void iq4_melody_dialog_close_99(void *,void *,uintptr_t);
void iq4_melody_menu_transition_99(void *,void *,void *);
void iq4_capture_mode_show_79(void *,void *,uintptr_t);
void iq4_ratio_grid_dispatch_wrapper_77(void);
#ifdef __cplusplus
}
#endif
typedef struct {uintptr_t site,target;uint32_t original;} Iq4UiPinHook99;
/* Verify every original byte, substituting only a complete, precisely bound
 * BL instruction. This also handles two registered hooks in one old window. */
static inline int iq4_ui_pin_targets_99(uintptr_t va,const void *actual,
 const unsigned char *stock,size_t n,const Iq4UiPinHook99 *hooks,size_t count){
 if(!actual||!stock||!n||n>UINTPTR_MAX-va||(!hooks&&count))return 0;
 const unsigned char *a=(const unsigned char *)actual;
 for(size_t h=0;h<count;++h){
  uintptr_t s=hooks[h].site;
  if(s>UINTPTR_MAX-4)return 0;
  if(va<s+4&&va+n>s&&(s<va||s-va>n||n-(s-va)<4))return 0;
 }
 for(size_t i=0;i<n;){
  size_t h=0;while(h<count&&hooks[h].site!=va+i)++h;
  if(h==count){if(a[i]!=stock[i])return 0;++i;continue;}
  const uintptr_t site=hooks[h].site,target=hooks[h].target;
  if(n-i<4||(site&3)||(target&3)||!target)return 0;
  uint64_t mag=target>=site?(uint64_t)(target-site):(uint64_t)(site-target);
  if((target>=site&&mag>=0x08000000u)||(target<site&&mag>0x08000000u))return 0;
  int64_t delta=target>=site?(int64_t)mag:-(int64_t)mag;
  uint32_t original,linked,branch=0x94000000u|((uint32_t)(delta/4)&0x03ffffffu);
  memcpy(&original,stock+i,4);memcpy(&linked,a+i,4);
  if(original!=hooks[h].original||linked!=branch)return 0;
  i+=4;
 }
 return 1;
}
static inline int iq4_ui_melody_pin_99(uintptr_t va,const void *actual,
 const unsigned char *stock,size_t n){
 const Iq4UiPinHook99 hooks[]={
  {0x4e12f8,(uintptr_t)&iq4_capture_mode_show_79,0xd63f0040},
  {0x4e1350,(uintptr_t)&iq4_melody_dialog_close_99,0xd63f0040},
  {0x4e7550,(uintptr_t)&iq4_melody_menu_transition_99,0x940002b0},
  {0x4e7600,(uintptr_t)&iq4_melody_menu_transition_99,0x94000284},
  {0x4abf7c,(uintptr_t)&iq4_ratio_grid_dispatch_wrapper_77,0xd63f0260}
 };
 return iq4_ui_pin_targets_99(va,actual,stock,n,hooks,sizeof hooks/sizeof *hooks);
}
#endif
