# Capture One IQP receive compatibility

Static analysis of the installed Capture One **16.7.7.19** arm64 code only. No
application launch, framework execution, camera session, SDK session or device
operation was performed. No third-party binary is included here.

Input `P1CaptureCoreObjC.framework/Versions/A/P1CaptureCoreObjC`:

- Universal binary: 30,528,080 bytes, SHA-256
  `bfda616e927594f2a316c0d051fdd1c4003bbb4cb5986b15b1abf9965c21a3f2`.
- arm64 slice: offset 15,925,248, 14,602,832 bytes, SHA-256
  `c970a119480c4353b0be720dfb7e2e850335cc3a76f1b366a45fcc9f6d9a46c2`.
- Addresses below are **arm64 Mach-O virtual addresses**, not IQ4 firmware
  addresses. [Window hashes](CAPTURE_ONE_HOST_CHECK.json) bind the observations.

## Conclusion and practical boundary

JPEG bytes with a `.JPG` filename can pass the inspected IQP `CaptureImage`
finalization and be inserted into CaptureCore's capture queue. This is a static
control-flow conclusion, not proof that the higher Capture One application
imports/displays the received JPEG. The IQP RAW parser rejects the JPEG header,
but the caller deliberately catches that exact exception type, proceeds without
RAW tags or a CaptureCore thumbnail, and retains the original filename and bytes.
The inspected properties builder has no mandatory RAW-tag failure.

**DataEndAck is not Capture One import validation.** It acknowledges completed
reception and placement into the delivery queue. The camera cannot infer disk
save, JPEG decode, catalog import or display success from that acknowledgment.

## Filename, bytes and finalization

| Address | Observed contract |
| --- | --- |
| `381a88` | `IQPCapture::Camera::ImageReceiver`. Type 1 branches to live view. Other types use the supplied wide filename and bytes. |
| `381bc8..381bd0` | Constructs `IQPCapture::CaptureImage` (`394bf8`) with the supplied filename. No extension check here. |
| `38203c..3820b0` | Allocates image storage, copies supplied bytes, calls `Finalize` (`3970b8`). |
| `382100`, `38219c..3821a4` | After normal Finalize return, inserts the image in the capture list and sends camera event `0x6600cb`. |
| `397128` | Attaches the original buffer using `RawCaptureImage::Attach` (`3e07f4`); attachment itself does not parse a file header. |
| `397130`, `397140`, `397148` | Calls `InitializeTags` (`3e089c`), `InitializeThumbnail` (`3e14b8`), and `InitializeProperties` (`39733c`). |
| `397998..397a80` | Extracts the actual filename suffix and adds extension property `0x12f00be`; no hardcoded IIQ requirement. |
| `397c60..397cb4` | Capture-number extraction uses `%u` / `%*[^0-9]%u`, not an IIQ suffix. Failure skips this optional property. |
| `395e2c` | `SaveToFile` writes image buffer `+30`, size `+3c`, to the caller's path. Calls file open at `395f54`, `fwrite` at `395f60..395f90`, close at `395f98`. It does not reinterpret or reserialize the bytes. |

The image also receives manufacturer, model and firmware strings from camera
properties before finalization. The filename is at CaptureImage `+10`, those
strings at `+18/+20/+28`, image bytes at `+30`, byte length at `+3c`, and the
`RawCaptureImage` object at `+40`.

## Why the RAW parse failure does not reject the capture

`InitializeTags` calls `FindMakerNoteOffset` (`3e0a7c`),
`FindExifIfdOffset` (`3e1fa0`) and `ReadTiffHeader` (`3e1e70`). The latter requires
little-endian TIFF `II` and magic 42 at `3e1ea4..3e1ebc`. A JPEG SOI fails this
check and throws `ModuleError(0x650067, "Unsupported image file format.")`
at `3e1f1c..3e1f3c`. It does not search JPEG APP1/Exif. Thumbnail initialization
also reads the TIFF header and throws on JPEG, after clearing thumbnail fields.

The exception recovery is proven by the exception metadata, not inferred only
from nearby catch-looking instructions:

- Finalize's LSDA is at `7342c0`, type-table end `734348`.
- Type 1 references GOT `98c888`, chained import 270: `std::exception` RTTI.
- Type 2 references GOT `98c010`, resolving to `UniversalError` RTTI `a23e98`.
- `ModuleError` RTTI `a23ec0` has base RTTI `a23e98`; this thrown error matches
  type 2.
- Tag-stage landing pad `3972e0` catches selector 1/2 and resumes at `39713c`,
  before thumbnail initialization.
- Thumbnail-stage landing pad `3972a4` catches selector 1/2 and resumes at
  `397144`, before properties initialization.
- Unmatched exceptions still clean up and rethrow at `397324`.

Thus supplying Exif inside JPEG does not populate this IQP RAW tag parser, but
that omission alone does not fail Finalize.

## Missing tags and missing thumbnail

`AddPropertiesFromTags` (`398178`) iterates 80 records of 48 bytes from
`a15b60` through `a16a60`. A missing tag is skipped if no callback exists; callback
failure drops only that property. The three callbacks are:

- `DescriptionPropertyBuild` (`398670`): manufacturer and firmware can use the
  camera-supplied strings; model tag absence returns false.
- `ImagePropertyBuild` (`399234`): all inspected raw-tag-dependent branches test
  null and return false. Width/height fallback tags are also checked.
- `CoordinatePropertyBuild` (`399c34`): absent width, height, active-frame and
  sensor-coordinate tags return false; rectangle helper methods also test tags.

`3975e4..3975f8` skips thumbnail properties when its dimensions are zero.
`InitializeProperties` still returns normally at `397f54`. A JPEG capture object
therefore lacks RAW-derived size/exposure/coordinate properties and the
CaptureCore thumbnail; the application's later JPEG loader must provide useful
image information after save. That higher-layer behavior was not established in
this audit.

## Acknowledgment ordering

| Thread / address | Behavior |
| --- | --- |
| receive callback `3c8108` | `ReceiveDataEnd` checks transfer identity and byte count, then changes data state from 2 to 3 at `3c8240`. |
| control thread `3c4b1c` | Observes state 3. |
| control thread `3c4bdc` | Adds an `ImageReceivePackage` containing bytes and filename to `ImageReceiveQueue::Add` (`3b5f8c`). |
| control thread `3c4c44..3c4cdc` | Resets transfer bookkeeping. |
| control thread `3c4ce8` | Queues `SendAsync_DataEndAck` (`3c6dec`). |
| delivery thread `3c58f8` | Dequeues a package using `3b60f4`. |
| delivery thread `3c59bc` | Calls callback dispatcher `3c7054`, eventually reaching `ImageReceiver`. |

There is no join waiting for ImageReceiver, Finalize or SaveToFile. Delivery may
race ahead of or behind EndAck; the ACK path does not depend on delivery success.
The delivery thread catches callback errors and continues; it cannot retroactively
turn that earlier EndAck into an import failure.

## Remaining acceptance checks

A future authorized device test must separately establish that the exact firmware
and Capture One version save a valid JPEG under the intended filename, display it,
and expose useful dimensions/metadata; also test two captures and IIQ+JPEG pairing.
A successful native Close/EndAck is a transport receipt only. Card catalog listing,
card download routing, reconnect replay, RAM-only failure retention and persistent
storage are separate contracts documented by the IQ4 transfer analyses.
