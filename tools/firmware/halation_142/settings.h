/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { IQ4_GLOW_STORE_OK151=0,IQ4_GLOW_STORE_ABSENT151=1,IQ4_GLOW_STORE_INVALID151=2,IQ4_GLOW_STORE_IO151=3 };
int iq4_glow_store_load_151(uint32_t*);
int iq4_glow_store_save_151(uint32_t);
#ifdef __cplusplus
}
#endif
