#include "mix.h"
#include "mix_tables.h"

struct Span74 {
    uintptr_t begin;
    size_t bytes;
};

static int span_74(const uint8_t *pixels, size_t capacity, size_t stride,
                   uint32_t width, uint32_t height, struct Span74 *span) {
    size_t row, bytes;
    uintptr_t address;
    if (!pixels || !width || !height || width > IQ4_DOUBLE_MIX_MAX_EDGE_74 ||
        height > IQ4_DOUBLE_MIX_MAX_EDGE_74 ||
        (uint64_t)width * height > IQ4_DOUBLE_MIX_MAX_PIXELS_74)
        return 0;
    row = (size_t)width * 3u;
    if (stride < row || (size_t)(height - 1u) > (SIZE_MAX - row) / stride)
        return 0;
    bytes = (size_t)(height - 1u) * stride + row;
    address = (uintptr_t)pixels;
    if (capacity < bytes || capacity > UINTPTR_MAX - address)
        return 0;
    span->begin = address;
    span->bytes = bytes;
    return 1;
}

static int overlaps_74(uintptr_t a, size_t an, uintptr_t b, size_t bn) {
    /* Subtraction avoids end-address overflow, including malformed metadata. */
    if (!an || !bn)
        return 0;
    return a <= b ? b - a < an : a - b < bn;
}

static uint8_t encode_74(uint32_t linear) {
    /* Adjacent thresholds are at least 19 units apart. A 16-value
     * bucket needs at most one comparison, including the white endpoint. */
    const uint32_t code = srgb_bucket_157[linear >> 4];
    return (uint8_t)(code + (linear >= srgb_encode_threshold_74[code]));
}

int iq4_double_mix_rgb24_74(const struct Iq4DoubleRgb24Input74 *first,
                          const struct Iq4DoubleRgb24Input74 *second,
                          const struct Iq4DoubleRgb24Output74 *output,
                          uint32_t first_opacity_percent) {
    struct Span74 first_span, second_span, output_span;
    const uint8_t *a, *b;
    uint8_t *out;
    size_t a_stride, b_stride, out_stride, row_bytes;
    uint32_t width, height, y;
    int same_sources, in_place_first, in_place_second;
    if (!first || !second || !output || first_opacity_percent > 100u)
        return 0;
    width = first->width;
    height = first->height;
    if (second->width != width || second->height != height ||
        output->width != width || output->height != height ||
        !span_74(first->pixels, first->capacity, first->stride, width, height, &first_span) ||
        !span_74(second->pixels, second->capacity, second->stride, width, height, &second_span) ||
        !span_74(output->pixels, output->capacity, output->stride, width, height, &output_span))
        return 0;
    same_sources = first->pixels == second->pixels && first->stride == second->stride;
    in_place_first = output->pixels == first->pixels && output->stride == first->stride;
    in_place_second = output->pixels == second->pixels && output->stride == second->stride;
    if ((!same_sources && overlaps_74(first_span.begin, first_span.bytes,
                                     second_span.begin, second_span.bytes)) ||
        (!in_place_first && overlaps_74(output_span.begin, output_span.bytes,
                                       first_span.begin, first_span.bytes)) ||
        (!in_place_second && overlaps_74(output_span.begin, output_span.bytes,
                                        second_span.begin, second_span.bytes)) ||
        overlaps_74(output_span.begin, output_span.bytes, (uintptr_t)first, sizeof *first) ||
        overlaps_74(output_span.begin, output_span.bytes, (uintptr_t)second, sizeof *second) ||
        overlaps_74(output_span.begin, output_span.bytes, (uintptr_t)output, sizeof *output))
        return 0;

    /* Only a validated, exactly in-place endpoint can skip the copy. */
    if ((first_opacity_percent == 100u && in_place_first) ||
        (first_opacity_percent == 0u && in_place_second)) return 1;

    /* Snapshot all needed fields before any write; no descriptor is retained. */
    a = first->pixels;
    b = second->pixels;
    out = output->pixels;
    a_stride = first->stride;
    b_stride = second->stride;
    out_stride = output->stride;
    row_bytes = (size_t)width * 3u;
    for (y = 0u; y < height; ++y) {
        const uint8_t *a_row = a + (size_t)y * a_stride;
        const uint8_t *b_row = b + (size_t)y * b_stride;
        uint8_t *out_row = out + (size_t)y * out_stride;
        size_t channel;
        if (first_opacity_percent == 0u || first_opacity_percent == 100u) {
            const volatile uint8_t *source = first_opacity_percent ? a_row : b_row;
            volatile uint8_t *destination = out_row;
            /* Volatile byte copies prevent hidden memcpy helpers in the target. */
            for (channel = 0u; channel < row_bytes; ++channel)
                destination[channel] = source[channel];
        } else {
            for (channel = 0u; channel < row_bytes; ++channel) {
                uint32_t first_linear = srgb_decode_74[a_row[channel]];
                uint32_t second_linear = srgb_decode_74[b_row[channel]];
                /* The numerator is bounded by 6,553,550 (<2^23). */
                uint32_t linear = (first_opacity_percent * first_linear +
                                  (100u - first_opacity_percent) * second_linear + 50u) / 100u;
                out_row[channel] = encode_74(linear);
            }
        }
    }
    return 1;
}
