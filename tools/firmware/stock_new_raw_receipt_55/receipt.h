#pragma once
#include <stdint.h>
#include <stddef.h>
#include "../perspective_90/capture.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Positive ordinary capture: Both stores snapshot only; JPEG-only additionally
 * requires an exclusively created full RAW inode. Card bits:
 * XQD=2, SD=4, matching native completion flags. Format IIQ=0/JPEG=1/Both=2.
 * `node` below is catalog slot+20. The original UI path installs the capture
 * node there; acquire verifies this relation, never matches a name alone. */
struct Iq4NewRawPolicy55 {
 /* Size choice: 0=stock 4K, 2=native low-scale 24MP. Retired choice1 is not admitted. */
 uint32_t format,size,sd_mode,jpeg_mask,raw_mask,generation;
 /* Resolved JPEG crop: 0=full image, 1..8 match published ratio IDs.
  * Follow-mask setting9 is resolved once before capture admission; it must
  * never enter this snapshot or be reread by a render/retry worker.
  * Extension-owned snapshot only; never written to native RAW metadata. */
 uint32_t crop;
 /* Glow uses the previous alignment padding; LUT offset32 stays fixed.
  * Extension-only immutable settings; never native RAW metadata. */
 uint32_t glow;
 uint64_t lut;
 /* Extension-owned JPEG grain settings + seed, frozen once per photograph.
  * Appended field: existing offsets stay unchanged; all users rebuild.
  * No pointer ownership and no bytes are written into native RAW metadata. */
 uint64_t grain;
};
#ifdef __cplusplus
static_assert(offsetof(Iq4NewRawPolicy55,lut)==32 && offsetof(Iq4NewRawPolicy55,grain)==40 && sizeof(Iq4NewRawPolicy55)==48,"Extension snapshot ABI");
#endif
struct Iq4NewRawTicket55 { uint64_t serial; };
/* An observation never owns a file or LUT. It distinguishes a failed start
 * from a later capture reusing the same catalog node, index and basename. */
struct Iq4NewRawOwner157 {
 uint64_t serial,epoch;
 uintptr_t pool,raw,meta,payload;
 uint32_t number,black,observed_cards;
};
/* Delivered together with a positively acquired receipt. Pixel rotation is
 * resolved only after the native catalog's ready handoff. No render worker
 * needs another try-lock to retrieve this capture's PC/time/status fields. */
struct Iq4NewRawSnapshot114 {
 Iq4PcCapture91 perspective;
 uint32_t capture_seconds;
 uint64_t status_id;
};
enum { IQ4_NEW_RAW_REJECT55=0, IQ4_NEW_RAW_OK55=1,
 IQ4_NEW_RAW_KEPT55=2, IQ4_NEW_RAW_MOUNT_RETRY157=3,
 IQ4_NEW_RAW_UNKNOWN55=-1, IQ4_NEW_RAW_BUSY154=-2 };
enum { IQ4_NEW_RAW_CATALOG_CHECK157=0, IQ4_NEW_RAW_CATALOG_PREPARE157=1,
       IQ4_NEW_RAW_CATALOG_RECHECK157=2 };
struct Iq4NewRawOps55 {
 void *context;
 int (*read)(void*,uintptr_t,void*,size_t);
 int (*policy)(void*,struct Iq4NewRawPolicy55*);
 /* Recheck SAME native catalog slot/index/node/base under its original mutex,
  * and after cleanup confirm no Source/Output/Backup consumer remains.
  * PREPARE reserves this capture's JPEG. RECHECK verifies all published
  * files against the reservation without creating another one. */
 int (*catalog)(void*,uintptr_t,uint32_t,const char*,uint32_t,int);
 /* Native clear-presence operation only AFTER exact owned inode removal.
  * Original 496e90(IFM,index,mask), not a caller-written catalog byte. */
 int (*removed)(void*,uintptr_t,uint32_t,uint32_t);
 uintptr_t xqd_fs,sd_fs;
 /* Same IFM/catalog node, exact RAW presence2, pending128 absent, and original
  * BackupStorage source/output clients quiescent. Reads under catalog mutex. */
 int (*backup_quiet)(void*,uintptr_t ifm,uintptr_t node,uint32_t index);
};
/* Existing JPEG worker only: schedule completed ordinary SD-only RAW once. */
void iq4_new_raw_sd_pending_118(uintptr_t ifm);
int iq4_new_raw_bind_55(const struct Iq4NewRawOps55*);
int iq4_new_raw_settings_enter_55(void);
void iq4_new_raw_settings_leave_55(void);
uint32_t iq4_new_raw_active_55(void);
int iq4_new_raw_policy_owner_157(uintptr_t node,uint32_t index,
 struct Iq4NewRawPolicy55*,struct Iq4NewRawOwner157*);
