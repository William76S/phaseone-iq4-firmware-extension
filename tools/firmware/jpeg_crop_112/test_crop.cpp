#include "crop.h"
#include "settings.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>
#include <vector>

// Geometry and persisted/menu IDs are independently declared public surfaces.
// Include both so duplicate enumerators and accidental ID drift fail at build.
static_assert((unsigned)IQ4_JPEG_CROP_MODE_OFF_112 == (unsigned)IQ4_JPEG_CROP_OFF112);
static_assert((unsigned)IQ4_JPEG_CROP_MODE_XPAN_65_24_112 == (unsigned)IQ4_JPEG_CROP_XPAN112);
static_assert((unsigned)IQ4_JPEG_CROP_MODE_16_9_112 == (unsigned)IQ4_JPEG_CROP_16_9_112);
static_assert((unsigned)IQ4_JPEG_CROP_MODE_3_2_112 == (unsigned)IQ4_JPEG_CROP_3_2_112);
static_assert((unsigned)IQ4_JPEG_CROP_MODE_1_1_112 == (unsigned)IQ4_JPEG_CROP_1_1_112);
static_assert((unsigned)IQ4_JPEG_CROP_MODE_5_4_112 == (unsigned)IQ4_JPEG_CROP_5_4_112);
static_assert((unsigned)IQ4_JPEG_CROP_MODE_7_6_112 == (unsigned)IQ4_JPEG_CROP_7_6_112);
static_assert((unsigned)IQ4_JPEG_CROP_MODE_21_9_112 == (unsigned)IQ4_JPEG_CROP_21_9_112);
static_assert((unsigned)IQ4_JPEG_CROP_MODE_17_6_112 == (unsigned)IQ4_JPEG_CROP_17_6_112);

static bool same(const Iq4JpegCrop112 &a, const Iq4JpegCrop112 &b) {
    return a.x == b.x && a.y == b.y && a.width == b.width &&
           a.height == b.height && a.bytes == b.bytes;
}

static Iq4JpegCrop112 plan(uint32_t w, uint32_t h, uint32_t mode) {
    Iq4JpegCrop112 p{};
    assert(iq4_jpeg_crop_plan_112(w, h, mode, &p));
    return p;
}

static void geometry() {
    const Iq4JpegCrop112 off{0, 0, 4000, 3000, 36000000};
    assert(same(plan(4000, 3000, 0), off));
    const std::array<std::array<uint32_t, 2>, 8> expected{{
        {{4000, 1476}}, {{4000, 2250}}, {{4000, 2666}}, {{3000, 3000}},
        {{3750, 3000}}, {{3500, 3000}}, {{4000, 1714}}, {{4000, 1411}}
    }};
    for (uint32_t mode = 1; mode <= 8; ++mode) {
        auto landscape = plan(4000, 3000, mode);
        auto portrait = plan(3000, 4000, mode);
        assert(landscape.width == expected[mode - 1][0]);
        assert(landscape.height == expected[mode - 1][1]);
        assert(portrait.width == landscape.height && portrait.height == landscape.width);
        assert(portrait.x == landscape.y && portrait.y == landscape.x);
        assert(landscape.bytes == portrait.bytes);
        const Iq4JpegCrop112 one{0, 0, 1, 1, 3};
        assert(same(plan(1, 1, mode), one));
        assert(plan(1, 7, mode).width == 1);
        assert(plan(7, 1, mode).height == 1);
    }
    auto odd = plan(13, 10, IQ4_JPEG_CROP_MODE_3_2_112);
    assert(odd.width == 13 && odd.height == 8 && odd.x == 0 && odd.y == 1);
    odd = plan(14, 11, IQ4_JPEG_CROP_MODE_3_2_112);
    assert(odd.height == 9 && odd.y == 1);
    odd = plan(13, 11, IQ4_JPEG_CROP_MODE_3_2_112);
    assert(odd.height == 8 && odd.y == 1); // 1 above, 2 below.
    assert(plan(100, 100, IQ4_JPEG_CROP_MODE_16_9_112).height == 56);
    assert(same(plan(17, 6, IQ4_JPEG_CROP_MODE_17_6_112), {0, 0, 17, 6, 306}));
    assert(same(plan(6, 17, IQ4_JPEG_CROP_MODE_17_6_112), {0, 0, 6, 17, 306}));

    Iq4JpegCrop112 sentinel{17, 18, 19, 20, 21}, output = sentinel;
    for (auto mode : {9u, UINT32_MAX}) {
        assert(!iq4_jpeg_crop_plan_112(4, 3, mode, &output));
        assert(same(output, sentinel));
    }
    assert(!iq4_jpeg_crop_plan_112(0, 3, 0, &output));
    assert(!iq4_jpeg_crop_plan_112(3, 0, 0, &output));
    assert(!iq4_jpeg_crop_plan_112(3, 3, 0, nullptr));
    assert(!iq4_jpeg_crop_plan_112(UINT32_MAX, UINT32_MAX, 0, &output));
    assert(same(output, sentinel));
    size_t bytes = 123;
    assert(!iq4_jpeg_crop_bytes_112(UINT32_MAX, UINT32_MAX, &bytes));
    assert(bytes == 123);
    if (SIZE_MAX > UINT32_MAX) {
        auto large = plan(UINT32_MAX, 1, IQ4_JPEG_CROP_MODE_16_9_112);
        assert(large.width == 1 && large.height == 1);
        large = plan(1, UINT32_MAX, IQ4_JPEG_CROP_MODE_16_9_112);
        assert(large.width == 1 && large.height == 1);
    }
}

