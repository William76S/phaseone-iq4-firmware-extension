#include "mix.h"

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static unsigned groups, reference_comparisons, max_reference_error;

static struct Iq4DoubleRgb24Input74 input(const uint8_t *p, size_t cap,
                                        size_t stride, uint32_t w, uint32_t h) {
    struct Iq4DoubleRgb24Input74 image = {p, cap, stride, w, h};
    return image;
}

static struct Iq4DoubleRgb24Output74 output(uint8_t *p, size_t cap,
                                          size_t stride, uint32_t w, uint32_t h) {
    struct Iq4DoubleRgb24Output74 image = {p, cap, stride, w, h};
    return image;
}

static double decode_reference(unsigned code) {
    double value = (double)code / 255.0;
    return value <= 0.04045 ? value / 12.92 : pow((value + 0.055) / 1.055, 2.4);
}

static unsigned reference(unsigned a, unsigned b, unsigned opacity) {
    double linear, value;
    if (!opacity)
        return b;
    if (opacity == 100u)
        return a;
    linear = ((double)opacity * decode_reference(a) +
              (double)(100u - opacity) * decode_reference(b)) / 100.0;
    value = linear <= 0.0031308 ? linear * 12.92 : 1.055 * pow(linear, 1.0 / 2.4) - 0.055;
    return (unsigned)floor(value * 255.0 + 0.5);
}

static void compare_reference(unsigned actual, unsigned a, unsigned b, unsigned opacity) {
    unsigned expected = reference(a, b, opacity);
    unsigned error = actual > expected ? actual - expected : expected - actual;
    assert(error <= 1u);
    if (error > max_reference_error)
        max_reference_error = error;
    ++reference_comparisons;
}

static void golden(void) {
    uint8_t a[] = {255, 0, 255}, b[] = {0, 255, 0}, out[] = {23, 23, 23};
    struct Iq4DoubleRgb24Input74 first = input(a, sizeof a, 3, 1, 1);
    struct Iq4DoubleRgb24Input74 second = input(b, sizeof b, 3, 1, 1);
    struct Iq4DoubleRgb24Output74 result = output(out, sizeof out, 3, 1, 1);
    assert(iq4_double_mix_rgb24_74(&first, &second, &result, 0) == 1);
    assert(!memcmp(out, b, sizeof out));
    assert(iq4_double_mix_rgb24_74(&first, &second, &result, 100) == 1);
    assert(!memcmp(out, a, sizeof out));
    assert(iq4_double_mix_rgb24_74(&first, &second, &result, 50) == 1);
    assert(out[0] == 188 && out[1] == 188 && out[2] == 188);
    assert(iq4_double_mix_rgb24_74(&first, &second, &result, 25) == 1);
    assert(out[0] == 137 && out[1] == 225 && out[2] == 137);
    assert(iq4_double_mix_rgb24_74(&first, &second, &result, 75) == 1);
    assert(out[0] == 225 && out[1] == 137 && out[2] == 225);
    assert(a[0] == 255 && a[1] == 0 && a[2] == 255);
    assert(b[0] == 0 && b[1] == 255 && b[2] == 0);
    ++groups;
}

static void exhaustive_reference(void) {
    const size_t bytes = 256u * 256u * 3u;
    const unsigned weights[] = {0, 1, 10, 25, 50, 75, 90, 99, 100};
    uint8_t *a = malloc(bytes), *b = malloc(bytes), *out = malloc(bytes);
    struct Iq4DoubleRgb24Input74 first, second;
    struct Iq4DoubleRgb24Output74 result;
    unsigned av, bv, w;
    size_t i;
    assert(a && b && out);
    for (av = 0; av < 256u; ++av)
        for (bv = 0; bv < 256u; ++bv) {
            i = ((size_t)av * 256u + bv) * 3u;
            a[i] = (uint8_t)av; b[i] = (uint8_t)bv;
            a[i + 1] = (uint8_t)bv; b[i + 1] = (uint8_t)av;
            a[i + 2] = (uint8_t)(255u - av); b[i + 2] = (uint8_t)(255u - bv);
        }
    first = input(a, bytes, 256u * 3u, 256, 256);
    second = input(b, bytes, 256u * 3u, 256, 256);
    result = output(out, bytes, 256u * 3u, 256, 256);
    for (w = 0; w < sizeof weights / sizeof weights[0]; ++w) {
        assert(iq4_double_mix_rgb24_74(&first, &second, &result, weights[w]) == 1);
        for (i = 0; i < bytes; ++i)
            compare_reference(out[i], a[i], b[i], weights[w]);
    }
    /* Exercise every integer opacity on deterministic triples. */
    first = input(a, bytes, 256u * 3u, 256, 1);
    second = input(b, bytes, 256u * 3u, 256, 1);
    result = output(out, bytes, 256u * 3u, 256, 1);
    for (w = 0; w <= 100u; ++w) {
        for (i = 0; i < 768u; ++i) {
            a[i] = (uint8_t)((i * 113u + w * 11u) & 255u);
            b[i] = (uint8_t)((i * 37u + w * 97u) & 255u);
        }
        assert(iq4_double_mix_rgb24_74(&first, &second, &result, w) == 1);
        for (i = 0; i < 768u; ++i)
            compare_reference(out[i], a[i], b[i], w);
    }
    /* Equal code values stay exactly equal, despite intermediate quantization. */
    for (i = 0; i < 768u; ++i)
        a[i] = b[i] = (uint8_t)(i & 255u);
    for (w = 0; w <= 100u; ++w) {
        assert(iq4_double_mix_rgb24_74(&first, &second, &result, w) == 1);
        assert(!memcmp(out, a, 768u));
    }
    free(out); free(b); free(a);
    ++groups;
}