/* Callable from a catalog guard. Reads only the node lifetime and captured
 * identity. 1 matches, 0 is a different owner, -1 is an unconfirmed read.
 * No receipt lock, native catalog call, or file operation. */
int iq4_new_raw_owner_current_157(uintptr_t node,uint32_t index,
 const struct Iq4NewRawOwner157*);
/* Release only an unclaimed state-1 receipt on a definite startup failure.
 * BUSY154 means the receipt lock was unavailable. MOUNT_RETRY157 means
 * this capture's single recoverable mount timeout has been recorded.
 * Never removes a RAW or ends a claimed ticket. */
int iq4_new_raw_abandon_157(const struct Iq4NewRawOwner157*,int mount_timeout);
int iq4_new_raw_acquire_55(uintptr_t catalog_node,uint32_t index,
 const struct Iq4NewRawPolicy55*,uint32_t raw_flags,uint32_t jpeg_mask,
 struct Iq4NewRawTicket55*);
/* 1: ticket and snapshot committed together; -1: lock busy, retain the native
 * pending job and retry; 0: no valid matching capture. Both outputs are zero
 * on non-success. A busy ready/catalog handoff never partially acquires an
 * entry. The legacy acquire55 wrapper has the same three-state result. */
int iq4_new_raw_acquire_snapshot_114(uintptr_t catalog_node,uint32_t index,
 const struct Iq4NewRawPolicy55*,uint32_t raw_flags,uint32_t jpeg_mask,
 struct Iq4NewRawTicket55*,struct Iq4NewRawSnapshot114*);
/* As above, but bind to the observation made before selecting card leases.
 * A still pending route or required RAW writer also returns -1 for retry. */
int iq4_new_raw_acquire_owner_157(uintptr_t catalog_node,uint32_t index,
 const struct Iq4NewRawPolicy55*,uint32_t raw_flags,uint32_t jpeg_mask,
 struct Iq4NewRawTicket55*,struct Iq4NewRawSnapshot114*,const struct Iq4NewRawOwner157*);
int iq4_new_raw_backup_suppressed_55(uintptr_t catalog_node,uint32_t index);
/* Publication/end return BUSY154 on mutex contention. Keep the exact ticket
 * and retry on the serial JPEG worker; never re-render an already saved JPEG. */
int iq4_new_raw_publication_55(struct Iq4NewRawTicket55,uint32_t fsynced_mask);
/* Return an unpublished acquired receipt to its admitted state after the
 * original renderer's temporary busy result. Caller must first release its
 * native consumers. Exact live capture/catalog identity is checked again;
 * no descriptor, RAW file or pending bit is retired by this operation.
 * Returns 1 on success, 0 on a definite rejection, or BUSY154 when the
 * receipt mutex is held. BUSY154 retains the exact state2 ticket for retry. */
int iq4_new_raw_retry_55(struct Iq4NewRawTicket55);
/* Call after original JPEG cleanup AND native tokens/consumers have ended.
 * Failure/unknown preserves RAW. Return OK means every owned source inode was
 * removed and its containing directory synced; native catalog was updated. */
int iq4_new_raw_end_55(struct Iq4NewRawTicket55,int original_job_ok);
/* 1: frozen policy copied; 0: no matching policy/invalid output; -1: lock
 * contention, retry without consulting live settings. Non-success leaves
 * the caller's output unchanged. */
int iq4_new_raw_policy_55(uintptr_t catalog_node,uint32_t index,
 struct Iq4NewRawPolicy55*);
/* Optional frozen native capture time; exact acquired receipt identity only.
 * Returns 0 for missing/invalid time without affecting RAW or JPEG success. */
int iq4_new_raw_capture_seconds_97(uint64_t serial,uintptr_t node,uint32_t index,
 uint32_t *capture_seconds);
#ifdef __cplusplus
}
#endif
