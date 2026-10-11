#ifndef IQ4_MANUAL_WHITE_BALANCE_CONVERSION84_H
#define IQ4_MANUAL_WHITE_BALANCE_CONVERSION84_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum Iq4ManualWbStatus84 {
    IQ4_MANUAL_WB_OK84 = 1,
    IQ4_MANUAL_WB_INVALID84 = 0,
    IQ4_MANUAL_WB_UNSUPPORTED84 = -1,
    IQ4_MANUAL_WB_NATIVE_FAILED84 = -2,
    IQ4_MANUAL_WB_NUMERIC_REJECTED84 = -3
};

enum {
    IQ4_MANUAL_WB_MIN_K84 = 2500,
    IQ4_MANUAL_WB_MAX_K84 = 10000,
    IQ4_MANUAL_WB_K_STEP84 = 10,
    IQ4_MANUAL_WB_MIN_TINT84 = -300,
    IQ4_MANUAL_WB_MAX_TINT84 = 300
};

typedef struct Iq4ManualWbValues84 {
    int32_t kelvin;
    int32_t tint_tenths; /* fixed point: 1 = 0.1 tint, range -300..300 */
} Iq4ManualWbValues84;

typedef struct Iq4ManualWbRgb84 {
    float r;
    float g;
    float b;
} Iq4ManualWbRgb84;

/* Read-only inverse result: native Kelvin and one decimal tint, not rounded
 * to the manual editor's 10 K grid. Still a model approximation. */
typedef struct Iq4WbReadout88 { int32_t kelvin, tint_tenths; } Iq4WbReadout88;

/* A single read snapshots the initialized source fields before conversion.
 * The caller owns/validates the source processor and borrowed helper lifetime. */
typedef struct Iq4ManualWbSource84 {
    uintptr_t sensor_helper;
    float red_factor;
    float blue_factor;
    uint32_t sensor_enum;
    uint8_t monochrome;
} Iq4ManualWbSource84;

/* Tests supply numerical fixtures. Target defaults are exact stock addresses.
 * The native processor is local to a call; these ports never receive the shared
 * source processor as a constructor, loader or conversion target. */
typedef struct Iq4ManualWbNativePorts84 {
    int (*read_bytes)(uintptr_t address, void *out, size_t bytes);
    void (*construct)(void *local, void *sensor_helper);
    void (*set_factors)(void *local, float red, float blue);
    void (*load_table)(void *local, uint32_t sensor_enum);
    int (*forward)(void *local, uint32_t kelvin, float native_tint, float *x, float *y);
    int (*inverse)(void *local, float x, float y, int32_t *kelvin, float *native_tint);
} Iq4ManualWbNativePorts84;

const Iq4ManualWbNativePorts84 *iq4_manual_wb_native_ports_84(void);
int iq4_manual_wb_snapshot_84(uintptr_t stock_processor,
                            const Iq4ManualWbNativePorts84 *ports,
                            Iq4ManualWbSource84 *out);
int iq4_manual_wb_encode_84(const Iq4ManualWbSource84 *source,
                          const Iq4ManualWbNativePorts84 *ports,
                          const Iq4ManualWbValues84 *values,
                          Iq4ManualWbRgb84 *out);
/* Decoding returns a nearest 10K/0.1-tint-unit UI approximation only if it is
 * in policy range. Native inverse is approximate, especially at node junctions.
 * Failure leaves out unchanged; no setting is written or clamped. */
int iq4_manual_wb_decode_84(const Iq4ManualWbSource84 *source,
                          const Iq4ManualWbNativePorts84 *ports,
                          const Iq4ManualWbRgb84 *rgb,
                          Iq4ManualWbValues84 *out);
int iq4_manual_wb_measure_88(const Iq4ManualWbSource84 *source,
                           const Iq4ManualWbNativePorts84 *ports,
                           const Iq4ManualWbRgb84 *rgb, Iq4WbReadout88 *out);
int iq4_manual_wb_readout_88(uintptr_t stock_processor,
                           const Iq4ManualWbRgb84 *rgb, Iq4WbReadout88 *out);

/* Production convenience APIs; callers must gate stock identity and processor
 * ownership first. Arrays use original property order R,G,B.
 * All integer tint arguments/results use tenths, not whole tint units. */
int iq4_manual_wb_supported_84(uintptr_t stock_processor);
int iq4_manual_wb_forward_84(uintptr_t stock_processor, int32_t kelvin,
                           int32_t tint, float rgb[3]);
int iq4_manual_wb_inverse_84(uintptr_t stock_processor, const float rgb[3],
                           int32_t *kelvin, int32_t *tint);
int iq4_manual_wb_values_valid_84(const Iq4ManualWbValues84 *values);
int iq4_manual_wb_rgb_from_coordinates_84(float x, float y, Iq4ManualWbRgb84 *out);

#ifdef __cplusplus
}
#endif
#endif
