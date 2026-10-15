# Delay Capture shortcut stays visible for custom seconds

The capture-screen Delay Capture shortcut is a native enum image button. Its
original property metadata defines 0, 1, 2, 3, 4 and 8 seconds. The button converts
the current value to that enum's index, reads its label ID, then looks up an image
in the shared icon table. A custom value such as 20 seconds has no enum index. The
native lookup falls back to the property's general ID, `0x382`, which is absent
from the shared table. The resulting image ID is zero. The invisible button still
receives touch events because its widget and input subscription were never hidden.

This change wraps only the exact Delay Capture shortcut constructor call. The
original constructor runs first, preserving its native widget, property binding,
child image and input behavior. After checking their identities and original
metadata/table, the extension gives that widget a private immutable icon map.
It contains all 21 original mappings plus `0x382 → 0x55d`, the original enabled
Delay icon. The original Off enum still resolves to `0x55e`. The native image
refresh then updates the shortcut before its constructor returns. Later native
setting notifications reuse this same private map.

No delay value, enum metadata, shared map, capture state, RAW input, timer or touch
handler is changed. The existing short/long press editor behavior is retained.
Unknown widget/property/map identities and mismatched original bytes retain the
original map. The full native enum constructor window is retained. Its existing
Manual WB initialization BL at `0x4b81f4` may be original or point to the exact
linked `iq4_manual_wb_icon_init_84`; no other destination, opcode or neighbouring
change is permitted. This shared call still performs native icon refresh for a
Delay property.

## Reproduction

From the repository root:

```sh
python3 analysis/firmware/delay_shortcut_icon_108/generate_pins.py
build/native-audit-env/bin/python analysis/firmware/delay_shortcut_icon_108/check_native.py
```

`integration.json` records one additional BL call replacement at `0x56414c`,
original bytes `e04ffd97`, and one newly compiled source object. The constructor
ABI is control, width, height, image collection, UI client, property DTO and icon
map in `x0 / w1 / w2 / x3 / x4 / x5 / x6` respectively. Eleven exact original
windows include the call context, native constructors/enum refresh, metadata
accessors and complete shared icon table.

`NATIVE_EXECUTION.json` contains 19 offline cases. It executes the actual native
callsite and enum/image construction, current-value-to-index conversion, enum
label and fallback selection, icon-map lookup and production ARM adapter. The
original 20-second and 5-second cases produce image ID zero; with the new adapter,
all retained native values and custom values select the correct Off/On icon.
Foreign map/DTO and a deliberate self-read byte mismatch retain the original map.
The constructor's seven argument identities, input RAW value and property binding
are checked explicitly. The existing Manual WB BL is linked to an explicit service
alias that forwards this non-WB property to original refresh. Wrong branch target,
B in place of BL and neighbouring changes are injected after native construction
but before the production pin check, and reject the private map.

Image assignment is observed, not rendered pixels. Generic widget construction,
property subscriptions, RTTI, RAW property locking, logging and OS self-read are
explicit service doubles; WB glyph and picker logic are outside this proof. The
host C++ fixture additionally checks every whole
second from 0 through 30, every retained icon mapping, original exceptions and
bad identities/pins. These results do not replace camera display acceptance.
