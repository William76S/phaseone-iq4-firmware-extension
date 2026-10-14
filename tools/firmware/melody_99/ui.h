#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Native UI only. All originals keep their result/exception semantics. */
void iq4_melody_system_append_99(void *parent,void *original);
void iq4_melody_menu_transition_99(void *navigator,void *old_menu,void *new_menu);
void iq4_melody_dialog_close_99(void *manager,void *dialog,uintptr_t original);
void iq4_melody_ui_refresh_99(void);
/* Worker-safe: posts a resident event, no native widget/UI callback here. */
void iq4_melody_ui_post_refresh_99(void);
/* Shutdown/thermal hook: atomic gate only; never waits on the UI thread. */
void iq4_melody_ui_quiesce_99(void);
void iq4_melody_ui_before_show_99(void *manager,void *dialog);
#ifdef __cplusplus
}
#endif
