#include "conversion.h"
#include "../native_runtime_01/self_read.h"

#include <cmath>
#include <cstring>
#include <limits>

namespace {
constexpr size_t kNativeContextBytes = 0x160;
constexpr size_t kNodeCountOffset = 0x48;
constexpr size_t kNodeOffset = 0x4c;
constexpr size_t kNodeStride = 12;
constexpr size_t kMaxNodes = 20;

template <typename T> T field(const unsigned char *bytes, size_t offset) {
    T result;
    std::memcpy(&result, bytes + offset, sizeof(result));
    return result;
}

bool color_sensor(uint32_t value) {
    return value == 0x19 || value == 0x1b || value == 0x1c ||
           value == 0x1e || value == 0x1f;
}

bool valid_source(const Iq4ManualWbSource84 *source) {
    return source && source->sensor_helper && !source->monochrome &&
           color_sensor(source->sensor_enum) &&
           std::isfinite(source->red_factor) && source->red_factor > 0 &&
           std::isfinite(source->blue_factor) && source->blue_factor > 0;
}

bool valid_ports(const Iq4ManualWbNativePorts84 *ports) {
    return ports && ports->construct && ports->set_factors && ports->load_table &&
           ports->forward && ports->inverse;
}

struct LocalContext {
    alignas(16) unsigned char bytes[kNativeContextBytes] = {};
};

int prepare(const Iq4ManualWbSource84 *source,
            const Iq4ManualWbNativePorts84 *ports, LocalContext *local) {
    if (!ports || !local || !valid_ports(ports)) return IQ4_MANUAL_WB_INVALID84;
    if (!valid_source(source)) return IQ4_MANUAL_WB_UNSUPPORTED84;
    ports->construct(local->bytes, reinterpret_cast<void *>(source->sensor_helper));
    ports->set_factors(local->bytes, source->red_factor, source->blue_factor);
    /* Use the snapshotted live enum explicitly; no shared cache is modified. */
    ports->load_table(local->bytes, source->sensor_enum);
    const int32_t count = field<int32_t>(local->bytes, kNodeCountOffset);
    if (count < 2 || count > static_cast<int32_t>(kMaxNodes))
        return IQ4_MANUAL_WB_NATIVE_FAILED84;
    uint32_t previous_kelvin = 0;
    float previous_x = 0, previous_y = 0;
    for (int32_t i = 0; i < count; ++i) {
        const size_t at = kNodeOffset + kNodeStride * static_cast<size_t>(i);
        const float x = field<float>(local->bytes, at);
        const float y = field<float>(local->bytes, at + 4);
        const uint32_t kelvin = field<uint32_t>(local->bytes, at + 8);
        const float green = (1.0f - x) - y;
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(green) ||
            x <= 0 || y <= 0 || green <= 0 || !kelvin ||
            (i && kelvin <= previous_kelvin))
            return IQ4_MANUAL_WB_NUMERIC_REJECTED84;
        if (!i && kelvin > IQ4_MANUAL_WB_MIN_K84)
            return IQ4_MANUAL_WB_UNSUPPORTED84;
        if (i && previous_kelvin < IQ4_MANUAL_WB_MAX_K84 &&
            kelvin >= IQ4_MANUAL_WB_MIN_K84 &&
            x == previous_x && y == previous_y)
            return IQ4_MANUAL_WB_UNSUPPORTED84;
        previous_kelvin = kelvin;
        previous_x = x;
        previous_y = y;
    }
    return previous_kelvin < IQ4_MANUAL_WB_MAX_K84
        ? IQ4_MANUAL_WB_UNSUPPORTED84 : IQ4_MANUAL_WB_OK84;
}

int direct_read(uintptr_t address, void *out, size_t bytes) {
    if (!address || !out || bytes > 0x40 || address > std::numeric_limits<uintptr_t>::max() - bytes)
        return 0;
    /* Backend owns the borrowed instance. Target reads still use bounded
     * kernel copies, checking stability without dereferencing caller pointers. */
#if defined(__aarch64__) && defined(__linux__) && !defined(IQ4_MANUAL_WB_CONVERSION_HOST84)
    unsigned char first[0x40], second[0x40];
    if (iq4_native_self_read_01(nullptr, address, first, bytes) != 1 ||
        iq4_native_self_read_01(nullptr, address, second, bytes) != 1 ||
        std::memcmp(first, second, bytes)) return 0;
    std::memcpy(out, first, bytes);
#else
    /* Standalone host checks use explicit numerical ports, never these native
     * addresses; this read exists only to make the fixture binary linkable. */
    std::memcpy(out, reinterpret_cast<const void *>(address), bytes);
#endif
    return 1;
}

