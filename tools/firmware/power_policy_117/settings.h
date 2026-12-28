#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum Iq4DvfsSettingsResult117 {
 IQ4_DVFS_SETTINGS_OK117=0, IQ4_DVFS_SETTINGS_ABSENT117=1,
 IQ4_DVFS_SETTINGS_INVALID117=2, IQ4_DVFS_SETTINGS_IO117=3,
 IQ4_DVFS_SETTINGS_UNCERTAIN157=4
};
/* Independent checksummed UBIFS boolean, default Off on every failed load.
 * Atomic publication retains the exact preceding valid bytes in .bak.
 * Never persists a work-frequency snapshot, owner, or policy metadata. */
int iq4_dvfs_settings_load_117(uint32_t *out);
int iq4_dvfs_settings_save_117(uint32_t enabled);
#ifdef __cplusplus
}
#endif
