import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.request
import xml.etree.ElementTree as ET
import zipfile

if os.name != "nt":
    raise SystemExit("Este instalador prepara o host Windows; use os scripts Linux/macOS nesse host.")
ROOT = Path(__file__).resolve().parents[1] / "build/setup"
ROOT.mkdir(parents=True, exist_ok=True)
CACHE = Path(os.environ['LOCALAPPDATA']) / 'NuvioSetup'
CACHE.mkdir(exist_ok=True)
SDK = Path(os.environ['LOCALAPPDATA']) / 'Android/Sdk'

def fetch(url, destination, checksum=None, algorithm='sha256'):
    if not destination.exists():
        print('Download:', destination.name, flush=True)
        temporary = destination.with_suffix('.part')
        with urllib.request.urlopen(url, timeout=90) as response, temporary.open('wb') as output:
            shutil.copyfileobj(response, output, 1024 * 1024)
        temporary.replace(destination)
    if checksum:
        with destination.open('rb') as source:
            actual = hashlib.file_digest(source, algorithm).hexdigest()
        if actual.lower() != checksum.lower():
            raise RuntimeError('Checksum invalido: ' + str(destination))

def run(command, **kwargs):
    print('Executando:', command[0], flush=True)
    subprocess.run(command, check=True, **kwargs)

def main():
    # Official Adoptium metadata supplies a checksum for the portable JDK.
    request = urllib.request.Request('https://api.github.com/repos/adoptium/temurin17-binaries/releases/latest', headers={'User-Agent': 'Nuvio-Setup'})
    with urllib.request.urlopen(request, timeout=60) as response:
        release = json.load(response)
    asset = next(a for a in release['assets'] if 'jdk_x64_windows_hotspot' in a['name'] and a['name'].endswith('.zip'))
    with urllib.request.urlopen(asset['browser_download_url'] + '.sha256.txt', timeout=60) as response:
        checksum = response.read().decode().split()[0]
    info = {'release_name': release['tag_name']}
    package = {'name': asset['name'], 'link': asset['browser_download_url'], 'checksum': checksum}
    jdk_root = Path(os.environ['LOCALAPPDATA']) / 'Java'
    jdk_root.mkdir(exist_ok=True)
    jdk = jdk_root / info['release_name']
    if not (jdk / 'bin/java.exe').is_file():
        archive = CACHE / package['name']
        fetch(package['link'], archive, package['checksum'])
        with zipfile.ZipFile(archive) as source:
            source.extractall(jdk_root)
        candidates = [p.parent.parent for p in jdk_root.glob('*/bin/java.exe') if p.parent.parent.name.startswith('jdk-17')]
        if not candidates:
            raise RuntimeError('JDK extraido nao encontrado')
        jdk = candidates[-1]
    env = os.environ.copy()
    env.update(JAVA_HOME=str(jdk), ANDROID_HOME=str(SDK), ANDROID_SDK_ROOT=str(SDK))
    env['PATH'] = str(jdk / 'bin') + os.pathsep + env['PATH']
    SDK.mkdir(parents=True, exist_ok=True)
    manager = SDK / 'cmdline-tools/latest/bin/sdkmanager.bat'
    if not manager.is_file():
        with urllib.request.urlopen('https://dl.google.com/android/repository/repository2-1.xml', timeout=60) as response:
            repository = ET.parse(response).getroot()
        candidates = []
        for package in repository.findall('remotePackage'):
            if not package.attrib.get('path', '').startswith('cmdline-tools;'):
                continue
            channel = package.find('channelRef')
            if channel is not None and channel.attrib.get('ref') != 'channel-0':
                continue
            version = package.find('revision')
            for archive in package.findall('archives/archive'):
                if archive.findtext('host-os') == 'windows':
                    candidates.append((tuple(int(version.findtext(k) or '0') for k in ('major','minor','micro')), archive.find('complete')))
        _, complete = max(candidates, key=lambda pair: pair[0])
        url = complete.findtext('url')
        checksum_node = complete.find('checksum')
        archive = CACHE / url
        fetch('https://dl.google.com/android/repository/' + url, archive, checksum_node.text, checksum_node.attrib.get('type','sha1'))
        stage = CACHE / 'cmdline-extracted'
        stage.mkdir(exist_ok=True)
        with zipfile.ZipFile(archive) as source:
            source.extractall(stage)
        manager.parent.parent.parent.mkdir(parents=True, exist_ok=True)
        shutil.move(str(stage / 'cmdline-tools'), str(manager.parent.parent))
    # Accept SDK licences for this explicitly requested developer setup.
    run([str(manager), '--sdk_root=' + str(SDK), '--licenses'], input='y\n' * 100, text=True, env=env)
    packages = ['platform-tools', 'platforms;android-35', 'build-tools;35.0.0', 'ndk;27.2.12479018', 'cmake;3.22.1']
    for package in packages:
        if not (SDK / package.replace(';', '/') / 'package.xml').is_file():
            print('Installing SDK package:', package, flush=True)
            run([str(manager.parent / 'android.exe'), '--sdk=' + str(SDK), 'sdk', 'install', package], env=env)
    missing = [package for package in packages if not (SDK / package.replace(';', '/') / 'package.xml').is_file()]
    if missing:
        raise RuntimeError('SDK packages incompletos: ' + ', '.join(missing))
    # Persist only user environment, retaining other JDK installations.
    script = ROOT / 'environment.ps1'
    script.write_text("[Environment]::SetEnvironmentVariable('JAVA_HOME', '" + str(jdk).replace("'", "''") + "', 'User')\n" +
                      "[Environment]::SetEnvironmentVariable('ANDROID_HOME', '" + str(SDK).replace("'", "''") + "', 'User')\n" +
                      "[Environment]::SetEnvironmentVariable('ANDROID_SDK_ROOT', '" + str(SDK).replace("'", "''") + "', 'User')\n" +
                      "$entries = @('" + str(jdk / 'bin') + "', '" + str(SDK / 'platform-tools') + "', '" + str(manager.parent) + "')\n" +
                      "$existing = [Environment]::GetEnvironmentVariable('Path', 'User')\n" +
                      "$all = @($entries) + @($existing -split ';' | Where-Object {$_ -and $_ -notin $entries})\n" +
                      "[Environment]::SetEnvironmentVariable('Path', ($all -join ';'), 'User')\n", encoding='utf-8')
    run(['powershell.exe', '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File', str(script)])
    run([str(SDK / 'platform-tools/adb.exe'), 'devices'], env=env)
    (ROOT / 'android-ready.json').write_text(json.dumps({'JAVA_HOME':str(jdk), 'ANDROID_HOME':str(SDK)}, indent=2))
    print('ANDROID TOOLS READY', flush=True)

try:
    main()
except Exception as error:
    print('SETUP FAILED:', repr(error), flush=True)
    sys.exit(1)
