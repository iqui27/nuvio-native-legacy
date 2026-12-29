"""Focused checks for UI evidence tooling; no device or SDK required."""
import argparse
import importlib.util
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import MagicMock, patch
import zlib

SPEC = importlib.util.spec_from_file_location("ui_review", Path(__file__).resolve().parents[1] / "tools/ui-review.py")
ui = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(ui)


def bmp(pixels):
    header = bytearray(54)
    header[:2] = b"BM"
    struct.pack_into("<I", header, 10, 54)
    struct.pack_into("<IiiHHI", header, 14, 40, 1, len(pixels), 1, 32, 0)
    return bytes(header) + b"".join(bytes(pixel) for pixel in pixels)


class EvidenceTests(unittest.TestCase):
    def test_png_preserves_top_bottom_and_converts_bgr(self):
        # BMP bottom row blue, top row red; alpha is discarded.
        png = ui.bmp_png(bmp([(255, 0, 0, 0), (0, 0, 255, 0)]))
        self.assertEqual(png[:8], b"\x89PNG\r\n\x1a\n")
        chunks = {}
        cursor = 8
        while cursor < len(png):
            size = struct.unpack_from(">I", png, cursor)[0]
            kind = png[cursor + 4:cursor + 8]
            payload = png[cursor + 8:cursor + 8 + size]
            crc = struct.unpack_from(">I", png, cursor + 8 + size)[0]
            self.assertEqual(crc, zlib.crc32(kind + payload))
            chunks[kind] = payload
            cursor += size + 12
        self.assertEqual(struct.unpack(">IIBBBBB", chunks[b"IHDR"]), (1, 2, 8, 2, 0, 0, 0))
        self.assertEqual(zlib.decompress(chunks[b"IDAT"]), b"\0\xff\0\0\0\0\0\xff")

    def test_rejects_partial_or_wrong_bmp(self):
        data = bmp([(0, 0, 0, 0)])
        for invalid in (b"", data[:-1], b"XX" + data[2:]):
            with self.subTest(invalid=invalid[:2]), self.assertRaises(ValueError):
                ui.bmp_png(invalid)

    def test_rejects_issue_path_traversal(self):
        args = argparse.Namespace(issue="../private", screen="before")
        with self.assertRaises(ValueError):
            ui.capture(args, None)

    def test_does_not_return_previous_capture_when_app_is_closed(self):
        args = argparse.Namespace(issue="ui-1", screen="before", target="desktop", timeout=0.1)
        old = MagicMock()
        old.exists.return_value = True
        old.stat.return_value.st_mtime_ns = 123
        request = MagicMock()
        request.exists.return_value = False
        with patch.object(ui, "desktop"), patch.object(ui, "Path", side_effect=[old, request]), \
                patch.object(ui.time, "monotonic", side_effect=[0, 1]):
            with self.assertRaisesRegex(ValueError, "expirou"):
                ui.capture(args, None)
        old.read_bytes.assert_not_called()

    def test_android_capture_requires_debug_app_in_foreground(self):
        args = argparse.Namespace(issue="ui-1", screen="before", target="android")
        with patch.object(ui, "run", return_value=subprocess.CompletedProcess([], 0, stdout="mCurrentFocus=other.app")) as command:
            with self.assertRaisesRegex(ValueError, "primeiro plano"):
                ui.capture(args, ["adb", "-s", "device"])
        self.assertEqual(command.call_count, 1)

    def test_capture_saves_png_and_checkout_metadata(self):
        args = argparse.Namespace(issue="ui-1", screen="before", target="android", note="Mobile; APK hash abc")
        png = ui.bmp_png(bmp([(0, 0, 255, 0)]))
        results = [
            subprocess.CompletedProcess([], 0, stdout="mCurrentFocus=" + ui.PACKAGE),
            subprocess.CompletedProcess([], 0, stdout=png),
            subprocess.CompletedProcess([], 0, stdout="commit123\n"),
            subprocess.CompletedProcess([], 0, stdout=" M src/main.c\n"),
        ]
        with tempfile.TemporaryDirectory() as folder, patch.object(ui, "ROOT", Path(folder)), \
                patch.object(ui, "run", side_effect=results), patch("builtins.print"):
            ui.capture(args, ["adb", "-s", "phone"])
            image = next(Path(folder).rglob("before.png"))
            self.assertEqual(image.read_bytes(), png)
            metadata = json.loads(image.with_name("evidence.json").read_text(encoding="utf-8"))
            self.assertEqual(metadata["source_commit"], "commit123")
            self.assertTrue(metadata["source_dirty"])
            self.assertEqual(metadata["serial"], "phone")
            self.assertEqual(metadata["note"], args.note)

    def test_git_timeout_preserves_image_and_marks_metadata_unknown(self):
        args = argparse.Namespace(issue="ui-1", screen="before", target="android", note="Mobile")
        png = ui.bmp_png(bmp([(0, 0, 255, 0)]))
        results = [
            subprocess.CompletedProcess([], 0, stdout="mCurrentFocus=" + ui.PACKAGE),
            subprocess.CompletedProcess([], 0, stdout=png),
            subprocess.CompletedProcess([], 0, stdout="commit123\n"),
            subprocess.TimeoutExpired(["git", "status"], 10),
        ]
        with tempfile.TemporaryDirectory() as folder, patch.object(ui, "ROOT", Path(folder)), \
                patch.object(ui, "run", side_effect=results), patch("builtins.print"):
            ui.capture(args, ["adb", "-s", "phone"])
            image = next(Path(folder).rglob("before.png"))
            self.assertEqual(image.read_bytes(), png)
            metadata = json.loads(image.with_name("evidence.json").read_text(encoding="utf-8"))
            self.assertIsNone(metadata["source_dirty"])
            self.assertIn("timed out", metadata["metadata_error"])

    def test_run_uses_existing_binary_without_rebuilding(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            binary = root / "build/linux/nuvio-native-legacy"
            binary.parent.mkdir(parents=True)
            binary.touch()
            with patch.object(ui.sys, "argv", ["ui-review", "run"]), \
                    patch.object(ui, "ROOT", root), patch.object(ui.platform, "system", return_value="Linux"), \
                    patch.object(ui, "run") as command:
                ui.main()
            self.assertEqual(command.call_args.args[0], [str(binary), str(root / "deploy/app/art")])
            self.assertEqual(command.call_args.kwargs["env"]["NUVIO_UI_PREVIEW"], "1")
            self.assertEqual(command.call_args.kwargs["env"]["NUVIO_DADOS"], str(root / "build/ui-review/profile"))
            self.assertTrue((root / "build/ui-review/profile").is_dir())

    def test_account_run_enables_login_in_separate_profile(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            binary = root / "build/linux/nuvio-native-legacy"
            binary.parent.mkdir(parents=True)
            binary.touch()
            with patch.object(ui.sys, "argv", ["ui-review", "run", "--account"]), \
                    patch.object(ui, "ROOT", root), patch.object(ui.platform, "system", return_value="Linux"), \
                    patch.object(ui, "run") as command:
                ui.main()
            env = command.call_args.kwargs["env"]
            self.assertEqual(env["NUVIO_UI_PREVIEW"], "0")
            self.assertEqual(env["NUVIO_DADOS"], str(root / "build/ui-review/account-profile"))
            self.assertTrue(Path(env["NUVIO_DADOS"]).is_dir())

    def test_install_rejects_production_package(self):
        with tempfile.TemporaryDirectory() as folder:
            apk = Path(folder) / "misleading-debug.apk"
            apk.write_bytes(b"fake")
            with patch.object(ui.sys, "argv", ["ui-review", "--target", "android", "install", str(apk)]), \
                    patch.object(ui, "adb", return_value=["adb", "-s", "device"]), \
                    patch.object(ui.shutil, "which", return_value="aapt"), \
                    patch.object(ui, "run", return_value=subprocess.CompletedProcess([], 0, stdout="package: name='space.nuvio.nativelegacy'")) as command:
                with self.assertRaisesRegex(ValueError, "applicationId"):
                    ui.main()
            self.assertEqual(command.call_count, 1)
            self.assertEqual(command.call_args.args[0][1:3], ["dump", "badging"])


if __name__ == "__main__":
    unittest.main()
