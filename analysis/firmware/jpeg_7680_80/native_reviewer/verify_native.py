#!/usr/bin/env python3
"""Verify finite 8K call/ABI evidence against the locally supplied stock input."""
import argparse
import hashlib
import json
import struct
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[3]


def elf_bytes(data, va, size):
    if data[:6] != b'\x7fELF\x02\x01' or struct.unpack_from('<H', data, 18)[0] != 183:
        raise SystemExit('expected little-endian AArch64 ELF')
    offset = struct.unpack_from('<Q', data, 32)[0]
    entry_size, count = struct.unpack_from('<HH', data, 54)
    for index in range(count):
        kind, _, file_offset, base, _, file_size, _, _ = struct.unpack_from(
            '<IIQQQQQQ', data, offset + index * entry_size)
        if kind == 1 and base <= va and va + size <= base + file_size:
            start = file_offset + va - base
            return data[start:start+size]
    raise SystemExit('unmapped native ABI bytes: ' + hex(va))


def branch(va, target):
    delta = target - va
    if delta % 4 or not -(1 << 27) <= delta < (1 << 27):
        raise SystemExit('bridge outside native BL reach: ' + hex(va))
    return struct.pack('<I', 0x94000000 | ((delta // 4) & 0x3ffffff))


def verify_linked(args, evidence, original):
    linked = args.linked_user.read_bytes()
    report = json.loads(args.link_report.read_text())
    if (hashlib.sha256(linked).hexdigest() != report['candidate_sha256'] or
            hashlib.sha256(original).hexdigest() != report['baseline_sha256']):
        raise SystemExit('linked report/input SHA-256 mismatch')
    normalized = []
    for hook in evidence['hooks']:
        va = int(hook['va'], 16)
        target = report['own_symbols'][hook['symbol']]
        expected = branch(va, target)
        if elf_bytes(linked, va, 4) != expected:
            raise SystemExit('live hook differs from exact bridge BL: ' + hook['va'])
        normalized.append((va, bytes.fromhex(hook['original']), expected))
    for window in evidence['abi_windows']:
        base, size = int(window['va'], 16), window['bytes']
        # This is the production pins() chunk size and normalization rule.
        for offset in range(0, size, 64):
            va, count = base + offset, min(64, size-offset)
            live = bytearray(elf_bytes(linked, va, count))
            for at, old, new in normalized:
                if at >= va + count or at + 4 <= va:
                    continue
                if at < va or at + 4 > va + count:
                    raise SystemExit('partial hook inside ABI chunk: ' + hex(at))
                index = at - va
                if live[index:index+4] not in (old, new):
                    raise SystemExit('unknown instruction at own hook: ' + hex(at))
                live[index:index+4] = old
            expected = elf_bytes(original, va, count)
            if live != expected:
                first = next(index for index in range(count) if live[index] != expected[index])
                raise SystemExit('unrecognized linked ABI change: ' + hex(va+first))
    return {'result': 'PASS', 'hooks': len(normalized),
            'windows': len(evidence['abi_windows']),
            'pins_chunk_bytes': 64, 'candidate_sha256': report['candidate_sha256']}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--original', type=Path,
                        default=ROOT / 'analysis/firmware/extracted/P1Linux_6.03.21.bin')
    parser.add_argument('--linked-user', type=Path,
                        help='optionally simulate runtime pins against this linked ELF')
    parser.add_argument('--link-report', type=Path,
                        help='exact LINK_REPORT.json for --linked-user')
    args = parser.parse_args()
    if bool(args.linked_user) != bool(args.link_report):
        parser.error('--linked-user and --link-report must be supplied together')
    evidence = json.loads((HERE / 'hooks.json').read_text())
    data = args.original.read_bytes()
    if hashlib.sha256(data).hexdigest() != evidence['original_sha256']:
        raise SystemExit('original SHA-256 mismatch')
    for hook in evidence['hooks']:
        va = int(hook['va'], 16)
        original = data[va-0x400000:va-0x400000+4]
        op = int.from_bytes(original, 'little')
        delta = op & 0x3ffffff
        if delta & 0x2000000:
            delta -= 0x4000000
        if (original.hex() != hook['original'] or op >> 26 != 0x25 or
                va + delta*4 != int(hook['original_target'], 16)):
            raise SystemExit('callsite mismatch: ' + hook['va'])
    for window in evidence['abi_windows']:
        va, size = int(window['va'], 16), window['bytes']
        original = data[va-0x400000:va-0x400000+size]
        if hashlib.sha256(original).hexdigest() != window['sha256']:
            raise SystemExit('ABI window mismatch: ' + window['va'])
    # These checks distinguish the RAW package from the temporary decoded
    # pixel view; equal offsets in two unrelated objects are not an ABI.
    source = evidence['raw_source_contract']
    if source['package_is_decoded_view'] is not False:
        raise SystemExit('RAW package must not be described as a decoded view')
    layout_words = {
        0x4950A0: 0xF9402000,  # package getter: ldr x0,[raw,+40]
        0x7B7960: 0x91004002,  # package+10 metadata vector, not image height
        0x7B7978: 0x940013BD,  # copy that vector via 7bc86c
        0x963D28: 0x97FEFAA2,  # construct decoded view via 9227b0
        0x963D58: 0x910D83E0,  # size getter argument is native sp+360
        0x963D60: 0x97FEF95C,  # decoded view size, not package size
        0x922824: 0x52800208,  # ctor fixes decoded samples at 16 bits
        0x9222D0: 0xB9401401,  # view height
        0x9222D4: 0xB9405000,  # view stride
    }
    for va, expected in layout_words.items():
        if int.from_bytes(data[va-0x400000:va-0x400000+4], 'little') != expected:
            raise SystemExit('RAW package/view layout proof mismatch: ' + hex(va))
    for getter in source['reader_getters'].values():
        va, tag = int(getter['va'], 16), int(getter['tag'], 16)
        # Each getter inserts its exact metadata tag using mov w3,#tag.
        expected = 0x52800003 | (tag << 5)
        if int.from_bytes(data[va-0x400000+0x9c:va-0x400000+0xa0], 'little') != expected:
            raise SystemExit('native reader tag mismatch: ' + getter['va'])
    request = evidence['request_contract']
    if (request['photo_id']['is_catalog_index'] is not False or
            request['photo_id']['zero_is_valid'] is not True or
            request['rectangle']['request_order'] != ['x', 'y', 'width', 'height'] or
            request['rectangle']['settings_order'] != ['y', 'x', 'width', 'height'] or
            request['rectangle']['derived_order'] != ['y', 'x', 'width', 'height'] or
            request['rectangle']['zero_degree_full_extent'] != ['width-1', 'height-1']):
        raise SystemExit('native request contract mismatch')
    request_words = {
        0x48DA50: 0xB940DC00,  # photo ID reads node+dc
        0x8C22B4: 0xB900DC20,  # monotonically assigned node ID
        0x48C89C: 0x9400046A,  # native photo ID getter, not catalog index
        0x48C8A0: 0xB900D3E0,  # write request+28
        0x48C88C: 0xB9407000,  # original signed node angle
        0x48C890: 0x1E220000,  # scvtf s0,w0, including -90
        0x48C6B0: 0xAA0103E8,  # original caller passes x8 sret
        0x48C6BC: 0x97FFEDF7,  # transform the stock full rectangle
        0x487EA4: 0xAA0803F3,  # callee saves x8 result address
        0x464678: 0x51000403,  # inclusive first endpoint = start+width-1
        0x464690: 0x51000401,  # inclusive second endpoint = start+height-1
        0x487E60: 0x1E603820,  # transformed width is max-min
        0x487E78: 0x1E603820,  # transformed height is max-min
        0x7B7B58: 0xB94417E0,  # request+14 -> saved Y
        0x7B7B60: 0xB94413E0,  # request+10 -> saved X
        0x7B7DF0: 0x2A0503E1,  # Y is first public Settings coordinate
        0x7B7DF4: 0x97F3569C,  # construct public rectangle
        0x48D884: 0xB9000001,  # first public coordinate
        0x48D890: 0xB9000401,  # second public coordinate
        0x48E654: 0x3901C01F,  # ctor zeroes flag+70
        0x48E65C: 0x3901C41F,  # ctor zeroes flag+71
        0x48EE80: 0x3941C001,  # copy preserves flag+70
        0x48EE90: 0x3941C401,  # copy preserves flag+71
        0x9824C8: 0x1E6C1008,  # half-pixel offset
        0x9825C8: 0x1E680142,  # ceil upper X
        0x9825D0: 0x1E680121,  # ceil upper Y
        0x9825D4: 0x1E700080,  # floor lower X
        0x9825D8: 0x1E7000A3,  # floor lower Y
        0x9825E8: 0x290002A3,  # derived output Y,X
    }
    for va, expected in request_words.items():
        if int.from_bytes(elf_bytes(data, va, 4), 'little') != expected:
            raise SystemExit('native request geometry proof mismatch: ' + hex(va))
    selection = evidence['source_selection_contract']
    if (selection['both_sources_can_coexist'] is not True or
            selection['consumer_priority'] != ['file_loader', 'cached_raw_and_mono'] or
            selection['producer_loader_cleanup_uses_request_field'] is not False or
            selection['wrapper_present_implies_package_ready'] is not False or
            selection['null_slot_retain_can_obtain_empty_pool_wrapper'] is not True or
            selection['file_only_source_supported_by_cache_bridge'] is not False):
        raise SystemExit('native source selection contract mismatch')
    source_words = {
        0x48D94C: 0xF9404400,  # native has-RAW check only reads node+88
        0x48C540: 0x9410D820,  # acquire RAW wrapper independently of file flag
        0x48C544: 0xF901C7E0,  # cached RAW local sp+388
        0x48C574: 0x12000000,  # catalog RAW file bit
        0x48C62C: 0x940D34D7,  # independently open the file loader
        0x48C644: 0xF901C3E0,  # file loader local sp+380
        0x48C8B0: 0xF90073E0,  # request+38 gets loader local
        0x48C8B8: 0xF90077E0,  # request+40 gets RAW local
        0x7B74EC: 0xF9421FE0,  # consumer reads request+38 first
        0x7B74F4: 0x54001780,  # null loader selects cached branch
        0x7B74FC: 0x39191FE0,  # non-null loader marks file-source branch
        0x7B77F4: 0x54001120,  # file-source branch skips all cached input
        0x7B7810: 0x94042B6C,  # consumer RAW retain on same node
        0x7B781C: 0x97F3761E,  # RAW wrapper package getter
        0x7B7834: 0x94042BC7,  # consumer mono retain on same node
        0x7B784C: 0x97F37618,  # mono wrapper package getter
        0x7B7854: 0xF94313E0,  # mono package must exist
        0x7B7860: 0xF94317E0,  # RAW package must also exist
        0x7B7868: 0x54000381,  # only both packages admit cached rendering
        0x4950B8: 0xF9402000,  # mono getter is wrapper+40, no ready flag
        0x7B7980: 0xF9400001,  # RAW package first qword is source blob
        0x8C25E0: 0xF9404400,  # RAW retain passes current node+88 to pool
        0x8C25F8: 0xF9004401,  # pool result is written back to node+88
        0x8C2770: 0xF9404800,  # mono retain passes current node+90 to pool
        0x8C2788: 0xF9004801,  # pool result is written back to node+90
        0x6F07F4: 0x54000741,  # a null RAW slot enters pool acquisition
        0x8C36E8: 0x54000741,  # a null mono slot enters pool acquisition
        0x6F091C: 0xB9001801,  # RAW pool reference count increment
        0x8C3810: 0xB9001801,  # mono pool reference count increment
        0x48CB34: 0xF941C3E0,  # producer cleanup uses original sp+380
        0x48CB48: 0x940D33E6,  # close original producer file loader
        0x48CB54: 0x94000529,  # unlock that original loader's mutex
        0x48CB60: 0xB904C801,  # restore producer current-file sentinel
        0x7B82AC: 0x9404294D,  # native successful consumer mono release
        0x7B82C0: 0x940428EA,  # native successful consumer RAW release
    }
    for va, expected in source_words.items():
        if int.from_bytes(elf_bytes(data, va, 4), 'little') != expected:
            raise SystemExit('native source selection proof mismatch: ' + hex(va))
    workspace = evidence['workspace_failure_contract']
    if (workspace['return_type'] != 'void' or
            workspace['stride_alignment_bytes'] != 32 or
            workspace['capacity_is_after_decoded_raw'] is not True or
            workspace['output_views_initialized_before_capacity_check'] is not True or
            workspace['multistage_intermediates'] != {
                'condition': 'stage_count > 1', 'count': 2, 'format': 3} or
            workspace['outer_render_ignores_void_processor_result'] is not True or
            workspace['runtime_out_of_memory_observed'] is not False):
        raise SystemExit('native workspace failure contract mismatch')
    format_bytes = struct.unpack('<19I', elf_bytes(data, 0xDC4628, 76))
    for format_id, size in workspace['format_bytes'].items():
        if format_bytes[int(format_id)-1] != size:
            raise SystemExit('native workspace pixel format mismatch: ' + format_id)
    message = workspace['capacity_error_message_text'].encode('ascii') + b'\0'
    if (elf_bytes(data, 0xDC6560, len(message)) != message or
            workspace['capacity_error_callsite'] != '0x91af0c' or
            workspace['capacity_error_native_target'] != '0x74654c' or
            workspace['capacity_error_level'] != 4 or
            workspace['capacity_error_source'] != '0xdc64b0' or
            workspace['capacity_error_line'] != 104):
        raise SystemExit('native workspace diagnostic ABI mismatch')
    workspace_words = {
        0x903F78: 0x531F7863,  # twice the border in pixels
        0x903F80: 0x0B010069,  # physical width = width + 2*border
        0x903F84: 0x0B020067,  # physical height = height + 2*border
        0x903FA4: 0x510004A8,  # alignment minus one
        0x903FAC: 0x4B0503EA,  # alignment negated for mask
        0x903FB4: 0x0A0A0108,  # aligned stride
        0x903FCC: 0x1B037CE9,  # bytes = physical height * aligned stride
        0x919E3C: 0x52800405,  # final image uses 32-byte alignment
        0x919E54: 0x97FFA847,  # assign output view before testing capacity
        0x919E70: 0x97FFA936,  # test whether mono view is initialized
        0x919EBC: 0x528001A4,  # optional auxiliary plane format 13 (2 bytes)
        0x919ED4: 0x97FFA827,  # assign optional auxiliary view
        0x919EF4: 0x54007BC8,  # stage_count > 1 creates two intermediates
        0x919F00: 0xF9400800,  # load processor's remaining workspace capacity
        0x919F08: 0x54007F63,  # insufficient single-stage capacity -> error
        0x91AE70: 0x52800405,  # intermediates also align to 32 bytes
        0x91AE78: 0x52800064,  # first intermediate is format 3 (6 bytes)
        0x91AE94: 0x97FFA437,  # first intermediate view
        0x91AEC4: 0x52800064,  # second intermediate is format 3
        0x91AEC8: 0x97FFA42A,  # second intermediate view
        0x91AEEC: 0xEB01001F,  # compare total plane bytes to capacity
        0x91AEF0: 0x54FF80E2,  # capacity >= required enters processing
        0x91AF00: 0x9112C021,  # diagnostic source dc64b0
        0x91AF04: 0x52800D02,  # diagnostic source line 104
        0x91AF08: 0x52800080,  # diagnostic severity 4
        0x91AF0C: 0x97F8AD90,  # exact OOM log call, no format varargs
        0x91AA40: 0xD65F03C0,  # common epilogue: no bool result assignment
        0x964860: 0x97FED53E,  # outer full-scale path calls void processor
        0x964864: 0xAA1503E0,  # immediately prepares destructor, not bool test
        0x964868: 0x97FED416,  # destroy processor
        0x96486C: 0x17FFFDF4,  # continue normal outer completion
    }
    for va, expected in workspace_words.items():
        if int.from_bytes(elf_bytes(data, va, 4), 'little') != expected:
            raise SystemExit('native workspace allocation proof mismatch: ' + hex(va))
    profiling = evidence['profiling_contract']
    decode = profiling['raw_decode']
    process = profiling['local_processing']
    cache = profiling['row_cache']
    if (profiling['measurement_only'] is not True or
            decode['callsite'] != '0x963d28' or decode['target'] != '0x9227b0' or
            decode['result_bytes'] != 96 or decode['result_register'] != 'x8' or
            decode['caller_result_slot'] != 'sp+0x360' or
            decode['following_caller_object'] != 'sp+0x3c0' or
            decode['maximum_constructor_field_offset'] != '0x59' or
            decode['register_arguments'] != [
                'thread_pool', 'correction_context', 'decoded_arena',
                'row_offset_vector', 'raw_blob', 'auxiliary_u32',
                'physical_width_u32', 'physical_height_u32'] or
            decode['stack_arguments'] != [
                'active_width_u32', 'active_height_u32', 'crop_y_u32',
                'crop_x_u32', 'roi_x_u32', 'roi_y_u32', 'roi_width_u32',
                'roi_height_u32', 'raw_mode_u32', 'missing_row_vector'] or
            decode['stack_argument_slots'] != 10 or
            decode['stack_argument_slot_bytes'] != 8 or
            decode['stack_argument_bytes'] != 80 or
            decode['empty_miss_list_skips_workers'] is not True or
            decode['not_equivalent_to_full_frame_decode'] is not True or
            process['callsite'] != '0x964860' or process['target'] != '0x919d58' or
            process['return_type'] != 'void' or process['register_arguments'] != 8 or
            process['stack_argument_slots'] != 1 or process['stack_argument_bytes'] != 8 or
            process['scale_one_path_only'] is not False or
            process['supported_modes'] != ['native4K observer', 'native small-scale24MP'] or
            cache['callsite'] != '0x963c40' or cache['target'] != '0x966350' or
            cache['return_type'] != 'void' or
            cache['argument_registers'] != ['x0', 'w1', 'x2', 'x3', 'x4', 'x5'] or
            cache['cache_hit_rate_measured'] is not False):
        raise SystemExit('native synchronous timing ABI contract mismatch')
    profiling_words = {
        0x963CF8: 0x910D83E8,  # indirect result address is caller sp+360
        0x963D20: 0xF90027F6,  # tenth stack argument: missing-row vector
        0x963D28: 0x97FEFAA2,  # full argument forwarding to decoded-view builder
        0x9227C0: 0x9E670108,  # callee preserves x8 (not an ordinary void return)
        0x9227E0: 0xB94173F4,  # seventh stack argument, caller sp+30
        0x9227E4: 0xB9417BF3,  # eighth stack argument, caller sp+38
        0x9227EC: 0xB9416BF5,  # sixth stack argument, caller sp+28
        0x922800: 0xB94163F9,  # fifth stack argument, caller sp+20
        0x922810: 0xF940C7F6,  # tenth stack argument, caller sp+48
        0x922818: 0xB94143E6,  # first stack argument, caller sp+0
        0x92281C: 0x9E660100,  # initialize the original indirect result object
        0x922820: 0xB9414BE7,  # second stack argument, caller sp+8
        0x922828: 0xB94153E4,  # third stack argument, caller sp+10
        0x922830: 0xB9415BE5,  # fourth stack argument, caller sp+18
        0x922868: 0x97FFFE42,  # 16-bit decoded-view constructor, not pixel decode
        0x9221C0: 0x3901640C,  # highest decoded-view member at +59 (96-byte slot)
        0x9228AC: 0xA9404EC0,  # begin/end of the missing-row vector
        0x9228BC: 0x34000C13,  # no misses: skip all worker creation/scheduling
        0x9229AC: 0xB94183E3,  # ninth stack argument, caller sp+40: RAW mode
        0x9229C8: 0xB9003A63,  # forward RAW mode to the row worker
        0x9229E4: 0x97F7D0B4,  # submit missing-row workers
        0x922A1C: 0x97F7D111,  # synchronously wait for those workers
        0x922A40: 0x9E660100,  # incidental x0 is result address, contents are in x8 slot
        0x964848: 0xF90003FC,  # RAW processor's ninth argument occupies caller sp+0
        0x964860: 0x97FED53E,  # selected scale=1 local RAW processing call
        0x91A160: 0xF941FBE0,  # processor reads ninth argument after its 3f0 frame
        0x963C24: 0xAA1603E5,  # cache call x5: missing-row vector
        0x963C28: 0x910443E4,  # cache call x4: hit-row vector
        0x963C30: 0xB941BA81,  # cache call w1: native source selector
        0x963C40: 0x940009C4,  # batch row-cache lookup
        0x966370: 0xAA0303F6,  # cache saves x3: needed-row vector
        0x966378: 0xAA0503F5,  # cache saves x5: missing-row vector
        0x96637C: 0xAA0403F9,  # cache saves x4: hit-row vector
    }
    for va, expected in profiling_words.items():
        if int.from_bytes(elf_bytes(data, va, 4), 'little') != expected:
            raise SystemExit('native synchronous timing ABI proof mismatch: ' + hex(va))
    result = {'result': 'PASS', 'hooks': len(evidence['hooks']),
                      'abi_windows': len(evidence['abi_windows']),
                      'bytes': sum(x['bytes'] for x in evidence['abi_windows']),
                      'raw_package_is_decoded_view': False,
                      'reader_tags': len(source['reader_getters']),
                      'request_photo_id_is_catalog_index': False,
                      'request_geometry_checks': len(request_words),
                      'source_selection_checks': len(source_words),
                      'file_source_priority': True,
                      'cache_bridge_supports_file_only': False,
                      'workspace_allocation_checks': len(workspace_words),
                      'synchronous_timing_checks': len(profiling_words),
                      'decode_timing_result_bytes': decode['result_bytes'],
                      'decode_timing_stack_bytes': decode['stack_argument_bytes'],
                      'device_stage_timings_observed': False,
                      'processor_return_type': 'void',
                      'runtime_out_of_memory_observed': False}
    if args.linked_user:
        result['linked_pins_simulation'] = verify_linked(args, evidence, data)
    print(json.dumps(result))


if __name__ == '__main__':
    main()
