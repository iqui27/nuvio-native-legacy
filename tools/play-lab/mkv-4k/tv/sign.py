"""Assina somente um APK de laboratório já compilado. A chave descartável não é exportada."""
from pathlib import Path
from tempfile import TemporaryDirectory
from xml.etree import ElementTree
import hashlib
import os
import secrets
import subprocess
from zipfile import ZipFile

os.umask(0o077)
os.chdir(Path(__file__).resolve().parent)
src=Path("apk/app/build/outputs/apk/release/app-release-unsigned.apk")
dst=Path("PlayLab-4k-release.apk")
if dst.exists():
    raise SystemExit("A saída já existe.")
name="space.nuvio.playlab.ab301226"
android="{http://schemas.android.com/apk/res/android}"
tools=Path(os.environ["ANDROID_HOME"])/"build-tools/35.0.0"
manifests=list(Path("apk/app/build/intermediates/merged_manifests/release").rglob("AndroidManifest.xml"))
if len(manifests)!=1: raise SystemExit("Manifesto ausente ou ambíguo")
manifest=ElementTree.parse(manifests[0]).getroot()
app=manifest.find("application")
permissions={e.get(android+"name") for e in manifest.findall("uses-permission")}
if (manifest.get("package")!=name or app.get(android+"allowBackup")!="false" or
    app.get(android+"usesCleartextTraffic")!="false" or app.get(android+"debuggable","false")!="false" or
    permissions-{"android.permission.INTERNET",name+".DYNAMIC_RECEIVER_NOT_EXPORTED_PERMISSION"} or
    [e.get(android+"name") for e in app.findall("activity")] != [name+".LabActivity"] or
    any(app.findall(tag) for tag in ("activity-alias","provider","service","receiver"))):
    raise SystemExit("O APK excede o escopo do laboratório")
with ZipFile(src) as z:
    if z.testzip() or any(x.startswith("lib/") for x in z.namelist()):
        raise SystemExit("APK inválido ou contém bibliotecas nativas")
with TemporaryDirectory(prefix="sign-",dir=".") as folder:
    ks=Path(folder)/"test-only.p12"
    env={**os.environ,"PLAYLAB_SIGN":secrets.token_urlsafe(32)}
    subprocess.run(["keytool","-genkeypair","-alias","lab","-keystore",str(ks),
                    "-storetype","PKCS12","-storepass:env","PLAYLAB_SIGN","-keyalg","RSA",
                    "-keysize","2048","-validity","7","-dname","CN=PlayLab Test"],check=True,env=env)
    subprocess.run([str(tools/"apksigner"),"sign","--ks",str(ks),
                    "--ks-pass","env:PLAYLAB_SIGN","--ks-key-alias","lab","--v4-signing-enabled","false",
                    "--out",str(dst),str(src)],check=True,env=env)
subprocess.run([str(tools/"apksigner"),"verify","--verbose","--print-certs",str(dst)],check=True)
subprocess.run([str(tools/"zipalign"),"-c","4",str(dst)],check=True)
report=subprocess.check_output([str(tools/"aapt"),"dump","badging",str(dst)],text=True)
if not report.startswith("package: name='"+name+"'") or "application-debuggable" in report:
    raise SystemExit("Aplicativo incorreto")
for line in report.splitlines():
    if line.startswith(("package:","uses-permission:","sdkVersion:","targetSdkVersion:","leanback-launchable-activity:")):
        print(line)
print("sha256",hashlib.sha256(dst.read_bytes()).hexdigest(),"bytes",dst.stat().st_size)
