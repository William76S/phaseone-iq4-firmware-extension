/* SPDX-License-Identifier: GPL-2.0-only */
#pragma once
#include <stdint.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Low bits: 0..3 Off/Weak/Medium/Strong, bit2 Coarse (otherwise Fine).
 * Snapshot high32 is a per-capture seed, bits3..31 must be zero.
 * This is extension-owned metadata, never written into native RAW data. */
uint32_t iq4_grain_settings_143(void);
int iq4_grain_set_143(uint32_t field,uint32_t choice);
void iq4_grain_restore_143(void);
uint64_t iq4_grain_capture_143(uint32_t capture_number);
int iq4_grain_valid_143(uint64_t snapshot);
size_t iq4_grain_workspace_143(uint32_t width,uint32_t height,uint64_t snapshot);
enum { IQ4_GRAIN_INVALID143=0,IQ4_GRAIN_APPLIED143=1,IQ4_GRAIN_SKIPPED143=2,
       IQ4_GRAIN_MEMORY143=3,IQ4_GRAIN_CANCEL143=-1 };
/* Packed RGB8 with explicit row strides; supports an active rectangle with
 * padding. Grain scale is relative to the final output's long edge.
 * Exact in-place supported; partial overlap rejected. Off/OOM does not write.
 * A cancelled PRIVATE output must never be encoded or published. */
int iq4_grain_rgb_143(uint64_t snapshot,const uint8_t *src,size_t src_bytes,
 size_t src_stride,uint8_t *dst,size_t dst_bytes,size_t dst_stride,
 uint32_t width,uint32_t height,int(*keep_going)(void));
#ifdef __cplusplus
}
struct Iq4GrainPixels143 {
 const uint8_t *pixels=nullptr,*source=nullptr;
 uint8_t *owned=nullptr;
 uint64_t snapshot=0;
 uint32_t width=0,height=0;
 int result=0;
 bool attempted=false;
 ~Iq4GrainPixels143();
 int prepare(uint64_t,const uint8_t*,uint32_t,uint32_t,int(*)(void),uint8_t *exclusive=nullptr);
 Iq4GrainPixels143()=default;
 Iq4GrainPixels143(const Iq4GrainPixels143&)=delete;
 Iq4GrainPixels143&operator=(const Iq4GrainPixels143&)=delete;
};
#endif
