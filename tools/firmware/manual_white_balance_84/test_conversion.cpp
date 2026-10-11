#include "conversion.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>

namespace {
unsigned char shared_processor[0x160], helper[0x38];
unsigned char pristine[0x160];
void *active_local;
int reads, constructs, loads, forwards, inverses;
int read_fail = 0, count = 2, forward_ok = 1, inverse_ok = 1;
int geometry = 0;
float forward_x = 0.2f, forward_y = 0.3f;
int32_t inverse_kelvin = 5355;
uint32_t expected_kelvin=5500;float expected_tint=-0.012f;
float inverse_tint = -0.0064f;

template <typename T> void put(unsigned char *p, size_t offset, T value) {
    std::memcpy(p + offset, &value, sizeof(value));
}

int read_fixture(uintptr_t at, void *out, size_t bytes) {
    ++reads;
    if (read_fail == reads) return 0;
    assert((at == reinterpret_cast<uintptr_t>(shared_processor) + 0x13c && bytes == 0x24) ||
           (at == reinterpret_cast<uintptr_t>(helper) + 0x14 && bytes == 0x24));
    std::memcpy(out, reinterpret_cast<void *>(at), bytes);
    return 1;
}

void construct_fixture(void *local, void *sensor_helper) {
    ++constructs;
    assert(sensor_helper == helper);
    assert(local != shared_processor);
    assert(reinterpret_cast<uintptr_t>(local) % 16 == 0);
    active_local = local;
    std::memset(local, 0, 0x160);
}

void factors_fixture(void *local, float r, float b) {
    assert(local == active_local && r == 1.25f && b == 0.75f);
    put(static_cast<unsigned char *>(local), 0x13c, r);
    put(static_cast<unsigned char *>(local), 0x140, b);
}

void load_fixture(void *local, uint32_t sensor_enum) {
    ++loads;
    assert(local == active_local && sensor_enum == 0x1f);
    unsigned char *p = static_cast<unsigned char *>(local);
    put(p, 0x48, int32_t{count});
    if (count < 2 || count > 20) return;
    put(p, 0x4c, geometry == 1 ? NAN : 0.2f);
    put(p, 0x50, 0.3f);
    put(p, 0x54, uint32_t{800});
    put(p, 0x58, geometry == 2 ? 0.2f : 0.4f);
    put(p, 0x5c, geometry == 2 ? 0.3f : 0.1f);
    put(p, 0x60, geometry == 3 ? uint32_t{800} : uint32_t{20000});
}

int forward_fixture(void *local, uint32_t kelvin, float tint, float *x, float *y) {
    ++forwards;
    assert(local == active_local && kelvin == expected_kelvin && x && y);
    assert(std::fabs(tint - expected_tint) < 1e-8f);
    *x = forward_x;
    *y = forward_y;
    return forward_ok;
}

int inverse_fixture(void *local, float x, float y, int32_t *kelvin, float *tint) {
    ++inverses;
    assert(local == active_local && kelvin && tint);
    assert(std::fabs(x - 0.2f) < 1e-6f && std::fabs(y - 0.3f) < 1e-6f);
    *kelvin = inverse_kelvin;
    *tint = inverse_tint;
    return inverse_ok;
}

const Iq4ManualWbNativePorts84 ports{read_fixture, construct_fixture, factors_fixture,
                                    load_fixture, forward_fixture, inverse_fixture};

void reset() {
    std::memset(shared_processor, 0xa5, sizeof(shared_processor));
    std::memset(helper, 0, sizeof(helper));
    put(shared_processor, 0x13c, 1.25f);
    put(shared_processor, 0x140, 0.75f);
    put(shared_processor, 0x158, reinterpret_cast<uintptr_t>(helper));
    put(helper, 0x34, uint32_t{0x1f});
    std::memcpy(pristine, shared_processor, sizeof(pristine));
    reads = constructs = loads = forwards = inverses = 0;
    read_fail = geometry = 0;
    count = 2; forward_ok = inverse_ok = 1;
    forward_x = 0.2f; forward_y = 0.3f;
    inverse_kelvin = 5355; inverse_tint = -0.0064f;
    expected_kelvin=5500;expected_tint=-0.012f;
}

Iq4ManualWbSource84 snapshot() {
    Iq4ManualWbSource84 source{};
    assert(iq4_manual_wb_snapshot_84(reinterpret_cast<uintptr_t>(shared_processor),
                                   &ports, &source) == IQ4_MANUAL_WB_OK84);
    assert(reads == 2 && source.sensor_enum == 0x1f);
    return source;
}
} // namespace