const Iq4ManualWbNativePorts84 stock_ports = {
    direct_read,
    reinterpret_cast<void (*)(void *, void *)>(uintptr_t{0x7e1fe4}),
    reinterpret_cast<void (*)(void *, float, float)>(uintptr_t{0x7e7904}),
    reinterpret_cast<void (*)(void *, uint32_t)>(uintptr_t{0x7e2d6c}),
    reinterpret_cast<int (*)(void *, uint32_t, float, float *, float *)>(uintptr_t{0x7e2a30}),
    reinterpret_cast<int (*)(void *, float, float, int32_t *, float *)>(uintptr_t{0x7e205c})
};
}  // namespace

extern "C" const Iq4ManualWbNativePorts84 *iq4_manual_wb_native_ports_84(void) {
    return &stock_ports;
}

extern "C" int iq4_manual_wb_values_valid_84(const Iq4ManualWbValues84 *values) {
    return values && values->kelvin >= IQ4_MANUAL_WB_MIN_K84 &&
        values->kelvin <= IQ4_MANUAL_WB_MAX_K84 &&
        (values->kelvin - IQ4_MANUAL_WB_MIN_K84) % IQ4_MANUAL_WB_K_STEP84 == 0 &&
        values->tint_tenths >= IQ4_MANUAL_WB_MIN_TINT84 && values->tint_tenths <= IQ4_MANUAL_WB_MAX_TINT84;
}

extern "C" int iq4_manual_wb_snapshot_84(uintptr_t processor,
        const Iq4ManualWbNativePorts84 *ports, Iq4ManualWbSource84 *out) {
    if (!processor || !ports || !ports->read_bytes || !out ||
        processor > std::numeric_limits<uintptr_t>::max() - 0x160)
        return IQ4_MANUAL_WB_INVALID84;
    unsigned char source_fields[0x24];
    if (ports->read_bytes(processor + 0x13c, source_fields, sizeof(source_fields)) != 1)
        return IQ4_MANUAL_WB_INVALID84;
    Iq4ManualWbSource84 source{};
    source.red_factor = field<float>(source_fields, 0);
    source.blue_factor = field<float>(source_fields, 4);
    source.sensor_helper = field<uintptr_t>(source_fields, 0x1c);
    if (!source.sensor_helper ||
        source.sensor_helper > std::numeric_limits<uintptr_t>::max() - 0x38)
        return IQ4_MANUAL_WB_INVALID84;
    unsigned char helper_fields[0x24];
    if (ports->read_bytes(source.sensor_helper + 0x14, helper_fields, sizeof(helper_fields)) != 1)
        return IQ4_MANUAL_WB_INVALID84;
    source.monochrome = field<uint8_t>(helper_fields, 0);
    source.sensor_enum = field<uint32_t>(helper_fields, 0x20);
    if (!valid_source(&source)) return IQ4_MANUAL_WB_UNSUPPORTED84;
    *out = source;
    return IQ4_MANUAL_WB_OK84;
}

extern "C" int iq4_manual_wb_rgb_from_coordinates_84(float x, float y,
                                                     Iq4ManualWbRgb84 *out) {
    if (!out) return IQ4_MANUAL_WB_INVALID84;
    const float green = (1.0f - x) - y;
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(green) ||
        x <= 0 || y <= 0 || green <= 0)
        return IQ4_MANUAL_WB_NUMERIC_REJECTED84;
    const float gb_minimum = green < y ? green : y;
    const float minimum = x < gb_minimum ? x : gb_minimum;
    const Iq4ManualWbRgb84 rgb{x / minimum, green / minimum, y / minimum};
    if (!std::isfinite(rgb.r) || !std::isfinite(rgb.g) || !std::isfinite(rgb.b) ||
        rgb.r < 1 || rgb.g < 1 || rgb.b < 1 || rgb.r > 8 || rgb.g > 8 || rgb.b > 8)
        return IQ4_MANUAL_WB_NUMERIC_REJECTED84;
    *out = rgb;
    return IQ4_MANUAL_WB_OK84;
}

