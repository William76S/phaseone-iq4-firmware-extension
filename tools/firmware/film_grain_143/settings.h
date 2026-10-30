/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { IQ4_GRAIN_STORE_OK143=0,IQ4_GRAIN_STORE_ABSENT143=1,
       IQ4_GRAIN_STORE_INVALID143=2,IQ4_GRAIN_STORE_IO143=3 };
int iq4_grain_store_load_143(uint32_t *out);
int iq4_grain_store_save_143(uint32_t choice);
#ifdef __cplusplus
}
#endif
