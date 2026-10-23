#ifndef IQ4_CAPTURE_MODE_COUPLING_79_H
#define IQ4_CAPTURE_MODE_COUPLING_79_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Read-only, bounded, and safe from workers: no catalog locks or card I/O.
 * Returns 1 only for a stable, validated current output plan with a card.
 * format: 0=IIQ, 1=JPEG, 2=IIQ+JPEG; presence bit0=SD, bit1=XQD.
 * Unknown/no-card returns 0 without changing the caller's outputs. */
int iq4_stock_storage_effective_output_79(uint32_t *format,
                                        uint32_t *presence,
                                        uint32_t *sd_mode);
/* Stable selected format, including cardless tethering:
 * 1=JPEG only, 0=RAW included, -1=unknown configuration. */
int iq4_stock_storage_jpeg_only_79(void);
/* Reject selecting JPEG Only while an original RAW capture dialog is active.
 * Ordinary RAW/JPEG shooting and Black Ref remain outside this gate. */
int iq4_capture_format_allowed_79(uint32_t format);
/* Replacement for the original UiDialog::show -> manager.show call. */
void iq4_capture_mode_show_79(void *manager, void *dialog, uintptr_t original);
/* The original Frame Averaging idle -> Start edge. Stops and aborts do not
 * pass through this gate. Known JPEG Only is refused before sequence setup. */
void iq4_capture_frame_start_79(void *handler);
/* Original capture-manager event dispatch. Only a pending native Dual EXP
 * start under known JPEG Only is cleared; every event keeps its delegate. */
void iq4_capture_manager_event_79(void *manager, void *event, uintptr_t original);
/* Exact XI RemoteCapture getter: route a human request on the active native
 * FA page through StartFromIqp. InProgress internal frames keep the original
 * getter and sequence; no mechanical PC-sync or maintenance input is hooked. */
int iq4_capture_remote_value_123(void *property);
#ifdef __cplusplus
}
#endif
#endif
