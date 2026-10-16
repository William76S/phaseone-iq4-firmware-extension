#pragma once
#ifdef __cplusplus
extern "C" {
#endif
/* Called only by the already pinned System Settings constructor, after its
 * native parent and UI owner have been validated. Adds only the persistent
 * Dynamic Frequency Off/On selector. No sampler or additional native hook. */
void iq4_power_menu_append_116(void *parent);
#ifdef __cplusplus
}
#endif
