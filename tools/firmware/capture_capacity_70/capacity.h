#ifndef IQ4_CAPTURE_CAPACITY_70_H
#define IQ4_CAPTURE_CAPACITY_70_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Display budget, not a modification of the factory admission counter.
 * 100 MiB is the existing native JPEG destination-buffer length ceiling.
 * Filesystem slack is independent of the encoded JPEG ceiling. */
#define IQ4_CAPACITY_JPEG_BYTES_70 UINT64_C(104857600)
#define IQ4_CAPACITY_SLACK_BYTES_70 UINT64_C(1048576)
struct Iq4CapacityInput70 {
    uint32_t native_count, format, sd_mode, presence, de_save;
    uint32_t pending[2]; /* SD, XQD factory in-flight RAW reserves */
    uint64_t free_bytes[2], raw_typical, raw_maximum, jpeg_budget;
    uint32_t pending_composites; /* Outstanding pairs keep their original Save choice. */
};
/* Return1: a format-aware estimate; return0: retain the native display.
 * Missing/malformed inputs and RAW-only retain the original count exactly. */
int iq4_capacity_estimate_70(const struct Iq4CapacityInput70 *, uint32_t *);
uint32_t iq4_capacity_read_ui_70(uintptr_t original_event, uintptr_t images_info);
/* Call only on the original UI thread after a successful output-format or
 * DE save/enabled change. Refreshes this widget; never writes capacity events. */
void iq4_capacity_ui_refresh_70(void);
/* Called only after the existing complete JPEG publication succeeds. The
 * byte count is an observation; it cannot change any save/retire decision. */
void iq4_capacity_observe_jpeg_70(uint32_t bytes);
/* Read-only binding bridge in the existing owning JPEG runtime. */
int iq4_capacity_storage_binding_70(uintptr_t *, uintptr_t *, uintptr_t *);
#ifdef __cplusplus
}
#endif
#endif
