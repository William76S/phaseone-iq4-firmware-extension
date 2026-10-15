#ifndef IQ4_DELAY_TOOL_PIN_COMPAT_107_H
#define IQ4_DELAY_TOOL_PIN_COMPAT_107_H
#include "../melody_99/shared_pins.h"

/* Keep the complete original window. Its one declared instruction may remain
 * original or name this build's exact wrapper. Partial instructions, changed
 * neighbours, other branch kinds and foreign destinations are not accepted.
 * The shared matcher owns branch alignment, signed range and target binding. */
static inline int iq4_delay_tool_pin_compat_107(uintptr_t va,const void *actual,
 const unsigned char *stock,size_t n,uintptr_t site,uint32_t original,
 uintptr_t target,uint32_t opcode){
 if(!actual||!stock||!n||n>UINTPTR_MAX-va||site>UINTPTR_MAX-4||
    (opcode!=0x14000000u&&opcode!=0x94000000u))return 0;
 if(va>=site+4||va+n<=site)return memcmp(actual,stock,n)==0;
 if(site<va||site-va>n||n-(site-va)<4||(site&3))return 0;
 const size_t at=(size_t)(site-va);
 const unsigned char *a=(const unsigned char *)actual;
 uint32_t before,linked;memcpy(&before,stock+at,4);memcpy(&linked,a+at,4);
 if(before!=original||memcmp(a,stock,at)||memcmp(a+at+4,stock+at+4,n-at-4))return 0;
 if(linked==original)return 1;
 if((linked&0xfc000000u)!=opcode)return 0;
 /* B and BL share the same signed imm26 encoding. Verify B first, then use
  * the existing strict BL matcher without altering any actual image byte. */
 linked|=0x80000000u;
 const Iq4UiPinHook99 hook={site,target,original};
 return iq4_ui_pin_targets_99(site,&linked,(const unsigned char *)&original,4,&hook,1);
}
#endif
