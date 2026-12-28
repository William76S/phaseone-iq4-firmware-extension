#ifndef IQ4_MANUAL_WHITE_BALANCE_BACKEND84_H
#define IQ4_MANUAL_WHITE_BALANCE_BACKEND84_H
#include <stdint.h>
#include "conversion.h"
#ifdef __cplusplus
extern "C" {
#endif

enum Iq4ManualWbBackendStatus84 {
    IQ4_MANUAL_WB_PENDING84 = 2,
    IQ4_MANUAL_WB_APPLIED84 = 1,
    IQ4_MANUAL_WB_UNBOUND_BACKEND84 = -1,
    IQ4_MANUAL_WB_IDENTITY_BACKEND84 = -2,
    IQ4_MANUAL_WB_THREAD_BACKEND84 = -3,
    IQ4_MANUAL_WB_CONVERSION_BACKEND84 = -4,
    IQ4_MANUAL_WB_BUSY_BACKEND84 = -5,
    IQ4_MANUAL_WB_VALUE_BACKEND84 = -6,
    IQ4_MANUAL_WB_BACKUP_BACKEND84 = -7,
    IQ4_MANUAL_WB_NATIVE_BACKEND84 = -8,
    IQ4_MANUAL_WB_UNKNOWN_BACKEND84 = -9,
    IQ4_MANUAL_WB_RATE_BACKEND84 = -10,
    /* No verdict on the submitted request. The UI can query it again. */
    IQ4_MANUAL_WB_POLL_UNAVAILABLE157 = -11
};

/* Exact startup BL replacements: each invokes its original constructor once.
 * Borrowed objects retain their stock process lifetime; no ownership transfers. */
void iq4_manual_wb_bind_84(uintptr_t ui_settings, uintptr_t raw_settings);
void iq4_manual_wb_processor_84(uintptr_t processor, uintptr_t sensor_helper);
void iq4_manual_wb_handler_84(uintptr_t handler, uintptr_t queue, uintptr_t mode,
                            uintptr_t active, uintptr_t custom1,
                            uintptr_t custom2, uintptr_t custom3);

/* Tint arguments/results are fixed-point tenths (1 = 0.1), range -300..300.
 * Original UI configurator thread only. get returns the exact last applied draft
 * while the saved C3 RGB matches; otherwise it decodes the saved Custom3 slot into
 * a UI approximation, without changing the selected WB mode or any property.
 * Only status == 1 is success. Failure leaves both output arguments unchanged. */
int iq4_manual_wb_get_84(int32_t *kelvin, int32_t *tint);
/* Nonmutating availability check for an explicit new draft when the existing
 * private slot cannot be decoded into policy range. It never invents a current
 * setting: UI may offer an editable 5000K/0 draft only after status == 1. */
int iq4_manual_wb_available_84(void);
/* Post one draft transaction to the original SettingsHandlers queue. 2 means
 * pending; poll status_84 until it changes. The queue selects enum7, writes
 * current RGB, and writes Custom3 through its ordinary typed setter. The
 * explicit slot setter makes readback immediate before later queued handlers.
 * Final success verifies RAM
 * readback, not a storage acknowledgement or a reboot-persistence result.
 * All writes require the separate original-slot backup to succeed first.
 * An unverified rollback latches UNKNOWN, preventing subsequent writes. */
int iq4_manual_wb_apply_84(int32_t kelvin, int32_t tint);
/* Original UI thread only. 0 means no request yet, 2 means pending/running,
 * 1 means final RAM Applied. POLL_UNAVAILABLE leaves the request pending
 * in the UI. Other negative values are final/refused errors. */
int iq4_manual_wb_status_84(void);
/* WbCustomHandler's queued active-to-slot propagation, on SettingsHandlers. */
uint32_t iq4_manual_wb_active_mode_157(uintptr_t source,uintptr_t getter);
void iq4_manual_wb_slot_157(uintptr_t target,Iq4ManualWbRgb84 value);

/* Exact picker completion calls. Each executes its native getter once and
 * returns it unchanged; the additional observation never calls a setter. */
Iq4ManualWbRgb84 iq4_manual_wb_pick_lv_88(uintptr_t property);
uintptr_t iq4_manual_wb_pick_replay_88(uintptr_t handle);
/* UI thread only. 0=no pick this session; 1=approximate readout; negative=
 * unavailable. Outputs change only on 1. origin 1=LV, 2=playback. */
int iq4_manual_wb_last_pick_88(Iq4WbReadout88 *out, uint32_t *origin);

#ifdef IQ4_MANUAL_WB_BACKEND_HOST84
/* Synthetic test process only; this symbol is absent from production. */
void iq4_manual_wb_backend_reset_test_84(void);
#endif
#ifdef __cplusplus
}
#endif
#endif
