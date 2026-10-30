# Ricoh-GRMod halation reference

Repository: https://github.com/Maxwooow/Ricoh-GRMod

Commit: `12c58a5d26f4fe045ada8bc926726c2c83012b4e`.

The four requested source files and LICENSE are retained verbatim. `SOURCE.json`
records byte lengths, SHA-256 and Git blob identities, checked against the
GitHub file responses. Their license is **GPL-2.0-only**, as declared by their
SPDX headers; the full license is in [LICENSE](LICENSE).

The IQ4 adaptation is in `tools/firmware/halation_142` and retains that license.
It replaces GR-specific addresses, ARM32 structures and YCbCr422 integration
with IQ4's existing RGB24 JPEG stage. `reference_host.c` runs the unmodified
numerical C routines with host allocation and cache no-ops; `reference_ts.py`
extracts the unchanged numerical TypeScript functions for comparison.

No Ricoh firmware image, generated ARM module, private photograph or proprietary
IQ4 firmware component is supplied in this directory. The separately downloaded
preview photograph is not covered by an assumed source-code license; see the
photo manifest and local-only comparison limitations.
