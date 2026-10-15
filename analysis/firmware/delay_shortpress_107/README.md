# Delay Capture shortcut opens the editor without changing the setting

The native capture-screen Delay Capture shortcut has two distinct interactions.
A long press opens its settings. A short press first checks whether the property
is disabled, then either clears a nonzero delay or restores the control's previous
value from its private cache. It reaches the settings page only when both the
current delay and the cache are zero. Redirecting the settings page alone therefore
could not change the native short-press toggle behavior.

The extension replaces the disabled-check call **at this short-press site only**.
It executes the original disabled predicate first. For an enabled property whose
exact DTO belongs to one of the retained Delay Capture menu leaves, on the owning
UI thread, it opens the shared numeric editor and consumes this shortcut event
before the native value getter, clear or cached restore runs. It does not change
the disabled property, configured seconds, cache or menu ownership. A disabled or
unrecognized property keeps the native result and behavior. Failure to open an
owned editor is consumed rather than clearing the existing delay.

The previous long-press/direct-page redirect remains installed. Both interactions
use the same numeric draft and explicit Apply action; closing without Apply keeps
the saved seconds.

## Reproduce offline checks

Run from the repository root:

```sh
python3 analysis/firmware/delay_shortpress_107/generate_pins.py
build/native-audit-env/bin/python analysis/firmware/delay_shortpress_107/check_native.py
```

The pin generator verifies the original User hash and exact hook instruction,
then regenerates seven context/accessor windows. `integration.json` describes the
single additional call replacement, its ABI and required symbol. It adds no
production object.

`NATIVE_EXECUTION.json` records nine cases with the actual original ARM event
handler, disabled predicate and navigator-root binding plus a freshly compiled
production ARM UI adapter. The previous behavior is reproduced: a nine-second
delay becomes zero; a zero-second delay with a nine-second cache becomes nine.
With the new call replacement both cases open the numeric editor and perform no
property writes. The remaining cases cover zero/thirty seconds, long press,
foreign identity and a genuinely disabled property.

Native-control construction/display, backend access and OS services are explicit
emulator doubles. The C++ host group additionally checks repeated taps, unapplied
drafts, allocation/binding failure, original exceptions and every hook mismatch.
These results are offline evidence; actual camera interaction and persistence
still require a firmware test.
