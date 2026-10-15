#ifndef IQ4_PC_CAPTURE91_H
#define IQ4_PC_CAPTURE91_H
#include <stdint.h>
#include "orientation.h"
/* Frozen at ordinary-capture admission, before enqueue can wake the JPEG
 * worker. Pitch is from THIS photo's native metadata, never a live LV sample.
 * Configuration is RAM-only. Optical-axis pitch is invariant under portrait
 * rotation. Freeze the native pixel rotation with this photo, independently
 * of later LV/UI pose; roll is still not corrected. */
typedef struct {unsigned enabled,focal,error;float pitch;int32_t rotation;} Iq4PcCapture91;
enum {PC91_NONE,PC91_WORKING,PC91_SAVED,PC91_METADATA,PC91_LENS,
      PC91_RANGE,PC91_SOURCE,PC91_MEMORY,PC91_CANCELLED,PC91_SAVE_FAILED,
      PC92_LEVEL_SAVED,PC92_DISABLED,PC92_NO_CAPTURE};
#ifdef __cplusplus
extern "C" {
#endif
unsigned iq4_pc_config_91(void); /* (focal_mm << 1) | enabled, one atomic load */
unsigned iq4_pc_photo_status_91(void);
void iq4_pc_photo_report_91(unsigned status);
/* The angle actually supplied to the last JPEG operation, not current LV.
 * INT32_MIN denotes no verified capture angle. */
void iq4_pc_photo_start_92(float pitch,unsigned valid);
int32_t iq4_pc_photo_pitch_92(void);
int iq4_new_raw_perspective_91(uint64_t serial,uintptr_t node,uint32_t index,Iq4PcCapture91*);
#ifdef __cplusplus
}
#endif
#endif
