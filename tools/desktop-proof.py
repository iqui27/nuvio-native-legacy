#!/usr/bin/env python3
"""Audit existing desktop artifacts. Never rebuild, publish, or install."""
import json
import os
from pathlib import Path
import plistlib
import re
import subprocess
import sys
import tempfile
import zipfile

out = Path(os.environ.get('NUVIO_DESKTOP_OUT', '/Volumes/ExternalSSD/tmp/rev/desktop'))
app = out / 'Nuvio.app'


def run(*args):
    return subprocess.check_output(args, text=True, stderr=subprocess.STDOUT, timeout=120)


def deps(binary):
    return [line.strip().split(' (compatibility')[0]
            for line in run('otool', '-L', str(binary)).splitlines() if line.startswith('\t')]


def mount_point(attach_output):
    return next(line.split('\t')[-1].strip()
                for line in attach_output.splitlines() if '\t/Volumes/' in line)


def audit_app_bundle(bundle, require_arm64=True, expected_arches=None):
    bundle = Path(bundle)
    binary = bundle / 'Contents/MacOS/Nuvio'
    assert binary.is_file(), binary
    arches = set(run('lipo', '-archs', str(binary)).split())
    if require_arm64:
        assert 'arm64' in arches, (binary, sorted(arches))
    if expected_arches is not None:
        assert arches == set(expected_arches), (sorted(arches), sorted(expected_arches))
    run('codesign', '--verify', '--deep', '--strict', str(bundle))
    frameworks = bundle / 'Contents/Frameworks'
    if (frameworks / 'libmpv.2.dylib').is_file():
        for item in [binary, *frameworks.glob('*.dylib'),
                     *[frameworks / f'{n}.framework/Versions/A/{n}'
                       for n in ['SDL2', 'SDL2_image', 'SDL2_ttf']]]:
            assert arches <= set(run('lipo', '-archs', str(item)).split()), item
            weak = set(re.findall(r'cmd LC_LOAD_WEAK_DYLIB\s+cmdsize \d+\s+name (.*?) \(offset',
                                  run('otool', '-l', str(item))))
            for dep in deps(item):
                if dep in weak and dep.startswith('@rpath/') and not (frameworks / dep.removeprefix('@rpath/')).exists():
                    continue  # Optional SDL_image AVIF/WebP acceleration.
                assert not dep.startswith(('/opt/homebrew/', '/usr/local/')), (item, dep)
                if dep.startswith('@loader_path/'):
                    assert (item.parent / dep.removeprefix('@loader_path/')).exists(), (item, dep)
                elif dep.startswith('@rpath/'):
                    assert (frameworks / dep.removeprefix('@rpath/')).exists(), (item, dep)
                else:
                    assert dep.startswith(('/System/Library/', '/usr/lib/')), (item, dep)
    return sorted(arches)


def audit_mounted_dmg(dmg, require_arm64=True, expected_arches=None):
    mounted = None
    try:
        result = run('hdiutil', 'attach', '-noverify', '-noautofsck', '-nobrowse', '-readonly', str(dmg))
        mounted = mount_point(result)
        mounted_root = Path(mounted)
        assert (mounted_root / 'Applications').is_symlink()
        return audit_app_bundle(mounted_root / 'Nuvio.app', require_arm64, expected_arches)
    finally:
        if mounted:
            run('hdiutil', 'detach', mounted)


def audit_unpacked_app():
    info = plistlib.loads((app / 'Contents/Info.plist').read_bytes())
    assert info['CFBundleShortVersionString'] == '2.1'
    assert info['SDL_FILESYSTEM_BASE_DIR_TYPE'] == 'resource'
    metadata = json.loads((out / 'mac-mpv-deps.json').read_text())
    architectures = set(metadata['architectures'])
    assert set(run('lipo', '-archs', str(app / 'Contents/MacOS/Nuvio')).split()) == architectures
    assert info['LSMinimumSystemVersion'] == metadata['minimum_macos']
    run('codesign', '--verify', '--deep', '--strict', str(app))
    frameworks = app / 'Contents/Frameworks'
    assert (frameworks / 'libmpv.2.dylib').is_file()
    for binary in [app / 'Contents/MacOS/Nuvio', *frameworks.glob('*.dylib'),
                   *[frameworks / f'{n}.framework/Versions/A/{n}' for n in ['SDL2', 'SDL2_image', 'SDL2_ttf']]]:
        assert architectures <= set(run('lipo', '-archs', str(binary)).split()), binary
        weak = set(re.findall(r'cmd LC_LOAD_WEAK_DYLIB\s+cmdsize \d+\s+name (.*?) \(offset',
                              run('otool', '-l', str(binary))))
        for dep in deps(binary):
            if dep in weak and dep.startswith('@rpath/') and not (frameworks / dep.removeprefix('@rpath/')).exists():
                continue  # Optional SDL_image AVIF/WebP acceleration.
            assert not dep.startswith(('/opt/homebrew/', '/usr/local/')), (binary, dep)
            if dep.startswith('@loader_path/'):
                assert (binary.parent / dep.removeprefix('@loader_path/')).exists(), (binary, dep)
            elif dep.startswith('@rpath/'):
                assert (frameworks / dep.removeprefix('@rpath/')).exists(), (binary, dep)
            else:
                assert dep.startswith(('/System/Library/', '/usr/lib/')), (binary, dep)
    return architectures


