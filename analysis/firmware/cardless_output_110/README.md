# Cardless capture: release completed card receipts

7.1.17 repairs an output-setting lock reported after the first cardless tethered capture. The older card-save receipt stayed active while its RAM photo node remained alive, even though no card destination needed it. Output setters therefore continued to refuse IIQ Only / JPEG Only / IIQ+JPEG changes. The [prior user report](DEVICE_REPORT_PRIOR.json) is not acceptance of 7.1.17.

## Completion, not the first route mask

The repair observes both native all-destinations-complete calls to `0x8c5990`, at `0x8dc1a4` and `0x8dc6a4`. Before the original call can complete or recycle the node, it validates the photo identity and queries the final native catalog destination flags. Only a valid final result with neither XQD nor SD qualifies. Initial zero card bits are insufficient: a required slow card can join later without repeating the first receipt callback.

An eligible receipt must still be the exact unclaimed state-1 entry, with no expected/sealed/published card result, no retirement already started, no held file or directory, and no active writer scope. Claimed entries and real card work keep their existing owner and cleanup. Unknown catalog/index/identity retains the receipt. The original completion call always runs.

## Contention and reuse

Each receipt has its own atomic completion latch, published with its complete frozen capture identity and unique serial. Completion sets the high flag with a serial-checked compare/exchange. If the receipt lock or a writer is busy, the flag remains for the next checked lock acquisition; it is not dropped into a separate queue that can overflow. Draining rechecks the serial, identity, state and ownership. Releasing or reusing the entry clears the token, so a late callback cannot mark a different capture in the same slot.

This retires card-side bookkeeping only. Independent IQP transfer ownership and its per-capture format snapshot remain unchanged. Native pending destinations, RAW/JPEG files, Black Ref and active-capture guards are not cleared. A valid output change affects subsequent captures, not an already queued transfer.

## Evidence and limits

- [Native route analysis](NATIVE_ROUTE.md) and [four-case ARM results](NATIVE_ROUTE_FINALITY.json) cover required slow XQD, optional late XQD, host-only completion and all destinations Off. The actual native catalog query executes; queue and other external services use explicit doubles.
- Production changes are in `tools/firmware/jpeg_only_retire_75/receipt.cpp`, with completion pins in `cardless_completion_pins_110.h` and host cases in `test_receipt.cpp`.
- [Release notes](../../../docs/RELEASE_7.1.17.md) and its verification directory bind the final build and regression results. No camera operation or 7.1.17 device acceptance is claimed here.
