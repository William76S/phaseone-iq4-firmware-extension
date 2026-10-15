# Empty saving dialog during Always On shutdown

The user reported a brief `Saving 1 of 0` display when shutting down with Always
On selected. This correction removes that misleading display while the existing
callback cleanup finishes. It does not reduce or bypass required shutdown work.

The original shutdown function (`0x6b5028`) reads two unsaved counts into its own
stack at `+0x38` and `+0x3c`, then checks the original override. At the accepted
hardware-write callsite (`0x6b51dc`), the existing extension may still need to wait
for a capture-manager or interface Done callback to finish. Previously that
extension-only deferral always entered the original `UiShowPowerDownDialog=true`
branch (`0x6b5194`). The original dialog obtains a total of zero and formats the
first item as one (`0x53e3c0`), producing `Saving 1 of 0`.

The production assembly now checks those two original stack snapshots only when
its existing callback gate defers shutdown. Zero/zero returns through the exact
original epilogue at `0x6b5370`; nonzero retains the original saving-dialog branch.
The existing 100 ms manager retry, callback fence, thermal handling and signal
acknowledgment remain unchanged. Every retry re-enters the original count and
override checks. No image counts, RAW/JPEG files, Black Ref processing, or queued
work are altered or consumed.

`check_native_shutdown.py` compiles the production assembly and executes it
inside the hash-bound original shutdown instructions. `NATIVE_EVIDENCE.json`
records zero-count deferral for all three requests, both nonzero count positions,
nonzero override cases, original hardware-call arguments and cleanup/return,
callee-saved registers and stack preservation, and a late image publication
caught by the next original count check. Native DTO access, the unchanged C++
callback gate, hardware I/O, logging and thread joins are explicit service
doubles. This is an offline control-flow result, not a camera shutdown test or
RAW/JPEG pipeline test.

The existing runtime pin window `0x6b51e0` plus 408 bytes already covers the
original epilogue. `integration.json` supplies the one additional linker alias;
there are no new patched callsites or weakened original-byte checks. The existing
`test_shutdown_wrappers.py` also covers the bridge branches and argument ABI.
