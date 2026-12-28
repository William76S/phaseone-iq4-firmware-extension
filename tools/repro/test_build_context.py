"""Check that a build cannot silently combine edited manifests or drivers."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import build
import source_closure


class BuildContextTests(unittest.TestCase):
    def test_literal_quotes_in_make_paths(self):
        line = r"""iq4-source-closure: O'Brien\ project/a.c x\#2/$$USD/leaf'1'.h "test".h"""
        self.assertEqual(source_closure._dep_paths(line), [
            Path("O'Brien project/a.c"), Path("x#2/$USD/leaf'1'.h"), Path('"test".h')])

    def test_moved_compiler(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder).resolve()
            local = Path('build/dependencies/zig-local/zig')
            (root / local).parent.mkdir(parents=True)
            (root / local).write_text('fixture')
            for path in (local, root / local, root.parent / 'original' / local):
                self.assertEqual(build.compiler_path(root, str(path)), root / local)

    def test_version_paths(self):
        self.assertEqual(build.package_version('009.6.008'), '9.06.8')
        for version in ('7.0.3', '7.00.3', '7.10.0'):
            app = build.package_version(version)
            dev = build.output_paths(Path('repo'), app, app, True)
            release = build.output_paths(Path('repo'), version, app, False)
            self.assertEqual(len(set(dev + release)), 4)

    def test_configuration_change_is_rejected(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve()
            for name in ('recipes.json', 'production_spec.json', 'release.json',
                         'build.py', 'source_closure.py', 'bootstrap.py'):
                path = root / 'tools/repro' / name
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text('fixture\n')
            with patch.object(build, 'ROOT', root):
                context = build.build_context('development', '7.00.3', '9.00.3', '2026-10-11')
                build.check_context(context)
                for field in ('manifests', 'tools'):
                    for member in context[field]:
                        with self.subTest(path=member['path']):
                            path = root / member['path']
                            path.write_text('edited after capture\n')
                            with self.assertRaisesRegex(ValueError, 'changed during build'):
                                build.check_context(context)
                            path.write_text('fixture\n')
                build.check_context(context)
                self.assertEqual(len(context['manifests']), 3)
                self.assertEqual(len(context['tools']), 3)
                self.assertTrue(all(not Path(r['path']).is_absolute()
                                    for r in context['manifests'] + context['tools']))


if __name__ == '__main__':
    unittest.main()
