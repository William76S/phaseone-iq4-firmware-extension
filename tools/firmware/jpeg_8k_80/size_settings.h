#ifndef IQ4_JPEG8K80_SIZE_SETTINGS_H
#define IQ4_JPEG8K80_SIZE_SETTINGS_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
struct Iq4Jpeg8k80Settings { uint32_t choice; };
enum Iq4Jpeg8k80SettingsResult {
    IQ4_JPEG8K80_SETTINGS_OK=0,
    IQ4_JPEG8K80_SETTINGS_ABSENT=1,
    IQ4_JPEG8K80_SETTINGS_INVALID=2,
    IQ4_JPEG8K80_SETTINGS_IO=3
};
/* Independent UBIFS v1 record: 0=4K, 1=8K, 2=24MP. Existing records retain
 * their magic/version, choice values and checksum. Every unsuccessful load
 * defaults to 4K. An unsuccessful save is not permission to update the active
 * choice; retry the same value after an uncertain rename/fsync result. */
enum Iq4Jpeg8k80SettingsResult iq4_jpeg8k80_settings_load_80(struct Iq4Jpeg8k80Settings *out);
enum Iq4Jpeg8k80SettingsResult iq4_jpeg8k80_settings_save_80(const struct Iq4Jpeg8k80Settings *value);
#ifdef __cplusplus
}
#endif
#endif
