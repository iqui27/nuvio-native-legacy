#!/usr/bin/env python3
"""Compile Nuvio's Android sources against pinned AARs, without an APK or device."""
import argparse
import hashlib
import os
import re
import subprocess
import tempfile
import zipfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
APP = ROOT / "android/app"
SRC = APP / "src/main/java"
CACHE = ROOT / "android/build/play-media3"
GRADLE_HOME = Path(os.getenv("GRADLE_USER_HOME", Path.home() / ".gradle"))
GRADLE = Path(os.getenv("GRADLE_RO_DEP_CACHE", GRADLE_HOME / "caches")) / "modules-2/files-2.1"
HLS = "androidx/media3/exoplayer/hls/HlsChunkSource"
JDK = Path(os.environ["JAVA_HOME"]) / "bin" if "JAVA_HOME" in os.environ else Path("")
LOCK = Path(__file__).with_name("artifacts.lock")


def verify_pins(production, ffmpeg_build):
    lock = {coordinate: digest for digest, coordinate in
            (line.split() for line in LOCK.read_text().splitlines())}
    declarations = re.findall(r'"androidx\.media3:([\w-]+):([^@"\s]+)(?:@aar)?"', production)
    modules = dict(declarations)
    pinned = modules.get("media3-exoplayer")
    required = {"media3-exoplayer", "media3-exoplayer-hls", "media3-exoplayer-dash", "media3-decoder"}
    if not required.issubset(modules) or any(version != pinned for _, version in declarations):
        raise SystemExit("Media3 production modules are missing or out of sync")
    for module in modules:
        if f"androidx.media3:{module}:{pinned}@aar" not in lock:
            raise SystemExit(f"Missing {module} {pinned} in artifacts.lock")
    ffmpeg = re.search(r'"(org\.jellyfin\.media3:media3-ffmpeg-decoder:([\d.]+)\+\d+)"', production)
    if not ffmpeg or ffmpeg[2] != pinned:
        raise SystemExit("Production FFmpeg and Media3 versions differ")
    digest = lock.get(ffmpeg[1] + "@aar")
    if not digest or f"AAR_HASH={digest}" not in ffmpeg_build.splitlines():
        raise SystemExit("FFmpeg SHA-256 differs from tools/android/ffmpeg-android.sh")
    print(f"Media3 {pinned}, FFmpeg {ffmpeg[1].split(':')[-1]} pins: OK", flush=True)
    return pinned


def dependencies(version, fetch):
    files = {}
    for line in LOCK.read_text().splitlines():
        digest, coordinate = line.split()
        gav, ext = coordinate.split("@")
        group, artifact, release = gav.split(":")
        if group == "androidx.media3" and release != version:
            continue
        name = f"{artifact}-{release}.{ext}"
        gradle_dir = GRADLE / group / artifact / release
        paths = [CACHE / name, CACHE.parent / "play-jvm" / name, *gradle_dir.glob("*/" + name)]
        path = next((p for p in paths if p.is_file()), None)
        if path is None:
            if not fetch:
                raise SystemExit(f"Missing {name}. Use --fetch for pinned Maven dependencies")
            CACHE.mkdir(parents=True, exist_ok=True)
            host = ("https://dl.google.com/dl/android/maven2/" if group.startswith("androidx.")
                    else "https://repo.maven.apache.org/maven2/")
            url = f"{host}{group.replace('.', '/')}/{artifact}/{release}/{name}".replace("+", "%2B")
            with tempfile.TemporaryDirectory(dir=CACHE) as download:
                part = Path(download) / name
                subprocess.run(["curl", "-fsSL", "--proto", "=https", "--max-time", "120",
                                "--retry", "2", url, "-o", str(part)], check=True)
                if hashlib.sha256(part.read_bytes()).hexdigest() != digest:
                    raise SystemExit(f"Checksum mismatch: {name}")
                path = part.replace(CACHE / name)
        elif hashlib.sha256(path.read_bytes()).hexdigest() != digest:
            raise SystemExit(f"Checksum mismatch: {name}")
        files[name] = path
    if f"media3-exoplayer-hls-{version}.aar" not in files:
        raise SystemExit(f"Missing Media3 {version} in artifacts.lock")
    return files


def classpath(files):
    return os.pathsep.join(map(str, files))


def extract_aar(path, output):
    with zipfile.ZipFile(path) as aar:
        data = aar.read("classes.jar")
        metadata = "META-INF/com/android/build/gradle/aar-metadata.properties"
        props = aar.read(metadata).decode() if metadata in aar.namelist() else ""
        sdk = re.search(r"(?m)^minCompileSdk=(\d+)", props)
    output.write_bytes(data)
    return int(sdk[1]) if sdk else 0


