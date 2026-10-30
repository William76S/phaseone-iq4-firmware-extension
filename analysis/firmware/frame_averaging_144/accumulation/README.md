# Native frame accumulation: verified software-to-PL contract

This is a read-only review of the unmodified IQ4 6.03.21 User application. It
does not change, run on, or connect to a camera. All addresses are ELF virtual
addresses, not offsets in a firmware package. `EVIDENCE.json` identifies the
input and finite instruction windows; `python3 .../accumulation/check.py`
rechecks the assertions without third-party packages.

## What is established

The manufacturer implements an online acquisition/PL accumulation path. It
does not first demosaic and develop N JPEGs, then average those JPEGs on the
CPU. The native capture plan calls `0x79b2d8` at `0x79c52c`, supplying frame count
and mode. That routine identifies itself in its diagnostic as `Do Frame
Averaging Capture`. It binds frame-averaging DMA, programs frame count and a
normalization coefficient, runs the capture hardware, waits on native events,
and collects accumulated-frame and compression results.

The helper implementation's own source-path string is
`../../Src/Fpga/PlFunctions.cpp` at `0xc44d10`. The exact PL field descriptors
include a dedicated frame-averaging interrupt, read DMA, write DMA, requested
frame count, skipped frames, stop request, multiplication constant and actual
accumulated-frame count. This combination is evidence of a hardware data path,
not merely an unused label in a menu. The executable follows these writes in
the actual native frame-averaging capture routine.

CPU responsibilities here include control, setup, event handling, cancellation
and metadata/results. This review does **not** assert that the CPU does no
work, nor that every sensor/calibration/compression operation occurs inside
one FPGA block. It does establish that high-throughput frame accumulation has
a PL interface and DMA path, unlike the extension's software JPEG effects.

## Mean normalization and its qualifications

At `0x79b6e0–0x79b6f0`, native mode 1 selects the reciprocal-count path and mode
2 selects a separate integration-slicing path. Ordinary mode-1 coefficient
construction at `0x79bf44–0x79bf84` is:

```
Q = 2^26 = 67108864
M = min(Q-1, floor((Q-1)/N + 1))
```

`0x79b904–0x79b90c` writes M to field ID `0xd2`, whose exact name is
`FRAME_AVERAGING_MULT_CONST_VALUE`, mask `0x03ffffff`. Field `0xce` contains the
requested frame count. After acquisition, `0x79bba0–0x79bbc4` reads actual count
`0xd4` and computes/stores a divisor `float(Q)/float(M)`. Thus the software
explicitly requests an approximately 1/N normalization rather than allowing
ordinary frame brightness to grow N-fold. `(sum of same-position sensor
samples)/N` is an appropriate conceptual model for the averaging behavior,
not an exact claim about every intermediate integer operation.

Important limits on that shorthand:

- The **26 bits describe the multiplier field**, not sensor ADC depth, saved
  IIQ bit depth, or internal accumulator width.
- Early stop can change the reciprocal using actual accumulated frames +1
  (`0x79c060–0x79c108`) before requesting final stop. The caller/UI's requested
  count and final accepted count need not be identical.
- A special native branch uses factor 4 instead of 1 and also adjusts
  `DIGITAL_GAIN_MULT` and `DIGITAL_GAIN_BLACK_MULT`
  (`0x79c2dc–0x79c35c`). Therefore the coefficient alone cannot be interpreted
  as final image exposure in all capture modes. We have not established the
  user-facing condition represented by native field `CM+0x24d8 == 4`.
- Mode 2 divides an integration interval into slices and uses M=Q-1; it is a
  separate native path and must not be generalized as normal UI Frame
  Averaging. This review does not determine every internal caller of mode 2.
- `FRAME_AVERAGING_CTRL_OFFSET` is a **one-bit control**, set differently by
  these branches. Its name is insufficient evidence that it means a numeric
  black level; no claim is made about its exact arithmetic meaning.
- The function is a native acquisition job. Its relation to a complete
  user-visible sequence and any additional outer batching is a separate
  state-machine question. Do not substitute its input N for every displayed
  UI count without following that caller.

## Buffers and pipeline ordering

At `0x79b3c8–0x79b488`, two DMA channels (7 and 8) receive the same address and
length. The address is an existing native buffer base plus a managed offset;
the reserved length is twice an estimated frame payload plus padding. If the
region would exceed the native capacity, the managed offset is reset before
binding. `0x781898` dispatches those channels to the frame-averaging read and
write DMA registers. Its diagnostics explicitly require circular buffers.

The controller also sets `IMG_PROC_CTRL_IMAGE_IN_MUX`, `BLACK_IN_MUX`, and
`CAL_OUT_MUX` through `0x7858e8` and reads native compression results at the end
(`0x79bcbc–0x79bccc`). This is native sensor/RAW acquisition and calibration
plumbing, before ordinary image development and JPEG export. The reviewed
path has no RGB rendering or image-registration loop.

The exact circular-buffer sample packing, Bayer phase, accumulator width,
and whether the intermediate representation is compressed are **not proven**
by this buffer-size calculation. A twice-payload reservation is not proof of
a 32-bit accumulator. No claim of a specific 16/24/32-bit internal format is
made.

## RAW bit depth and black-reference limits

The exact saved IIQ bit depth for every original FA capture mode is **not yet
established by this review**. There are separate original
`FrameAverageSensorCompression` and `FrameAverageFileCompression` settings;
it is not valid to infer saved bit depth from the current ordinary-shot format
icon, coefficient mask, or DMA allocation. A sample IIQ plus its capture mode,
or a complete trace through the output-format builder, is needed for that
more specific assertion.

The black-input mux and dedicated digital-black gain show that calibration
is integrated in the native hardware path. They do not establish when a dark
frame is taken or whether one is shared across the whole sequence. The sibling
sequence review corrects an old reverse-engineering label: Settings+0x828 is
ShutterMode, **not BlackControl**. This document does not reuse the incorrect
claim that the FA setup saves BlackControl at that address.

## Consequences that follow from averaging mathematics

For a fixed scene with independent zero-mean frame noise and unchanged
exposure, averaging N samples retains mean brightness and reduces the random
noise standard deviation by approximately sqrt(N). Four frames give about
half the random noise; 16 about one quarter. These are model predictions,
**not measured IQ4 results or promises about every noise source**. Fixed
pattern noise, correlated noise, clipping in each input exposure, motion and
temperature drift do not obey that simple improvement law. Frame averaging
does not by itself recover highlights already clipped in each exposure or
create sensor-shift spatial resolution.

## Verification boundary

Confirmed: exact unchanged input hash, native call and register identities,
normalization-coefficient instructions, DMA channel binding, actual-count
readback, and the distinction between accumulation and JPEG rendering.

Unconfirmed: FPGA RTL/bitstream arithmetic, final IIQ depth for all modes,
exact buffer packing, shutter dead time, alignment behavior, dark-reference
scheduling, runtime throughput, actual noise/dynamic-range gains and thermal
behavior. There has been no physical capture, sensor simulation, or new
firmware build for this read-only analysis.
