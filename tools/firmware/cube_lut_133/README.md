# Camera CUBE LUT import and application

`Live View Settings → Color LUT → LUT Library` lists up to32 CUBE files
per card from the root `LUT/` directory and the legacy root `LUT.cube`.
Since7.6.3 these appear in one64-row maximum list: filenames are deduplicated
(ASCII case-insensitive), XQD wins, and same-card LUT/ wins over the root file.
Both card scans publish together; merged entries preserve exact source identity.
The first visit requests a scan; Refresh handles changed cards/files.
Names are bounded UTF-8 and source files are read-only. Native menu
GetVisible (+0x58) hides unused rows and GetEnabled (+0x60) gates actions.
Each displayed entry has a generation token; a stale row cannot select a
different file after a scan reorders the list.

The selected model is cached in private UBIFS records by `store139.inc`.
The first import enables both LV and JPEG at100%; later selections preserve
scope and strength. Small preference updates do not rewrite the color table.
Startup restores the validated binary model before returning from the existing
extension initialization, with no card dependency, extra thread or boot scan.
Menu changes become active after the existing idle worker confirms saving.
An already saved JPEG contains its graded pixels and does not depend on the
card LUT or active setting during playback.

Cache format `IQ4LUTB1` uses explicit little-endian binary32 values, dimensions,
domain, UTF-8 title and checksum; it contains no runtime pointers or native
object bytes. Its maximum size is3,295,616bytes. `IQ4LUTC1` is a172-byte
preference with cache slot, length/hash, scope, strength and source label.
Three rotating table slots plus current/backup configuration protect the active
model while importing a replacement. Writes require UBIFS, checked regular
files, exclusive temporary names, exact identity, fsync and atomic rename.
Positively invalid private regular records can be moved to a non-overwritten
`.invalid` recovery file. Symlinks, hardlinks and uncertain I/O are refused.
A fallback restore is reported explicitly; complete config+table pairs are
validated before promoting any backup. The third slot preserves current and
backup while a new table is prepared. Old slots0/1 remain readable.

`ui140.inc` bridges completion through a resident native queued observer.
Only its callback on the proven UI queue fires menu change events, refreshing
visible row count, scroll extent and checkmarks after worker completion.

## Supported file format

One 3D CUBE table, size2 through65, including common17/33/65 grids. The
red input axis varies fastest. Optional TITLE, comments, UTF-8 BOM,
DOMAIN_MIN/DOMAIN_MAX or a mutually exclusive LUT_3D_INPUT_RANGE are
accepted. File size is limited to16MiB, line length4096bytes and TITLE
256bytes. Display titles are shortened only at valid UTF-8 boundaries.
Nonfinite values, invalid domains, duplicate/unknown directives, wrong
row counts, 1D shapers and combined1D/3D dialects are rejected. Numeric
table/domain values are bounded to±1e6 before float conversion.

The input is the factory's already processed8-bit RGB, not log or linear
sensor data. Use a LUT intended for that input. There is no automatic
camera-log conversion or ICC color-space selection in this module.

## Image and ownership paths

- The existing JPEG worker receives the import request from the UI. It
  uses the checked gallery card lease, reads a no-follow regular file,
  verifies size/identity and closes file descriptors before publication.
  No extra thread, card write or native image queue is added. Only the private
  LUT cache/preferences on UBIFS are written after successful parsing and
  release of the card lease.
- `core.cpp` parses a private table and publishes an immutable generation.
  A model is reserved before persistent publication and becomes selected only
  after saving; failure releases the reservation. Eight slots bound memory retained by in-flight photos; old unused tables
  are freed. A full registry rejects import and keeps the active LUT.
- The ordinary capture receipt freezes a reference-counted model and
  strength. Card and IQP each hold their own reference. A synchronous IQP
  worker also retains its snapshot across native node invalidation.
- The card path uses `perspective → crop → LUT → JPEG`. LUT processing
  reuses an already-owned crop buffer or allocates a private copy. It
  never overwrites the factory RGB source or RAW pixels.
- The two-shot composite uses ungraded full-frame references, mixes them,
  then applies the second shot's crop and LUT once to the final JPEG.
- The LV path grades only the proven freshly written LCD rectangle after
  reference-overlay blending and before masks, guides and recording UI.
  Its A,R,G,B pixel layout preserves alpha. Original LV/video source
  buffers remain unchanged. Video files are not LUT-graded by this version.
- JPEG decoding in replay is unchanged: it decodes the already graded
  file and never reapplies the current LUT. In IIQ+JPEG grouped replay,
  the factory may still choose the RAW preview; that RAW preview is not
  changed or claimed to match the JPEG look.

Any import/read/parse failure preserves the previous selection. Cancellation
and publication share a short gate; no gate spans card I/O or parsing. LUT
references are released on exact receipt/slot retirement and worker exit.
Pixel cancellation is checked every32rows and again before encoding.
The existing performance lease encloses import work; active LV and JPEG
retain their current performance protection. LUT Off has no pixel copy.

## Verification

`test_core.cpp` checks axes, identity/invert, domains, UTF-8, malformed files,
reference lifetimes, concurrent replacement, LCD bounds and cancellation.
`test_import.cpp` reads real temporary files through explicit native card
ports and execs a new process to verify reboot restoration without the card.
It checks stale list tokens, changed files, failed writes and config fallback.
`check_library139.py` binds native row visibility/count/selection instructions.
Existing display/menu, receipt, card and IQP tests exercise the real
LUT core, including4K/24MP and composite encoding inputs. The older host
image-core library remains independent; it is not linked into the firmware.

This is host/static validation. Real import timing, LV frame rate, image
appearance and playback after restart require camera testing.

`test_persistence140.cpp` adds recovered-config and model-corruption cases plus a40-case filesystem fault matrix. `test_ui140.cpp` covers native queue ownership and menu refresh. The expanded native checker binds18 original windows.

## 7.6.2 LCD computation cache

`core.cpp` prepares an exact R-axis interpolation cache off the draw callback,
with a per-model, strength-tagged exact-color memo. All live models share a
26 MiB reservation limit. Publication is atomic and model references protect
readers; OOM/budget exhaustion preserves the original exact algorithm. The
first two rows select memo use versus a compact fallback for noisy large
LUTs. JPEG interpolation, serialized format, photo keys and draw allocation
behavior are unchanged. See [evidence and reproducer](../../../analysis/firmware/lv_lut_zoom_149/README.md).
