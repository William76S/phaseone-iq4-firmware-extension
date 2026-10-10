#ifndef IQ4_DE_REPLAY_GALLERY77_H
#define IQ4_DE_REPLAY_GALLERY77_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Offer takes base[9] and relative[27] from a successful primary-card
 * publication. Copies only; zero native calls, card I/O or catalog mutation.
 * Queue32 and registry1024 are bounded; refusal leaves the real JPEG intact. */
int iq4_de_gallery_offer_77(uintptr_t catalog,uint32_t card,const char *base,const char *relative);
unsigned iq4_de_gallery_pending_77(void);
/* Only the original JPEG task's wait boundary after ordinary cleanup.
 * 3 = temporary card lease refusal, retains receipt. All other outcomes
 * consume one receipt: 2 appended, 1 already owned, 0 finite refusal,
 * -1 unknown native cleanup. No sort, RAW edits or synthetic thumbnail. */
int iq4_de_gallery_drain_77(void);
#ifdef __cplusplus
}
#endif
#endif
