#ifndef IQ4_H264_MP467_H
#define IQ4_H264_MP467_H
#include "../../../src/recording/native_mkv.h"
#ifdef __cplusplus
extern "C" {
#endif
#define IQ4_H264_AVCC_LIMIT67 512u
#define IQ4_MP4_TIMESCALE67 1000000u
/* Internal legacy function/type names preserve existing worker/session ABI.
 * The bytes emitted by this implementation are ISO BMFF fragmented MP4.
 * Config: progressive Baseline, one SPS/PPS, AVCC four-byte NAL lengths.
 * No B-frames. Timing is source-observed nanoseconds quantized to 1us ticks.
 * Each preceding sample duration is patched from the next actual PTS.
 * Seal repeats the final observed interval for the last sample (1us if only
 * one sample exists); it never adds frames or assumes a 30/60fps frame rate. */
enum Iq4MkvStatus iq4_mkv_h264_config_67(struct Iq4Mkv*,const uint8_t*,uint32_t);
enum Iq4MkvStatus iq4_mkv_h264_packet_67(struct Iq4Mkv*,const uint8_t*,uint32_t,
 uint64_t observed_ns,uint64_t local_sequence,int is_idr);
enum Iq4MkvScanStatus iq4_mp4_validate_seal_67(const struct Iq4Mkv*,const struct Iq4MkvReader*,uint64_t);
#ifdef __cplusplus
}
#endif
#endif