static void padded_in_place(void) {
    uint8_t a[128], b[128], out[128], original_a[128], original_b[128], expected[128];
    const unsigned weights[] = {0, 1, 25, 50, 99, 100};
    struct Iq4DoubleRgb24Input74 first = input(a + 1, 67, 23, 7, 3);
    struct Iq4DoubleRgb24Input74 second = input(b + 1, 79, 29, 7, 3);
    struct Iq4DoubleRgb24Output74 result = output(out + 1, 83, 31, 7, 3);
    unsigned w, y, x;
    size_t i;
    memset(a, 0xa7, sizeof a); memset(b, 0xb7, sizeof b);
    for (y = 0; y < 3; ++y)
        for (x = 0; x < 21; ++x) {
            a[1u + y * 23u + x] = (uint8_t)(y * 31u + x * 13u);
            b[1u + y * 29u + x] = (uint8_t)(255u - y * 23u - x * 7u);
        }
    memcpy(original_a, a, sizeof a); memcpy(original_b, b, sizeof b);
    for (w = 0; w < sizeof weights / sizeof weights[0]; ++w) {
        struct Iq4DoubleRgb24Output74 in_place;
        memset(out, 0xce, sizeof out);
        assert(iq4_double_mix_rgb24_74(&first, &second, &result, weights[w]) == 1);
        memcpy(expected, out, sizeof out);
        assert(!memcmp(a, original_a, sizeof a) && !memcmp(b, original_b, sizeof b));
        for (i = 0; i < sizeof out; ++i) {
            int active = 0;
            for (y = 0; y < 3; ++y)
                if (i >= 1u + y * 31u && i < 1u + y * 31u + 21u)
                    active = 1;
            if (!active)
                assert(out[i] == 0xce);
        }
        in_place = output(b + 1, 79, 29, 7, 3);
        assert(iq4_double_mix_rgb24_74(&first, &second, &in_place, weights[w]) == 1);
        for (y = 0; y < 3; ++y)
            assert(!memcmp(b + 1u + y * 29u, expected + 1u + y * 31u, 21));
        memcpy(b, original_b, sizeof b);
        in_place = output(a + 1, 67, 23, 7, 3);
        assert(iq4_double_mix_rgb24_74(&first, &second, &in_place, weights[w]) == 1);
        for (y = 0; y < 3; ++y)
            assert(!memcmp(a + 1u + y * 23u, expected + 1u + y * 31u, 21));
        memcpy(a, original_a, sizeof a);
    }
    /* The two sources may exactly alias, including when output aliases both. */
    result = output(a + 1, 67, 23, 7, 3);
    for (w = 0; w <= 100; ++w) {
        assert(iq4_double_mix_rgb24_74(&first, &first, &result, w) == 1);
        assert(!memcmp(a, original_a, sizeof a));
    }
    result = output(out + 1, 83, 31, 7, 3);
    assert(iq4_double_mix_rgb24_74(&first, &first, &result, 50) == 1);
    for (y = 0; y < 3; ++y)
        assert(!memcmp(a + 1u + y * 23u, out + 1u + y * 31u, 21));
    ++groups;
}

static void rejected_unchanged(const struct Iq4DoubleRgb24Input74 *a,
                               const struct Iq4DoubleRgb24Input74 *b,
                               const struct Iq4DoubleRgb24Output74 *out,
                               unsigned opacity, uint8_t *protected_bytes, size_t count) {
    uint8_t before[256];
    assert(count <= sizeof before);
    memcpy(before, protected_bytes, count);
    assert(iq4_double_mix_rgb24_74(a, b, out, opacity) == 0);
    assert(!memcmp(before, protected_bytes, count));
}