static void pixels() {
    for (uint32_t w = 1; w <= 29; ++w) {
        for (uint32_t h = 1; h <= 23; ++h) {
            std::vector<uint8_t> source((size_t)w * h * 3u);
            for (uint32_t y = 0; y < h; ++y) {
                for (uint32_t x = 0; x < w; ++x) {
                    auto offset = ((size_t)y * w + x) * 3;
                    source[offset] = (uint8_t)x;
                    source[offset + 1] = (uint8_t)y;
                    source[offset + 2] = (uint8_t)(x * 7 + y * 13);
                }
            }
            const auto original = source;
            for (uint32_t mode = 0; mode <= 8; ++mode) {
                auto p = plan(w, h, mode);
                assert(p.x <= w && p.width <= w - p.x && p.y <= h && p.height <= h - p.y);
                assert(p.width == w || p.height == h);
                std::vector<uint8_t> destination(p.bytes + 32, 0xa5);
                Iq4JpegCrop112 actual{};
                assert(iq4_jpeg_crop_rgb24_112(source.data(), source.size(), w, h, mode,
                                              destination.data() + 16, p.bytes, &actual));
                assert(same(actual, p));
                for (uint32_t y = 0; y < p.height; ++y)
                    for (uint32_t x = 0; x < p.width; ++x)
                        for (size_t c = 0; c < 3; ++c)
                            assert(destination[16 + ((size_t)y * p.width + x) * 3 + c] ==
                                   source[((size_t)(p.y + y) * w + p.x + x) * 3 + c]);
                assert(std::all_of(destination.begin(), destination.begin() + 16, [](uint8_t b){return b == 0xa5;}));
                assert(std::all_of(destination.end() - 16, destination.end(), [](uint8_t b){return b == 0xa5;}));
                if (mode == 0)
                    assert(std::equal(source.begin(), source.end(), destination.begin() + 16));
                assert(source == original);
            }
        }
    }
}

static void rejection() {
    alignas(Iq4JpegCrop112) std::array<uint8_t, 256> source{}, destination{};
    source.fill(0x12);
    destination.fill(0x34);
    const auto saved_source = source, saved_destination = destination;
    const Iq4JpegCrop112 sentinel{1, 2, 3, 4, 5};
    Iq4JpegCrop112 output = sentinel;
    auto fails = [&](const uint8_t *src, size_t sc, uint32_t w, uint32_t h, uint32_t m,
                     uint8_t *dst, size_t dc, Iq4JpegCrop112 *out) {
        assert(!iq4_jpeg_crop_rgb24_112(src, sc, w, h, m, dst, dc, out));
        assert(source == saved_source && destination == saved_destination);
        assert(same(output, sentinel));
    };
    fails(source.data(), 35, 4, 3, 0, destination.data(), 36, &output);
    fails(source.data(), 36, 4, 3, 0, destination.data(), 35, &output);
    fails(source.data(), 36, 4, 3, 99, destination.data(), 36, &output);
    fails(source.data(), 36, 0, 3, 0, destination.data(), 36, &output);
    fails(nullptr, 36, 4, 3, 0, destination.data(), 36, &output);
    fails(source.data(), 36, 4, 3, 0, nullptr, 36, &output);
    fails(source.data(), 36, 4, 3, 0, destination.data(), 36, nullptr);
    fails(source.data(), 36, 4, 3, 0, source.data(), 36, &output);
    fails(source.data(), 36, 4, 3, 0, source.data() + 1, 36, &output);
    fails(source.data() + 1, 36, 4, 3, 0, source.data(), 36, &output);
    fails(source.data(), 36, 4, 3, 0, destination.data(), 36,
          reinterpret_cast<Iq4JpegCrop112 *>(source.data()));
    fails(source.data(), 36, 4, 3, 0, destination.data(), 36,
          reinterpret_cast<Iq4JpegCrop112 *>(destination.data()));
    fails(reinterpret_cast<const uint8_t *>(UINTPTR_MAX - 1), 36, 4, 3, 0,
          destination.data(), 36, &output);
    fails(source.data(), 36, 4, 3, 0, reinterpret_cast<uint8_t *>(UINTPTR_MAX - 1), 36, &output);
    fails(source.data(), 36, 4, 3, 0, destination.data(), 36,
          reinterpret_cast<Iq4JpegCrop112 *>(UINTPTR_MAX - 1));
    fails(source.data(), SIZE_MAX, UINT32_MAX, UINT32_MAX, 0, destination.data(), SIZE_MAX, &output);
    // A destination in unused source capacity is safe: source-used bytes end at 36.
    assert(iq4_jpeg_crop_rgb24_112(source.data(), source.size(), 4, 3, 0,
                                 source.data() + 36, 36, &output));
    assert(std::equal(source.begin(), source.begin() + 36, source.begin() + 36));
}

int main() {
    geometry();
    pixels();
    rejection();
    std::puts("PASS JPEG center crop: all ratios/orientations, 6003 pixel grids, Off identity, odd and tiny dimensions, capacity/address overflow, overlap and immutable source");
}
