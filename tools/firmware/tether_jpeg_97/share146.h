#ifndef IQ4_TETHER_SHARE146_H
#define IQ4_TETHER_SHARE146_H
#include "../stock_new_raw_receipt_55/receipt.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Optional handoff to a currently waiting IQP renderer. Matches the shared
 * nonzero capture token, node, frozen render policy/pose/time and quality100.
 * Physical card route masks are ignored: they are unresolved at admission
 * and can change during receipt acquisition/retry without changing pixels. Copies
 * the encoded bytes; never shares native pixels, RAW/node owners or a storage
 * success receipt. No requester / race / OOM -> ordinary independent render.
 * The card caller still owns all input bytes for this synchronous call. */
void iq4_tether_jpeg_offer_146(uintptr_t node,const struct Iq4NewRawPolicy55*,
 const struct Iq4NewRawSnapshot114*,const uint8_t*,uint32_t bytes,
 uint32_t width,uint32_t height,unsigned perspective_status);
#ifdef __cplusplus
}
#endif
#endif
