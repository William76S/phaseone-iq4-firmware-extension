# Digital-format Live View

This module adds `Ratio Mask → Digital Zoom`: Native, 44×33, 135 and APS-C.
It uses 43.8×32.9, 36×24 and 23.5×15.6 mm against the IQ4 150MP's
53.4×40.0 mm image area. It changes the viewfinder only. The selection lives
in RAM and starts at Native after an application restart.

The native LV scale, pan and coordinate conversion remain in control. A
selected format fits within the available view bounds; ordinary zoom-in
remains possible, with pan constrained to that format. Zooming out stops at
the format fit. Opaque bands hide the area outside the selected format.
Ratio Mask, when enabled, is calculated inside it using its own opacity.
`Off / Native` disables only Ratio Mask; it does not reset Digital Zoom.
The existing mask icon's blue dot still means that Ratio Mask is enabled.

Both Ratio Mask entry routes own separate native submenu objects. They
share only the selected format. Titles and nontechnical labels follow the
camera's Chinese/English selection. Video temporarily uses its existing
full-frame LV path and resolution; it does not record this digital crop.

## Native integration

- `runtime.cpp` uses the existing UI queue, LV owner, scale setter and pan
  reconfiguration. There is no extra worker, frame copy, pixel resampler,
  sensor register write or saved-file hook.
- `pins.h` binds the original method entries and bounds virtual method.
  The thirteen caller replacements and original branch bytes are in
  `analysis/firmware/digital_zoom_132/HOOKS.json` and the production spec.
- `zoom.h` holds physical-format geometry and pan limits. `menu.inc` is
  compiled into the existing bilingual Ratio Mask menu object.
- `ratio_landscape_78/display.c` draws only into the validated LCD surface.
  `ratio_grid_77` binds native composition guides to the selected format.
- `f4_video_clean_77/resolution.cpp` restores the selected still-LV fit
  when the video mode's resolution is released.

Validation rejects foreign UI ownership, a retained/frozen frame, unknown
source geometry, unsupported transforms and unexpected original bytes.
The native 14204×10652 and 7102×5326 geometries are recognized. Unsupported
geometries are not assigned a guessed sensor size. A failed active switch
restores the previous scale, pan and choice when the native owner is still
valid; an unprovable rollback disables the added format overlay.

## Evidence and limits

`test_runtime.cpp` covers native-port ownership, mode switches, zoom/pan
limits, video bypass and rollback. The display and menu tests additionally
cover Off/zero-opacity independence, guide bounds and both navigators.
`analysis/firmware/digital_zoom_132/check_native.py` executes the original
ARM64 forward/inverse coordinate conversion and LV ROI selection with
explicitly mocked hardware services. This is not camera acceptance.

The native LV producer chooses its own preview resolution. Enlarging a
preview does not prove a sharper source stream. This implementation does
not crop IIQ data, JPEG output, stored previews or DE composites. In
particular `JPEG Crop → Follow Ratio Mask` still follows the mask ratio,
not the new physical-format rectangle. Actual cropped RAW remains a
separate investigation described in the accompanying evidence directory.