int main() {
    static_assert(sizeof(uintptr_t) == 8, "fixture uses target-width pointers");
    const Iq4ManualWbValues84 values{5500, 120};
    Iq4ManualWbRgb84 rgb{99, 99, 99};
    reset();
    auto source = snapshot();
    assert(iq4_manual_wb_encode_84(&source, &ports, &values, &rgb) == IQ4_MANUAL_WB_OK84);
    assert(rgb.r == 1.0f && std::fabs(rgb.g - 2.5f) < 1e-6f && std::fabs(rgb.b - 1.5f) < 1e-6f);
    assert(constructs == 1 && loads == 1 && forwards == 1);
    assert(std::memcmp(pristine, shared_processor, sizeof(pristine)) == 0);
    Iq4ManualWbValues84 decoded{0, 0};
    const Iq4ManualWbRgb84 proportional{2, 5, 3};
    assert(iq4_manual_wb_decode_84(&source, &ports, &proportional, &decoded) == IQ4_MANUAL_WB_OK84);
    assert(decoded.kelvin == 5360 && decoded.tint_tenths == 64 && inverses == 1);
    assert(std::memcmp(pristine, shared_processor, sizeof(pristine)) == 0);

    // Actual forward request keeps the new 10 K and fractional tint values.
    for(int delta : {10,50,100})for(int t : {-300,-10,-5,-1,0,1,5,10,300}) {
        expected_kelvin=5500+delta;expected_tint=float(t)*-0.0001f;
        const Iq4ManualWbValues84 fine{int32_t(expected_kelvin),t};
        assert(iq4_manual_wb_encode_84(&source,&ports,&fine,&rgb)==1);
    }
    assert(!memcmp(pristine,shared_processor,sizeof pristine));
    expected_kelvin=5500;expected_tint=-0.012f;

    // Malformed or absent borrowed state cannot become a conversion target.
    for (int fail : {1, 2}) {
        reset(); read_fail = fail;
        Iq4ManualWbSource84 untouched{42, 3, 4, 5, 6};
        assert(iq4_manual_wb_snapshot_84(reinterpret_cast<uintptr_t>(shared_processor), &ports,
                                       &untouched) == IQ4_MANUAL_WB_INVALID84);
        assert(untouched.sensor_helper == 42 && constructs == 0);
    }
    reset(); put(helper, 0x14, uint8_t{1});
    Iq4ManualWbSource84 untouched{};
    assert(iq4_manual_wb_snapshot_84(reinterpret_cast<uintptr_t>(shared_processor), &ports,
                                   &untouched) == IQ4_MANUAL_WB_UNSUPPORTED84);
    reset(); put(helper, 0x34, uint32_t{0x20});
    assert(iq4_manual_wb_snapshot_84(reinterpret_cast<uintptr_t>(shared_processor), &ports,
                                   &untouched) == IQ4_MANUAL_WB_UNSUPPORTED84);
    reset(); put(shared_processor, 0x13c, NAN);
    assert(iq4_manual_wb_snapshot_84(reinterpret_cast<uintptr_t>(shared_processor), &ports,
                                   &untouched) == IQ4_MANUAL_WB_UNSUPPORTED84);

    // Wrong table count, unsorted nodes, NaN and monochrome-like geometry fail.
    reset(); source = snapshot();
    for (int invalid_count : {0, 1, 21, -1}) {
        count = invalid_count;
        assert(iq4_manual_wb_encode_84(&source, &ports, &values, &rgb) == IQ4_MANUAL_WB_NATIVE_FAILED84);
    }
    count = 2;
    geometry = 1;
    assert(iq4_manual_wb_encode_84(&source, &ports, &values, &rgb) == IQ4_MANUAL_WB_NUMERIC_REJECTED84);
    geometry = 2;
    assert(iq4_manual_wb_encode_84(&source, &ports, &values, &rgb) == IQ4_MANUAL_WB_UNSUPPORTED84);
    geometry = 3;
    assert(iq4_manual_wb_encode_84(&source, &ports, &values, &rgb) == IQ4_MANUAL_WB_NUMERIC_REJECTED84);
    geometry = 0;

    // No silent tint/temperature clamping or final gain clipping.
    for (Iq4ManualWbValues84 invalid : {Iq4ManualWbValues84{2400, 0}, {10100, 0},
                                     {5501, 0}, {5500, -301}, {5500, 301}}) {
        assert(iq4_manual_wb_encode_84(&source, &ports, &invalid, &rgb) == IQ4_MANUAL_WB_INVALID84);
    }
    rgb = {99, 99, 99};
    forward_ok = 0;
    assert(iq4_manual_wb_encode_84(&source, &ports, &values, &rgb) == IQ4_MANUAL_WB_NATIVE_FAILED84);
    assert(rgb.r == 99 && rgb.g == 99 && rgb.b == 99);
    forward_ok = 1;
    for (float invalid : {0.0f, -0.1f, 0.01f, 0.8f, NAN, INFINITY}) {
        forward_x = invalid;
        assert(iq4_manual_wb_encode_84(&source, &ports, &values, &rgb) == IQ4_MANUAL_WB_NUMERIC_REJECTED84);
        assert(rgb.r == 99);
    }
    forward_x = 0.2f;
    forward_y = 0.8f;
    assert(iq4_manual_wb_encode_84(&source, &ports, &values, &rgb) == IQ4_MANUAL_WB_NUMERIC_REJECTED84);
    forward_y = 0.3f;

    decoded = {111, 222};
    inverse_ok = 0;
    assert(iq4_manual_wb_decode_84(&source, &ports, &proportional, &decoded) == IQ4_MANUAL_WB_NATIVE_FAILED84);
    assert(decoded.kelvin == 111 && decoded.tint_tenths == 222);
    inverse_ok = 1;
    for (int32_t invalid : {10005, 2494, std::numeric_limits<int32_t>::max()}) {
        inverse_kelvin = invalid;
        assert(iq4_manual_wb_decode_84(&source, &ports, &proportional, &decoded) == IQ4_MANUAL_WB_UNSUPPORTED84);
    }
    inverse_kelvin = 5355;
    for (float invalid : {-0.031f, 0.031f, NAN, INFINITY}) {
        inverse_tint = invalid;
        assert(iq4_manual_wb_decode_84(&source, &ports, &proportional, &decoded) == IQ4_MANUAL_WB_UNSUPPORTED84);
    }
    inverse_tint = -0.0064f;
    for (Iq4ManualWbRgb84 invalid : {Iq4ManualWbRgb84{0, 2, 3}, {1, 2, 9},
                                   {NAN, 2, 3}, {1, INFINITY, 3}}) {
        assert(iq4_manual_wb_decode_84(&source, &ports, &invalid, &decoded) == IQ4_MANUAL_WB_NUMERIC_REJECTED84);
    }
    assert(decoded.kelvin == 111 && decoded.tint_tenths == 222);
    // Readout precision is independent of the manual editor's steps/range.
    reset();source=snapshot();inverse_kelvin=5355;inverse_tint=-0.0064f;
    Iq4WbReadout88 measured{111,222};
    assert(iq4_manual_wb_measure_88(&source,&ports,&proportional,&measured)==1);
    assert(measured.kelvin==5355&&measured.tint_tenths==64);
    inverse_kelvin=12001;inverse_tint=0.0003f;
    assert(iq4_manual_wb_measure_88(&source,&ports,&proportional,&measured)==1);
    assert(measured.kelvin==12001&&measured.tint_tenths==-3);
    for(int k:{799,20001}) {inverse_kelvin=k;measured={111,222};
        assert(iq4_manual_wb_measure_88(&source,&ports,&proportional,&measured)<0&&measured.kelvin==111);}
    inverse_kelvin=5355;inverse_tint=NAN;
    assert(iq4_manual_wb_measure_88(&source,&ports,&proportional,&measured)<0&&measured.kelvin==111);
    inverse_tint=0;inverse_ok=0;
    assert(iq4_manual_wb_measure_88(&source,&ports,&proportional,&measured)<0&&measured.kelvin==111);
    assert(!memcmp(shared_processor,pristine,sizeof pristine));
    std::puts("PASS manual WB conversion guards: explicit native fixtures, immutable shared context, local calibration, malformed/mono tables, numerical boundaries, truthful UI rounding. No AArch64 algorithm or camera execution.");
}
