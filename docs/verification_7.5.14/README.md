# Host verification for IQ4 7.5.14

These records validate two newly generated output directories from one source root.
They do not prove an independent clone, camera installation, runtime functionality or recovery.
CURRENT_HOST_TESTS.json includes all current groups and binds the recorded test inputs.
FINAL_VERIFICATION.json identifies the release, source and host records.
Feature descriptions, installation instructions and changelog must be reviewed separately.

## Manual white balance shortcuts

- 206 objects and User/FWP match across two complete builds; only UI object172
and localization object162 differ from7.5.13. The other204 are byte-identical.
- 72 host groups /306 invocations and61 build-tool tests pass.
- The final User preserves all178 existing hooks and1618 registered windows;
nine additional gesture/popup windows are checked by check_shortcuts.py.
- Tests include first-use K Hold before opening settings, other presets and
short taps, repeated Hold, independent popup ownership, shared drafts,
reset without Apply, pending Apply, incorrect pins and allocation refusal.
- No native WB setter/backups/RAW or Black Ref algorithms changed.

[Additional evidence](ADDITIONAL_HOST_CHECKS.json). No camera was connected;
actual touch and screen rendering remain unverified.
