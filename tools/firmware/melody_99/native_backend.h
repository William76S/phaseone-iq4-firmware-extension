#ifndef IQ4_MELODY_NATIVE_BACKEND_99_H
#define IQ4_MELODY_NATIVE_BACKEND_99_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Exact original call-site adapters; no raw SPI or hardware register writes. */
void iq4_melody_buzzer_ctor_99(void *,void *,void *);
void iq4_melody_warning_tone_99(void *,uint32_t,uint32_t,uintptr_t);
void iq4_melody_buzzer_base_dtor_99(void *);
void iq4_melody_buzzer_nondelete_99(void *);
void iq4_melody_buzzer_delete_99(void *,size_t);
#ifdef __cplusplus
}
#endif
#endif
