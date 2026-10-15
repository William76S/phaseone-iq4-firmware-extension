# Standby menu cleanup

The Standby Mode menu now contains only Original and Always On. The Sync Diagnostics submenu, its 14 readouts, private callback tables, and 56 diagnostic-only translations are removed. The normal selected-mode label and Paused in LV value remain bilingual.

Title ID 1268 is an empty reserved slot; 1267 remains Standby Mode and 1269 remains Melody Test. Runtime capture handling, internal diagnostic records and trace preparation are unchanged. The existing native UI hook and original-byte requirements are unchanged.

`HOST_UI_CHECKS.json` records the source identities and host results. The native-menu fixture verifies the actual child list, mode selection, duplicate installation and all remaining allocation failures; the catalog suite verifies both languages and stable IDs. No device or capture test was performed.
