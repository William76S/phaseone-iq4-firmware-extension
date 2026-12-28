#ifndef IQ4_TETHER_ROUTER97_H
#define IQ4_TETHER_ROUTER97_H
#include <stdint.h>
#include "../stock_new_raw_receipt_55/receipt.h"
#include "../perspective_90/capture.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Admission precedes the native queue. It is an observation, not a RAW ref,
 * device command, card-success receipt or permission to delete any file.
 * Null/invalid policy positively classifies the ordinary photo but holds its
 * IQP transfer; it must not fall back to native RAW. */
void iq4_tether_admit_97(uintptr_t node,uintptr_t raw,uintptr_t meta,
 uintptr_t payload,uint32_t capture_number,const struct Iq4NewRawPolicy55*,
 const Iq4PcCapture91*,uint32_t capture_seconds);
/* Card and IQP admission share both the frozen perspective and its status ID.
 * The legacy entry above allocates a private status ID for JPEG observations. */
void iq4_tether_admit_114(uintptr_t node,uintptr_t raw,uintptr_t meta,
 uintptr_t payload,uint32_t capture_number,const struct Iq4NewRawPolicy55*,
 const Iq4PcCapture91*,uint32_t capture_seconds,uint64_t status_id);
/* Bind the capture to its node lifetime before native enqueue. Only the
 * returned IQP serial may be cancelled on rejection of that enqueue. */
uint64_t iq4_tether_admit_owned_157(uintptr_t node,uintptr_t raw,uintptr_t meta,
 uintptr_t payload,uint32_t capture_number,const struct Iq4NewRawPolicy55*,
 const Iq4PcCapture91*,uint32_t capture_seconds,uint64_t status_id,uint64_t epoch);
void iq4_tether_cancel_157(uintptr_t node,uint64_t serial);
void iq4_tether_invalidate_97(uintptr_t node);
int iq4_tether_store_97(uintptr_t device,uintptr_t node,uintptr_t fs,
 uintptr_t constants,uintptr_t identity,uintptr_t firmware,const char* pattern);
uint32_t iq4_tether_retry_status_97(uintptr_t manager,uint32_t device_index);
/* Status is separate from card publication. ACK means native transfer receipt,
 * not proof that Capture One has decoded/imported the file. */
enum {IQ4_TETHER_IDLE97,IQ4_TETHER_RENDERING97,IQ4_TETHER_RAW97,
 IQ4_TETHER_JPEG97,IQ4_TETHER_ACK97,IQ4_TETHER_FAILED97,IQ4_TETHER_BUSY97};
uint32_t iq4_tether_status_97(void);
#ifdef __cplusplus
}
#endif
#endif
