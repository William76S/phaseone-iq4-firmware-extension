/* SPDX-License-Identifier: GPL-2.0-only
 * 2026-10-23: host bridge only. The included upstream C is unmodified.
 * Bypass the GR address-range entry guard; use real host allocation and no-op
 * cache callbacks. Pixel computation is the upstream halate/halate_white.
 */
#include <stdlib.h>
#include <stdint.h>
#define sync ricoh_cache_sync142
#include "../../../third_party/ricoh-grmod-halation-12c58a5d/tools/halation/halation.c"
#undef sync
static void* host_alloc142(u32 n){return malloc(n);}
static void cache_noop142(void*p,u32 a,u32 n){(void)p;(void)a;(void)n;}
int iq4_ricoh_reference142(uint8_t*y,uint8_t*c,unsigned w,unsigned h,
 unsigned stride,unsigned level,unsigned bloom,const uint16_t*light,const uint8_t*lut){
 if(!y||!c||!light||!lut||w<2||h<2||(w&1)||w>12000||h>12000||stride<w||stride>65535||level<1||level>3)return 0;
 struct ctx k={0};k.alloc=host_alloc142;k.release=free;k.invalidate=cache_noop142;
 k.clean=cache_noop142;k.lut=lut;k.p.narrow=14;k.p.wide=49;k.p.mix=154;
 struct picture p={0};p.format=1;p.y=y;p.c=c;p.width=w;p.height=h;p.stride=stride;p.c_height=h;
 if(bloom)halate_white(&k,0,&p,24+24*level,light);else halate(&k,0,&p,24+24*level,light);
 return 1;
}
