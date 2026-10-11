# Manual WB UI failure in 7.0.12

User photographs show the localized Manual label, three original WB settings rows without a numeric submenu, and the original C3 bitmap in the WB grid. They do not independently identify the installed package hash.

`RUNTIME_PIN_REGRESSION_7.0.12.json` inspects the actual source-built 7.0.12 User, bound to its complete SHA-256. Of the 27 UI byte windows, the 56-byte native dialog-show span contains one existing registered extension branch at `0x4e12f8`. The runtime adapter required stock bytes there and rejected its own composite application. The build-time verifier permits exactly registered hook changes; the old host fixture supplied stock bytes instead of the linked bytes, hiding that distinction. The 52 backend and 22 conversion package windows still match.

A second independent backend error treats UISettings+0x18 as the enum label. The native enum DTO starts at +8, stores metadata at DTO+0x10, count at +0x18 and label at +0x1c; the correct absolute label location is UISettings+0x24. The old fixture repeated the wrong layout. This would refuse all backend operations even after the UI appears.

Finally, the WB grid uses a separate DataObjectIconDialog cell constructor at `0x507c68`, reached from BL `0x508640`. The current-mode EnumIconControl hook cannot repaint that cell. Both must retain the original constructor and replace only the appropriate WB/index8 child draw; all other modes pass through.

The fix verifies the registered dialog-show branch target and unchanged surrounding instructions, models complete native DTO layout, and adds the separate grid path. None of this is a claim of device acceptance. Keep 7.0.12 evidence immutable, and bind new host/link results and subsequent user feedback to the new package.
