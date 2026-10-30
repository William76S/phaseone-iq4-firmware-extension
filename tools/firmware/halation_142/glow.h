/* SPDX-License-Identifier: GPL-2.0-only
 * IQ4 RGB adaptation of Ricoh-GRMod halation, 2026-10-23.
 * Source/changes: README.md and third_party/ricoh-grmod-halation-12c58a5d.
 */
#pragma once
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { IQ4_GLOW_OFF142=0, IQ4_GLOW_RED142=1, IQ4_GLOW_BLOOM142=2 };
enum { IQ4_GLOW_REFERENCE142=0, IQ4_GLOW_FULL142=1, IQ4_GLOW_PRECISE142=2,
       IQ4_GLOW_INTERPOLATED142=3 };
enum { IQ4_GLOW_INVALID142=0, IQ4_GLOW_APPLIED142=1,
       IQ4_GLOW_SKIPPED142=2, IQ4_GLOW_MEMORY142=3, IQ4_GLOW_CANCEL142=-1 };
/* One atomic word: mode bits0..1, strength2..3 (12/18/24), radius4..5
 * (0.5/1/1.5), highlight start6..7 (200/220/235). No current-state read
 * inside pixel processing. Zero is the per-photo Off snapshot. */
void iq4_glow_restore_151(void); /* Startup/menu only; no I/O in capture or rendering. */
uint32_t iq4_glow_settings_142(void);
uint32_t iq4_glow_capture_142(void);
int iq4_glow_set_142(uint32_t field,uint32_t choice);
int iq4_glow_valid_142(uint32_t snapshot);
size_t iq4_glow_workspace_142(uint32_t,uint32_t,uint32_t);
/* RGB24, interleaved 8-bit full-range components; no chroma subsampling.
 * strided active rectangles; caller supplies span from its ROI origin.
 * Exact in-place is allowed, partial overlap is rejected. Off/no-energy/
 * allocation failure never writes output. Cancellation may partially write
 * the PRIVATE destination; caller must not publish that destination.
 * The numerical transfer calibration is an sRGB neutral-axis assumption,
 * not a claim about native IQ4 ICC/transfer characteristics. */
int iq4_glow_rgb_142(uint32_t snapshot,const uint8_t *src,size_t src_bytes,
                    size_t src_stride,uint8_t *dst,size_t dst_bytes,
                    size_t dst_stride,uint32_t width,uint32_t height,
                    uint32_t variant,int(*keep_going)(void));
#ifdef __cplusplus
}
/* Exactly one private result per synchronous encode transaction. Re-entry
 * for the same input/configuration reuses it; a different input is refused.
 * Address reuse in another photo is safe because this object is job-local. */
struct Iq4GlowPixels142 {
 const uint8_t *pixels=nullptr,*source=nullptr;
 uint8_t *owned=nullptr;
 uint32_t width=0,height=0,snapshot=0;
 int result=0;
 bool attempted=false;
 ~Iq4GlowPixels142();
 int prepare(uint32_t,const uint8_t*,uint32_t,uint32_t,int(*)(void),uint8_t *exclusive=nullptr);
 Iq4GlowPixels142()=default;
 Iq4GlowPixels142(const Iq4GlowPixels142&)=delete;
 Iq4GlowPixels142&operator=(const Iq4GlowPixels142&)=delete;
};
#endif
