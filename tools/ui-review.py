#!/usr/bin/env python3
"""Build, navigation and local UI evidence for Gemini; Python standard library only."""
import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shutil
import struct
import subprocess
import sys
import time
import zlib

ROOT = Path(__file__).resolve().parents[1]
PACKAGE = "space.nuvio.nativelegacy.strictdebug"
KEYS = {"up": "19", "down": "20", "left": "21", "right": "22", "ok": "23", "back": "4"}


def run(command, **kwargs):
    return subprocess.run(command, cwd=ROOT, check=True, **kwargs)


def adb_path():
    sdk = os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
    if not sdk and os.name == "nt":
        sdk = str(Path(os.environ.get("LOCALAPPDATA", "")) / "Android/Sdk")
    candidate = Path(sdk or "") / "platform-tools" / ("adb.exe" if os.name == "nt" else "adb")
    return str(candidate) if candidate.is_file() else shutil.which("adb")


def adb(serial):
    executable = adb_path()
    if not executable:
        raise ValueError("ADB ausente: instale platform-tools e configure ANDROID_HOME.")
    result = run([executable, "devices"], capture_output=True, text=True).stdout
    devices = [line.split()[0] for line in result.splitlines()[1:]
               if len(line.split()) == 2 and line.split()[1] == "device"]
    if serial:
        if serial not in devices:
            raise ValueError("Dispositivo nao conectado/autorizado: " + serial)
    elif len(devices) == 1:
        serial = devices[0]
    else:
        raise ValueError("Conecte e autorize um dispositivo; use --serial se houver mais de um.")
    return [executable, "-s", serial]


def desktop():
    if platform.system() not in ("Linux", "Darwin"):
        raise ValueError("Preview desktop exige Linux/WSL com display ou macOS. Veja docs/automacao/GEMINI-UI.md.")


def doctor(target):
    checks = {"python": sys.version.split()[0], "host": platform.system(), "target": target}
    if target == "android":
        java_home = os.environ.get("JAVA_HOME")
        java = str(Path(java_home) / "bin/java") if java_home else shutil.which("java")
        checks["java"] = run([java, "-version"], capture_output=True, text=True).stderr.strip() if java else "AUSENTE (exige JDK 17)"
        sdk = os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
        if not sdk and os.name == "nt":
            sdk = str(Path(os.environ.get("LOCALAPPDATA", "")) / "Android/Sdk")
        checks["sdk"] = sdk or "AUSENTE"
        for part in ("ndk/27.2.12479018", "platforms/android-35", "build-tools/35.0.0", "cmake/3.22.1"):
            checks[part] = bool(sdk and (Path(sdk) / part).is_dir())
        checks["adb"] = adb_path() or "AUSENTE"
        if adb_path():
            checks["devices"] = run([adb_path(), "devices"], capture_output=True, text=True).stdout.strip()
        checks["build_host"] = "macOS/Linux; tools/android.sh nao foi validado no Windows"
    else:
        checks["supported_host"] = platform.system() in ("Linux", "Darwin")
        checks["compiler"] = shutil.which("cc")
        checks["pkg_config"] = shutil.which("pkg-config")
        checks["display"] = os.environ.get("DISPLAY") or os.environ.get("WAYLAND_DISPLAY")
        if platform.system() == "Linux" and checks["pkg_config"]:
            checks["linux_dependencies"] = subprocess.run(
                ["pkg-config", "--exists", "sdl2", "SDL2_image", "SDL2_ttf", "glesv2", "egl", "zlib"],
                cwd=ROOT).returncode == 0
    print(json.dumps(checks, indent=2, ensure_ascii=False))


