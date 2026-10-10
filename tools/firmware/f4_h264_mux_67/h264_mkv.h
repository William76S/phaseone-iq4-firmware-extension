#ifndef IQ4_H264_MKV67_H
#define IQ4_H264_MKV67_H
#include "../../../src/recording/native_mkv.h"
#ifdef __cplusplus
extern "C" {
#endif
#define IQ4_H264_AVCC_LIMIT67 512u
/* Begin retains the old struct/API ABI but emits no bytes until config.
 * Baseline, progressive 8-bit 4:2:0, one SPS/PPS, four-byte NAL lengths.
 * Encoder must disable B-frames/reordering. Config is synchronous and copied
 * into the owned file, not retained as a caller-owned pointer. */
enum Iq4MkvStatus iq4_mkv_h264_config_67(struct Iq4Mkv*,const uint8_t*,uint32_t);
enum Iq4MkvStatus iq4_mkv_h264_packet_67(struct Iq4Mkv*,const uint8_t*,uint32_t,
 uint64_t observed_ns,uint64_t local_sequence,int is_idr);
#ifdef __cplusplus
}
#endif
#endif