extern "C" int iq4_manual_wb_encode_84(const Iq4ManualWbSource84 *source,
        const Iq4ManualWbNativePorts84 *ports, const Iq4ManualWbValues84 *values,
        Iq4ManualWbRgb84 *out) {
    if (!out || !iq4_manual_wb_values_valid_84(values)) return IQ4_MANUAL_WB_INVALID84;
    LocalContext local;
    const int status = prepare(source, ports, &local);
    if (status != IQ4_MANUAL_WB_OK84) return status;
    float x = NAN, y = NAN;
    const float native_tint = static_cast<float>(values->tint_tenths) * -0.0001f;
    if ((ports->forward(local.bytes, static_cast<uint32_t>(values->kelvin),
                        native_tint, &x, &y) & 0xff) != 1)
        return IQ4_MANUAL_WB_NATIVE_FAILED84;
    return iq4_manual_wb_rgb_from_coordinates_84(x, y, out);
}

extern "C" int iq4_manual_wb_decode_84(const Iq4ManualWbSource84 *source,
        const Iq4ManualWbNativePorts84 *ports, const Iq4ManualWbRgb84 *rgb,
        Iq4ManualWbValues84 *out) {
    if (!rgb || !out) return IQ4_MANUAL_WB_INVALID84;
    if (!std::isfinite(rgb->r) || !std::isfinite(rgb->g) || !std::isfinite(rgb->b) ||
        rgb->r <= 0 || rgb->g <= 0 || rgb->b <= 0)
        return IQ4_MANUAL_WB_NUMERIC_REJECTED84;
    const float gb_minimum = rgb->g < rgb->b ? rgb->g : rgb->b;
    const float minimum = rgb->r < gb_minimum ? rgb->r : gb_minimum;
    const float gb_maximum = rgb->g > rgb->b ? rgb->g : rgb->b;
    const float maximum = rgb->r > gb_maximum ? rgb->r : gb_maximum;
    if (!std::isfinite(maximum / minimum) || maximum / minimum > 8)
        return IQ4_MANUAL_WB_NUMERIC_REJECTED84;
    const float sum = (rgb->r + rgb->g) + rgb->b;
    if (!std::isfinite(sum) || sum <= 0) return IQ4_MANUAL_WB_NUMERIC_REJECTED84;
    LocalContext local;
    const int status = prepare(source, ports, &local);
    if (status != IQ4_MANUAL_WB_OK84) return status;
    int32_t kelvin = 0;
    float native_tint = NAN;
    if ((ports->inverse(local.bytes, rgb->r / sum, rgb->b / sum,
                       &kelvin, &native_tint) & 0xff) != 1)
        return IQ4_MANUAL_WB_NATIVE_FAILED84;
    const float ui_tint = native_tint * -10000.0f;
    if (!std::isfinite(ui_tint) || kelvin < IQ4_MANUAL_WB_MIN_K84 - 5 ||
        kelvin >= IQ4_MANUAL_WB_MAX_K84 + 5 || ui_tint <= -300.5f || ui_tint >= 300.5f)
        return IQ4_MANUAL_WB_UNSUPPORTED84;
    const Iq4ManualWbValues84 values{
        ((kelvin + 5) / IQ4_MANUAL_WB_K_STEP84) * IQ4_MANUAL_WB_K_STEP84,
        static_cast<int32_t>(ui_tint >= 0 ? ui_tint + 0.5f : ui_tint - 0.5f)};
    if (!iq4_manual_wb_values_valid_84(&values)) return IQ4_MANUAL_WB_UNSUPPORTED84;
    *out = values;
    return IQ4_MANUAL_WB_OK84;
}

