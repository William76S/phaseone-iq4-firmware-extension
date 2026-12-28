#!/usr/bin/env python3
"""Read-only feature navigation; no original firmware or compiler is needed.

modules.json declares reading anchors, not a second build inventory. Object
membership is resolved through recipes' source/dependency paths, hooks and
required symbols through production_spec, and runner coverage through the
current host-case manifest. Symbol prefixes select shared entry points; they
are not evidence that every symbol belongs exclusively to one feature.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[2]
INPUTS = {
    "map": "tools/repro/modules.json",
    "recipes": "tools/repro/recipes.json",
    "production": "tools/repro/production_spec.json",
    "host_cases": "tests/current_host_cases.json",
}


def project_path(value: str) -> str | None:
    """Ignore external/vendor placeholders; normalize only repository paths."""
    if value.startswith("${ROOT}/"):
        value = value[len("${ROOT}/"):]
    elif "${" in value:
        return None
    path = PurePosixPath(value)
    if path.is_absolute() or ".." in path.parts or not path.parts:
        raise ValueError(f"Expected a repository-relative path: {value}")
    return path.as_posix()


def recipe_paths(recipe: dict, field: str) -> list[str]:
    return sorted({p for row in recipe.get(field, [])
                   if (p := project_path(row["path"])) is not None})


def case_paths(case: dict) -> list[str]:
    return sorted(set(case.get("sources", []) + case.get("c_sources", []) + case.get("included_tests", [])))


def resolve_feature(feature: dict, recipes: dict, spec: dict,
                    cases: list[dict], root: Path = ROOT) -> dict:
    anchors = feature["sources"] + feature["headers"]
    for path in anchors + feature["tests"]:
        if project_path(path) != path or not (root / path).is_file():
            raise ValueError(f"Missing/invalid anchor for {feature['id']}: {path}")
    selected = []
    covered = set()
    for recipe in recipes["objects"]:
        sources = recipe_paths(recipe, "sources")
        dependencies = recipe_paths(recipe, "dependencies")
        matched = sorted(set(anchors) & set(sources + dependencies))
        if matched:
            covered.update(matched)
            selected.append({"recipe_id": recipe["id"],
                             "object_name": recipe["object_name"],
                             "kind": recipe["kind"], "sources": sources,
                             "matched_anchors": matched})
    # The preprocessed project-wide closure may be newer/more complete than
    # per-object dependency rows. Report that evidence without inventing the
    # owning recipe; the translation-unit anchor still provides the entry.
    closure = {p for row in recipes.get("project_source_header_closure", [])
               if (p := project_path(row["path"])) is not None}
    closure_only = sorted((set(anchors) & closure) - covered)
    if feature["scope"] == "production":
        missing = set(anchors) - covered - closure
        if missing:
            raise ValueError(f"Production anchors absent from recipes for "
                             f"{feature['id']}: {', '.join(sorted(missing))}")
    elif selected or closure_only:
        raise ValueError(f"Host scope conflicts with production recipes: {feature['id']}")

    prefixes = tuple(feature["symbol_prefixes"])
    hooks = []
    for section in ("BL_hooks", "auxiliary_hooks"):
        for hook in spec.get(section, []):
            if prefixes and hook["target_symbol"].startswith(prefixes):
                row = {"manifest_section": section,
                       "va": hex(hook["va"]),
                       "branch_kind": hook.get("branch_kind", "BL"),
                       "target_symbol": hook["target_symbol"]}
                if "original_target" in hook:
                    row["original_target"] = hex(hook["original_target"])
                hooks.append(row)
    symbols = sorted({s for s in spec.get("required_functions", [])
                      if prefixes and s.startswith(prefixes)} |
                     {hook["target_symbol"] for hook in hooks})
    tests = []
    mapped_tests = set()
    for case in cases:
        matched = sorted(set(feature["tests"]) & set(case_paths(case)))
        if matched:
            mapped_tests.update(matched)
            tests.append({"name": case["name"],
                          "sources": case.get("sources", []),
                          "c_sources": case.get("c_sources", []),
                          "included_tests": case.get("included_tests", []),
                          "defines": case.get("defines", []),
                          "c_defines": case.get("c_defines", []),
                          "runs": case.get("runs", [[]]),
                          "matched_anchors": matched})
    return {**feature, "recipe_objects": selected,
            "project_closure_only_anchors": closure_only, "symbols": symbols,
            "hooks": sorted(hooks, key=lambda h: int(h["va"], 16)),
            "current_host_cases": tests,
            "additional_test_anchors": sorted(set(feature["tests"]) - mapped_tests)}


def load_navigation(root: Path = ROOT) -> dict:
    inputs = {key: json.loads((root / path).read_text(encoding="utf-8"))
              for key, path in INPUTS.items()}
    declared = inputs["map"]
    if declared.get("schema") != "iq4_module_navigation_v1":
        raise ValueError("Unsupported modules.json schema")
    ids = [feature["id"] for feature in declared["features"]]
    if len(ids) != len(set(ids)):
        raise ValueError("Duplicate feature IDs")
    features = []
    for feature in declared["features"]:
        if feature["scope"] not in ("production", "host-only", "host-tooling"):
            raise ValueError(f"Unknown scope: {feature['scope']}")
        features.append(resolve_feature(feature, inputs["recipes"],
                                        inputs["production"], inputs["host_cases"], root))
    return {"schema": declared["schema"], "manifest_inputs": INPUTS,
            "note": declared["note"], "verification_level": "navigation-only",
            "camera_accessed": False,
            "current_inventory": {"source_recipe_objects": len(inputs["recipes"]["objects"]),
                                  "production_hooks": sum(len(inputs["production"].get(k, []))
                                                          for k in ("BL_hooks", "auxiliary_hooks")),
                                  "host_runner_cases": len(inputs["host_cases"])},
            "features": features}


def render_feature(feature: dict) -> str:
    lines = [f"{feature['id']} — {feature['title']} [{feature['scope']}]",
             feature["summary"], "", "Source reading anchors:"]
    lines.extend(f"  {path}" for path in feature["sources"])
    if feature["headers"]:
        lines.append("Header reading anchors:")
        lines.extend(f"  {path}" for path in feature["headers"])
    lines.append("Current source-recipe objects:")
    lines.extend(f"  #{r['recipe_id']} {r['object_name']} <- {', '.join(r['sources'])}"
                 for r in feature["recipe_objects"])
    if not feature["recipe_objects"]:
        lines.append("  none (host code; not linked by current production recipes)")
    if feature["project_closure_only_anchors"]:
        lines.append("Project preprocessing closure only (per-object ownership not recorded):")
        lines.extend(f"  {p}" for p in feature["project_closure_only_anchors"])
    lines.append("Current required/hook symbols (shared selectors):")
    lines.extend(f"  {s}" for s in feature["symbols"])
    if not feature["symbols"]:
        lines.append("  none")
    lines.append("Current production hooks:")
    lines.extend(f"  {h['va']} {h['branch_kind']} -> {h['target_symbol']}"
                 for h in feature["hooks"])
    if not feature["hooks"]:
        lines.append("  none")
    lines.append("Current host-runner cases:")
    lines.extend(f"  {case['name']} ({len(case['runs'])} run(s)): "
                 + ", ".join(case["matched_anchors"])
                 for case in feature["current_host_cases"])
    if not feature["current_host_cases"]:
        lines.append("  none listed in tests/current_host_cases.json")
    if feature["additional_test_anchors"]:
        lines.append("Additional test reading anchors (not in that runner):")
        lines.extend(f"  {p}" for p in feature["additional_test_anchors"])
    if feature["host_commands"]:
        lines.append("Host commands (shown only, never executed by navigation):")
        lines.extend(f"  {cmd}" for cmd in feature["host_commands"])
    lines.append("Capability limits:")
    lines.extend(f"  - {limit}" for limit in feature["limitations"])
    return "\n".join(lines)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    selector = parser.add_mutually_exclusive_group()
    selector.add_argument("--list", action="store_true", help="list feature IDs (default)")
    selector.add_argument("--feature", metavar="ID", help="show one feature's current mapping")
    parser.add_argument("--json", action="store_true", help="print machine-readable JSON")
    args = parser.parse_args(argv)
    try:
        report = load_navigation()
    except (OSError, ValueError, KeyError, TypeError) as exc:
        parser.error(str(exc))
    if args.feature:
        feature = next((f for f in report["features"] if f["id"] == args.feature), None)
        if feature is None:
            parser.error("Unknown feature ID; choose " + ", ".join(f["id"] for f in report["features"]))
        report["features"] = [feature]
        output = render_feature(feature)
    else:
        output = "\n".join(f"{f['id']:14} [{f['scope']}] {f['title']}" for f in report["features"])
    if args.json:
        print(json.dumps(report, ensure_ascii=False, indent=2))
    else:
        print(output)
        print("\nRead-only navigation; host evidence is not camera acceptance.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