static void malformed(void) {
    uint8_t a[128], b[128], out[128];
    struct Iq4DoubleRgb24Input74 first = input(a, sizeof a, 23, 7, 3);
    struct Iq4DoubleRgb24Input74 second = input(b, sizeof b, 29, 7, 3);
    struct Iq4DoubleRgb24Output74 result = output(out, sizeof out, 31, 7, 3);
    struct Iq4DoubleRgb24Input74 bad_first, bad_second;
    struct Iq4DoubleRgb24Output74 bad_out;
    unsigned mode;
    memset(a, 0xa8, sizeof a); memset(b, 0xb8, sizeof b); memset(out, 0xc8, sizeof out);
    rejected_unchanged(NULL, &second, &result, 50, out, sizeof out);
    rejected_unchanged(&first, NULL, &result, 50, out, sizeof out);
    rejected_unchanged(&first, &second, NULL, 50, out, sizeof out);
    rejected_unchanged(&first, &second, &result, 101, out, sizeof out);
    rejected_unchanged(&first, &second, &result, UINT32_MAX, out, sizeof out);
    for (mode = 0; mode < 11; ++mode) {
        bad_first = first;
        switch (mode) {
        case 0: bad_first.pixels = NULL; break;
        case 1: bad_first.width = 0; break;
        case 2: bad_first.height = 0; break;
        case 3: bad_first.width = IQ4_DOUBLE_MIX_MAX_EDGE_74 + 1u; break;
        case 4: bad_first.height = IQ4_DOUBLE_MIX_MAX_EDGE_74 + 1u; break;
        case 5: bad_first.stride = 0; break;
        case 6: bad_first.stride = 20; break;
        case 7: bad_first.capacity = 66; break;
        case 8: bad_first.capacity = SIZE_MAX; break;
        case 9: bad_first.stride = SIZE_MAX; break;
        case 10: bad_first.pixels = (const uint8_t *)(uintptr_t)(UINTPTR_MAX - 4u); break;
        }
        rejected_unchanged(&bad_first, &second, &result, 50, out, sizeof out);
    }
    bad_second = second; bad_second.width = 6;
    rejected_unchanged(&first, &bad_second, &result, 50, out, sizeof out);
    bad_second = second; bad_second.height = 2;
    rejected_unchanged(&first, &bad_second, &result, 50, out, sizeof out);
    bad_second = second; bad_second.capacity = 78;
    rejected_unchanged(&first, &bad_second, &result, 50, out, sizeof out);
    bad_second = second; bad_second.pixels = NULL;
    rejected_unchanged(&first, &bad_second, &result, 50, out, sizeof out);
    bad_out = result; bad_out.width = 6;
    rejected_unchanged(&first, &second, &bad_out, 50, out, sizeof out);
    bad_out = result; bad_out.height = 2;
    rejected_unchanged(&first, &second, &bad_out, 50, out, sizeof out);
    bad_out = result; bad_out.capacity = 82;
    rejected_unchanged(&first, &second, &bad_out, 50, out, sizeof out);
    bad_out = result; bad_out.stride = 20;
    rejected_unchanged(&first, &second, &bad_out, 50, out, sizeof out);
    bad_out = result; bad_out.pixels = NULL;
    rejected_unchanged(&first, &second, &bad_out, 50, out, sizeof out);
    /* Equal malformed dimensions reach the actual bound checks, rather than
     * only the earlier three-image dimension equality check. */
    for (mode = 0; mode < 4; ++mode) {
        bad_first = first; bad_second = second; bad_out = result;
        if (mode == 0)
            bad_first.width = bad_second.width = bad_out.width = 0;
        else if (mode == 1)
            bad_first.height = bad_second.height = bad_out.height = 0;
        else if (mode == 2)
            bad_first.width = bad_second.width = bad_out.width = IQ4_DOUBLE_MIX_MAX_EDGE_74 + 1u;
        else
            bad_first.height = bad_second.height = bad_out.height = IQ4_DOUBLE_MIX_MAX_EDGE_74 + 1u;
        rejected_unchanged(&bad_first, &bad_second, &bad_out, 50, out, sizeof out);
    }
    /* Single-row images do not use stride to advance; huge unused stride is safe. */
    first = input(a, 3, SIZE_MAX, 1, 1);
    second = input(b, 3, SIZE_MAX, 1, 1);
    result = output(out, 3, SIZE_MAX, 1, 1);
    assert(iq4_double_mix_rgb24_74(&first, &second, &result, 50) == 1);
    ++groups;
}

