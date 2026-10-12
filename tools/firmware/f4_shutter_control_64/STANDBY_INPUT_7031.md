# Always On: human shutter input isolation

The 7.0.31 change prevents a user press of the rear-screen capture button from starting a second native capture while Always On is selected. It reuses the existing UI adapters; it does not filter the general `RemoteCapture` setter or its notifications. The standby worker's requests, native completion/reset writes and mechanical PC-sync snapshots retain their original paths.

## Native evidence

All addresses refer to unchanged P1Linux 6.03.21 User SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.

- `0x54AB98` and `0x54AC24` are the native BoolButton down/up virtual methods. Each first delegates to the original base method (including visual pressed state), then calls the button's bound Bool setter. Existing hooks at `0x54AC10` and `0x54AC98` intercept only those final user-input setter calls.
- BoolButton vtable `0xBA6EF8` has slot `+0xE8 = 0x458CB4` (reads the native pressed byte), `+0xF0 = 0x54AB98` and `+0xF8 = 0x54AC24`. Its target DTO is `button+0x90`; native `0x563230` supplies that binding.
- The shared capture control constructor `0x56D590` receives the target in `x6`, creates this BoolButton, and binds it through `0x56D79C -> 0x563230`. The LV call at `0x519170` supplies LV's `+0x308` reference to LiveViewData `+0xE0`. Other ordinary capture-page calls at `0x53FDFC`, `0x542E08`, `0x561F7C` and `0x565E90` supply that group's `+0xE0` directly. The new guard therefore validates the button/DTO/group identity without requiring the LV page to be current.
- Not every use of the shared control is an ordinary capture. Calls at `0x533C60` and `0x536FAC` bind other tool-specific targets. These do not match the LiveViewData `0xBD5758` plus `0xE0` identity and are not broadly intercepted.
- The existing physical XT forwarding hook `0x8F8D30` receives `XtBodyEventGroup` (`0xBC4218`) `XtCaptureButton` at `+0x7E8`. Native construction `0x5D15D0` names that property; `I+0x8C0` subscribes to its event at `+0x7F0`. The handler checks the actual button and tool-use state before forwarding `RemoteCapture=true`. This is a software button event, not mechanical PC-sync.

Only `mode == 1` consumes a new matching human capture press. The matching release is consumed even if the user returns to Original in between. A release belonging to a previously forwarded Original press remains native. Every fresh press checks the current mode, so a missing release during page navigation cannot leave a permanent bypass. Existing recording-owned press/release pairs remain owned by the recording adapter; an Always On press does not start recording.

## Pins and reproduction

The original 65 module windows are preserved. Four additive windows are copied byte-for-byte from the bound original User using its ELF64 `PT_LOAD` virtual-address mapping:

| Address | Bytes | Purpose |
| --- | ---: | --- |
| `0x53FDAC` | 84 | Ordinary capture page `x6 = group + 0xE0` through capture-control constructor call |
| `0x542DB0` | 92 | Same binding in another original capture page |
| `0x561F28` | 88 | Same binding in another original capture page |
| `0x565E40` | 88 | Same binding in another original capture page |

To regenerate these additions, verify the original SHA-256 above, read each range from the corresponding `PT_LOAD` file offset (`p_offset + VA - p_vaddr`), and append arrays `F4ShutterBytes62_65` through `_68` and their entries to `pins.h`. No instruction bytes are synthesized. The existing disassembly reader `analysis/firmware/manual_white_balance/backend/disasm_local.py` exposes this exact `span(VA, size)` mapping and checks the original input hash. `build/STANDBY_SHUTTER_7031_STATIC.json` records the source hashes, added bytes and comparison results. All 69 windows match both stock and the preceding 7.0.30 linked User; the new 7.0.31 final linked bytes must also be checked during the release build.

The focused native-boundary fixture is `test_shutter.cpp`. It passes 41 cases including no-current-LV main-page capture, both mode transitions between edges, missing releases, unrelated Bool controls, failed identities, recording ownership and XT forwarding. Its native getters and input callbacks are modeled boundaries, not hardware execution.

## Limits

The silver rear-key dispatch chain into the shared BoolButton methods has not been independently closed in this audit; do not claim its complete hardware coverage from the UI fixture. The existing XT software button is statically identified. IQP host Capture commands take another native route and are not filtered here. Mechanical synchronization and any user-visible disabled appearance require separate validation; this change consumes input and does not recolor or disable the native widget.
