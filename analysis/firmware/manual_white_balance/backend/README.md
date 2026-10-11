# Native instance, setter, queue and persistence closure

This directory records bounded static evidence and synthetic host checks for
the unchanged 6.03.21 User input. `HOST_BACKEND.json` binds its identity, finite
native windows, three constructor call contracts, object offsets, queue owner,
default RGB initialization and current source hashes. No device was accessed.

The 7.0.12 review found an independently reproducible binding error. Enum DTO
constructor `0x597e08` stores metadata at DTO+0x10, count at DTO+0x18, and ID
at DTO+0x1c. The nested WB enum begins at U+8, so its ID is U+0x24. The prior
backend checked U+0x18, which contains metadata `0xf51fb8`, against ID107.
The corrected host fixture represents the full relevant native DTO prefixes,
including metadata and count, and the exact old backend now deterministically
fails its first valid read. RGB DTO constructor `0x598234` has a different ID
offset, +0x10; its original gate was already correct. The current checker pins
both constructors and records every member/label/raw bridge instruction.

`REGRESSION_7.0.12.json` retains the prior source hash and expected fixture
failure. `LINKED_RUNTIME_PIN_7.0.12.json` compares all current 54 backend byte
windows and 29 conversion words to the linked 7.0.12 ELF without adjusting any
patched byte. All match; backend/conversion pins do not self-reject an installed
hook. The separate UI module's overlapping pin caused the absent row/icon and
is outside this backend finding.

The implementation and public ABI are documented in
[README_backend.md](../../../../tools/firmware/manual_white_balance_84/README_backend.md).
The reproducible checker is
[check_backend.py](../../../../tools/firmware/manual_white_balance_84/check_backend.py).

The most consequential static finding is the notification boundary. WbCustomHandler
ctor `0x6a8734` receives the queue stored at startup `sp+0x1760`. Startup
`0x41c074` constructs that queue through `0x70ff38` with the stock
`SettingsHandlers` name at `0x9f4918`, and `0x41c078` stores its pointer.
Handler subscriptions call `0x70fed8 -> 0x710060`, creating native listeners
whose VT `0xc23c90` notification slot is `0x710820`. That method always calls
`0x713c6c` to enqueue, so enum/current setter return does not imply handler
completion. The backend posts one transaction to that same queue rather than
assuming UI-thread setter operations are synchronous.

The typed getters/setters and the saved Custom3 property are original objects.
Persistence registration is `0x6a60c4` for mode key 8 and `0x6a6148` for
Custom3 key 11. Storage's callback route reaches `0x718178`, native limiter
`0x718468` and driver VT +0x50. Neither this static path nor successful RAM
readback proves current-device storage success. LVAccess stores the shared
enum/current WB objects, but immediate LV color, JPEG and IIQ metadata effects
remain device-acceptance work outside this offline session.

`disasm_local.py` is a narrow local-window inspection aid. The production
checker enforces identity before extracting any proof; it does not publish the
stock application or calibration tables.
