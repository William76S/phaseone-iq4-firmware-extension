/* SPDX-License-Identifier: GPL-2.0-only
 * In-memory persistence port for pixel/menu/integration host tests only.
 * Real filesystem publication is tested separately against settings.c. */
#include "settings.h"
static uint32_t saved;
static int present;
int iq4_grain_test_save_fail143;
int iq4_grain_test_load_fail143;
int iq4_grain_store_load_143(uint32_t *out){
 if(iq4_grain_test_load_fail143)return IQ4_GRAIN_STORE_IO143;
 *out=present?saved:0;return present?IQ4_GRAIN_STORE_OK143:IQ4_GRAIN_STORE_ABSENT143;
}
int iq4_grain_store_save_143(uint32_t value){if(iq4_grain_test_save_fail143)return IQ4_GRAIN_STORE_IO143;saved=value;present=1;return IQ4_GRAIN_STORE_OK143;}

/* Other core tests use memory-only persistence; real storage has its own tests. */
#include "../halation_142/settings.h"
static uint32_t glow_saved151=0x50;static int glow_present151;
int iq4_glow_test_save_fail151;
int iq4_glow_store_load_151(uint32_t *out){*out=glow_present151?glow_saved151:0x50;return glow_present151?IQ4_GLOW_STORE_OK151:IQ4_GLOW_STORE_ABSENT151;}
int iq4_glow_store_save_151(uint32_t value){if(iq4_glow_test_save_fail151)return IQ4_GLOW_STORE_IO151;glow_saved151=value;glow_present151=1;return IQ4_GLOW_STORE_OK151;}
