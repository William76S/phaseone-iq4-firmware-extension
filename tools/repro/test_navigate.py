#!/usr/bin/env python3
"""Host-only navigation regressions; no compiler, input download or camera."""
from __future__ import annotations

import copy
import json
from pathlib import Path
import re
import subprocess
import sys
import unittest
import importlib.util
from tempfile import TemporaryDirectory
from unittest import mock

import navigate


class NavigationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.root = Path(__file__).resolve().parents[2]
        cls.report = navigate.load_navigation(cls.root)
        cls.features = {f["id"]: f for f in cls.report["features"]}
        cls.recipes = json.loads((cls.root / navigate.INPUTS["recipes"]).read_text())
        cls.spec = json.loads((cls.root / navigate.INPUTS["production"]).read_text())
        cls.cases = json.loads((cls.root / navigate.INPUTS["host_cases"]).read_text())

    def cli(self, *args):
        return subprocess.run([sys.executable, str(self.root / "tools/repro/navigate.py"), *args],
                              cwd=self.root, capture_output=True, text=True)

    def test_list_and_feature_selectors(self):
        expected = {"jpeg", "jpeg-crop", "ratio-mask", "digital-zoom", "color-lut", "halation", "film-grain", "antiflicker-status", "dual-exp", "overlay", "video", "output-policy",
                    "localization", "capacity", "manual-white-balance", "perspective-guide", "mechanical-standby", "delay-capture", "melody", "storage-maintenance", "power-policy", "build", "lut-host"}
        result = self.cli("--list", "--json")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual({f["id"] for f in json.loads(result.stdout)["features"]}, expected)
        result = self.cli("--feature", "output-policy", "--json")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual([f["id"] for f in json.loads(result.stdout)["features"]], ["output-policy"])
        self.assertEqual(self.cli("--feature", "not-a-feature").returncode, 2)
        self.assertEqual(self.cli("--list", "--feature", "jpeg").returncode, 2)

    def test_every_production_anchor_has_actual_recipe_membership(self):
        recipes = {r["id"]: r for r in self.recipes["objects"]}
        for feature in self.features.values():
            anchors = set(feature["sources"] + feature["headers"])
            for path in anchors | set(feature["tests"]):
                self.assertTrue((self.root / path).is_file(), path)
            if feature["scope"] != "production":
                continue
            covered = set()
            for row in feature["recipe_objects"]:
                actual = recipes[row["recipe_id"]]
                self.assertEqual(row["object_name"], actual["object_name"])
                inputs = set(navigate.recipe_paths(actual, "sources") +
                             navigate.recipe_paths(actual, "dependencies"))
                self.assertEqual(set(row["matched_anchors"]), anchors & inputs)
                covered.update(row["matched_anchors"])
            closure = {navigate.project_path(row["path"])
                       for row in self.recipes["project_source_header_closure"]}
            self.assertEqual(set(feature["project_closure_only_anchors"]), (anchors & closure) - covered)
            self.assertEqual(covered | set(feature["project_closure_only_anchors"]), anchors, feature["id"])

    def test_every_hook_and_current_case_has_a_navigation_entry(self):
        cases = {c["name"] for f in self.features.values() for c in f["current_host_cases"]}
        self.assertEqual({c["name"] for c in self.cases}, cases)
        hooks = {(h["manifest_section"], h["va"], h["target_symbol"])
                 for f in self.features.values() for h in f["hooks"]}
        self.assertEqual({(section, hex(h["va"]), h["target_symbol"])
                          for section in ("BL_hooks", "auxiliary_hooks")
                          for h in self.spec[section]}, hooks)

    def test_included_zoom_exercises_color_lut(self):
        feature = self.features["color-lut"]
        grid = next(c for c in feature["current_host_cases"] if c["name"] == "ratio_landscape_grid")
        zoom = "tests/display/test_ratio_mask_landscape_zoom.c"
        self.assertIn(zoom, grid["included_tests"])
        self.assertIn(zoom, grid["matched_anchors"])
        self.assertNotIn(zoom, feature["additional_test_anchors"])

    def test_interrupted_first_group_invalidates_previous_success(self):
        spec = importlib.util.spec_from_file_location("current_cases", self.root / "tests/run_current.py")
        runner = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(runner)
        with TemporaryDirectory() as folder:
            runner.OUT = Path(folder)
            report = runner.OUT / "RESULTS.json"
            report.write_text('{"all_passed":true}')
            with mock.patch.object(runner, "run_groups", side_effect=FileNotFoundError):
                with self.assertRaises(FileNotFoundError):
                    runner.main()
            self.assertFalse(json.loads(report.read_text())["all_passed"])

    def test_hook_addresses_and_symbols_come_from_current_spec(self):
        for feature in self.features.values():
            prefixes = tuple(feature["symbol_prefixes"])
            expected = {(hex(h["va"]), h["target_symbol"])
                        for section in ("BL_hooks", "auxiliary_hooks")
                        for h in self.spec[section]
                        if prefixes and h["target_symbol"].startswith(prefixes)}
            self.assertEqual({(h["va"], h["target_symbol"]) for h in feature["hooks"]}, expected)
            self.assertTrue({h["target_symbol"] for h in feature["hooks"]} <= set(feature["symbols"]))
            sources = {p for r in feature["recipe_objects"] for p in r["sources"]}
            text = "\n".join((self.root / p).read_text() for p in sources)
            for hook in feature["hooks"]:
                self.assertIsNotNone(re.search(r"\b" + re.escape(hook["target_symbol"]) + r"\b", text),
                                     f"{feature['id']} lacks a compiled source reading anchor for {hook['target_symbol']}")
        policy = self.features["output-policy"]
        symbols = {h["target_symbol"] for h in policy["hooks"]}
        self.assertTrue({"iq4_capture_frame_start_79", "iq4_capture_manager_event_79",
                         "iq4_capture_mode_show_79"} <= symbols)
        compiled_sources = {p for r in policy["recipe_objects"] for p in r["sources"]}
        self.assertIn("tools/firmware/capture_mode_coupling_79/runtime.cpp", compiled_sources)
        self.assertIn("capture_mode_output", {c["name"] for c in policy["current_host_cases"]})
        crop = self.features["jpeg-crop"]
        crop_objects = {row["recipe_id"]: row for row in crop["recipe_objects"]}
        self.assertIn(196, crop_objects)
        self.assertEqual(crop_objects[196]["sources"],
                         ["tools/firmware/jpeg_crop_112/settings.c"])
        crop_sources = {p for row in crop["recipe_objects"] for p in row["sources"]}
        self.assertTrue({"tools/firmware/capture_capacity_70/storage_runtime.cpp",
                         "tools/firmware/jpeg_only_retire_75/receipt.cpp",
                         "tools/firmware/tether_jpeg_97/router.cpp",
                         "tools/firmware/tether_jpeg_97/render.cpp"} <= crop_sources)
        self.assertTrue({"iq4_stock_jpeg_4k_01", "iq4_stock_jpeg_encode_write_01",
                         "iq4_new_raw_node_event_55", "iq4_tether_store_97",
                         "iq4_tether_retry_status_97"} <=
                        {h["target_symbol"] for h in crop["hooks"]})
        self.assertTrue({"jpeg_crop_settings", "jpeg_crop_pixels"} <=
                        {c["name"] for c in crop["current_host_cases"]})
        zoom = self.features["digital-zoom"]
        self.assertIn(207, {r["recipe_id"] for r in zoom["recipe_objects"]})
        self.assertIn("digital_zoom_runtime", {c["name"] for c in zoom["current_host_cases"]})

    def test_current_case_inputs_and_runs_are_preserved(self):
        actual = {case["name"]: case for case in self.cases}
        for feature in self.features.values():
            covered = set()
            for row in feature["current_host_cases"]:
                case = actual[row["name"]]
                self.assertEqual(row["sources"], case["sources"])
                self.assertEqual(row["c_sources"], case.get("c_sources", []))
                self.assertEqual(row["included_tests"], case.get("included_tests", []))
                self.assertEqual(row["runs"], case.get("runs", [[]]))
                self.assertEqual(row["c_defines"], case.get("c_defines", []))
                self.assertEqual(set(row["matched_anchors"]),
                                 set(feature["tests"]) & set(navigate.case_paths(case)))
                covered.update(row["matched_anchors"])
            self.assertEqual(set(feature["additional_test_anchors"]), set(feature["tests"]) - covered)
        self.assertIn("video_dvfs_activity", {case["name"] for case in self.features["video"]["current_host_cases"]})
        self.assertTrue(self.features["video"]["additional_test_anchors"])

    def test_resolution_reads_changed_manifests_not_copied_inventory(self):
        feature = self.features["capacity"]
        recipes, spec, cases = copy.deepcopy((self.recipes, self.spec, self.cases))
        source = "${ROOT}/tools/firmware/capture_capacity_70/capacity.c"
        recipe = next(r for r in recipes["objects"] if any(s["path"] == source for s in r["sources"]))
        old_id = recipe["id"]
        recipe["id"], recipe["object_name"] = 9000, "changed_capacity.o"
        hook = next(h for h in spec["BL_hooks"] if h["target_symbol"] == "iq4_capacity_read_wrapper_70")
        hook["va"] = 0x123456
        case = next(c for c in cases if c["name"] == "capacity")
        case["name"], case["runs"] = "changed_capacity", [["new-scenario"]]
        result = navigate.resolve_feature(feature, recipes, spec, cases, self.root)
        self.assertNotIn(old_id, {r["recipe_id"] for r in result["recipe_objects"]})
        self.assertIn((9000, "changed_capacity.o"), {(r["recipe_id"], r["object_name"]) for r in result["recipe_objects"]})
        self.assertIn("0x123456", {h["va"] for h in result["hooks"]})
        self.assertEqual(result["current_host_cases"][0]["runs"], [["new-scenario"]])
        self.assertEqual(result["current_host_cases"][0]["name"], "changed_capacity")

    def test_lut_host_has_no_production_objects_or_hooks(self):
        lut = self.features["lut-host"]
        self.assertEqual(lut["scope"], "host-only")
        self.assertFalse(lut["recipe_objects"])
        self.assertFalse(lut["hooks"])
        self.assertFalse(lut["symbols"])
        self.assertFalse(lut["current_host_cases"])
        recipes = copy.deepcopy(self.recipes)
        recipes["objects"].append({"id": 9001, "kind": "project_compile", "object_name": "lut.o",
                                   "sources": [{"path": "${ROOT}/src/core/lib/image_core.cpp"}],
                                   "dependencies": []})
        with self.assertRaisesRegex(ValueError, "Host scope conflicts"):
            navigate.resolve_feature(lut, recipes, self.spec, self.cases, self.root)

    def test_no_hash_inventory_or_absolute_workspace_paths_in_output(self):
        serialized = json.dumps(self.report)
        self.assertNotIn("sha256", serialized)
        self.assertNotIn(str(self.root), serialized)
        self.assertFalse(self.report["camera_accessed"])
        self.assertEqual(self.report["verification_level"], "navigation-only")


if __name__ == "__main__":
    unittest.main(verbosity=2)
