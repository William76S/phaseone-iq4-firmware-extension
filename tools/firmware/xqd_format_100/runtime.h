#ifndef IQ4_CARD_FORMAT_RUNTIME_100_H
#define IQ4_CARD_FORMAT_RUNTIME_100_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void iq4_format_xqd_ctor_100(void*,const char*,void*,void*,const char*);
void iq4_format_sd_ctor_100(void*,const char*,void*,void*,const char*);
uint32_t iq4_format_unsaved_157(uintptr_t);
void iq4_format_confirm_100(void*,unsigned);
void iq4_format_base_dtor_100(void*);
int iq4_format_xqd_100(uintptr_t);
int iq4_format_sd_100(uintptr_t);
#ifdef __cplusplus
}
#endif
#endif