def bmp_png(data):
    """Convert the app's uncompressed 32-bit BMP capture to PNG."""
    if len(data) < 54 or data[:2] != b"BM":
        raise ValueError("Captura BMP invalida.")
    offset = struct.unpack_from("<I", data, 10)[0]
    width, height = struct.unpack_from("<ii", data, 18)
    bpp, compression = struct.unpack_from("<HI", data, 28)
    if width <= 0 or height <= 0 or bpp != 32 or compression != 0:
        raise ValueError("Formato diferente do BMP 32-bit produzido pelo app.")
    if len(data) != offset + width * height * 4:
        raise ValueError("Captura BMP incompleta.")
    rows = []
    for y in reversed(range(height)):
        row = data[offset + y * width * 4:offset + (y + 1) * width * 4]
        rgb = bytearray(width * 3)
        rgb[0::3], rgb[1::3], rgb[2::3] = row[2::4], row[1::4], row[0::4]
        rows.append(b"\0" + rgb)

    def chunk(kind, payload):
        return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", zlib.crc32(kind + payload))

    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(b"".join(rows))) + chunk(b"IEND", b""))


def capture(args, device):
    # Never overwrite evidence or accept path traversal in the issue/screen names.
    for value in (args.issue, args.screen):
        if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]{0,79}", value):
            raise ValueError("Issue/tela: use de 1 a 80 letras ASCII, numeros, - ou _.")
    if args.target == "android":
        focus = run(device + ["shell", "dumpsys", "window", "windows"], capture_output=True, text=True).stdout
        if not any(PACKAGE in line for line in focus.splitlines() if "mCurrentFocus" in line or "mFocusedApp" in line):
            raise ValueError("O app strictdebug precisa estar em primeiro plano para capturar.")
        data = run(device + ["exec-out", "screencap", "-p"], capture_output=True).stdout
        if not data.startswith(b"\x89PNG\r\n\x1a\n"):
            raise ValueError("ADB nao retornou PNG.")
    else:
        desktop()
        shot = Path("/tmp/nuvio-shot.bmp")
        previous = shot.stat().st_mtime_ns if shot.exists() else None
        request = Path("/tmp/nuvio-shot-req")
        if request.exists() and request.stat().st_size:
            raise ValueError("Captura anterior ainda pendente; aguarde o app antes de repetir.")
        request.write_text("1\n")
        deadline = time.monotonic() + args.timeout
        while not shot.exists() or shot.stat().st_mtime_ns == previous:
            if time.monotonic() >= deadline:
                raise ValueError("Captura expirou: abra uma unica instancia do app neste host/usuario.")
            time.sleep(0.1)
        data = bmp_png(shot.read_bytes())
    revision, dirty, metadata_error = None, None, None
    # Windows Git avoids slow Linux stat calls for every file on a mounted NTFS checkout.
    git = shutil.which("git.exe") if os.environ.get("WSL_DISTRO_NAME") and str(ROOT).startswith("/mnt/") else None
    git = git or "git"
    try:
        revision = run([git, "rev-parse", "HEAD"], capture_output=True, text=True, timeout=5).stdout.strip()
        dirty = bool(run([git, "--no-optional-locks", "status", "--porcelain"],
                         capture_output=True, text=True, timeout=10).stdout.strip())
    except (OSError, subprocess.SubprocessError) as error:
        # A slow Windows-mounted checkout must not discard a successful screenshot.
        metadata_error = str(error)
    folder = ROOT / "build/ui-review" / args.issue / datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    folder.mkdir(parents=True, exist_ok=False)
    output = folder / (args.screen + ".png")
    output.write_bytes(data)
    metadata = {"issue": args.issue, "screen": args.screen, "target": args.target,
                "captured_at": datetime.now(timezone.utc).isoformat(), "source_commit": revision,
                "source_dirty": dirty, "note": args.note, "image": output.name,
                "image_sha256": hashlib.sha256(data).hexdigest(),
                "build_provenance": "Informar APK/binario e comando de build na nota; source_commit identifica o checkout, nao prova a origem do binario."}
    if metadata_error:
        metadata["metadata_error"] = metadata_error
        print("Aviso: metadados Git incompletos; veja evidence.json.", file=sys.stderr)
    if device:
        metadata["serial"] = device[2]
    (folder / "evidence.json").write_text(json.dumps(metadata, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    print(output)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--target", choices=("desktop", "android"), default="desktop")
    parser.add_argument("--serial", help="Serial ADB; obrigatorio com varios dispositivos")
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("doctor")
    sub.add_parser("build")
    launch = sub.add_parser("run")
    launch.add_argument("--account", action="store_true", help="Login e sync reais em perfil local separado; exige build com servidor configurado")
    install = sub.add_parser("install")
    install.add_argument("apk", type=Path)
    key = sub.add_parser("key")
    key.add_argument("key", choices=KEYS)
    shot = sub.add_parser("capture")
    shot.add_argument("--issue", required=True)
    shot.add_argument("--screen", required=True)
    shot.add_argument("--note", required=True, help="Passos, modo TV/Mobile e APK/binario usado")
    shot.add_argument("--timeout", type=float, default=15)
    args = parser.parse_args()
    if args.command == "doctor":
        doctor(args.target)
        return
    if args.command == "build":
        desktop()
        script = "tools/android.sh" if args.target == "android" else "tools/mac.sh" if platform.system() == "Darwin" else "tools/linux.sh"
        env = os.environ.copy()
        env["NUVIO_MAC_SO_COMPILAR"] = "1"
        flags = ["--debug-only"] if args.target == "android" else ["--build"] if platform.system() == "Linux" else []
        run(["bash", script] + flags, env=env)
        return
    device = adb(args.serial) if args.target == "android" else None
    if args.command == "install":
        if not device:
            raise ValueError("install exige --target android.")
        apk = args.apk.resolve()
        if not apk.is_file():
            raise ValueError("APK nao encontrado.")
        # Check the actual package; filenames do not prove this is a debug build.
        aapt = shutil.which("aapt")
        sdk = os.environ.get("ANDROID_HOME") or os.environ.get("ANDROID_SDK_ROOT")
        if not sdk and os.name == "nt":
            sdk = str(Path(os.environ.get("LOCALAPPDATA", "")) / "Android/Sdk")
        candidate = Path(sdk or "") / "build-tools/35.0.0" / ("aapt.exe" if os.name == "nt" else "aapt")
        if candidate.is_file():
            aapt = str(candidate)
        if not aapt:
            raise ValueError("Instale build-tools 35.0.0 para verificar o applicationId do APK.")
        info = run([aapt, "dump", "badging", str(apk)], capture_output=True, text=True).stdout
        if not re.search(r"^package: name='" + re.escape(PACKAGE) + r"'", info, re.M):
            raise ValueError("Use apenas APK com applicationId " + PACKAGE)
        run(device + ["install", "-r", str(apk)])
        print("APK SHA-256:", hashlib.sha256(apk.read_bytes()).hexdigest())
    elif args.command == "run":
        if device:
            run(device + ["shell", "am", "start", "-W", "-n", PACKAGE + "/space.nuvio.nativelegacy.NuvioActivity"])
        else:
            desktop()
            env = os.environ.copy()
            env["NUVIO_UI_PREVIEW"] = "0" if args.account else "1"
            env["NUVIO_DADOS"] = str(ROOT / "build/ui-review" / ("account-profile" if args.account else "profile"))
            Path(env["NUVIO_DADOS"]).mkdir(parents=True, exist_ok=True)
            if platform.system() == "Darwin":
                binary = Path(os.environ.get("NUVIO_MAC_BIN") or str(Path(os.environ.get("TMPDIR") or "/tmp") / "nuvio-native-legacy-mac"))
            else:
                binary = ROOT / "build/linux/nuvio-native-legacy"
            if not binary.is_file():
                raise ValueError("Binario ausente: execute o comando build antes de run.")
            run([str(binary), str(ROOT / "deploy/app/art")], env=env)
    elif args.command == "key":
        if device:
            run(device + ["shell", "input", "keyevent", KEYS[args.key]])
        else:
            desktop()
            mailbox = Path("/tmp/nuvio-key")
            if mailbox.exists() and mailbox.stat().st_size:
                raise ValueError("Tecla anterior ainda nao consumida; aguarde o app.")
            mailbox.write_text(args.key + "\n")
    elif args.command == "capture":
        if not 0 < args.timeout <= 60:
            raise ValueError("Timeout deve ser maior que zero e no maximo 60 segundos.")
        capture(args, device)


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, subprocess.CalledProcessError) as error:
        print("ui-review:", error, file=sys.stderr)
        sys.exit(1)
