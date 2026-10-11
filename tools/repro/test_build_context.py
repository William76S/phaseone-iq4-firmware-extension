"""Check that a build cannot silently combine edited manifests or drivers."""
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import build


class BuildContextTests(unittest.TestCase):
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
