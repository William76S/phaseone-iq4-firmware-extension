#ifndef IQ4_POWER_ACTIVITY_116_H
#define IQ4_POWER_ACTIVITY_116_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Diagnostic observations only. No member authorizes suspend, frequency,
 * resource release or cancellation. These extension owners do not cover every
 * native RAW/Black Ref, replay, DMA, card or power-manager operation. Different
 * components are sampled independently; there is no global atomic snapshot. */
enum Iq4PowerPart116 {
 IQ4_POWER_CARD116=1u, IQ4_POWER_RENDER116=2u, IQ4_POWER_TETHER116=4u,
 IQ4_POWER_DE116=8u, IQ4_POWER_VIDEO116=16u, IQ4_POWER_STANDBY116=32u,
 IQ4_POWER_ALL116=63u
};
typedef struct {
 uint32_t bound,actor,held,derived_held,gallery_lease,maintenance_mask,receipts;
} Iq4PowerCard116;
typedef struct {
 /* 0=none,1=producer,2=late consumer,3=prepare/cleanup/unknown release.
  * Phase3 is deliberately not presented as quiescent. Covers private cached
  * JPEG/24MP render, not every original4K/replay graph. */
 uint32_t phase;
} Iq4PowerRender116;
typedef struct {
 uint32_t worker,status,transport,pending,failed,unassigned;
 /* pending only counts assigned IQP jobs lacking their required ACKs.
  * unassigned are capture observations, including card-only captures; they
  * must not be mislabeled as actual queued network transfers. */
} Iq4PowerTether116;
typedef struct {
 uint32_t enabled,pairs,workers,full_leases,preview_leases,pending_second,error;
 /* A retained first-photo reference without a worker/lease is memory, not
  * evidence that a compositor is spending CPU while waiting for photo2. */
} Iq4PowerDe116;
typedef struct {
 uint32_t size,version,valid,busy,uncertain;
 Iq4PowerCard116 card;
 Iq4PowerRender116 render;
 Iq4PowerTether116 tether;
 Iq4PowerDe116 de;
 uint32_t video_actor,video_held,video_enabled;
 uint32_t standby_selected,standby_waiting;
} Iq4PowerActivity116;
/* No native calls, allocations, waits or cleanup. Try-lock failure leaves the
 * corresponding output untouched; the adapter marks that component unknown. */
int iq4_power_card_observe_116(Iq4PowerCard116 *);
int iq4_power_render_observe_116(Iq4PowerRender116 *);
int iq4_power_tether_observe_116(Iq4PowerTether116 *);
int iq4_power_de_observe_116(Iq4PowerDe116 *);
int iq4_power_activity_observe_116(Iq4PowerActivity116 *);
#ifdef __cplusplus
}
#endif
#endif
