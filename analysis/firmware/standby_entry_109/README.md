# Always On capture-tool entry guard

The user confirmed the 7.1.15 display fixes, then reported that opening Dual Exposure cancelled Always On. Frame Averaging was already inaccessible in that device state, but its upstream reason has not been established.

The shared Show adapter previously enforced only JPEG Only output. The native Dual dialog still has vtable `0xba2608`. After the existing dispatch hook at `0x4e12f8`, the manager calls its OnShow slot at `VT+0x170`. Dual OnShow writes sensor operation mode 3 and enables its capture group. The standby environment then correctly rejects that incompatible mode and cancels the selection. See [native windows](NATIVE_ENTRY.json) and [existing original checks](ORIGINAL_MODE_CHECK.json).

The adapter now refuses precisely the two native RAW tool dialogs before the original manager Show. It checks selected Always On, including its temporary LV pause, without changing that selection. A translated native message explains that Original is required. Warning construction requires the verified UI queue and existing byte pins; failure to display does not authorize entry. Short upper-left key or touch confirmation closes only the owned warning. Ordinary, unknown and Black Ref dialogs retain their original delegate and exception behavior.

The formal `capture_mode_output` host group adds 48 active/paused, output format, storage binding and language combinations, plus repeated entry, warning close, wrong queue, missing pins and Original restoration. It retains the existing 54 storage plans and worker-side JPEG Only tests. These are offline checks; actual camera entry, display and mechanical synchronization remain device tests.
