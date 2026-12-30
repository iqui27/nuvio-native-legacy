"""Validate the media bytes, manifest, alignment and one-use test signature."""
import hashlib
import json
import os
from pathlib import Path
import secrets
import subprocess
from tempfile import TemporaryDirectory
from xml.etree import ElementTree
from zipfile import ZIP_STORED, ZipFile

os.umask(0o077)
os.chdir(Path(__file__).resolve().parent)
src = Path("apk/app/build/outputs/apk/release/app-release-unsigned.apk")
dst = Path("PlayLab-4k-loop-v4-release.apk")
name = "space.nuvio.playlab.ab301226"
android = "{http://schemas.android.com/apk/res/android}"
tools = Path(os.environ["ANDROID_HOME"]) / "build-tools/35.0.0"
media = json.loads(Path("media.json").read_text())
if dst.exists():
    raise SystemExit("APK já existe")
if set(media) != {"avc.mkv"}:
    raise SystemExit("Lista de vídeos incorreta")
manifests = list(Path("apk/app/build/intermediates/merged_manifests/release").rglob("AndroidManifest.xml"))
if len(manifests) != 1:
    raise SystemExit("Manifesto ausente ou ambíguo")
manifest = ElementTree.parse(manifests[0]).getroot()
app = manifest.find("application")
if (manifest.get("package") != name or manifest.get(android + "versionCode") != "4" or
        app.get(android + "allowBackup") != "false" or
        app.get(android + "usesCleartextTraffic") != "false" or
        app.get(android + "debuggable", "false") != "false" or
        [child.get(android + "name") for child in manifest if "permission" in child.tag]
        != ["android.permission.INTERNET"] or
        app.get(android + "networkSecurityConfig") != "@xml/network" or
        [e.get(android + "name") for e in app.findall("activity")] != [name + ".LabActivity"] or
        [e.get(android + "name") for e in app.findall(".//action")] != ["android.intent.action.MAIN"] or
        app.findall(".//data") or
        any(app.findall(tag) for tag in ("activity-alias", "provider", "service", "receiver"))):
    raise SystemExit("Escopo do manifesto divergente")


def digest(stream):
    h = hashlib.sha256()
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        h.update(chunk)
    return h.hexdigest()


def check_assets(path):
    with ZipFile(path) as z:
        files = [entry for entry in z.namelist() if entry.startswith("assets/")]
        # Android Gradle Plugin may add two small baseline profiles for ART.
        profiles = {"assets/dexopt/baseline.prof": bytes.fromhex("70726f00"),
                    "assets/dexopt/baseline.profm": bytes.fromhex("70726d00")}
        for record, magic in profiles.items():
            if record in files:
                if z.getinfo(record).file_size > 65536 or not z.read(record).startswith(magic):
                    raise SystemExit("Perfil ART inválido")
                files.remove(record)
        if sorted(files) != sorted("assets/" + f for f in media):
            raise SystemExit("Assets adicionais ou ausentes")
        if any(x.startswith("lib/") for x in z.namelist()):
            raise SystemExit("Código nativo inesperado")
        for key in media:
            item = z.getinfo("assets/" + key)
            if item.compress_type != ZIP_STORED:
                raise SystemExit("Asset exige descompressão durante a leitura")
            with z.open(item) as stream:
                if digest(stream) != media[key]["sha256_file"]:
                    raise SystemExit("Asset diferente do relatório")


check_assets(src)
with TemporaryDirectory(prefix="sign-", dir=".") as folder:
    ks = Path(folder) / "test-only.p12"
    env = {**os.environ, "PLAYLAB_SIGN": secrets.token_urlsafe(32)}
    subprocess.run(["keytool", "-genkeypair", "-alias", "lab", "-keystore", str(ks),
                    "-storetype", "PKCS12", "-storepass:env", "PLAYLAB_SIGN", "-keyalg", "RSA",
                    "-keysize", "2048", "-validity", "7", "-dname", "CN=PlayLab Loopback Test"],
                   check=True, env=env)
    subprocess.run([str(tools / "apksigner"), "sign", "--ks", str(ks),
                    "--ks-pass", "env:PLAYLAB_SIGN", "--ks-key-alias", "lab",
                    "--v4-signing-enabled", "false", "--out", str(dst), str(src)],
                   check=True, env=env)
    subprocess.run([str(tools / "apksigner"), "verify", "--verbose", "--print-certs", str(dst)],
                   check=True)
    subprocess.run([str(tools / "zipalign"), "-c", "4", str(dst)], check=True)
    check_assets(dst)
    report = subprocess.check_output([str(tools / "aapt"), "dump", "badging", str(dst)], text=True)
    if (not report.startswith("package: name='" + name + "' versionCode='4'") or
            "application-debuggable" in report or
            [line for line in report.splitlines() if line.startswith("uses-permission")] !=
            ["uses-permission: name='android.permission.INTERNET'"] or
            "leanback-launchable-activity: name='" + name + ".LabActivity'" not in report):
        raise SystemExit("Identidade, permissões ou configuração incorretas")
for line in report.splitlines():
    if line.startswith(("package:", "sdkVersion:", "targetSdkVersion:", "leanback-launchable-activity:")):
        print(line)
print("Permission INTERNET only. Uncompressed AVC asset matches media.json.")
with dst.open("rb") as stream:
    print("sha256", digest(stream), "bytes", dst.stat().st_size)