def main():
    architectures = audit_unpacked_app()
    label = 'universal' if len(architectures) == 2 else next(iter(architectures))
    dmg = out / f'Nuvio-mac-{label}.dmg'
    if '--mount-only' in sys.argv:
        audit_mounted_dmg(dmg, require_arm64=True, expected_arches=architectures)
        print('desktop DMG: mounted arm64 application, signature and Applications link OK')
        raise SystemExit(0)
    run('7zz', 't', str(dmg))
    for name in ['mac-home-1280.png', 'mac-home-narrow.png', 'mock-vs-app.png', 'mac-video.png']:
        assert (out / name).read_bytes().startswith(b'\x89PNG\r\n\x1a\n'), name
    assert '1280' in run('sips', '-g', 'pixelWidth', str(out / 'mac-home-1280.png'))
    assert '800' in run('sips', '-g', 'pixelHeight', str(out / 'mac-home-1280.png'))
    for name in ['mac-video.png', 'windows-video.png']:
        brightness = float(run('magick', str(out / name), '-colorspace', 'gray', '-format', '%[fx:mean]', 'info:'))
        assert brightness > .03, (name, 'black playback frame')
    assert 'tela=busca' in (out / 'mac-scene.log').read_text(errors='replace')
    for root in [app / 'Contents/Resources/art', out / 'Nuvio-win64/art']:
        assert (root / 'marcas').is_dir()
        assert not (root / 'catalogo-rede.bin').exists()
        assert not (root / 'catalogo.txt').exists()
        assert not (root / 'cache').exists()

    with zipfile.ZipFile(out / 'Nuvio-win64.zip') as z:
        assert z.testzip() is None
        names = z.namelist()
        for name in ['Nuvio.exe', 'SDL2.dll', 'SDL2_image.dll', 'SDL2_ttf.dll',
                     'libcurl-x64.dll', 'libwinpthread-1.dll', 'mpv-2.dll', 'libmpv-2.dll',
                     'vulkan-1.dll', 'README.md']:
            assert f'Nuvio-win64/{name}' in names
        assert not any(n.endswith('local.properties') or '/.env' in n or n.endswith('/env.h') for n in names)
        # Inspect the deliverable itself, including transitive DLL bytes.
        archive_dir = tempfile.TemporaryDirectory(prefix='nuvio-zip-proof-', dir=out)
        for name in names:
            relative = Path(name)
            assert not relative.is_absolute() and '..' not in relative.parts, name
        z.extractall(archive_dir.name)

    system = set('kernel32.dll user32.dll gdi32.dll ole32.dll oleaut32.dll shell32.dll '
                 'advapi32.dll imm32.dll version.dll winmm.dll setupapi.dll msvcrt.dll '
                 'ws2_32.dll bcrypt.dll crypt32.dll wldap32.dll normaliz.dll '
                 'iphlpapi.dll opengl32.dll secur32.dll ucrtbase.dll cfgmgr32.dll '
                 'comdlg32.dll winspool.drv shlwapi.dll ntdll.dll rpcrt4.dll usp10.dll '
                 'avrt.dll dwmapi.dll dxgi.dll d3d11.dll d3d9.dll d3d12.dll dxva2.dll '
                 'powrprof.dll hid.dll winhttp.dll mfplat.dll mf.dll mfuuid.dll '
                 'propsys.dll ksuser.dll oleacc.dll shcore.dll userenv.dll ncrypt.dll '
                 'wintrust.dll imagehlp.dll msimg32.dll dnsapi.dll dsound.dll '
                 'uxtheme.dll dwrite.dll bcryptprimitives.dll avicap32.dll d2d1.dll '.split())
    pkg = Path(archive_dir.name) / 'Nuvio-win64'
    bundled = {p.name.lower() for p in pkg.glob('*.dll')}
    imports = {}
    for binary in [pkg / 'Nuvio.exe', *sorted(pkg.glob('*.dll'))]:
        table = run('x86_64-w64-mingw32-objdump', '-p', str(binary))
        assert 'pei-x86-64' in table
        dependencies = re.findall(r'DLL Name:\s*(\S+)', table)
        imports[binary.name] = dependencies
        missing = [d for d in dependencies if d.lower() not in system | bundled and not d.lower().startswith(('api-ms-win-', 'ext-ms-win-'))]
        assert not missing, (binary.name, missing)
    assert any('mpv' in d.lower() for d in imports['Nuvio.exe'])
    archive_dir.cleanup()
    (out / 'dll-imports.json').write_text(json.dumps(imports, indent=2) + '\n')
    print('desktop artifacts: mpv closure, architectures, signatures, DMG, PNGs, ZIP and Windows imports OK')


if __name__ == '__main__':
    main()
