# Capture-screen Delay Capture shortcut

The numeric Delay Capture editor previously worked through Camera settings but
the direct capture-screen shortcut showed only a title and an empty content area.
Both paths reference the same Delay Capture property; they do not open it in the
same way.

The ordinary settings navigator calls the selected leaf's activation callback.
The extension replaces this callback with the numeric editor and deliberately
provides no enum children. The capture-screen control instead binds that leaf to
its own embedded enum dialog and calls `Show` directly. This bypasses activation
and therefore displayed an empty enum page.

The two exact native shortcut `Show` calls now redirect to the same reusable
numeric editor when the dialog, navigator, manager and retained root leaf all
match their checked identities. The native leaf, property binding, ownership and
setting notifications are unchanged. Other native dialogs and unmodified leaves
retain their original `Show`. Unavailable settings do not open the intentionally
empty enum page or write stale values.

## Reproduction and verification

`NATIVE_CONTRACT.json` records the untouched original instruction identities and
two call replacements: `0x5651cc` (`3ff0fd97`) and `0x565290` (`0ef0fd97`) both
originally call `0x4e12c8`. The replacement ABI is `void(void *dialog)` in `x0`.
There are five additional checked instruction windows; no extra production object
is required.

Run the pin generator from the project root:

```sh
python3 tools/firmware/delay_capture_98/generate_shortcut_pins_105.py
```

`check_native_shortcut.py` executes the original short-tap and long-press event
branches, native enum-dialog binding and navigator-root store using Unicorn. It
proves that both routes bind the expected leaf and directly show the embedded
dialog with **zero leaf activation calls**. Peripheral service accessors, repaint
and actual display are mocked and described in `NATIVE_EXECUTION.json`.

```sh
build/native-audit-env/bin/python analysis/firmware/delay_shortcut_105/check_native_shortcut.py
```

The existing `delay_capture_ui` host group now reproduces the old direct shortcut
as a childless enum page and checks the redirected numeric editor. It also covers
shared reopen state, draft changes versus Apply, closing without Apply, Chinese
labels, duplicate input, factory fallback, invalid property/binding and every
hook-target mismatch. The new ABI instruction windows fail closed.

These are offline/native-instruction and host-control results. They do not prove
the camera's screen layout, physical-key behavior or persistent acceptance.
