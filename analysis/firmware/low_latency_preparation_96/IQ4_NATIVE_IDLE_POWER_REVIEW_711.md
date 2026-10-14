# Always On: native idle power and readiness review

This is a static review of the original IQ4 User application, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
It responds to the 7.1 observation that an initial mechanical trigger starts the
10-second preparation sequence, subsequent triggers work, and idle time can make
the initial preparation necessary again while Always On stays selected.
No device was accessed. These contracts do not prove the cause of the observed
roughly one-minute interval or validate a new firmware fix.

The companion [instruction windows](IQ4_NATIVE_IDLE_POWER_711.json) retain exact
addresses, original bytes, bounded window hashes and disassembly. They are an
audit snapshot, not a replacement for current runtime/build tests.

## There is no identified 60-second capture timeout here

The literal 60000 at `0x74bea8` passed to timer start `0x715948` at `0x74beac`
belongs to **LogAndTraceToFileSystemEventHandler**. The owning source string is
at `0xc34d00`, RTTI at `0xc34dc8`, and vtable at `0xc34d98`.
It is a trace-to-storage flush timer. Do not alter it for capture standby.

CaptureManager also has a distinct sensor-power timer at `CM+0x1940`:

- Prepare `0x79ca50` stops that timer, then checks `CM+0x8116`; only a false flag
  runs sensor power preparation `0x79c950`.
- Delayed release `0x79ca98` starts this timer for **1000 ms**, not 60 seconds.
- Timer dispatch `0x79cf1c` stops it, calls PL control `0x782228(true)` and sensor
  power `0x79c748(false)`, then clears `CM+0x8116`.
- Completion `0x79d128..0x79d134` starts this same 1000 ms timer on one branch.
- Capture preparation and this timer dispatch run through the same CM callback.
  An owned capture plan still executing in that callback does not itself permit
  the callback's queued timer handler to run concurrently.

Globally removing either timer is unsupported. A disappeared or never acquired
owned capture transaction remains a separate explanation from mandatory sleep.

## Working power has an ownership API

There is another native lifecycle independent of screen illumination:
`IQ4PowerManager` transitions **Working / Idle**, acquires PL and GTH power when
working, and releases them when idle (subject to HDMI use for some resources).

`DigitalBackManager+0x268` is positively bound to its Working API:

1. `0x418fe0..0x419000` allocates 0x3b8 bytes and constructs
   `AsynchronousWithTimerDeviceRequestApi` at `0x8cc638`, with the name
   `Working` at `0x9f3fd8`; saves the object in the main frame at `+0x1ef8`.
2. `0x425d24/0x425d80` passes it in the derived manager constructor's stack
   argument `+0xf8`.
3. `0x6b45ac..0x6b45b0` passes it to the base constructor at `+0x78`.
4. `0x6b1a84..0x6b1a8c` stores it at manager `+0x268`.
5. `0x6b1afc..0x6b1b1c` registers the native `DbManager` client and stores its
   identifier at manager `+0x270`.

Native capture start `0x6b2efc` requests this API using blocking request
`0x8ca888` with a 1000 ms wait, at `0x6b2f44`. End/abort `0x6b2f84` releases the
native client through `0x8ca708` at `0x6b2ffc`. A longer-lived extension must use
its own client rather than borrow `+0x270`: otherwise native end would clear the
extension's supposed ownership as well.

The operation-settings constructor `0x5ed5e8` sets `WorkingTime` to **10000 ms**
at `0x5ed634`; power-manager propagation `0x8ce51c..0x8ce550` updates the API via
`0x8cc768`. The device's current saved value has not been read. This is a grace
period after the final external client releases, not proof of the user's
approximately one-minute symptom.

### Specific ownership contract

| Interface | Native address / field | Contract |
| --- | --- | --- |
| API identity | vtable `0xdb6a20`; name pointer `API+0x68` | Verify exact Working object before use. |
| Register | `0x8ca3ec(API, static_name)` | First free slot among 32 names; **returns 0 on exhaustion**, so validate the returned slot's pointer matches the extension name. |
| Name table | `API+0x70 + 8*client` | Keep name storage alive for the API lifetime; register once per bound object. |
| Async request | `0x8ca598(API, client)` | Adds the client's bit and publishes requested state. Return is underlying actual state, **not** a success/error code. |
| Blocking request | `0x8ca888(API, client, timeout_ms)` | Native manager uses this for immediate capture preparation; timeout result equals 1 in the manager's check. |
| Release | `0x8ca708(API, client)` | Clears only that client's bit. |
| Client mask | `API+0x17c` | One bit per client. Use native functions to mutate it. |
| Shutdown | `API+0x178` | Request/release reject operation during shutdown; prevent re-acquisition. |

Asynchronous request `0x8cc810` calls base `0x8cae94`, adds the internal timer
client and stops its idle timer. Release `0x8cc874` starts the configured grace
period only when the remaining mask equals the internal timer client's bit.
Timer callback `0x8ccb40` releases that timer client. Thus a valid independent
extension client held across rearm gaps prevents this ordinary idle transition
without modifying the global timeout or claiming other clients' ownership.

A narrow candidate integration is to acquire a dedicated Working client on
Always On admission before starting the capture transaction, retain it during
capture/rearm, and release it after owned native cleanup has completed on
Original/cancel/conflicting mode/shutdown. Do not release merely because the UI
mode bit changed while the owned native capture is still active. Do not bypass
thermal, storage, Black Ref or native shutdown gates. This only addresses the
power lifetime: it cannot substitute for successful sensor/trigger preparation.

## Readiness does not prove power or armed hardware

Initial `DigitalBackManager+0x274` readiness is computed at
`0x6b1f38..0x6b1fa8` as `CamIf/CM ready && Storage ready`. The rejection log at
`0xc069a0` identifies the two fields as manager `+0x1f8` and `+0x208`.
Event handling `0x6b27bc..0x6b285c` allows an additional existing capture
condition at `+0x1e8`; `0x6b2970..0x6b29c4` applies BlockCapture when not already
mid-capture. Do not replace this logic with an extension mode flag.

The CamIf/CM source is `XfCameraInterface+0x290`, named CameraReadyEvent (getter
`0x430778`). For the technology-camera branch, `0x8fa1ac..0x8fa2e0` copies
CaptureManager Ready at `CM+0x7e8` (getter `0x8fb584`). Types 1/2 add another gate.
This chain does **not** directly inspect Working operational state or sensor
power flag `CM+0x8116`.

Consequently there is no demonstrated circular dependency in which DbReady
requires Working but Working is requested only after DbReady. Such a claim
needs further evidence. Equally, a selected Always On mode plus Ready=true is
not evidence that hardware preparation has succeeded. Diagnostics should
separate extension admission, owned capture stage, Working ownership and actual
native trigger/power state instead of reporting all as simply ready.
