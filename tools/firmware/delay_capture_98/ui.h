#ifndef IQ4_DELAY_UI_98_H
#define IQ4_DELAY_UI_98_H
#ifdef __cplusplus
extern "C" {
#endif
/* Exact native MenuPropertyEnum constructor call replacements. The original
 * 0x48-byte object, DTO binding, observers and children are constructed first. */
void iq4_delay_menu_ctor_lv_98(void *leaf,void *dto);
void iq4_delay_menu_ctor_camera_98(void *leaf,void *dto);
/* The capture-screen Delay Capture shortcut opens an enum navigator directly,
 * bypassing the leaf's activation callback. Redirect that native show only
 * when its bound root is one of our exact retained Delay Capture leaves. */
void iq4_delay_shortcut_show_105(void *dialog);
/* Tag-8 short-press guard only: opens the exact owned property's numeric
 * editor and returns a local consume result before stock toggle/restore. */
unsigned iq4_delay_shortpress_107(void *delay_dto);
#ifdef __cplusplus
}
#endif
#endif
