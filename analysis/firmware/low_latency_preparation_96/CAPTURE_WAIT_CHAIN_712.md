# Native capture-wait argument audit

This is a **host execution of original AArch64 instructions**, performed while
investigating the 7.1.1 Always On timeout. It is not a camera test or a fix.

The audit starts at the native stage dispatcher `0x79c3c8`, executes its ordinary
stage-1 body at `0x799b78`, and follows the original argument setup into
`0x788d98`. It also executes the actual snapshot and observer-base constructors.
It stops at the flush wait before any sensor completion is invented.

Both initial VirtualReady states reach the same native flush wait:

| Item | Actual value produced by native instructions |
| --- | --- |
| Thread / snapshot receiver | CM primary object |
| Properties | CM + `0x2278` |
| Abort DTO | CM + `0xb48`, read at inner stack + `0x238` |
| External flag | 1 |
| Flush observer source | CM + `0x12c8` |
| VirtualReady observer source, when needed | CM + `0x1b10` |
| Snapshot vtable | `0xc23c90` |
| Original flush timeout | 10,000 ms |

These values match the extension's existing scope checks. The native snapshot
wait is separately executed for immediate completion, completion during a wait,
repeated timeouts, and no duplicate completion. Success returns the **same
observer pointer**; timeout returns null. The original flush caller also compares
pointer identity at `0x788f5c..0x788f64`.

The current-thread service is a controlled boundary in the runnable audit.
Independent instruction inspection traces the CM root from its constructor
`0x7988e0` through the OsThread constructor `0x7131d8`. The thread closure retains
that root at `0x7132dc..0x713308`; bootstrap `0x713e40` stores it in TLS at
`0x713ef4..0x713ef8` and dispatches vtable slot `+0x10` with the same root. The CM
run loop `0x792d20` dispatches slot `+0x18` without a pointer adjustment. Getter
`0x710b0c` returns that TLS value through `0x713f60`. There is no demonstrated
multiple-inheritance offset requiring a different scope comparison.

This rules out an argument-layout mismatch **for the tested ordinary path**. It
does not establish the device's actual plan fields, event order, ownership epoch,
sensor readiness or electrical sync. No scope guard was weakened. The remaining
device failure must be distinguished using the first retained stop reason and
the actual body/wait scope readings.

Reproduce from the repository root with the local, hash-matched original input:

```sh
build/native-audit-env/bin/python analysis/firmware/low_latency_preparation_96/check_capture_wait_chain_712.py --out analysis/firmware/low_latency_preparation_96/CAPTURE_WAIT_CHAIN_712.json
```

The adjacent JSON records the original image identity, exact native windows,
observed arguments and explicit stubbed service boundaries. Hardware access,
buffer allocation, OS waits/event subscription and logging are not emulated.
