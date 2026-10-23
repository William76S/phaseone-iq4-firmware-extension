# Physical-format LV crop: evidence and next RAW boundary

Input: stock `P1Linux_6.03.21.bin`, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.

The selected format is a centered rectangle in the native full-image
coordinate domain. `check_native.py` runs the original forward mapper at
`0x51f50c`, inverse mapper at `0x51f338` and pan/ROI selection at `0x51e3d4`.
The real hardware calls are mocked and listed in `NATIVE_MAPPING.json`.
All three format boundaries fit and center within rounding error, and the
screen center maps back to the sensor center. This verifies selected
instructions offline, not successful sensor acquisition.

`HOOKS.json` contains seven original scale calls to `0x520814`, five pan
calls to `0x51e3d4` and one initial-offset call to `0x4c4a10`. The extension
changes those LV callers, not capture configuration. The linked build
checks the exact original branch bytes and new targets. Runtime method
entry checks are in the module's `pins.h`.

## Cropped RAW is not yet connected

The stock binary does contain `SensorCropTop` and `SensorCropLength`, so
it would be incorrect to conclude that native sensor cropping does not
exist. Their property constructors are at `0x57f6fc..0x57f740`, at offsets
`0x3c00` and `0x3ce0` of that configuration owner, respectively. Native
numeric UI items at `0x59654c..0x5965b8` bind those properties to labels
`0x48d/0x48e` with 0..65535 range and step 2.

In the acquisition preparation block `0x795378..0x79548c`, native code
rounds the length up to an even value, compares it with the native sensor
extent and, when accepted, passes an even top and length to a device
virtual method. One sampling mode doubles the top before that call.
`0x7a0094..0x7a00e8` also uses the length for a duration calculation. These
are acquisition controls, not a proven arbitrary rectangular IIQ writer.

The next stage must establish horizontal crop/line stride, active-area and
black-row coordinates, compression dimensions, IIQ metadata and embedded
previews as one contract. Black Ref, Dual EXP and frame averaging need the
same sampling/origin contract; neither the property names nor FPGA register
names establish that. No such properties or registers are changed in this
LV test build. No cropped-size RAW or derived cropped JPEG is claimed.

## Device checks

1. Open Ratio Mask from its existing long-press shortcut, select Off /
   Native, then select each Digital Zoom format. Check fit and centering.
2. Enable Ratio Mask and composition guides, then pan/zoom and return to
   fit. The mask and guides should follow the selected format.
3. Check the same menu via Live View Settings and both UI languages.
4. Return to Native, then enter/leave video mode. Verify the video uses
   its selected existing resolution and still-LV returns to its format.
5. Compare the saved still image with the viewfinder: this stage keeps
   the full original capture. Do not treat the viewfinder rectangle as a
   promise that the saved file has been cropped.

No camera connection or device write was performed during this work.
