#ifndef IQ4_TETHER_TRANSPORT_97_H
#define IQ4_TETHER_TRANSPORT_97_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Synchronous IQP storage-worker call. fs is the selected native IQP FileSystem,
 * not the handler or a POSIX filesystem. name is a basename of at most 64 bytes.
 * The caller owns jpeg for this call only; every native borrow uses our copy.
 * Returns 1 only after every byte and native End ACK; 0 is failure (never an
 * instruction to fall back to RAW). No retry or storage-success publication.
 * Concurrent extension sends are refused. Native Open arbitrates stock users.
 * A failed/throwing Write permanently retains one <=132KiB context and disables
 * further sends, since a zero-copy borrow may outlive the failed native call.
 */
int iq4_tether_send_jpeg_97(uintptr_t fs,const char *name,const void *jpeg,uint32_t bytes);
/* 0 idle, 1 sending, 2 stopped with uncertain native ownership until restart. */
unsigned iq4_tether_transport_state_97(void);
#ifdef __cplusplus
}
#endif
#endif
