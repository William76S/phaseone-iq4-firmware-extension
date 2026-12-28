#ifndef IQ4_JPEG_CROP_112_H
#define IQ4_JPEG_CROP_112_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* These stable values describe JPEG output only. They do not change RAW,
 * native capture geometry, orientation metadata, or the live-view mask. */
enum Iq4JpegCropMode112 {
    IQ4_JPEG_CROP_MODE_OFF_112 = 0,
    IQ4_JPEG_CROP_MODE_XPAN_65_24_112 = 1,
    IQ4_JPEG_CROP_MODE_16_9_112 = 2,
    IQ4_JPEG_CROP_MODE_3_2_112 = 3,
    IQ4_JPEG_CROP_MODE_1_1_112 = 4,
    IQ4_JPEG_CROP_MODE_5_4_112 = 5,
    IQ4_JPEG_CROP_MODE_7_6_112 = 6,
    IQ4_JPEG_CROP_MODE_21_9_112 = 7,
    IQ4_JPEG_CROP_MODE_17_6_112 = 8
};

struct Iq4JpegCrop112 {
    uint32_t x;
    uint32_t y;
    uint32_t width;
    uint32_t height;
    size_t bytes;
};

/* Checked size for tightly packed RGB24, with no row padding. */
static inline int iq4_jpeg_crop_bytes_112(uint32_t width, uint32_t height,
                                         size_t *bytes) {
    size_t row;
    if (!bytes || !width || !height || (uint64_t)width > (uint64_t)SIZE_MAX / 3u)
        return 0;
    row = (size_t)width * 3u;
    if ((uint64_t)height > (uint64_t)SIZE_MAX / row)
        return 0;
    *bytes = row * (size_t)height;
    return 1;
}

/* source dimensions must already include the actual pixel orientation.
 * Portrait sources transpose the selected landscape ratio. Square sources
 * use the landscape ratio. No scaling occurs: the limiting edge is retained
 * and the other is rounded down to whole pixels, with a minimum of one pixel.
 * A non-even remainder puts the extra discarded pixel on the right/bottom.
 * Off preserves the entire source. Invalid input leaves *output unchanged. */
static inline int iq4_jpeg_crop_plan_112(uint32_t source_width,
                                        uint32_t source_height,
                                        uint32_t mode,
                                        struct Iq4JpegCrop112 *output) {
    uint32_t numerator = 0, denominator = 0;
    uint32_t width = source_width, height = source_height;
    size_t source_bytes;
    struct Iq4JpegCrop112 result;
    if (!output || !iq4_jpeg_crop_bytes_112(source_width, source_height, &source_bytes))
        return 0;
    switch (mode) {
    case IQ4_JPEG_CROP_MODE_OFF_112: break;
    case IQ4_JPEG_CROP_MODE_XPAN_65_24_112: numerator = 65; denominator = 24; break;
    case IQ4_JPEG_CROP_MODE_16_9_112: numerator = 16; denominator = 9; break;
    case IQ4_JPEG_CROP_MODE_3_2_112: numerator = 3; denominator = 2; break;
    case IQ4_JPEG_CROP_MODE_1_1_112: numerator = 1; denominator = 1; break;
    case IQ4_JPEG_CROP_MODE_5_4_112: numerator = 5; denominator = 4; break;
    case IQ4_JPEG_CROP_MODE_7_6_112: numerator = 7; denominator = 6; break;
    case IQ4_JPEG_CROP_MODE_21_9_112: numerator = 21; denominator = 9; break;
    case IQ4_JPEG_CROP_MODE_17_6_112: numerator = 17; denominator = 6; break;
    default: return 0;
    }
    if (mode != IQ4_JPEG_CROP_MODE_OFF_112) {
        if (source_width < source_height) {
            uint32_t swap = numerator;
            numerator = denominator;
            denominator = swap;
        }
        if ((uint64_t)source_width * denominator > (uint64_t)source_height * numerator) {
            width = (uint32_t)((uint64_t)source_height * numerator / denominator);
            if (!width) width = 1;
        } else {
            height = (uint32_t)((uint64_t)source_width * denominator / numerator);
            if (!height) height = 1;
        }
    }
    if (!width || !height || width > source_width || height > source_height ||
        !iq4_jpeg_crop_bytes_112(width, height, &result.bytes))
        return 0;
    result.x = (source_width - width) / 2u;
    result.y = (source_height - height) / 2u;
    result.width = width;
    result.height = height;
    *output = result;
    return 1;
}

/* Reject integer address wrap before doing overlap checks. The caller still
 * owns allocation size, pointer validity, access rights and buffer lifetime. */
static inline int iq4_jpeg_crop_range_112(const void *pointer, size_t bytes,
                                         uintptr_t *begin, uintptr_t *end) {
    uintptr_t address = (uintptr_t)pointer;
    if (!pointer || !bytes || bytes > UINTPTR_MAX - address) return 0;
    *begin = address;
    *end = address + bytes;
    return 1;
}

/* Copy the computed center crop from read-only packed RGB24 into a separate,
 * caller-owned packed RGB24 allocation. No allocation, resampling, rotation,
 * native-buffer mutation, or retained pointer. Exact and partial overlap are
 * both rejected, including overlap of *output with either pixel buffer.
 * Only used bytes participate in overlap checks; unused capacity is untouched.
 * On failure, pixels and *output are unchanged. On success *output is the
 * exact copied rectangle and byte count. Off is a byte-exact full copy; callers
 * may bypass this function entirely for Off to retain the original buffer. */
static inline int iq4_jpeg_crop_rgb24_112(const uint8_t *source,
                                         size_t source_capacity,
                                         uint32_t source_width,
                                         uint32_t source_height,
                                         uint32_t mode,
                                         uint8_t *destination,
                                         size_t destination_capacity,
                                         struct Iq4JpegCrop112 *output) {
    struct Iq4JpegCrop112 plan;
    size_t source_bytes, source_row, cropped_row;
    uintptr_t source_begin, source_end, destination_begin, destination_end;
    uintptr_t output_begin, output_end;
    uint32_t row;
    if (!output || !iq4_jpeg_crop_plan_112(source_width, source_height, mode, &plan) ||
        !iq4_jpeg_crop_bytes_112(source_width, source_height, &source_bytes) ||
        source_capacity < source_bytes || destination_capacity < plan.bytes ||
        !iq4_jpeg_crop_range_112(source, source_bytes, &source_begin, &source_end) ||
        !iq4_jpeg_crop_range_112(destination, plan.bytes, &destination_begin, &destination_end) ||
        !iq4_jpeg_crop_range_112(output, sizeof(*output), &output_begin, &output_end))
        return 0;
    if ((source_begin < destination_end && destination_begin < source_end) ||
        (output_begin < source_end && source_begin < output_end) ||
        (output_begin < destination_end && destination_begin < output_end))
        return 0;
    if (plan.x > source_width || plan.width > source_width - plan.x ||
        plan.y > source_height || plan.height > source_height - plan.y)
        return 0;
    source_row = (size_t)source_width * 3u;
    cropped_row = (size_t)plan.width * 3u;
    if (!plan.x && plan.width == source_width) {
        memcpy(destination, source + (size_t)plan.y * source_row, plan.bytes);
    } else {
        for (row = 0; row < plan.height; ++row) {
            const size_t source_offset = ((size_t)plan.y + row) * source_row + (size_t)plan.x * 3u;
            memcpy(destination + (size_t)row * cropped_row, source + source_offset, cropped_row);
        }
    }
    *output = plan;
    return 1;
}

#endif
