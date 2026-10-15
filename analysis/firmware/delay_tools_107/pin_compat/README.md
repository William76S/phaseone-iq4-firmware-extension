# Shared renderer and constructor pin compatibility

The Delay Capture tool UI adds an exact constructor call replacement inside the existing Dual Exposure instruction window, and an exact branch inside the UILabel renderer used by Manual White Balance and Delay Capture. Their previous all-original comparisons rejected the new package and cached that rejection, preventing those existing controls from being created.

`tool_pin_compat_107.h` preserves the complete old windows. Only the declared four-byte instruction can remain original or become the exact branch to the linked wrapper. All neighbouring bytes still match the unchanged baseline. The helper rejects partial instructions, a different branch kind, an unaligned or out-of-range destination, and any foreign target. It reuses the existing shared BL target matcher; a B instruction is first checked as B, then its shared imm26 encoding is validated without modifying the executable.

Dual Exposure checks the complete constructor window at `0x536ed8` against the registered BL at `0x536fac`. Manual White Balance and Delay Capture check the renderer window at `0x4ad450` against the registered B at `0x4ad4ec`, including the same 64-byte chunks their production readers use. Delay Capture's previously registered menu/show/close hooks retain their exact checks.

The independent Manual White Balance checker also recognizes this one shared renderer branch. An image that registers that branch must contain its exact `own_symbols` destination; all other hook overlaps remain rejected. Historical stock-window and show-bridge checks remain valid.

Run from the repository root:

```sh
python3 analysis/firmware/delay_tools_107/pin_compat/check.py
python3 analysis/firmware/delay_tools_107/pin_compat/check.py \
  --user PATH_TO_CURRENT_USER.bin --link-report PATH_TO_CURRENT_LINK_REPORT.json
```

The first command runs 24 affected host protocol checks, including the existing Manual White Balance failure controls. The independent helper test checks 127 original windows, three overlapping windows, 4,384 single-byte mutations and 71 reader chunks. The second command additionally reads the specified final ELF and checks all three complete affected windows against its actual linked targets. It runs the standalone Manual White Balance audit against that same ELF and rejects temporary variants with the wrong target, wrong branch kind and a changed neighbour. Temporary variants are removed, and the supplied firmware remains unchanged.

`HOST_PIN_COMPAT.json`, `LINKED_PIN_COMPAT.json` and `MANUAL_WB_LINKED_AUDIT.json` bind these results to source and artifact hashes. These are host/static package checks, not camera acceptance or a claim that the UI has been observed on hardware.
