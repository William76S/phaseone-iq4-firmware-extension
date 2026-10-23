# Withdrawal of startup timing and XQD optimisation

The user cancelled this research on2026-10-19 and requested retention of the7.5.6 capture fixes. The last reported result was `fat超出校验上限 0`, consistent with the verifier rejecting a FAT larger than its128MiB cap; the installed hash was not independently read. That cap is not being increased and there is no further startup test request.

The current build removes the startup menu, instrumentation and FAT verifier source, twelve hooks, two linked objects, their four host groups and their navigation entry. Exact previous hook addresses and original bytes are retained in [REMOVAL_PLAN.json](REMOVAL_PLAN.json). The camera again calls the factory power/probe/mount/fsck/df paths directly. No extension usefree mount selection remains. Previous records and packages describe retired builds only.

The JPEG Size transfer status row is removed. 4K,24MP and JPEG Crop remain, as do the tether routing, rendering and transport backend. Menu tests no longer supply a status getter substitute and require the actual three-child menu, so a leftover UI dependency fails to link or fails that test.

[verify.py](verify.py) checks the actual linked application against the hash-bound original at all twelve restored addresses, verifies absence of startup symbols/title, and verifies retention of the native FA input hook and tether backend. It compares every retained object with7.5.6: only JPEG menu22, localisation162, title dispatcher163, startup initializer164 and System menu189 differ. The capture-mode object and every other retained object match7.5.6 exactly. [LINKED_VERIFICATION.json](LINKED_VERIFICATION.json) records the final check. Original RAW/Black Ref algorithms are not changed.

```sh
python3 analysis/firmware/startup_withdrawal_127/verify.py --build build/repro7.5.10
```

These are offline byte and host checks, not camera acceptance. Full build records and package identity are in [7.5.10 verification](../../../docs/verification_7.5.10/README.md). Do not automatically resume or reintroduce the withdrawn optimisation.
