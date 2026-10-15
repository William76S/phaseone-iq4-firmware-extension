#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Synchronous native gallery/cold-scan lease. card 10=SD,11=XQD.
 * enter: 1 leased,0 finite busy/refusal,-1 unknown ownership/HOLD.
 * guard: 1 only for the same owning thread and exact native requester/card.
 * leave: 1 retired,0 foreign/refused,-1 unknown/HOLD; borrowed JPEG output
 * tokens are never released by this interface. No RAW-source token required. */
int iq4_stock_jpeg_gallery_card_enter_55(uint32_t card);
int iq4_stock_jpeg_gallery_card_guard_55(uint32_t card);
int iq4_stock_jpeg_gallery_card_leave_55(uint32_t card);
/* Native card-present property: 1 present, 0 absent, -1 unavailable.
 * Read only, without acquiring a requester or waiting for the card. */
int iq4_stock_jpeg_gallery_card_present_55(uint32_t card);
/* Formatting admission only. No client, FD, pending image or receipt is
 * released here. begin: 1 owns this card's exclusion, 0 already excluded or
 * invalid. ready: 1 borrowers retired, 0 still busy, -1 ownership unknown.
 * The caller must retain the exclusion until the original formatter returns.
 * end records a successful media replacement for the JPEG worker to reconcile. */
int iq4_stock_card_maintenance_begin_100(uint32_t card);
int iq4_stock_card_maintenance_ready_100(uint32_t card);
/* Atomic final fence after ready: 1 exclusively freezes the JPEG actor,
 * 0 borrowers/work arrived (gate remains held), -1 unknown. Already queued
 * JPEG jobs may drain before commit; after it new jobs return native retry 7
 * without retiring their receipt or clearing pending photos. */
int iq4_stock_card_maintenance_commit_100(uint32_t card);
void iq4_stock_card_maintenance_end_100(uint32_t card,unsigned success);
/* Internal cold-reset fence: exact registered native JPEG worker and no
 * active extension write or gallery card lease. No filesystem operation. */
int iq4_stock_card_worker_safe_100(void);
#ifdef __cplusplus
}
#endif