extern "C" int iq4_manual_wb_measure_88(const Iq4ManualWbSource84 *source,
        const Iq4ManualWbNativePorts84 *ports, const Iq4ManualWbRgb84 *rgb,
        Iq4WbReadout88 *out) {
    if (!rgb || !out) return IQ4_MANUAL_WB_INVALID84;
    if (!std::isfinite(rgb->r) || !std::isfinite(rgb->g) || !std::isfinite(rgb->b) ||
        rgb->r <= 0 || rgb->g <= 0 || rgb->b <= 0)
        return IQ4_MANUAL_WB_NUMERIC_REJECTED84;
    const float gb_minimum = rgb->g < rgb->b ? rgb->g : rgb->b;
    const float minimum = rgb->r < gb_minimum ? rgb->r : gb_minimum;
    const float gb_maximum = rgb->g > rgb->b ? rgb->g : rgb->b;
    const float maximum = rgb->r > gb_maximum ? rgb->r : gb_maximum;
    if (!std::isfinite(maximum / minimum) || maximum / minimum > 8)
        return IQ4_MANUAL_WB_NUMERIC_REJECTED84;
    const float sum = (rgb->r + rgb->g) + rgb->b;
    if (!std::isfinite(sum) || sum <= 0) return IQ4_MANUAL_WB_NUMERIC_REJECTED84;
    LocalContext local;
    const int status = prepare(source, ports, &local);
    if (status != IQ4_MANUAL_WB_OK84) return status;
    int32_t kelvin = 0;
    float native_tint = NAN;
    if ((ports->inverse(local.bytes, rgb->r / sum, rgb->b / sum,
                       &kelvin, &native_tint) & 0xff) != 1)
        return IQ4_MANUAL_WB_NATIVE_FAILED84;
    const int32_t count = field<int32_t>(local.bytes, kNodeCountOffset);
    const uint32_t low = field<uint32_t>(local.bytes, kNodeOffset + 8);
    const uint32_t high = field<uint32_t>(local.bytes,
        kNodeOffset + kNodeStride * (count - 1) + 8);
    const float tenths = native_tint * -10000.0f;
    // Numeric guards, not clipping to the manual editor's narrower policy.
    if (kelvin <= 0 || uint32_t(kelvin) < low || uint32_t(kelvin) > high ||
        !std::isfinite(tenths) || tenths <= -10000 || tenths >= 10000)
        return IQ4_MANUAL_WB_UNSUPPORTED84;
    *out = {kelvin, static_cast<int32_t>(tenths >= 0 ? tenths + 0.5f : tenths - 0.5f)};
    return IQ4_MANUAL_WB_OK84;
}

extern "C" int iq4_manual_wb_readout_88(uintptr_t processor,
        const Iq4ManualWbRgb84 *rgb, Iq4WbReadout88 *out) {
    Iq4ManualWbSource84 source{};
    const int status = iq4_manual_wb_snapshot_84(processor, &stock_ports, &source);
    return status == IQ4_MANUAL_WB_OK84
        ? iq4_manual_wb_measure_88(&source, &stock_ports, rgb, out) : status;
}

extern "C" int iq4_manual_wb_supported_84(uintptr_t processor) {
    Iq4ManualWbSource84 source{};
    int status = iq4_manual_wb_snapshot_84(processor, &stock_ports, &source);
    if (status != IQ4_MANUAL_WB_OK84) return status;
    LocalContext local;
    return prepare(&source, &stock_ports, &local);
}

extern "C" int iq4_manual_wb_forward_84(uintptr_t processor, int32_t kelvin,
                                       int32_t tint, float rgb[3]) {
    if (!rgb) return IQ4_MANUAL_WB_INVALID84;
    Iq4ManualWbSource84 source{};
    int status = iq4_manual_wb_snapshot_84(processor, &stock_ports, &source);
    if (status != IQ4_MANUAL_WB_OK84) return status;
    Iq4ManualWbValues84 values{kelvin, tint};
    Iq4ManualWbRgb84 output{};
    status = iq4_manual_wb_encode_84(&source, &stock_ports, &values, &output);
    if (status == IQ4_MANUAL_WB_OK84) {
        rgb[0] = output.r; rgb[1] = output.g; rgb[2] = output.b;
    }
    return status;
}

extern "C" int iq4_manual_wb_inverse_84(uintptr_t processor, const float rgb[3],
                                       int32_t *kelvin, int32_t *tint) {
    if (!rgb || !kelvin || !tint) return IQ4_MANUAL_WB_INVALID84;
    Iq4ManualWbSource84 source{};
    int status = iq4_manual_wb_snapshot_84(processor, &stock_ports, &source);
    if (status != IQ4_MANUAL_WB_OK84) return status;
    Iq4ManualWbRgb84 input{rgb[0], rgb[1], rgb[2]};
    Iq4ManualWbValues84 values{};
    status = iq4_manual_wb_decode_84(&source, &stock_ports, &input, &values);
    if (status == IQ4_MANUAL_WB_OK84) { *kelvin = values.kelvin; *tint = values.tint_tenths; }
    return status;
}
