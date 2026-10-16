# Native admission and lifetime guard

All addresses refer to the original `P1Linux_6.03.21.bin`, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
This is original-binary analysis and host verification; no camera was accessed.
The application is not available as original source.

## Two early hooks

| Original VA | Original instruction | Replacement symbol |
| --- | --- | --- |
| `0x8ca6cc` | `60003fd6`, `blr x3` | `iq4_dvfs_native_request_117` |
| `0x8ca9cc` | `80003fd6`, `blr x4` | `iq4_dvfs_native_request_wait_117` |

The existing `x3`/`x4` is already the final callback argument. These C++ functions
need no assembly argument shuffle. They retain all 64-bit arguments and the
original callback result, and balance `Iq4DvfsWork117` through exceptions. Every
native resource dispatch gets the performance scope, not only a recognized
capture class. The client bit is published at `0x8ca6a8` / `0x8ca99c` before the
hook, and actual native requested-state dispatch occurs inside the scope.

The controller and hook must use the same frequency-I/O gate. If an acquire
publishes its mask after the worker's final idle read, its callback still waits
for synchronous restore before executing. A restore failure disables subsequent
downshifts but must not suppress, replace or fabricate the original work result.
The restore-failure path cannot promise that a failed sysfs operation restored
the hardware.

`native_idle` requires the exact linked BL at both sites before authorizing any
downshift. Its own layout pins are version-bound. The shared comparison helper
additionally accepts untouched stock instructions for existing consumers; that
compatibility is not sufficient to authorize DVFS.

## Resource state and initial discovery

| Resource | Exact vtable / name pointer | Owner mask | Requested / actual state |
| --- | --- | --- | --- |
| Working | `db6a20` / `9f3fd8` | `+17c` | u32 `+240` / u32 `+320` |
| PL | `db6628` / `9f3fd0` | `+17c` | u32 `+240` / u32 `+320` |
| PL_MGT_EN (GTH) | `db6e20` / `9f4df8` | `+17c` | byte `+2a0` / u32 `+29c` |

All three must be known, of the exact type, have zero owner mask, requested and
actual state, and zero shutdown byte `+178`, in two agreeing observations.
Unknown clients count as busy. Unreadable memory, changing identity, missing
objects and failed pins forbid downshift. No native resource lock or callback is
used by the idle reader: the asynchronous acquire already holds that resource's
mutex, so acquiring it under the frequency-I/O gate would invert lock order.

Working and PL start with an initial owner, so waiting only for a later acquire
would leave an otherwise idle system unbound. The reader traverses the original
DeviceRequest list, head `41fc5e8`, tail `41fc5f0`, link `API+170`, bounded to 128
distinct nodes. It validates stable endpoints, stable links, exact identities,
unique matches and the terminal tail before publishing the three bindings. This
uses the same original list already used by the card resource bridge. The
ordinary wrappers can also bind exact identities while the policy is disabled.

## Concrete work lifetimes

The recorded instruction windows and original names are in
[NATIVE_LIFECYCLE.json](NATIVE_LIFECYCLE.json).

| Work | Proven native lifetime / additional scope |
| --- | --- |
| Ordinary manager capture | `DigitalBackManager+268` owns Working, client `+270`. `6b2f44` requests it before capture; `6b2ffc` releases at native end/abort. Working's internal timer owner remains until its configured grace expires (`8cc810..8cc968`, expiry `8ccb40`). This does not alone prove every later processing task is finished. |
| XF hardware request | `XfWorkingRequestEventHandler` (`46928c`) registers client name `XF`. Handler `4693dc` acquires Working; after its original actual-state wait succeeds, `469428` publishes ready. Request deassertion calls release at `469468`. The native acquire wrappers cover this path independently of ordinary manager capture. |
| RAW compression | Common body `799b78` installs a `CM+14f0` observer at `79a050..79a060`; constructor names it `DoneCompression` (`798f60..798f74`, literal `d73c80`). Original wait is `79a15c`; it remains inside the capture-plan callback. Native stage 2 deliberately skips that wait. The complete plan scope preserves this branch rather than treating one wait or a CPU sample as completion. |
| Independent and appended Black Ref | Native class 5 plan is `[8,3,9,0]`; an ordinary body's nonzero return appends `[8,5,9]`. Both execute inside `79c3c8` called from `79cb08`. `iq4_standby_capture_plan_96` holds performance before its owned/unowned decision and through the entire original plan, its stages, waits and internal cleanup. Original mode, unknown classes and every Black Ref class are delegated within this scope. Earlier preparation is protected by the native resource acquire hooks; later asynchronous extension work requires its own scope. |
| Frame Averaging / Dual EXP | The FA branch `79c52c -> 79b2d8` is inside the same original plan dispatch. Dual EXP and other native stage selection remain untouched. The complete plan scope surrounds original `79c3c8`, not only the ordinary-stage hook. |
| LV | `LiveViewAccess` (`6b56ec`) holds PL at `+98` and GTH at `+a0`, with dedicated clients `+a8/+ac`. Start requests at `6b5be4` / `6b5c04`. Stop waits for `CM+710` (getter `42fb08`) to become false at `6b5fbc..6b6004`, then releases at `6b6020` / `6b603c`. Other stop branches retain these owners. |
| XF completion / LV resume | `8f7944..8f7a88` can call `79d830` outside the CM queue. The LV resource owners above persist while the session remains active. Any new extension completion work must retain its own scope. |
| HDMI / PC tether / extensions | Working and the actual PL/GTH requested/actual states are checked without filtering by client name, so HDMI's native retained resources count as busy. JPEG, tether, replay, rendering and other extension work additionally require the controller's explicit scopes/diagnostic admission; native resource ownership alone is not a proof of all CPU-only tasks. |

