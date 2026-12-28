#ifndef IQ4_STOCK_JPEG_GALLERY_55_H
#define IQ4_STOCK_JPEG_GALLERY_55_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Only the registered native JPEG worker may discard copied cold candidates
 * after successful formatting, with no gallery lease or write still active.
 * Returns 1 reset/dirty, 0 busy/refused, -1 unknown; no native resource release. */
int iq4_stock_jpeg_gallery_cold_reset_100(uint32_t card);
/* A true independent JPEG catalog and native LCD consumer binding.  No RAW
 * presence bits are forged.  Zero means JPEG-only retirement is unavailable. */
int iq4_stock_jpeg_only_gallery_bound_55(void);
/* Invoke once after backend/card clients are genuinely bound.  Cold card
 * notifications may precede that constructor and therefore cannot bind it. */
int iq4_stock_jpeg_gallery_bind_55(uintptr_t catalog);
/* Caller owns the native photo/job lease, has published and fsynced all JPEG
 * outputs, and holds no catalog mutex.  This acquires catalog+1c0 itself.
 * 1 = exact JPEG source prepared; 0 = finite refusal; -1 = unknown/hold.
 * Prepare must precede deleting any corresponding original RAW inode.
 * Commit follows native RAW-presence removal only when both RAW bits are zero;
 * it preserves the original node/index and changes the record to its real JPG.
 * card is the primary true JPEG target (10 SD, 11 XQD). The serial is the
 * current receipt owner. Abandon discards only its uncommitted reservation,
 * never a file or a committed catalog entry. */
int iq4_stock_jpeg_gallery_prepare_retire_55(uintptr_t catalog,uintptr_t node,
 uint32_t index,uint32_t card,uint64_t serial);
/* Confirm one required file under its own card lease. A nonzero serial
 * also requires the primary preview reservation for this exact capture. */
struct Iq4JpegFileId157;
int iq4_stock_jpeg_gallery_published_157(uintptr_t catalog,uintptr_t node,
 uint32_t card,const char *base,const char *relative,const struct Iq4JpegFileId157 *id,
 uint64_t reservation);
int iq4_stock_jpeg_gallery_commit_retire_55(uintptr_t catalog,uintptr_t node,
 uint32_t index,uint32_t card,uint64_t serial);
int iq4_stock_jpeg_gallery_abandon_retire_157(uintptr_t node,uint32_t card,uint64_t serial);
/* Native common card-event refresh wrapper; original refresh executes once. */
uintptr_t iq4_stock_jpeg_gallery_card_refresh_55(uintptr_t catalog);
/* Cold/card-refresh work runs only at the original JPEG worker idle wait.
 * Discovery visits the current native DCIM directory once; each drain probes
 * at most four real JPEG files, closes its search, and releases the card.
 * 3 = not ready/busy or more bounded work; 0 = finished; -1 = unknown/HOLD.
 * Absent cards finish until a new native card event marks them dirty. */
unsigned iq4_stock_jpeg_gallery_cold_pending_55(void);
int iq4_stock_jpeg_gallery_cold_drain_55(void);
/* Nonzero only for a full batch with more files on this card, after release. */
int iq4_stock_jpeg_gallery_cold_batch_157(unsigned *advanced);
/* Copy/atomic only. Native route preparation clears JPEG presence while its
 * photo index is still live; request reconstruction after ordinary cleanup. */
void iq4_stock_jpeg_gallery_cold_dirty_55(uintptr_t catalog);
int iq4_stock_jpeg_gallery_metadata_55(uintptr_t catalog,uintptr_t node,
 uint32_t load_thumbnail);
int iq4_stock_jpeg_gallery_is_photo_55(uintptr_t catalog,uintptr_t node);
uintptr_t iq4_stock_jpeg_gallery_preview_enqueue_55(uintptr_t queue,
 uintptr_t request);
uintptr_t iq4_stock_jpeg_gallery_final_enqueue_55(uintptr_t queue,
 uintptr_t request);
#ifdef __cplusplus
}
#endif
#endif
