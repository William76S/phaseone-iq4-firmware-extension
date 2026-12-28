#ifndef IQ4_JPEG_CROP_112_SETTINGS_H
#define IQ4_JPEG_CROP_112_SETTINGS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum Iq4JpegCrop112Choice {
    IQ4_JPEG_CROP_OFF112=0,IQ4_JPEG_CROP_XPAN112,IQ4_JPEG_CROP_16_9_112,
    IQ4_JPEG_CROP_3_2_112,IQ4_JPEG_CROP_1_1_112,IQ4_JPEG_CROP_5_4_112,
    IQ4_JPEG_CROP_7_6_112,IQ4_JPEG_CROP_21_9_112,IQ4_JPEG_CROP_17_6_112,
    /* Configuration intent only; capture admission resolves it to 0..8. */
    IQ4_JPEG_CROP_FOLLOW_MASK112=9,IQ4_JPEG_CROP_CHOICES112
};
enum Iq4JpegCrop112SettingsResult {
    IQ4_JPEG_CROP_SETTINGS_OK112=0,IQ4_JPEG_CROP_SETTINGS_ABSENT112=1,
    IQ4_JPEG_CROP_SETTINGS_INVALID112=2,IQ4_JPEG_CROP_SETTINGS_IO112=3,
    IQ4_JPEG_CROP_SETTINGS_UNCERTAIN157=4
};
/* Storage runtime owns the capture busy gate and settings generation.
 * These menu APIs return 1 on success; unavailable/rejected returns 0. */
int iq4_jpeg_crop_get_112(uint32_t *out);
int iq4_jpeg_crop_set_112(uint32_t choice);
/* Independent UBIFS v1 record; choices 0..8 retain their existing IDs,
 * choice 9 follows Ratio Mask at capture admission. Neither saving this
 * setting nor reading its record modifies Ratio Mask or JPEG Size.
 * Return the SettingsResult above (0 is success). Every unsuccessful load
 * outputs Off. An absent record is the first-use default, not a write.
 * Unknown records are preserved; save never overwrites an unrecognized
 * current or backup record. A successful change keeps the exact previous
 * record in .bak. Retry the same value after uncertain rename/fsync results. */
int iq4_jpeg_crop_settings_load_112(uint32_t *out);
int iq4_jpeg_crop_settings_save_112(uint32_t choice);
int iq4_jpeg_crop_uncertain_157(void);
#ifdef __cplusplus
}
#endif
#endif
