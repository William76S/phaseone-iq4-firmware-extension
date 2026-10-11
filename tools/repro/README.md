# Source build tools

These host-only tools compile and package the IQ4 7.0.2 extension (P1Linux/IQ 7.00.2, System 9.00.2, dated 2026-10-11). They never enumerate or control a camera. Start with the repository's `BUILD.md`.

For a first contribution, read [AGENT_START_HERE](../../docs/AGENT_START_HERE.md), the [worked integration example](../../docs/ADDING_A_FEATURE.md), [resource lifecycles](../../docs/RESOURCE_LIFECYCLES.md), and the [release workflow](../../docs/RELEASE_WORKFLOW.md).

```sh
python3 tools/repro/navigate.py --list
python3 tools/repro/navigate.py --feature jpeg
python3 tools/repro/navigate.py --feature output-policy --json
python3 -m unittest discover -s tools/repro -p 'test_*.py'
```

Navigation and these tooling tests need Python 3.12+ only, with no camera, stock inputs or vendor downloads. The ten feature selectors distinguish production modules, host-only LUT code, and host tooling. Mappings resolve dynamically from the current recipes, link spec and host-case manifest; a reading anchor is not a second build inventory.

- `bootstrap.py` verifies a legally obtained, exact factory FWP and extracts the required User application, FWR and C++ library locally. It prepares the pinned Zig and OpenH264 dependencies.
- `recipes.json` contains the ordered compiler commands, source/header identities, vendor archive identities and the 167 clean object identities. Historical object rows explain provenance; those old files are never build inputs.
- `build.py` recompiles every object, collects the actual preprocessor dependency closure, links against the original User, verifies native instruction pins and ELF/unwind structure, seals the extension contract and creates a User-only FWP.
- `production_spec.json` describes the current object roles, imported original interfaces and finite hook sites. The driver replaces object and source rows with the current build's verified identities.
- `source_closure.py` checks downloaded/generated vendor inputs and records the actual source/header dependency graph.
- `modules.json` and `navigate.py` map a feature to reading anchors, current compiled objects, hooks, symbols, host cases and capability limits.
- `promote.py` validates a completed development build and previews the baseline update; `--apply` backs up and updates the three manifests. Historical `original_object` roles and native ABI/hook contracts are preserved.
- `release_bundle.py` compares actual development/default builds and current host evidence, then previews a curated release bundle. `--apply` creates new verification/install directories; it never overwrites an existing release or publishes to GitHub.
- `release.json` identifies the current 7.0.2 baseline. Default builds must reproduce its objects and final package. Development builds require explicit newer versions; the documented next-version example uses P1Linux/IQ 7.00.3 and System 9.00.3.

The linker and packaging backends remain under `tools/firmware/` because their exact identities are checked. Numeric directory suffixes record when a module was introduced; the active dependency graph, rather than the largest suffix, determines which module is used.

Generated outputs, downloaded dependencies and factory inputs are ignored by Git. Keep third-party license notices with redistributed packages. A successful source build is host evidence; installation, recovery and image-quality acceptance require separate hardware evidence.

New builds bind the recipes/spec/baseline/driver in `BUILD_CONTEXT.json` and reject edits during the build. Promotion requires that stamp; older records must be rebuilt rather than retroactively stamped. Follow the release workflow for development → freeze → default rebuild → evidence collection. Documentation/tooling maintenance does not itself change firmware versions or old package hashes.

The current 7.0.2 development and default builds each recompiled all 167 objects in fresh output directories under one source root on macOS arm64. Object hashes, User and FWP matched; see [SOURCE_BUILD.json](../../docs/verification_7.0.2/SOURCE_BUILD.json) and [REPRODUCIBILITY.json](../../docs/verification_7.0.2/REPRODUCIBILITY.json). All [18 host regression groups](../../docs/verification_7.0.2/CURRENT_HOST_TESTS.json) passed. No camera was accessed, and current JPEG-retry/mode-coupling/device acceptance remains pending.

The three-source-directory macOS arm64 reproduction in `docs/verification_7.0/` belongs to the historical 7.0 source-build revision. It does not establish a fresh-clone reproduction of 7.0.2. Current status is recorded in `STATUS.md`; the 7.0.2 package identity is recorded in [SHA256SUMS](../../deploy/iq4_7.0.2/SHA256SUMS).
