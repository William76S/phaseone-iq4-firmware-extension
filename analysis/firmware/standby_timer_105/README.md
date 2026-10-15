# The second shutter-seconds overlay

7.1.11 device feedback still showed changing seconds inside the ordinary
large shutter button while Always On was selected. The previous adapter only
intercepted `0x56e360`, which formats the capture control's elapsed text.

The native `UiBoolButton` draw has a separate, higher-priority path. If child
`+0x98` holds a numeric DTO, `0x54a678` reads milliseconds; `0x54a6bc` formats
`%ds` into a ten-byte stack buffer and `0x54a714` draws it over the static
shutter symbol. That branch then skips the control's elapsed-text overlay.
The original handler can restore this binding from control `+0x280` after
initial CaptureExposing setup. Therefore hiding only the elapsed member does
not cover all of the native shutter display.

The new exact-site formatter adapter preserves the original formatter and
its exceptions, verifies its original stack layout and reciprocal native
parent/child bindings, then filters only that stack text. The existing
elapsed adapter and this added numeric adapter share the runtime's separate
display policy: native state 1 requires ownership of an ordinary request or
body; state 2 additionally requires the pre-sync flag. Original/unowned,
actual later long exposure, Black Ref and real Delay Capture retain their
native display. No bound value, capture-state DTO, acquisition timer or sync
operation is changed. The old timer pin checks remain intact; twelve exact
original windows have been added for the separate path.

`check_native.py --write` generates the added pin header and records the
original ABI. `test_native_draw.py` compiles the current production ARM
adapter and executes the actual original `0x549f24` draw branch. Its eight
cases record text submitted to the native drawing service. The unpatched
branch draws `17s` without ever entering the old elapsed formatter; the new
filter hides approved text and preserves foreign controls, Delay, Black Ref
and later long exposure. Numeric DTO, UI elapsed member and native seconds
counter remain unchanged by the new path.

Graphics/font/OS and ownership services are explicit doubles. This verifies
the overlooked native software path, not the device's precise runtime state
or current screen appearance. The new firmware still needs device testing.
