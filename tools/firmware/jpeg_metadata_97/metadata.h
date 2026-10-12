#ifndef IQ4_JPEG_METADATA_97_H
#define IQ4_JPEG_METADATA_97_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/* Copied values only. capture_seconds is the native photograph timestamp
 * (metadata payload+d8), whose calendar conversion matches the RAW writer's
 * gmtime. It is not the JPEG encode time and does not establish a time zone.
 * Empty make/model omit that tag; nonempty strings must be bounded ASCII. */
typedef struct Iq4JpegMetadata97 {
 uint32_t capture_seconds, width, height;
 char make[32], model[64];
} Iq4JpegMetadata97;
enum {
 IQ4_JPEG_METADATA_OK97=1,
 IQ4_JPEG_METADATA_INVALID97=0,
 IQ4_JPEG_METADATA_EXISTS97=-1,
 IQ4_JPEG_METADATA_CAPACITY97=-2
};
/* Adds one bounded APP1 to an encoder-owned JPEG in place. Preserves every
 * existing byte and the entropy stream; keeps a leading JFIF APP0 first.
 * No allocation, clock, filesystem, native pointer or persistent state.
 * Failure leaves JPEG and *bytes unchanged. Existing Exif is never replaced.
 * Actual SOF dimensions must match metadata. Orientation is 1: caller supplies
 * pixels already rendered in their final orientation. Inputs must not alias. */
int iq4_jpeg_metadata_apply_97(uint8_t *jpeg,uint32_t *bytes,
 uint32_t capacity,const Iq4JpegMetadata97 *metadata);
/* Convenient publication adapter. Returns the new byte count on success,
 * otherwise the original count with the original bytes intact. Make is the
 * known manufacturer; Model stays absent until its exact source is supplied. */
uint32_t iq4_jpeg_metadata_add_97(uint8_t *jpeg,uint32_t bytes,
 uint32_t capacity,uint32_t capture_seconds,uint32_t width,uint32_t height);
#ifdef __cplusplus
}
#endif
#endif
