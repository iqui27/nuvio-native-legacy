"""The mounted Mac DMG copy must be Apple Silicon arm64, not only present."""
import importlib.util
import os
from pathlib import Path
import plistlib
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
PROOF = ROOT / 'tools/desktop-proof.py'


def load_proof():
    spec = importlib.util.spec_from_file_location('desktop_proof', PROOF)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def mount_only_source():
    text = PROOF.read_text()
    start = text.index("if '--mount-only' in sys.argv:")
    end = text.index("run('7zz', 't', str(dmg))", start)
    return text[start:end]


class MountedDmgArm64Contract(unittest.TestCase):
    def test_mount_only_checks_arm64_lipo_and_signature(self):
        block = mount_only_source()
        self.assertIn('audit_mounted_dmg', block)
        source = PROOF.read_text()
        start = source.index('def audit_mounted_dmg(')
        end = source.index('\ndef audit_unpacked_app(', start)
        mounted = source[start:end]
        bundle = source[source.index('def audit_app_bundle('):start]
        combined = mounted + bundle
        self.assertIn('lipo', combined)
        self.assertIn('arm64', combined)
        self.assertIn('codesign', combined)

    def test_proof_module_is_importable_without_artifacts(self):
        proof = load_proof()
        self.assertTrue(callable(getattr(proof, 'audit_mounted_dmg', None)))


@unittest.skipUnless(sys.platform == 'darwin', 'DMG mount audit requires macOS')
class MountedDmgArm64Runtime(unittest.TestCase):
    def make_dmg(self, directory, arch):
        root = Path(directory)
        app = root / 'src' / 'Nuvio.app'
        binary = app / 'Contents/MacOS/Nuvio'
        binary.parent.mkdir(parents=True)
        source = root / 'main.c'
        source.write_text('int main(void) { return 0; }\n')
        subprocess.check_call(['cc', '-arch', arch, str(source), '-o', str(binary)])
        with open(app / 'Contents/Info.plist', 'wb') as handle:
            plistlib.dump({
                'CFBundleExecutable': 'Nuvio',
                'CFBundleIdentifier': 'app.nuvio.desktop',
                'CFBundleName': 'Nuvio',
                'CFBundlePackageType': 'APPL',
                'CFBundleShortVersionString': '2.1',
                'CFBundleVersion': '2.1',
            }, handle)
        subprocess.check_call(['codesign', '--force', '--sign', '-', str(app)],
                              stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        os.symlink('/Applications', root / 'src' / 'Applications')
        dmg = root / f'Nuvio-mac-{arch}.dmg'
        subprocess.check_call([
            'hdiutil', 'create', '-ov', '-fs', 'HFS+', '-format', 'UDZO',
            '-volname', 'Nuvio', '-srcfolder', str(root / 'src'), str(dmg),
        ], stdout=subprocess.DEVNULL)
        return dmg

    def test_intel_only_mounted_copy_is_rejected(self):
        proof = load_proof()
        with tempfile.TemporaryDirectory(prefix='nuvio-dmg-x86-') as directory:
            dmg = self.make_dmg(directory, 'x86_64')
            with self.assertRaises(AssertionError):
                proof.audit_mounted_dmg(dmg)

    def test_arm64_mounted_copy_is_accepted(self):
        proof = load_proof()
        with tempfile.TemporaryDirectory(prefix='nuvio-dmg-arm-') as directory:
            dmg = self.make_dmg(directory, 'arm64')
            arches = proof.audit_mounted_dmg(dmg)
            self.assertIn('arm64', arches)

    def test_universal_mounted_copy_keeps_arm64(self):
        proof = load_proof()
        with tempfile.TemporaryDirectory(prefix='nuvio-dmg-univ-') as directory:
            root = Path(directory)
            arm = root / 'arm'
            intel = root / 'intel'
            arm.mkdir()
            intel.mkdir()
            arm_dmg = self.make_dmg(arm, 'arm64')
            intel_dmg = self.make_dmg(intel, 'x86_64')
            # Rebuild a universal executable from the two thin slices.
            mounted_src = root / 'src'
            shutil.copytree(arm / 'src', mounted_src, symlinks=True)
            subprocess.check_call([
                'lipo', '-create',
                str(arm / 'src/Nuvio.app/Contents/MacOS/Nuvio'),
                str(intel / 'src/Nuvio.app/Contents/MacOS/Nuvio'),
                '-output', str(mounted_src / 'Nuvio.app/Contents/MacOS/Nuvio'),
            ])
            subprocess.check_call(
                ['codesign', '--force', '--sign', '-', str(mounted_src / 'Nuvio.app')],
                stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            dmg = root / 'Nuvio-mac-universal.dmg'
            subprocess.check_call([
                'hdiutil', 'create', '-ov', '-fs', 'HFS+', '-format', 'UDZO',
                '-volname', 'Nuvio', '-srcfolder', str(mounted_src), str(dmg),
            ], stdout=subprocess.DEVNULL)
            arches = proof.audit_mounted_dmg(dmg)
            self.assertEqual(set(arches), {'arm64', 'x86_64'})
            self.assertTrue(arm_dmg.is_file() and intel_dmg.is_file())


if __name__ == '__main__':
    unittest.main()