def strip_hls(jar, out):
    overlay = re.compile(re.escape(HLS) + r"(\$.*)?\.class")
    with zipfile.ZipFile(jar) as source, zipfile.ZipFile(out, "w") as target:
        if HLS + ".class" not in source.namelist():
            raise SystemExit("Missing upstream HlsChunkSource")
        for name in source.namelist():
            if not overlay.fullmatch(name):
                target.writestr(name, source.read(name))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--candidate", action="store_true", help="try upstream 1.11.2 on API 36")
    mode.add_argument("--pins-only", action="store_true", help="check production versions and FFmpeg SHA without SDK")
    parser.add_argument("--fetch", action="store_true", help="download missing pinned jars and AARs")
    args = parser.parse_args()
    production = (APP / "build.gradle.kts").read_text()
    pinned = verify_pins(production, (ROOT / "tools/android/ffmpeg-android.sh").read_text())
    if args.pins_only:
        return 0
    compile_sdk = int(re.search(r"compileSdk\s*=\s*(\d+)", production)[1])
    version, sdk = ("1.11.2", 36) if args.candidate else (pinned, compile_sdk)
    sdk_root = Path(os.getenv("ANDROID_HOME", os.getenv("ANDROID_SDK_ROOT", Path.home() / "Library/Android/sdk")))
    android = sdk_root / f"platforms/android-{sdk}/android.jar"
    if not android.is_file():
        android = CACHE / ("android.jar" if sdk == 35 else f"android-{sdk}.jar")
    sdl = Path(os.getenv("NUVIO_ANDROID_CACHE", Path.home() / ".cache/nuvio-android")) / "src"
    if not (sdl / "SDL2-2.30.9").is_dir():
        sdl = CACHE
    sdl = sdl / "SDL2-2.30.9/android-project/app/src/main/java"
    if not android.is_file() or not (sdl / "org/libsdl/app/SDLActivity.java").is_file():
        raise SystemExit(f"Need android-{sdk}/android.jar and SDL2-2.30.9 Java sources")
    files = dependencies(version, args.fetch)
    CACHE.mkdir(exist_ok=True, parents=True)
    with tempfile.TemporaryDirectory(prefix="play-check-", dir=CACHE) as out:
        return compile_player(Path(out), files, version, compile_sdk, sdk, android, sdl, args.candidate)


def compile_player(tmp, files, version, compile_sdk, sdk, android, sdl, candidate):
    compiler = [p for n, p in files.items() if n.startswith(("kotlin", "trove4j", "annotations-"))]
    inputs = [android, files["kotlin-stdlib-2.0.21.jar"]]
    inputs += [p for p in files.values() if p.suffix == ".jar" and p not in compiler]
    min_sdk = 0
    original = tmp / f"media3-exoplayer-hls-{version}.jar"
    for artifact in files.values():
        if artifact.suffix != ".aar":
            continue
        jar = tmp / (artifact.stem + ".jar")
        min_sdk = max(min_sdk, extract_aar(artifact, jar))
        inputs.append(jar)
    print(f"Media3 {version}, minCompileSdk {min_sdk}, project {compile_sdk}, test {sdk}", flush=True)
    if min_sdk > sdk:
        raise SystemExit("AAR requires higher compileSdk")
    patched = tmp / "patched.jar"
    strip_hls(original, patched)
    overlay_cp = [patched if p == original else p for p in inputs]
    overlay = tmp / "overlay"
    overlay.mkdir()
    javac = [str(JDK / "javac"), "-proc:none", "-nowarn", "-source", "17", "-target", "17"]
    overlay_result = subprocess.run([*javac, "-classpath", classpath(overlay_cp), "-d", str(overlay),
                                     str(SRC / (HLS + ".java"))])
    print("Local HLS overlay:", "FAIL" if overlay_result.returncode else "OK", flush=True)
    if not candidate:
        if overlay_result.returncode:
            return overlay_result.returncode
        inputs = [overlay, *overlay_cp]
    build_config = tmp / "BuildConfig.kt"
    build_config.write_text("package space.nuvio.nativelegacy\n"
                            "object BuildConfig { const val NUVIO_AUDIO_DELAY_EXPERIMENT = true }\n")
    sources = sorted(SRC.rglob("*.kt"))
    result = subprocess.run([str(JDK / "java"), "-Xmx720m", "-XX:ActiveProcessorCount=2",
                             "-XX:+UseSerialGC", "-XX:TieredStopAtLevel=1",
                             "-cp", classpath(compiler), "org.jetbrains.kotlin.cli.jvm.K2JVMCompiler",
                             "-no-reflect", "-no-stdlib", "-nowarn", "-jvm-target", "17",
                             "-classpath", classpath(inputs), f"-Xjava-source-roots={sdl}",
                             "-d", str(tmp / "app"), *map(str, sources), str(build_config), str(sdl)])
    print(f"Kotlin {len(sources)} sources, {'stock HLS' if candidate else 'patched HLS'}:",
          "FAIL" if result.returncode else "OK")
    return result.returncode or overlay_result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
