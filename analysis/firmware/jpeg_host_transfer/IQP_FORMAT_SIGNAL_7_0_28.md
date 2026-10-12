# IQP JPEG format signalling after the 7.0.28 transfer test

Offline inspection of unchanged IQ4 P1Linux 6.03.21 and the installed Capture One
16.7.7.19 arm64 framework. No camera connection, application execution or
production changes. [Window identities](IQP_FORMAT_SIGNAL_7_0_28.json) bind the
static observations. Firmware VAs and host Mach-O VAs are different namespaces.

## Finding

The native IQP file path does not provide a proven per-file JPEG capture-kind
selector to the inspected Capture One receiver. Firmware supplies the filename
and bytes successfully; **the host itself assigns captured-image type 0** to
every completed image transfer. Type 1 is assigned by a separate live-view
callback. It is not a wire-format enum that the JPEG sender can change.

This fits the parent task's device observation: the second received file contains
a valid 3840×2880 JPEG, while CaptureCore logs preserve its `.JPG` filename and
extension property `0x012F00BE`. The higher application's forced `.iiq` naming is
a separate host behavior. That observation was supplied by the parent; this
review did not reopen private photographs or reproduce a device test.

## Firmware path and header

| Firmware address | Verified behavior |
| --- | --- |
| `0x860358 → 0x85fd44` | IQP FileSystem Open receives filesystem, File, filename and three booleans. The extension calls the same `(1,1,0)` mode used by native card-copy transfer. No file-format argument. |
| `0x85fff0..0x85fff4` | Stores the caller's filename pointer at handler `+0x8e8`. |
| `0x85f994`, especially `0x85fa34..0x85fa5c` | Begin-information callback returns handler `+0x8f0` and copies the filename into the supplied buffer. `+0x8f0` is a size quantity, not image kind: it is initialized to `0x1312d000` and compared/expanded by Write. |
| `0x865694..0x8657d0` | Allocates transfer identity, requests the above size/name, then calls `0x866360(handler,name,size)`. |
| `0x866360`, `0x867eb0` | Constructs DataBegin class 2/message 1 with a 0x38-byte header. Caller passes zero for header `+0x10`; transfer ID is `+0x14`; size is written at `+0x20` and `+0x28`; the filename length/offset are `+0x30/+0x32`, followed by filename bytes. No MIME/extension-derived JPEG discriminator is generated. |

The adapter's Open/Write/Close route therefore uses the same native file-transfer
protocol as RAW; it changes bytes and basename. The existing 7.0.28 behavior is
not caused by passing a RAW-format enum to Open. Header fields not consumed as
format in this path must not be assigned invented JPEG meanings.

## Host receive path

| Host arm64 address | Verified behavior |
| --- | --- |
| `0x3c7b24` (`ImageTransferAgent::ReceiveDataBegin`) | Reads the 0x38-byte header and filename. `0x3c7d4c..0x3c7d70` saves transfer ID (`header+0x14`), size (`+0x20`), filename and `+0x2c` bookkeeping. The function has no per-file JPEG/RAW selection. |
| `0x3aaf5c..0x3aaf70` (`Camera::TransferImageCallback`) | Reorders transfer ID, bytes, size and filename, then **`mov w1,#0` at `0x3aaf6c`** before `CallImageReceiver`. Image kind is supplied here by the host. |
| `0x3ab0b0..0x3ab0c4` (`Camera::LiveViewImageCallback`) | The separate live-view callback uses **`mov w1,#1` at `0x3ab0c0`**. |
| `0x381ac4..0x381b10` | ImageReceiver treats type 1 as live view. Other types continue into ordinary IQP CaptureImage construction (`0x381bd0`). |
| `0x397998..0x397a80` | Independently extracts the original filename suffix into property `0x012F00BE`. The parent observed `JPG` here. |

An initially suspicious constant property is unrelated: `0x397428..0x39746c`
creates `0x012F0008` with integer value 20. The host log identifies that property
as **Tether connection / USB**, not JPEG or RAW format. Do not change transfer
fields based on this constant.

## Actionable boundary

There is no supported firmware-only format override proven in this audited
native Open/DataBegin/receive path. Changing the basename again cannot repair
an application method that already receives `JPG` and then overrides it. Sending
through live view changes the delivery destination, not the still-file format.
The separate higher-application audit should drive any host-side remedy; camera
identity spoofing and guessed packet enums are not established solutions.

This does not prove that all Capture One versions or every alternative protocol
lack JPEG support. It specifically bounds the current IQ4 native IQP path and
this installed framework. The framework's EndAck remains a transport receipt,
not import acceptance, as documented in [the earlier host review](CAPTURE_ONE_HOST_COMPATIBILITY.md).
