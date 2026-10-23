#ifndef IQ4_STANDBY_DELAY_PIN_COMPAT_105_H
#define IQ4_STANDBY_DELAY_PIN_COMPAT_105_H
#include "../melody_99/shared_pins.h"
#include "../delay_capture_98/threshold_pin_121.h"
/* The original RemoteCapture window also covers Delay Capture's new start
 * getter/arm hooks. Keep every original byte and accept only these exact BLs. */
static inline int iq4_standby_delay_pin_105(uintptr_t va,const void *actual,
 const unsigned char *stock,size_t n,uintptr_t start,uintptr_t arm,uintptr_t threshold,uintptr_t remote){
 const Iq4UiPinHook99 hooks[]={
  {0x8f7de4,start,0x97ec7351},
  {0x8f7e10,arm,0x97f876ce},
  {0x8f7d88,remote,0x97ec72fd}
 };
 return iq4_delay_shared_pin_121(va,actual,stock,n,hooks,3,threshold);
}
#endif
