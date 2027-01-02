"""Exercise the macOS packaging preflight without Apple tools or real dylibs."""
import importlib.util
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch


script = Path(__file__).resolve().parents[1] / 'tools/mac-mpv-bundle.py'
spec = importlib.util.spec_from_file_location('mac_mpv_bundle', script)
bundle = importlib.util.module_from_spec(spec)
spec.loader.exec_module(bundle)


class AppleSiliconPreflight(unittest.TestCase):
    def inspect_chain(self, leaf_arches, require='1'):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory).resolve() / 'libmpv.dylib'
            leaf = root.with_name('libcodec.dylib')
            root.touch()
            leaf.touch()

            def run(tool, flag, path):
                if (tool, flag) == ('otool', '-L'):
                    dep = '@loader_path/libcodec.dylib' if path == str(root) else '/usr/lib/libz.dylib'
                    return f'{path}:\n\t{dep} (compatibility version 99.0.0)'
                if (tool, flag) == ('lipo', '-archs'):
                    return 'x86_64 arm64' if path == str(root) else leaf_arches
                self.assertEqual((tool, flag), ('otool', '-l'))
                minimum = '12.0' if path == str(root) else '13.2'
                return f'cmd LC_BUILD_VERSION\n cmdsize 32\n platform 1\n minos {minimum}'

            with patch.object(bundle, 'run', run), patch.dict(os.environ, clear=True):
                if require is not None:
                    os.environ['NUVIO_MAC_REQUIRE_ARM64'] = require
                return bundle.metadata(bundle.closure(root))

    def test_arm64_dependency_limits_universal_root(self):
        self.assertEqual(self.inspect_chain('arm64'), {
            'architectures': ['arm64'], 'minimum_macos': '13.2', 'libraries': 2})

    def test_universal_keeps_both_architectures(self):
        self.assertEqual(self.inspect_chain('x86_64 arm64')['architectures'], ['arm64', 'x86_64'])

    def test_intel_only_dependency_rejected_for_apple_silicon(self):
        with self.assertRaisesRegex(RuntimeError, 'arm64.*libcodec'):
            self.inspect_chain('x86_64')

    def test_default_accepts_intel(self):
        self.assertEqual(self.inspect_chain('x86_64', require=None)['architectures'], ['x86_64'])


if __name__ == '__main__':
    unittest.main()
