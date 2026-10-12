# IQ4 card enumeration and file download — static review

Reviewed offline on 2026-10-12. Input is the unchanged ELF64 AArch64
`analysis/firmware/extracted/P1Linux_6.03.21.bin`, 11,874,544 bytes,
SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
Addresses below are exact ELF virtual addresses. No camera, SDK, USB session or
Capture One protocol trace was used. No production changes resulted from this review.

**Scope correction:** the user subsequently confirmed a card-reader import.
The parent task observed that Capture One already lists the JPEGs. The protocol
gaps below therefore do not explain that card-reader presentation issue; they are
separate prerequisites for future camera-connected JPEG listing/download.

## Catalog identity and host filtering

The current extension uses the original catalog (`vtable 0xb7ece0`, IFM at
catalog `+0x328`; reverse catalog pointer at IFM `+0xfa8`). Records have the
filename at `+0`, presence byte at `+0xe`, attributes halfword at `+0x10`, and
image identity at `+0x18`. The two flag fields are distinct.

| Evidence | Consequence |
| --- | --- |
| `0x87a3a4..0x87a3b0`, IQP image-enumeration connection handling, passes `0x11` to `0x4965cc(IFM, filter)`; the setter stores catalog `+0x65c`. | Default host listing selects attribute bits `0x1` or `0x10`. |
| `0x87a46c`, list-request handling with flag `0x80`, maps the requested filter to `(host_filter & 1) \| ((host_filter << 3) & 0x10)` before calling `0x4965cc`. | This request mapping also cannot select attribute `0x20`. |
| `0x496460 → 0x49746c` counts; `0x49648c → 0x497900` finds the next record. Both use `0x487990`, which tests `record.attributes & filter`. List context type 4 calls the next-record function at `0x497e94`. | This is an actual list exclusion, not just an inaccurate total count. |
| `tools/firmware/double_exposure_gallery_78/gallery.cpp` standalone registration and `stock_jpeg_gallery_55/cold_scan.inc` construct `.JPG` entries with presence `0x10` and attributes `0x20`. | These standalone/cold-scanned JPEG entries fail the stock default host filter. Converted JPEG Only records clear attribute bit 1; their other attributes depend on the preceding record, so do not assume every conversion has exactly `0x20`. |
| Paired IIQ/JPEG registration ORs presence `0x10` into the existing `.IIQ` record. | It does not create a separate JPEG filename/image identity for the host. |

The factory same-basename JPEG scan at `0x493598` likewise adds presence `0x10`
to an IIQ record. The camera-local replay adaptations in
`analysis/firmware/jpeg_cold_scan_83/` and `jpeg_cold_wakeup_87/` do not establish
IQP JPEG integration.

## Full-file requests still choose RAW storage routes

`IqpImageTransferHandler::RequestImage` is identified by its string at
`0xda32d0`. Function `0x85f51c` reads requested image ID at request `+0x10`,
resolves it through `0x496110(IFM, id, &index)`, and writes the index through the
DTO at handler `+0x708` (`0x85f698`). No format selector is consumed by this
examined request handler. This is separate from the enumeration handler's
preview/zoom `RequestImageBuffer` path.

`IqpLocalStorageTransferEventHandler` (`0xc032b8` source-path string) processes
the card transfer in `0x6a1610`:

| Address | Exact behavior |
| --- | --- |
| `0x6a18e4` | Calls `0x496df4(IFM,index)`, which locks the catalog and calls `0x4879d8`; that getter loads the record presence byte at `+0xe`. |
| `0x6a1938` | Calls `0x496f64`, which returns the record's existing filename via `0x487a04`. |
| `0x6a1940..0x6a198c` | Presence bit `0x2` selects the first card route and directory (`self+0x218`, `self+0x220`). |
| `0x6a1994..0x6a19e0` | Presence bit `0x4` selects the second card route and directory (`self+0x228`, `self+0x230`). |
| `0x6a19e4..0x6a1a2c` | No selected filesystem produces the literal error at `0xc03370`: “Unable to acquire filesystem for the image”. There is no presence-`0x10` JPEG selection branch. |
| `0x6a1a30..0x6a1a8c` | Builds `%s/%s` using the selected directory and unchanged catalog filename, then opens the source. |
| `0x6a1bac..0x6a1bd8` | Opens the IQP destination with that filename. Error text at `0xc033e0` explicitly says “Failed to open IQP file”. |
| `0x6a1c34..0x6a1d64` | Copies file bytes in chunks up to `0x1fffe`, checking read/write counts. |
| `0x6a1db0..0x6a1dd0` | Calls `0x496784(IFM,index,1)` and closes destination/source. The setter ORs its byte into record presence at `0x4967e8..0x4967f8`; hence presence bit 1 represents the original host-transferred state in this path. |

A paired record still requests its IIQ filename. A standalone JPEG record with
only presence `0x10` has no source route here, even if an adapter exposes it in
the host list. One host-transferred flag per catalog record also does not encode
independent acknowledgments for an IIQ/JPEG pair.

## Adapter boundary and remaining proof

A future adapter needs distinct stable identity and filename for each desired
host file, deliberate enumeration attributes/list metadata, an exact JPEG card
route, and independent completion/retry ownership. Do not set RAW presence bits
or attributes merely to bypass these checks: other native consumers interpret
the same fields, and the shared host-transferred flag can suppress one file after
the other transfers.

The downstream card-copy loop is byte-oriented, which is a useful reuse point,
but it does not prove the IQP receiver accepts JPEG names/content or that its
notify, file-size, completion, close and acknowledgment contracts cover a second
file. Fresh-capture transport is reviewed separately. No host implementation,
wire trace, JPEG capability bit or Capture One acceptance was established here.
Camera protocol changes cannot repair metadata or sorting after files have
already been read directly from a card.

Reproduce each window with:

```sh
build/native-audit-env/bin/python analysis/firmware/manual_white_balance/backend/disasm_local.py 0x6a18d8:0x1c4 0x6a1a9c:0x480 0x487990:0x74 0x87a46c:0x310
```
