#ifndef IQ4_DELAY_TOOL_UI_107_H
#define IQ4_DELAY_TOOL_UI_107_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Native constructors run first. Registry and drawing are UI-thread owned. */
void iq4_delay_tool_register_107(void *control,void *manager,void *dialog,unsigned kind);
void iq4_delay_tool_timer_destroy_107(void *timer);
/* Original UInt property notifications run on the control's native UI client;
 * invalidate current tool graphics without a timer or worker-thread drawing. */
void iq4_delay_tool_event_107(void *control,void *event);
/* Matches only current original Dual EXP / Frame Averaging controls. A zero
 * button additionally permits the original FA Stop/Abort property callbacks.
 * Returns identities, never submits a capture, cancel or sequence action. */
int iq4_delay_tool_input_107(uintptr_t property,uintptr_t button,
                            uintptr_t *global_remote,uintptr_t *abort_dto);
int iq4_delay_tool_frame_action_107(uintptr_t dialog,uintptr_t *global_remote,
                                   uintptr_t *abort_dto);
/* Draw only an actual backend delay ticket, then skip the original text.
 * Retains the original exposure bindings and all native acquisition state. */
int iq4_delay_tool_draw_107(void *button,void *canvas,void *box,void *font);
int iq4_delay_tool_label_107(void *label,void *canvas,void *box,void *font);
void iq4_delay_tool_fa_ctor_wrapper_107(void);
void iq4_delay_tool_dual_ctor_wrapper_107(void);
void iq4_delay_tool_draw_wrapper_107(void);
void iq4_delay_tool_label_wrapper_107(void);
void iq4_delay_tool_event_wrapper_107(void);
#ifdef __cplusplus
}
#endif
#endif
