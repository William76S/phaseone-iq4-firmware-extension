#ifndef IQ4_DOUBLE_EXPOSURE_CORE74_H
#define IQ4_DOUBLE_EXPOSURE_CORE74_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* All photo identity and route fields are supplied by the existing ordinary
 * capture/JPEG owner, never inferred from a gallery name or UI selection. */
typedef struct {
    uintptr_t node;
    uint64_t ticket;
    uint32_t index, format, jpeg_mask, generation;
    char base[33];
} Iq4DeCapture74;
typedef struct {
    const uint8_t *rgb;
    size_t bytes;
    uint32_t width, height, stride;
    char base[9];
} Iq4DeDerived74;
typedef struct {
    int requested, encoded, published, unknown;
    uint32_t published_mask;
} Iq4DeOutcome74;
typedef struct {
    uint32_t enabled, opacity, save, keep_first, keep_second;
    uint32_t phase, error, overlay, first_index, second_index;
} Iq4DeView74;
enum { IQ4_DE_OFF74=0, IQ4_DE_FIRST74=1, IQ4_DE_REFERENCE74=2,
       IQ4_DE_SECOND74=3, IQ4_DE_HOLD74=4 };
enum { IQ4_DE_OPACITY74=1, IQ4_DE_SAVE74=2,
       IQ4_DE_KEEP_FIRST74=3, IQ4_DE_KEEP_SECOND74=4 };
enum { IQ4_DE_MAX_PAIRS157=4 };
int iq4_de_view_74(Iq4DeView74 *);
/* Current settings and unfinished composites, taken under one core lock. */
int iq4_de_capacity_view_157(Iq4DeView74 *,uint32_t *pending_composites);
/* UI actions only. Drawing and capture callbacks never load the settings. */
int iq4_de_prepare_settings_on_ui_157(void);
/* Only after an explicit, successful change of the storage format. */
void iq4_de_iiq_selected_on_ui_157(void);
int iq4_de_settings_view_157(Iq4DeView74 *);
int iq4_de_toggle_on_ui_74(void);
int iq4_de_setting_on_ui_74(uint32_t key, uint32_t value);
void iq4_de_cancel_on_ui_74(void);
/* Current effective JPEG/Both output and actual card presence; final
 * writeability is checked by the owning job. 1=eligible, 0=IIQ-only,
 * -1=unavailable. Does not change storage settings. */
int iq4_de_storage_eligible_on_ui_74(void);
int iq4_de_capture_begin_worker_74(const Iq4DeCapture74 *);
/* Exact terminal rejection before the encoder has borrowed RGB. */
void iq4_de_capture_failed_157(uintptr_t node,uint32_t index,uint32_t capture_number);
/* Borrowed native RGB is valid only during this synchronous call. Return1
 * requests an additional JPEG; 0 leaves the original JPEG path unchanged. */
int iq4_de_capture_rgb_worker_74(const Iq4DeCapture74 *, const void *,
                               uint32_t width, uint32_t height,
                               Iq4DeDerived74 *);
/* Called once after the original owning job has finished its cleanup.
 * Original failures never retire sources or advance a successful pair. */
void iq4_de_capture_end_worker_74(const Iq4DeCapture74 *, int original_ok,
                                const Iq4DeOutcome74 *);
/* Submission is observed only after the original full ordinary/BlackRef
 * classifier succeeds. Ready is the matching native catalog publication,
 * not an assertion that files have already been synced. */
void iq4_de_capture_submit_native_74(uintptr_t node, uint32_t capture_number);
void iq4_de_capture_invalidated_native_74(uintptr_t node);
void iq4_de_preview_rgb_native_74(uintptr_t node, const void *rgb,
                                uint32_t width, uint32_t height,
                                uint32_t stride);
void iq4_de_capture_ready_native_74(uintptr_t node, uint32_t index);
void *iq4_de_settings_root_on_ui_74(void);
void iq4_de_settings_refresh_on_ui_74(void);
void iq4_de_ui_refresh_on_ui_74(void);
void iq4_de_quick_append_on_ui_74(void *, void *, void *);
void iq4_de_quick_cleanup_on_ui_74(void *);
/* Called between the original LV draw and Ratio Mask. Source pixels and
 * original photo/video buffers must remain untouched. */
void iq4_de_after_stock_draw_74(const void *);
#ifdef __cplusplus
}
#endif
#endif
