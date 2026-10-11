# Manual white balance native backend

The backend edits the original Custom3 WB slot through the stock typed property
interfaces. It preserves the first original mode/current RGB/Custom3 snapshot
using the separate backup module before any WB setter. Kelvin/tint conversion
uses a local stock processor with the borrowed sensor helper and initialized
factors; it does not reload the shared LV/capture processor, edit calibration,
or modify RAW pixels.

The supported binary is the unchanged 6.03.21 User, SHA-256
`9b611efe64067685b770ba3984ae951684c5a401f73f77a03b316be374032cdb`.
Runtime gates verify 52 bounded native code/type windows and all 29 conversion
instruction pins. Packaging owns the exact original BL instructions separately.

| Original startup call | Replacement | Borrowed identity |
| --- | --- | --- |
| `0x41af40 -> 0x595bf0` | `iq4_manual_wb_bind_84` | UI settings U and raw settings S |
| `0x41e108 -> 0x7e1fe4` | `iq4_manual_wb_processor_84` | initialized processor and sensor helper |
| `0x42842c -> 0x6a8734` | `iq4_manual_wb_handler_84` | WbCustomHandler and SettingsHandlers queue |

Each wrapper invokes its original constructor once before capturing identities.
The first two use `void(x0=this,x1=borrowed)`. The handler uses seven integer
arguments: handler, queue, raw enum, active UI RGB, Custom1, Custom2, Custom3.
Objects and two native event/observer pairs are retained for process lifetime.
An uncertain attachment/delivery retains its storage and prohibits a new write.

`get_84` decodes saved Custom3 into a nearest 100K/one-unit UI approximation,
leaving outputs unchanged on failure. `available_84` validates a supported
source and a 5000K/0 conversion without changing any property; UI may then offer
an explicit new draft when the existing private slot lies outside policy.
An approximation or a new draft is not evidence of an existing stored K/tint.

`apply_84` must be called on the original UiIQ4Configurator thread. Return 2
means the resident draft was posted to the captured SettingsHandlers queue;
`status_84` returns 2 while queued/running, 1 after final RAM readback, or a
negative error. It initially returns 0 before any request. UI completion is
marshalled through a second native event to the exact captured UI queue before
calling `iq4_manual_wb_refresh_ui_84`. The worker never calls UI controls.

The stock WbCustomHandler subscribes using queued listeners, so its callback
does not finish inside an enum/current setter. A transaction must run on its
own SettingsHandlers queue. Earlier WB notifications drain first. The worker
validates that owner, converts, snapshots, backs up, revalidates, then calls:

1. Raw enum setter `0x50385c(S+8,7)`.
2. Typed RGB adapter `0x6a8ce8(U+0x308,new RGB)`.
3. The same typed adapter `0x6a8ce8(U+0x5a8,new RGB)` for saved Custom3.

The third ordinary setter makes current and saved slot agree before later
queued handler callbacks run. Those callbacks read the final properties and
perform their normal propagation. The typed RGB getter `0x6a8c84` returns an
AArch64 HFA of three floats R/G/B; the setter takes those floats in s0/s1/s2.
UI RGB vtable +0x48 is a serialization method and is never used as this setter.

The snapshot must be double stable and finite. For original enum 5/6/7, active
RGB must equal its selected saved slot before writes, so rollback cannot alter
a private Custom1/Custom2 slot. Failure restores original Custom3, mode and
active using ordinary typed setters and checks all three. Unconfirmed rollback
latches Unknown until restart. At least 500ms separates write attempts.

Native PersistentSettings registers mode key 8 and Custom3 key 11. Typed
setters notify the original SettingsStorage callback, which calls its ordinary
write driver and rate limiter. The setter offers no storage acknowledgement.
Final status 1 therefore means **Applied in RAM**, without claiming reboot
persistence, current LV color output, JPEG color or IIQ WB metadata acceptance.
The stock default Custom3 RGB is (1,1,1), initialized at `0x5802ac..0x5802c0`
and copied by the raw settings constructor; it is not a zero sentinel. The
separate backup intentionally preserves any validated finite original bits.

Run the offline identity/ABI and genuinely queued synthetic owner fixtures:

```
build/research-tools-80/bin/python tools/firmware/manual_white_balance_84/check_backend.py --output analysis/firmware/manual_white_balance/backend/HOST_BACKEND.json
```

The host fixtures verify delayed native notifications before and after the
transaction, no write on UI submission, pending duplicate rejection, exact
worker ownership, UI completion refresh, negative conversion results, failed
backup, unstable reads, invalid floats, rate rejection, restore failures,
Custom1/Custom2 preservation, reentry, and partial notification exceptions.
They do not execute native ARM instructions or access a camera.