This closes the specifically identified early native request gap and keeps
resource power-down transitions busy until actual state reaches off. It does
not constitute exhaustive analysis of every original worker, hardware capture
timing, RAW image quality, or acceptance of the new frequency policy on a camera.

The outer `iq4_capture_manager_event_79` is intentionally not given an
unconditional performance scope. It also dispatches idle and deferred events;
boosting each notification could continually restart idle dwell. The existing
plan hook at `79cd94` is reached only after the original CM capture decision.
The standby host fixture verifies 100 idle CM notifications cause no enter,
all tested Original/owned plan classifications enter before the native plan,
and both plan and body exceptions leave the scope. The scope acquires no new
native mutex; its original caller may already hold the CM/resource mutex.
Consequently the idle reader never calls a native locking getter under the
controller's frequency-I/O gate.

## Exact overlap compatibility

The source-table scan found five existing windows spanning the new instructions:

| Consumer | Pin windows |
| --- | --- |
| JPEG storage runtime, `StockHalfStockPins57` | `8ca598:368`, `8ca888:424` |
| JPEG pair delete, `JpegPairBytes61_61` | `8ca9c8:64` |
| Card/recording bridge, `f3_signatures05` | `8ca598:368`, `8ca888:368` |

`native_overlap_test.py` parses these actual tables, verifies their original
bytes against the SHA-bound ELF, then executes the production comparator with
the exact replacement branches. Every other individual byte mutation is
rejected. No entire window is ignored or weakened. Existing host consumers
retain original-byte comparison under `IQ4_STOCK_JPEG_TEST`,
`IQ4_JPEG_PAIR_TEST`, and `IQ4_CARD_HOST_TEST117` respectively.
The new native module also has its own two overlapping pin windows. The
XQD-format pins begin after `8ca9cc` and do not require compatibility changes.

## Reproduction

`python3 tools/firmware/power_policy_117/native_generate.py --check` verifies the
generated production pins against the unchanged original ELF. C++ host tests
are `native.cpp + native_test.cpp` with `IQ4_DVFS_NATIVE_HOST117`; they test
unbound/busy/changing/unreadable states, registry startup/cycle/wrong-tail cases,
missing hooks, 64-bit callbacks, native exceptions and exact compatibility.

`python3 tools/firmware/power_policy_117/native_overlap_test.py` writes
[NATIVE_OVERLAP_TEST.json](NATIVE_OVERLAP_TEST.json).

`build/native-audit-env/bin/python -B tools/firmware/power_policy_117/native_audit_test.py`
executes eight original AArch64 acquisition/shutdown cases with explicit mutex,
log and callback substitutes; [NATIVE_ABI_TEST.json](NATIVE_ABI_TEST.json) binds
the original and the test source hashes. On this macOS host, sandboxed Unicorn
memory mapping raised SIGILL; the exact same local-only command passed with
the approved sandbox override. This is not a camera execution result.

`build/native-audit-env/bin/python tools/firmware/power_policy_117/native_lifecycle_evidence.py`
regenerates the 20 static lifecycle windows; it does not modify production pins.
