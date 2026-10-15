#ifndef IQ4_RATIO_MASK_MENU_H
#define IQ4_RATIO_MASK_MENU_H
#ifdef __cplusplus
extern "C" {
#endif
/* Capture/display threads may call this without UI ownership. One atomic
 * snapshot encodes the effective switch AND ratio: 0 = off, 1..8 = active
 * ratio (stable saved mode IDs). It never loads settings or touches native
 * objects. Opacity and the remembered disabled ratio are deliberately absent.
 * Read once at capture enqueue and retain that value for all output targets;
 * later UI changes must not change a photograph already in flight. */
unsigned iq4_f1_mode_get_01(void);
unsigned iq4_f1_opacity_get_01(void);
int iq4_f1_mode_set_on_ui_01(unsigned);
int iq4_f1_opacity_set_on_ui_01(unsigned);
/* Called only by original UI-thread control callbacks. */
int iq4_f1_toggle_on_ui_01(void);
void *iq4_f1_quick_menu_root_on_ui_01(void);
#ifdef __cplusplus
}
#endif
#endif
