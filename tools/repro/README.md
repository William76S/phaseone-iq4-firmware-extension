# Source build tools

These host-only tools compile and package the IQ4 extension. They never enumerate or control a camera. Start with the repository's `BUILD.md`.

- `bootstrap.py` verifies a legally obtained, exact factory FWP and extracts the required User application, FWR and C++ library locally. It prepares the pinned Zig and OpenH264 dependencies.
- `recipes.json` contains the ordered compiler commands, source/header identities, vendor archive identities and the 166 clean object identities. Historical object rows explain provenance; those old files are never build inputs.
- `build.py` recompiles every object, collects the actual preprocessor dependency closure, links against the original User, verifies native instruction pins and ELF/unwind structure, seals the extension contract and creates a User-only FWP.
- `production_spec.json` describes the current object roles, imported original interfaces and finite hook sites. The driver replaces object and source rows with the current build's verified identities.
- `source_closure.py` checks downloaded/generated vendor inputs and records the actual source/header dependency graph.
- `release.json` identifies the published 7.0 source-build revision. Default builds must reproduce its objects and final package. Development builds require explicit newer versions.

The linker and packaging backends remain under `tools/firmware/` because their exact identities are checked. Numeric directory suffixes record when a module was introduced; the active dependency graph, rather than the largest suffix, determines which module is used.

Generated outputs, downloaded dependencies and factory inputs are ignored by Git. Keep third-party license notices with redistributed packages. A successful source build is host evidence; installation, recovery and image-quality acceptance require separate hardware evidence.
