# Native RAW handoff as a standby completion receipt

Offline static review, 2026-10-12. Input: original `P1Linux_6.03.21.bin`, 11,874,544 bytes, SHA-256 `9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`. Addresses are ELF virtual addresses. No camera, SDK, firmware deployment or original-binary modification was involved.

## Recommended existing boundary

Reuse the existing `0x79D300 -> 0x8C58E8` RAW enqueue hook, whose thunk supplies the capture manager from `x19` as argument 3. Existing arguments are `x0=CM->pool` (`CM+0x2090`) and `x1=CM->node` (`CM+0x2098`). Original call bytes are `7aa10494`.

The linked `tools/firmware/jpeg_only_retire_75/receipt.cpp` already freezes an ordinary capture identity before this call. Its double-read classifier requires matching CM/pool/node identities, nonproduction mode, compare-test zero, native abort false, first/calibration false, black class `<=4`, and matching capture number and class in the copied RAW metadata. Standby's earlier outer-stage guard remains narrower (`<=3`, ordinary plan and external mechanical ownership); this RAW classifier alone must not broaden that eligibility.

The strongest additive receipt is **ordinary classification passed AND native queue push returned true**, followed by the matching native Done dispatch. Store only the frozen identity/number and owned generation; never inspect a node after enqueue returns, because its consumer can already run. No new hook is required. The existing double-exposure notification before enqueue explicitly means admission only and is too early for this receipt.

## Native push returns a real boolean

The extension previously declared `iq4_new_raw_original_enqueue_55` as `void`, but the original machine code returns an actual boolean in `w0`:

1. `0x8C58E8` calls `0x8C709C(pool+0x98, node+0x78)` at `0x8C5910`, then executes only `nop; ldp x29,x30; ret`. It preserves `w0`.
2. `0x8C709C` locks the queue and calls intrusive push `0x8C7804` at `0x8C70DC`. It saves the low-byte result, conditionally notifies listeners, unlocks, and explicitly restores `w0` from the saved result at `0x8C7188`.
3. `0x8C7804` returns false for a NULL link or a link with non-NULL next pointer (`0x8C7814–0x8C7884`). Successful list insertion ends with `mov w0,#1` at `0x8C78E4`.

Therefore normal return alone is insufficient. The linked source and host stub now both declare an unsigned result; the wrapper captures it and notifies standby only when it is exactly 1 and the earlier classifier passed. Native arguments, call count, exceptions, and the outward wrapper ABI are preserved. The native call site itself ignores `w0`, so observing this result requires no native behavior change. An exception or false return produces no success receipt.

Implemented integration contract, with the stateful implementation owned by the standby runtime:

```cpp
// Values frozen before the original queue call; no post-enqueue node reads.
unsigned queued = iq4_new_raw_original_enqueue_55(pool, node);
if (de_admitted && queued == 1u)
    iq4_standby_raw_queued_96(uintptr_t(cm), de_number);
```

The callback must itself verify the active owned CM/generation, successful matching DoneFlushing phase, and native plan-return phase. It must not revive an invalidated generation or treat a foreign capture as owned. This observation proves native RAW queue handoff, **not card storage or JPEG publication success**.

The additive callback is outside the receipt lock and outside the original-queue exception handler. Callback exceptions are swallowed without invalidating a successful native handoff or changing existing RAW/DE receipt semantics. Existing JPEG policy admission remains unchanged even on a false native push; this change observes success only for standby and does not redesign that older lifecycle.

Focused host regression `jpeg_receipt_retry` passed with 78 groups using the current manifest's `-O2 -Wall -Wextra -Werror -UNDEBUG -std=c++17` configuration. Added cases cover native return 0, unexpected 2/257, queue exception, observer exception, RAW-only success, identity frozen before node recycling, and first/production/compare/abort/black-class/metadata-number rejection. This is a host fixture result; parent integration owns the complete current test run and firmware rebuild.

## Success path and Done ordering

After native plan call `0x79CD94 -> 0x79C3C8`, the nonproduction branch requires first/calibration false (`0x79CD9C–0x79CDA8`, `0x79CF94`), native abort false (`0x79D13C–0x79D140`), and black class not 5 (`0x79D144–0x79D150`) before reaching normal image handling. It increments the native capture counter, stores that number in `CM+0x2330` at `0x79CE2C`, copies the photograph's properties to the RAW payload at `0x79CE78`, and requires compare-image mode zero at `0x79CECC–0x79CED4` before reaching `0x79D300`. The existing stricter ordinary classifier checks the frozen metadata and rejects other cases.

On queue return, native `0x79D304` clears `CM+0x2098`, then performs its reference cleanup. The Done=true publication at `0x79CFE8–0x79CFF4` occurs later on this same CM callback. But failure/skip path `0x79CF98` also reaches that same Done publication. Thus Done=true alone is not success, whereas fresh owned RAW-success receipt followed by Done=true gives both positive handoff and native cleanup evidence.

The interface clears CM Done before starting a new capture (`0x8F7B38–0x8F7B54`) and sets its in-progress byte `I+0x390` at `0x8F7B60`. Its Done observer is `*(I+0x728)` and reads current `CM+0xA70`. Standby should recognize that exact observer with current Done=true only for the fresh owned receipt, return it to original dispatch, and wait until native cleanup has cleared `I+0x390`, RemoteCapture is false, readiness is true, and the native queue has drained. The RemoteCapture=false notification generated by Done must also be returned through native dispatch before any new true request. Cancellation, shutdown and environment gates still apply.

## Rejected earlier candidates

- `0x79CE30 -> 0x7A0EDC` is only a conditional callback: it reads a bool through object `+0x10`; if false and callback target `+8` exists, it invokes target vtable `+0x40`. It neither enqueues RAW nor returns a durable success identity.
- `0x79CE78 -> 0x710BB0` copies captured properties into the payload. It is useful classification provenance, but occurs before the compare-image branch and queue insertion and cannot prove the queue accepted the node.
- The body return at `0x799B78` is the native needs-Black-Ref flag, not a success code; a normal capture can return 1.

## Checked byte windows

| VA, byte count | SHA-256 |
|---|---|
| `8C58E8`, `38` hex | `003d8ba0edda87efcc8d6da186f45b095ddf3bae738da17805d43c0d45994fe0` |
| `8C709C`, `114` hex | `bebaae9d7d705177f9302b39ddcfc677e39054823e27031c5eddd00d061fe5b5` |
| `8C7804`, `EC` hex | `04df368006fa334f24b0c86edecf13fdcc9468ae242f4ccb87347735752546b6` |
| `79CD94`, `88` hex | `622c2dcdf70020b224d9ba2859f47291a3671abd7a27f659d9cde27e13a51435` |
| `79D13C`, `18` hex | `68d722829ff624878700e1bb4b25f91cf739ba0895cae650fdf00d5b5ac2cfc5` |
| `79D2A0`, `6C` hex | `80176e92240270ec2b4593bc1fc68edcc0877258c467ee122950f977d49cdc83` |
| `79CFC4`, `34` hex | `33b22b940e53a81456d3abe252386e090433ab34706c2fe391e580705dfaf9df` |

These windows were read through the existing hash-guarded `inspect_native.Image` reader. This is static evidence and an integration recommendation, not hardware acceptance or a guarantee against every concurrent native producer.
