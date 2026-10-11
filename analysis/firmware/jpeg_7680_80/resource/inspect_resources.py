#!/usr/bin/env python3
"""Read-only, hash-bound inspection of stock IQ4 JPEG render resources.

Requires capstone 5.x. Writes only --output when explicitly supplied.
This is static evidence: it does not open a camera or establish 8K support.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import struct

import capstone

ROOT = Path(__file__).resolve().parents[4]
STOCK = "analysis/firmware/extracted/P1Linux_6.03.21.bin"
SHA256 = "9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb"

# Only short intervals needed for the claims below, not a firmware dump.
SPANS = {
    "ifm_allocation": (0x4872B4, 0x4872D4),
    "ifm_mutex_policy": (0x495C8C, 0x495CA8),
    "two_inline_descriptors": (0x495D64, 0x495DD8),
    "descriptor_layout": (0x45FEAC, 0x45FEE8),
    "rgb24_stride": (0x45FF74, 0x45FF94),
    "jpeg_borrow_try": (0x4979D0, 0x497A40),
    "jpeg_borrow_release": (0x497A9C, 0x497AEC),
    "ifm_consumer_capacity": (0x496B10, 0x496B50),
    "ice_arena_constructor_call": (0x7B53C8, 0x7B53E4),
    "render_arena_partition": (0x9621E4, 0x962204),
    "raw_decoded_size": (0x9222D0, 0x9222E0),
    "raw_stride_getter": (0x922540, 0x922548),
    "raw_package_getter": (0x495094, 0x4950AC),
    "mono_package_metadata_dimensions": (0x7BAD5C, 0x7BAE7C),
    "raw_package_blob_pointer": (0x7B797C, 0x7B7994),
    "reader_initialized_before_pixels": (0x7B7A30, 0x7B7A58),
    "reader_metadata_constructor": (0x960478, 0x9604B8),
    "reader_full_width_getter": (0x943378, 0x9434F8),
    "reader_full_height_getter": (0x9431F8, 0x943378),
    "reader_active_width_getter": (0x943978, 0x943AF8),
    "reader_active_height_getter": (0x943C88, 0x943E08),
    "reader_crop_x_getter": (0x943078, 0x9431F8),
    "reader_crop_y_getter": (0x9437F8, 0x943978),
    "decoded_view_reader_dimensions": (0x963AE0, 0x963B24),
    "decoded_view_constructor_arguments": (0x963CC4, 0x963D2C),
    "decoded_view_fixed_depth": (0x922818, 0x92286C),
    "decoded_view_physical_shape": (0x9221B0, 0x9222D0),
    "cached_raw_present_predicate": (0x48D940, 0x48D964),
    "native_source_alternatives": (0x48C65C, 0x48C6A0),
    "render_subtract_decoded_raw": (0x963D58, 0x963D80),
    "processor_workspace_guard": (0x919EF8, 0x919F0C),
    "processor_workspace_guard_multistage": (0x91AEE0, 0x91AF10),
    "external_image_view": (0x903F70, 0x903FF0),
    "external_image_release": (0x903CA8, 0x903D00),
    "fullscale_output_then_scaled_output": (0x963ED0, 0x963FEC),
    "raw_roi_rows": (0x961CE0, 0x961D48),
    "raw_roi_origin_address": (0x963DE8, 0x963E34),
    "pixel_copy_then_completion": (0x7B8218, 0x7B8330),
    "request_pointer_copy": (0x48EE00, 0x48EE5C),
    "raw_lease_retain": (0x6F090C, 0x6F0924),
    "raw_lease_release": (0x6F0A20, 0x6F0A40),
    "node_lease_retain": (0x8C6E54, 0x8C6E6C),
    "node_lease_release": (0x8C6F64, 0x8C6F94),
    "node_lease_wrappers": (0x8C253C, 0x8C2594),
    "worker_acquires_source_after_dequeue": (0x7B7800, 0x7B783C),
    "producer_releases_raw_on_exit": (0x48CBF0, 0x48CC04),
    "producer_releases_node_on_exit": (0x48CC1C, 0x48CC28),
    "worker_releases_source_before_result": (0x7B829C, 0x7B82DC),
    "consumer_dispatch_call": (0x7B6728, 0x7B6734),
    "consumer_trailing_border": (0x7B7D48, 0x7B7E18),
    "consumer_result_cleanup": (0x7B8308, 0x7B8340),
    "consumer_return": (0x7B83F4, 0x7B8410),
    "request_destructor": (0x48ED4C, 0x48ED70),
    "request_rectangle_destructor": (0x457CA4, 0x457CC8),
    "render_derived_roi_gate": (0x963A7C, 0x963A84),
    "render_derived_roi_prefix": (0x964240, 0x96428C),
    "roi_rectangle_coordinate_order": (0x982498, 0x9824C8),
    "roi_transform_constructor": (0x9834E8, 0x983550),
    "roi_matrix_constructor": (0x984670, 0x9846C0),
    "roi_matrix_settings": (0x9846C0, 0x984748),
    "region_pixel_pointer": (0x9043C8, 0x904418),
    "mono_dimensions_clamp": (0x7B7FE4, 0x7B806C),
    "mono_copy_call_arguments": (0x7B8254, 0x7B829C),
    "mono_packed_byte_copy": (0x7B976C, 0x7B982C),
    "rgba_drop_first_byte_copy": (0x7B982C, 0x7B9948),
    "mono_output_format": (0x91AF44, 0x91AF80),
    "jpeg_encoder_error_constructor": (0x98D124, 0x98D17C),
    "jpeg_encoder_error_longjmp": (0x98CF08, 0x98CF48),
    "jpeg_encoder_wrapper_setjmp": (0x98D8D0, 0x98D940),
    "jpeg_encoder_cleanup": (0x98D638, 0x98D658),
    "jpeg_encoder_memory_destination_call": (0x98D6E8, 0x98D704),
    "jpeg_encoder_dimensions": (0x98D740, 0x98D7BC),
    "jpeg_encoder_finish_return": (0x98D884, 0x98D8A4),
    "jpeg_compressor_master_call": (0x9A3A38, 0x9A3A40),
    "jpeg_compressor_master_selection": (0x9A7E18, 0x9A7E30),
    "jpeg_compressor_dimension_checks": (0x9A8DB0, 0x9A8E24),
    "jpeg_compressor_input_dimensions": (0x9A9090, 0x9A90AC),
    "jpeg_destination_growth": (0x9A26E8, 0x9A2764),
    "jpeg_destination_final_pointer": (0x9A2660, 0x9A2684),
    "jpeg_destination_initial_ownership": (0x9A2948, 0x9A29B8),
    "jpeg_destroy_dispatch": (0x9A3D28, 0x9A3D5C),
    "jpeg_destroy_memory_manager": (0x9A4230, 0x9A4278),
    "roi_rotation_matrix_angle": (0x985DBC, 0x985E34),
    "roi_rotation_coordinate_evaluation": (0x986478, 0x9864CC),
}

# Exact instruction semantics expected from the fixed stock binary.
EXPECT = {
    0x4872B4: ("mov", "x0, #0xce28"),
    0x4872B8: ("movk", "x0, #0x7f4, lsl #16"),
    0x495CA4: ("bl", "#0x71201c"),
    0x495D98: ("bl", "#0x45fe8c"),
    0x495DD4: ("bl", "#0x45fe8c"),
    0x45FF8C: ("str", "w1, [x0, #0xc]"),
    0x497ADC: ("bl", "#0x712204"),
    0x496B40: ("movk", "w3, #0x3fa, lsl #16"),
    0x7B53D4: ("mov", "x2, #0x3b600000"),
    0x7B53E0: ("bl", "#0x962058"),
    0x9621E4: ("mov", "x0, #0x5000000"),
    0x962200: ("stp", "x23, x21, [x19, #0x198]"),
    0x9222D8: ("mul", "w0, w0, w1"),
    0x4950A0: ("ldr", "x0, [x0, #0x40]"),
    0x7B7990: ("str", "x1, [x0, #0x7988]"),
    0x7B7A54: ("bl", "#0x960478"),
    0x9604B4: ("stur", "q0, [x0, #-0x58]"),
    0x7BAD7C: ("ldr", "w0, [x0, #0x58]"),
    0x7BADAC: ("ldr", "w0, [x0, #0x5c]"),
    0x7BAE3C: ("ldr", "w0, [x0, #0x60]"),
    0x7BAE6C: ("ldr", "w0, [x0, #0x64]"),
    0x7BADDC: ("ldr", "w0, [x0, #0x68]"),
    0x7BAE0C: ("ldr", "w0, [x0, #0x6c]"),
    0x943414: ("mov", "w3, #0x108"),
    0x943294: ("mov", "w3, #0x109"),
    0x943A14: ("mov", "w3, #0x10c"),
    0x943D24: ("mov", "w3, #0x10d"),
    0x963AE4: ("bl", "#0x943378"),
    0x963AF0: ("bl", "#0x9431f8"),
    0x963AFC: ("bl", "#0x943978"),
    0x963B08: ("bl", "#0x943c88"),
    0x963D28: ("bl", "#0x9227b0"),
    0x922824: ("mov", "w8, #0x10"),
    0x922864: ("str", "w8, [sp, #0x48]"),
    0x922868: ("bl", "#0x922170"),
    0x9221D0: ("add", "w9, w5, w6"),
    0x9221DC: ("add", "w10, w4, w7"),
    0x9221F4: ("mul", "w1, w8, w9"),
    0x922238: ("stp", "w1, w10, [x0, #0x10]"),
    0x48D94C: ("ldr", "x0, [x0, #0x88]"),
    0x48C670: ("b.eq", "#0x48cbd4"),
    0x963D70: ("ldr", "x22, [x20, #0x198]"),
    0x963D7C: ("sub", "x0, x22, w0, uxtw"),
    0x919F08: ("b.lo", "#0x91aef4"),
    0x963F44: ("bl", "#0x919d58"),
    0x963FB4: ("bl", "#0x903f70"),
    0x963FE8: ("bl", "#0x903f70"),
    0x7B8308: ("bl", "#0x48fff8"),
    0x6F091C: ("str", "w1, [x0, #0x18]"),
    0x6F0A2C: ("str", "w1, [x0, #0x18]"),
    0x8C6E64: ("str", "w1, [x0, #0x20]"),
    0x8C6F70: ("str", "w1, [x0, #0x20]"),
    0x8C2558: ("bl", "#0x8c5770"),
    0x8C2584: ("bl", "#0x8c5798"),
    0x7B7810: ("bl", "#0x8c25c0"),
    0x7B7834: ("bl", "#0x8c2750"),
    0x48CC00: ("bl", "#0x8c2668"),
    0x48CC24: ("bl", "#0x48ead0"),
    0x7B672C: ("bl", "#0x7b749c"),
    0x7B8310: ("bl", "#0x48ed4c"),
    0x7B8328: ("bl", "#0x7bbf44"),
    0x7B840C: ("ret", ""),
    0x48ED60: ("bl", "#0x457ca4"),
    0x457CB8: ("str", "x1, [x0]"),
    0x963A80: ("cbz", "w0, #0x964240"),
    0x964268: ("bl", "#0x9834e8"),
    0x964278: ("bl", "#0x982498"),
    0x9824C0: ("add", "w4, w5, w4"),
    0x9824C4: ("add", "w3, w3, w6"),
    0x983524: ("mov", "x2, #0x118"),
    0x98352C: ("str", "x21, [x20, #0x120]"),
    0x9846B8: ("ret", ""),
    0x903F78: ("lsl", "w3, w3, #1"),
    0x903F80: ("add", "w9, w3, w1"),
    0x903F84: ("add", "w7, w3, w2"),
    0x9043F8: ("madd", "w2, w2, w3, w1"),
    0x7B8008: ("bl", "#0x4600e0"),
    0x7B8040: ("bl", "#0x4600e0"),
    0x7B8298: ("bl", "#0x7b976c"),
    0x7B97E8: ("mov", "w1, w2"),
    0x7B97EC: ("strb", "w1, [x0]"),
    0x7B9808: ("add", "x0, x1, x0"),
    0x91AF50: ("mov", "w4, #0xc"),
    0x98D160: ("str", "x1, [x0]"),
    0x98D178: ("str", "x1, [x0, #0x430]"),
    0x98CF44: ("bl", "#0x40b060"),
    0x98D8D8: ("bl", "#0x40a140"),
    0x98D8F4: ("bl", "#0x98d62c"),
    0x98D64C: ("bl", "#0x9a2248"),
    0x98D700: ("bl", "#0x9a28d0"),
    0x98D748: ("str", "w1, [x0, #0x170]"),
    0x98D754: ("str", "w1, [x0, #0x174]"),
    0x98D7B0: ("mul", "w0, w1, w0"),
    0x98D89C: ("ldr", "x0, [sp, #0x50]"),
    0x9A3A3C: ("bl", "#0x9a7e18"),
    0x9A7E2C: ("bl", "#0x9a8d50"),
    0x9A8DE0: ("mov", "w1, #0xffdc"),
    0x9A8DE8: ("b.hi", "#0x9a9030"),
    0x9A8DF4: ("b.hi", "#0x9a9030"),
    0x9A8E04: ("tst", "x0, #-0x100000000"),
    0x9A90A0: ("str", "d1, [x19, #0x50]"),
    0x9A2948: ("str", "xzr, [x19, #0x38]"),
    0x9A2708: ("lsl", "x21, x2, #1"),
    0x9A2710: ("bl", "#0x40a5e0"),
    0x9A2728: ("bl", "#0x40a530"),
    0x9A2730: ("cbz", "x0, #0x9a2738"),
    0x9A2734: ("bl", "#0x40b120"),
    0x9A2674: ("str", "x0, [x4]"),
    0x9A267C: ("str", "x0, [x2]"),
    0x9A3D40: ("ldr", "x1, [x1, #0x50]"),
    0x9A4244: ("bl", "#0x9a40d8"),
    0x9A4250: ("bl", "#0x9a40d8"),
    0x985DC8: ("bl", "#0x40a500"),
    0x985DD4: ("bl", "#0x409ef0"),
}


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def read_va(blob: bytes, va: int, size: int) -> bytes:
    if blob[:4] != b"\x7fELF" or blob[4:6] != b"\x02\x01":
        raise ValueError("ELF64 little-endian input required")
    e = struct.unpack_from("<16sHHIQQQIHHHHHH", blob)
    if e[2] != 183:
        raise ValueError("AArch64 input required")
    for i in range(e[10]):
        p = struct.unpack_from("<IIQQQQQQ", blob, e[5] + i * e[9])
        if p[0] == 1 and p[3] <= va and va + size <= p[3] + p[5]:
            off = p[2] + va - p[3]
            return blob[off:off + size]
    raise ValueError(f"unmapped file-backed VA {va:#x}+{size:#x}")


def inspect(path: Path) -> dict:
    blob = path.read_bytes()
    if digest(blob) != SHA256:
        raise ValueError("stock input SHA-256 mismatch")
    md = capstone.Cs(capstone.CS_ARCH_ARM64, capstone.CS_MODE_LITTLE_ENDIAN)
    spans = []
    found = {}
    for name, (lo, hi) in SPANS.items():
        data = read_va(blob, lo, hi - lo)
        instructions = []
        for i in md.disasm(data, lo):
            found[i.address] = (i.mnemonic, i.op_str)
            instructions.append({"va": f"0x{i.address:x}", "mnemonic": i.mnemonic,
                                 "operands": i.op_str})
        if len(instructions) != len(data) // 4:
            raise ValueError(f"incomplete instruction span: {name}")
        spans.append({"name": name, "va_start": f"0x{lo:x}", "va_end": f"0x{hi:x}",
                      "bytes": len(data), "sha256": digest(data), "bytes_hex": data.hex(),
                      "instructions": instructions})
    for va, expected in EXPECT.items():
        if found.get(va) != expected:
            raise ValueError(f"expected instruction differs at {va:#x}: {found.get(va)!r}")
    format_data = read_va(blob, 0xDC4628, 19 * 4)
    format_bytes = struct.unpack("<19I", format_data)
    if format_bytes[4] != 4 or format_bytes[11] != 1 or format_bytes[12] != 2:
        raise ValueError("CImageBuffer format byte table differs")

    w, h = 14204, 10652
    ow, oh = 7680, 5760
    capacity = 0x3B600000 - 0x05000000
    # Tight-stride lower bounds, not an estimate of all temporary allocations.
    raw = w * h * 2
    full_planes = w * h * 5  # native full-render RGBA8 and mono8
    scaled_planes = ow * oh * 5
    return {
        "schema": "iq4_jpeg_7680_resource_static_v1", "camera_tested": False,
        "firmware": {"path": STOCK, "bytes": len(blob), "sha256": SHA256},
        "capstone": capstone.__version__, "exact_instruction_checks": len(EXPECT),
        "all_instruction_checks_passed": True,
        "ifm": {"allocation_bytes": 0x07F4CE28, "buffer_bytes_each": 0x03FA5E00,
                "first_pixels_offset": "0x1010", "first_descriptor_offset": "0x3fa6e10",
                "second_pixels_offset": "0x3fa6e28", "second_descriptor_offset": "0x7f4cc28",
                "descriptor_bytes": 24, "format_rgb24": 0, "initial_width": 3840,
                "initial_height": 3840, "mutex_offset": "0xfb8",
                "refcount_offset": "0x7f4cc40", "recursive_mutex_policy": 0},
        "render_engine": {"ice_object_offset": "0x2d8", "arena_ice_offset": "0x5c8",
                          "arena_total_bytes": 0x3B600000, "reserved_bytes": 0x05000000,
                          "usable_bytes": capacity, "usable_capacity_offset": "0x198",
                          "usable_pointer_offset": "0x1a0",
                          "decoded_raw_bytes_formula": "decoded_view.physical_height(+0x14) * decoded_view.stride(+0x50); this is the stack view constructed by 9227b0, not the RAW package returned by 495094",
                          "raw_package": {"getter": "495094 returns pool object+0x40",
                                          "blob_pointer_offset": "0x0",
                                          "metadata_vector_offset": "0x10",
                                          "blob_length_offset": "0x2d888",
                                          "reader_init_selector_offset": "0x2d88c"},
                          "mono_package": {"getter": "4950ac returns pool object+0x40",
                                           "geometry_offsets": {"full_width": "0x58", "full_height": "0x5c", "crop_x": "0x60", "crop_y": "0x64", "active_width": "0x68", "active_height": "0x6c"},
                                           "metadata_mapping": "7baadc receives RAWpackage in x2 and monoPackage in x3; geometry fields come from monoPackage"},
                          "source_selection": {
                              "native_cached_raw_offset": "request+0x40",
                              "native_file_loader_offset": "request+0x38",
                              "native_accepts_both": True,
                              "native_priority": "nonzero file loader selects the file initialization branch even when a cached RAW wrapper also exists",
                              "candidate_cached_bridge": "Validate existing node+0x88/+0x90, exact retained RAW/mono wrappers and populated packages; clear only the matching private Request file-loader pointer so the original cached consumer initializes metadata",
                              "file_only_supported_by_candidate": False,
                              "ownership": "Preserve original producer loader cleanup and hold both cached inputs through the exact full-consumer and delayed-publication completion fence",
                              "evidence": "analysis/firmware/jpeg_7680_80/SOURCE_SELECTION.md",
                              "qualification": "Normal capture creates and fills both packages in native code. This is static evidence, not proof that a particular device request still has ready caches or that 8K export works."},
                          "decoded_reader": {"pointer_offset": "0x1a8", "initialized_by": "7b7a54 calls 960478 before the 7b7ed0 pixels call",
                                             "getter_abi": "uint32_t getter(uintptr_t reader)",
                                             "getters": {"full_width": "0x943378", "full_height": "0x9431f8", "crop_x": "0x943078", "crop_y": "0x9437f8", "active_width": "0x943978", "active_height": "0x943c88"},
                                             "predicted_decoded_bytes": "align32(2*max(full_width,crop_x+active_width))*max(full_height,crop_y+active_height)",
                                             "depth": 16,
                                             "qualification": "Predicted from the exact native temporary-view constructor, not an actual compressed RAW slot stride. Package+0x14/+0x50 are not decoded-view height/stride, and RAWpackage does not contain the monoPackage geometry fields. Check sums/products in uint64 and preserve native workspace guards and returned-view bounds."},
                          "settings_public_roi": {"y": "0x10", "x": "0x14", "width": "0x18", "height": "0x1c"},
                          "settings_roi": {"y": "0x2b8", "x": "0x2bc", "width": "0x2c0", "height": "0x2c4"},
                          "derived_roi_prefix": {
                              "condition": "settings+0x291 == 0",
                              "matrix_bytes": 0x118, "transform_bytes": 0x128,
                              "native_stack_alignment": 16,
                              "calls": [
                                  "984670(matrix)", "9846c0(matrix,settings+4)",
                                  "9834e8(transform,matrix,settings)",
                                  "982498(transform,settings+2b8,settings+10)",
                                  "983540(transform)", "9846b8(matrix)"]},
                          "cimagebuffer_padding": "constructor w3 applies equally before/after each axis; use 9043c8 for region pixels"},
        "pixel_copy": {
            "format_byte_table": {"va": "0xdc4628", "bytes": len(format_data),
                                  "sha256": digest(format_data), "enum_first": 1,
                                  "bytes_per_pixel": list(format_bytes)},
            "rgba_view_format": 5, "mono_view_format": 12,
            "rgb_destination": "7b982c copies 3 of every 4 source bytes into packed RGB24",
            "mono_destination": "7b976c copies width*height bytes packed; destination descriptor format/stride are not read",
            "dimension_bound": "consumer clamps both outputs with min(view extent,request+68/+6c) before copying",
        },
        "jpeg_encoder": {
            "wrapper": "0x98d8a8", "compressor_body": "0x98d680",
            "input_dimensions": "actual width/height copied to compressor+0x30/+0x34; RGB stride defaults to 3*width",
            "dimension_guard": {"max_width": 65500, "max_height": 65500,
                                "va": "0x9a8de0..0x9a8df4",
                                "row_bytes_must_fit_uint32": True},
            "example": {"width": ow, "height": oh, "rgb_stride": ow * 3,
                        "rgb_bytes": ow * oh * 3, "passes_static_dimension_checks": True},
            "error_recovery": {
                "constructor_error_pointer": "encoder+0x388 stored at encoder+0x140",
                "constructor_error_exit": "0x98cf08; error+0xa8 points to encoder",
                "setjmp": "0x98d8d8 establishes encoder+8 before invoking 98d680",
                "error_exit": "0x98cf44 longjmp(encoder+8,1)",
                "recovery": "0x98d8f4 destroys compressor through 98d62c and returns 0"},
            "destination": {
                "setup": "0x9a28d0 stores pointers to 98d680 local output-pointer and capacity variables",
                "initial_malloc_owned_pointer": "dest+0x38 is zero for a caller-supplied nonzero buffer/capacity",
                "growth": "0x9a26e8 mallocs twice capacity and copies the full previous capacity; only nonzero dest+0x38 is freed",
                "finalization": "0x9a2660 updates those local variables; 98d680 returns only byte count",
                "ownership_risk": "growth does not free the original inline caller buffer, but its new malloc pointer is not returned by 98d680; compressor destroy frees tracked JPEG pools, not this direct malloc",
                "bounded_exit_requirement": "8K must avoid this growable destination or use an identity-bound handler invoking the existing setjmp error path; returning suspension 0 can leave 98d680's scanline loop without progress"},
            "qualification": "This is static ABI/dimension/error-path evidence, not native 7680 rendering/encoding/card-write validation."},
        "tight_stride_example": {
            "source": [w, h], "target": [ow, oh], "rgb24_output_bytes": ow * oh * 3,
            "decoded_raw_lower_bound_bytes": raw, "full_rgba_and_mono_bytes": full_planes,
            "scaled_rgba_and_mono_bytes": scaled_planes,
            "planes_only_bytes": full_planes + scaled_planes,
            "raw_and_planes_lower_bound_bytes": raw + full_planes + scaled_planes,
            "workspace_capacity_bytes": capacity,
            "planes_only_exceeds_workspace": full_planes + scaled_planes > capacity,
            "quarter_roi_size": [w // 2, h // 2],
            "quarter_target_size": [ow // 2, oh // 2],
            "quarter_raw_and_planes_lower_bound_bytes": raw + (w // 2) * (h // 2) * 5 + (ow // 2) * (oh // 2) * 5,
            "qualification": "ROI example excludes alignment, operation border, thread scratch and pyramid cache; it is not tile correctness or device success."},
        "limits": [
            "The original JPEG descriptor constructor does not allocate pixels or verify capacity.",
            "Native requests can have both cached RAW request+0x40 and file loader request+0x38; the consumer prefers a nonzero file loader. The candidate bridge supports only verified ready RAW/mono caches, including BOTH requests via a private cached copy; general file-only input remains unsupported.",
            "A successful try-borrow excludes other threads but permits same-thread recursive borrowing.",
            "Native workspace is shared by replay/rendering; replacing its pointers requires separate ownership and cache proofs.",
            "Cancellation bytes and timeout return are not proof that an asynchronous worker stopped writing.",
            "A queued request copies raw pointers, not owning leases. Node and RAW source must remain retained until the exact worker terminal fence, including a request not yet dequeued at timeout.",
            "The request rectangle at +8 owns no heap pixels/string. Its destructor only resets its vtable; the consumer's other local buffers/settings still must finish before releasing shared resources.",
            "Native result publication notifies before returning. A completion fence must also cover the delayed publication call, not just the original consumer return.",
            "Source pixel/ROI numeric capability and output JPEG dimensions require a separate device test."],
        "spans": spans,
    }


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--firmware", type=Path, default=ROOT / STOCK)
    ap.add_argument("--output", type=Path)
    args = ap.parse_args()
    report = inspect(args.firmware)
    data = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(data, encoding="utf-8")
    else:
        print(data, end="")


if __name__ == "__main__":
    main()
