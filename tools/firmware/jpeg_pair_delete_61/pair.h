#ifndef IQ4_JPEG_PAIR_DELETE_61_H
#define IQ4_JPEG_PAIR_DELETE_61_H
#include <stdint.h>
#include "../f3_stock_jpeg_xqd_01/stock.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Called only by the two native human DeleteFile RAW File.delete sites.
 * It does not participate in JPEG-only automatic RAW retirement. */
int iq4_jpeg_pair_raw_delete_61(uintptr_t raw_file, uintptr_t native_parent_sp,
                               uint32_t card);
int iq4_jpeg_only_delete_61(uintptr_t native_parent_sp);
/* Indexed by card-10. Both files were published from one ordinary buffer. */
typedef struct {
 Iq4JpegFileId157 file[2];
 char relative[2][27];
} Iq4JpegMirror157;
void iq4_jpeg_pair_record_157(uintptr_t catalog,uintptr_t node,uint64_t serial,
                              const Iq4JpegMirror157 *mirror);
int iq4_jpeg_pair_sd_jpeg_delete_157(uintptr_t file,uintptr_t native_parent_sp);
#ifdef __cplusplus
}
#endif
#endif
