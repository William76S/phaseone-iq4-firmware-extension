# Capture dates in ordinary JPEGs

The existing publication path writes the native JPEG encoder output directly.
When it contains no Exif, a host image browser cannot obtain the photograph's
capture date from a DateTimeOriginal tag. This module adds a small APP1 segment
to ordinary 4K/24MP JPEGs while leaving the encoder's image data unchanged.

The date is copied at ordinary-capture admission into the existing RAW receipt,
then retrieved only for the same acquired serial, node and catalog index. It
survives an unpublished busy retry. It never uses the later encode clock or a
filesystem modification time. Missing/invalid metadata, insufficient capacity,
unexpected JPEG headers, and pre-existing Exif preserve the original JPEG.
Derived two-shot JPEGs and historical/manual export without a receipt are not
changed by the integration.

The public publication adapter is:

```c
uint32_t iq4_jpeg_metadata_add_97(uint8_t *buffer, uint32_t bytes,
    uint32_t capacity, uint32_t capture_seconds, uint32_t width, uint32_t height);
```

It returns the new byte count, or the original count after leaving all bytes
unchanged. The lower-level `iq4_jpeg_metadata_apply_97` accepts optional copied
Make/Model strings and returns an explicit result. The publication adapter adds
the known manufacturer `Phase One`; exact Model is currently omitted until its
source is validated. It adds Orientation 1, TIFF DateTime, ExifDateTimeOriginal,
DateTimeDigitized, ExifVersion and actual pixel dimensions. It does not claim a
color space, timezone offset, subsecond precision, lens identity or exposure
settings. Rendered pixels already carry their final orientation.

## Native evidence

All VAs refer to original P1Linux 6.03.21, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`,
11,874,544 bytes. `capture_pins.h` binds the field/copy instructions. This is
offline analysis, not camera or Capture One acceptance.

| Native window | Meaning |
| --- | --- |
| `0x79a298..0x79a2a4`, also `0x79bc90..0x79bc9c` | Calls RTC getter `0x8f4ed0` and stores a uint32 timestamp in CM `+0x2350`. |
| `0x8f4ed0..0x8f4f64` | Reads native DateTime with `0x8f4bd0`, converts through `0x709be4` (identified by its GetUtcTimeStamp diagnostic). Invalid DateTime returns zero. |
| `0x79ce68..0x79ce78` | Copies `0x24e8` bytes from CM `+0x2278` into the exact photograph's metadata payload. Its timestamp is therefore payload `+0xd8`. |
| `0x7ce844..0x7ce850` | Native RAW writer copies payload `+0xd8` to writer `+0x44`. |
| `0x7d561c..0x7d56ac` | Reads writer `+0x44`, calls imported `gmtime` at `0x40a630`, and formats year/month/day/hour/minute/second. The format at `0xd86200` is `%4.4d:%2.2d:%2.2d %2.2d:%2.2d:%2.2d`. |
| `0x7d56f4`, `0x7d5760` | Emit ASCII tags `0x9003` and `0x9004` from that same formatted value. |

The pure conversion matches the original RAW writer's UTC-style calendar
conversion. This does not prove that the camera's configured wall clock denotes
a particular physical timezone; no OffsetTime tag is invented.

## Verification and integration boundary

`test_metadata.c` checks TIFF tag types/offsets, leap years including 2100,
uint32 timestamp limits, portrait dimensions, byte preservation, existing Exif,
capacity and malformed-input failures. It is registered as `jpeg_metadata` in
the current host cases. `test_decode.py` independently reads generated RGB and
monochrome JPEGs with Pillow, checks Exif dates/dimensions and identical decoded
pixels. It needs Pillow; it never reads private photos or cards.

The receipt regression checks both JPEG Only and IIQ+JPEG, delayed worker time,
retry, invalid timestamp, wrong index/serial, and recycled capture identity.
The existing JPEG worker test uses an intentionally minimal encoder stub; its
67 scenarios ensure optional metadata does not change publication/cleanup
outcomes. Host verification does not establish firmware installation, camera
capture-date accuracy, or a refreshed Capture One catalog's sort behavior.
