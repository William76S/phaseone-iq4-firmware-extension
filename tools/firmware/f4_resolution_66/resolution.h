#ifndef IQ4_F4_RESOLUTION66_H
#define IQ4_F4_RESOLUTION66_H
#include "../f4_native_source_02/source.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Same Source02 result enum. OK means original SetConfig and Resume accepted
 * the request, not that a completed frame has the requested dimensions.
 * Caller must detach/fence before changing modes and must not call this until
 * any active recording has finished/drained/released its owners. */
int iq4_f4_resolution_request_on_ui_66(void *source,unsigned high);
/* Only resets the next-native-start/unzoom preference. No device object I/O;
 * use on normal LV departure. It does not reconfigure a running stream. */
void iq4_f4_resolution_forget_on_ui_66(void);
unsigned iq4_f4_resolution_requested_66(void);
#ifdef __cplusplus
}
#endif
#endif