static void overlap(void) {
    uint8_t a[128], b[128], out[128];
    union { struct Iq4DoubleRgb24Output74 descriptor; uint8_t storage[128]; } alias;
    struct Iq4DoubleRgb24Input74 first = input(a, sizeof a, 12, 3, 3);
    struct Iq4DoubleRgb24Input74 second = input(b, sizeof b, 12, 3, 3), other;
    struct Iq4DoubleRgb24Output74 result = output(out, sizeof out, 12, 3, 3), bad_out;
    memset(a, 0xa9, sizeof a); memset(b, 0xb9, sizeof b); memset(out, 0xc9, sizeof out);
    other = input(a + 1, sizeof a - 1u, 12, 3, 3);
    rejected_unchanged(&first, &other, &result, 50, out, sizeof out);
    other = input(a, sizeof a, 13, 3, 3);
    rejected_unchanged(&first, &other, &result, 50, out, sizeof out);
    bad_out = output(a + 1, sizeof a - 1u, 12, 3, 3);
    rejected_unchanged(&first, &second, &bad_out, 50, a, sizeof a);
    bad_out = output(b + 1, sizeof b - 1u, 12, 3, 3);
    rejected_unchanged(&first, &second, &bad_out, 50, b, sizeof b);
    bad_out = output(a, sizeof a, 13, 3, 3);
    rejected_unchanged(&first, &second, &bad_out, 50, a, sizeof a);
    bad_out = output(b, sizeof b, 13, 3, 3);
    rejected_unchanged(&first, &second, &bad_out, 50, b, sizeof b);
    /* Conservative envelopes reject overlap in between-row padding too. */
    first = input(a, sizeof a, 16, 1, 2);
    second = input(b, sizeof b, 16, 1, 2);
    bad_out = output(a + 4, sizeof a - 4u, 16, 1, 2);
    rejected_unchanged(&first, &second, &bad_out, 0, a, sizeof a);
    other = input(a + 4, sizeof a - 4u, 16, 1, 2);
    result = output(out, sizeof out, 16, 1, 2);
    rejected_unchanged(&first, &other, &result, 100, out, sizeof out);
    /* A descriptor embedded in output storage must survive rejection. */
    memset(&alias, 0xcd, sizeof alias);
    alias.descriptor = output(alias.storage, sizeof alias.storage, 3, 1, 1);
    first = input(a, sizeof a, 3, 1, 1); second = input(b, sizeof b, 3, 1, 1);
    rejected_unchanged(&first, &second, &alias.descriptor, 50, alias.storage, sizeof alias.storage);
    bad_out = output((uint8_t *)&first, sizeof first, 3, 1, 1);
    rejected_unchanged(&first, &second, &bad_out, 50, (uint8_t *)&first, sizeof first);
    bad_out = output((uint8_t *)&second, sizeof second, 3, 1, 1);
    rejected_unchanged(&first, &second, &bad_out, 50, (uint8_t *)&second, sizeof second);
    ++groups;
}

static void full_frame_4k(void) {
    const uint32_t width = 3840, height = 2880;
    const size_t bytes = (size_t)width * height * 3u;
    uint8_t *a = malloc(bytes), *b = malloc(bytes), *out = malloc(bytes);
    struct Iq4DoubleRgb24Input74 first, second;
    struct Iq4DoubleRgb24Output74 result;
    clock_t begin;
    size_t i;
    assert(a && b && out);
    memset(a, 0, bytes); memset(b, 255, bytes); memset(out, 0x42, bytes);
    first = input(a, bytes, width * 3u, width, height);
    second = input(b, bytes, width * 3u, width, height);
    result = output(out, bytes, width * 3u, width, height);
    begin = clock();
    assert(iq4_double_mix_rgb24_74(&first, &second, &result, 50) == 1);
    printf("host_full_frame_3840x2880_cpu_seconds=%.6f\n", (double)(clock() - begin) / CLOCKS_PER_SEC);
    for (i = 0; i < bytes; ++i)
        assert(out[i] == 188 && a[i] == 0 && b[i] == 255);
    /* Portrait is the same complete frame with exchanged edges, no resize. */
    first = input(a, bytes, height * 3u, height, width);
    second = input(b, bytes, height * 3u, height, width);
    result = output(a, bytes, height * 3u, height, width);
    assert(iq4_double_mix_rgb24_74(&first, &second, &result, 25) == 1);
    for (i = 0; i < bytes; ++i)
        assert(a[i] == 225 && b[i] == 255);
    free(out); free(b); free(a);
    ++groups;
}

int main(void) {
    golden();
    exhaustive_reference();
    padded_in_place();
    malformed();
    overlap();
    full_frame_4k();
    printf("groups=%u reference_comparisons=%u max_8bit_reference_error=%u\n",
           groups, reference_comparisons, max_reference_error);
    return 0;
}
