#ifndef IQ4_F4_UI62_H
#define IQ4_F4_UI62_H
#include "../f4_native_menu_03/menu.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Root-owned controller. No start/stop operation belongs to the icon. */
unsigned iq4_f4_mode_enabled_62(void);
int iq4_f4_mode_toggle_on_ui_62(void);
int iq4_f4_recording_active_on_ui_62(void);
int iq4_f4_view_on_ui_62(Iq4F4UiView03*);
int iq4_f4_set_card_next_on_ui_62(void);
void iq4_f4_lv_leaving_on_ui_62(void);
void iq4_f4_shutter_ui_cleanup_62(void*);
/* Actual original LV UI-thread lifecycle. No constructor initializes video. */
void iq4_f4_quick_append_on_ui_62(void*,void*,void*);
void iq4_f4_quick_cleanup_on_ui_62(void*);
void *iq4_f4_current_lv_on_ui_62(void);
void *iq4_f4_current_manager_on_ui_62(void);
void iq4_f4_ui_refresh_on_ui_62(void);
void *iq4_f4_settings_root_on_ui_62(void);
void iq4_f4_settings_refresh_on_ui_62(void);
void iq4_f4_border_restore_on_ui_62(void);
void iq4_f4_border_cleanup_on_ui_62(void);
#ifdef __cplusplus
}
#endif
#endif
