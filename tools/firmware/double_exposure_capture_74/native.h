#ifndef IQ4_DOUBLE_CAPTURE_NATIVE74_H
#define IQ4_DOUBLE_CAPTURE_NATIVE74_H
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
 uintptr_t args[9], caller_sp, caller_fp, return_pc;
} Iq4DeCall74;
int iq4_de_capture_read_74(uintptr_t,void*,size_t);
void iq4_de_preview_after_native_74(const Iq4DeCall74*);
void iq4_de_ready_after_native_74(const Iq4DeCall74*);
void iq4_de_preview_wrapper_74(void);
void iq4_de_ready_wrapper_74(void);
#ifdef __cplusplus
}
#endif
#endif
