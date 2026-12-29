import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import urllib.request

if os.name != "nt":
    raise SystemExit("Execute no Windows com WSL ja instalado.")
ROOT = Path(__file__).resolve().parents[1] / "build/setup"
ROOT.mkdir(parents=True, exist_ok=True)
DISTRO = 'Nuvio-UI'
WSL = str(Path(os.environ['ProgramFiles']) / 'WSL/wsl.exe')
CACHE = Path(os.environ['LOCALAPPDATA']) / 'NuvioSetup'
CACHE.mkdir(parents=True, exist_ok=True)

def run(args, **kwargs):
    print('Running:', ' '.join(args[:7]), flush=True)
    if '--import' in args:
        result = subprocess.run(args, capture_output=True)
        print(result.stdout.decode('utf-16-le', errors='replace'), flush=True)
        print(result.stderr.decode('utf-16-le', errors='replace'), flush=True)
        result.check_returncode()
        return result
    return subprocess.run(args, check=True, **kwargs)

try:
    result = subprocess.run([WSL, '--list', '--quiet'], capture_output=True)
    names = result.stdout.decode('utf-16-le', errors='replace')
    if DISTRO not in names.split():
        with urllib.request.urlopen('https://raw.githubusercontent.com/microsoft/WSL/master/distributions/DistributionInfo.json', timeout=60) as response:
            info = json.load(response)
        release = next(x for x in info['ModernDistributions']['Ubuntu'] if x['Name'] == 'Ubuntu-24.04')['Amd64Url']
        archive = CACHE / 'ubuntu-24.04.wsl'
        if not archive.exists():
            print('Downloading official Ubuntu WSL rootfs', flush=True)
            with urllib.request.urlopen(release['Url'], timeout=90) as response, archive.with_suffix('.part').open('wb') as output:
                shutil.copyfileobj(response, output, 1024 * 1024)
            archive.with_suffix('.part').replace(archive)
        with archive.open('rb') as source:
            checksum = hashlib.file_digest(source,'sha256').hexdigest()
        if checksum.lower() != release['Sha256'].lower():
            raise RuntimeError('Ubuntu rootfs checksum mismatch')
        destination = Path(os.environ['LOCALAPPDATA']) / 'WSL' / DISTRO
        destination.mkdir(parents=True, exist_ok=True)
        run([WSL, '--import', DISTRO, str(destination), str(archive), '--version', '2'])
    setup = '''set -eu
export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install -y build-essential pkg-config libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev libgles2-mesa-dev libegl1-mesa-dev zlib1g-dev python3 git ca-certificates xvfb xauth mesa-utils
id nuvio >/dev/null 2>&1 || useradd -m -s /bin/bash nuvio
'''
    run([WSL, '-d', DISTRO, '-u', 'root', '--', 'bash', '-c', setup])
    run([WSL, '-d', DISTRO, '-u', 'nuvio', '--', 'bash', '-lc', 'cc --version | head -1; pkg-config --modversion sdl2 SDL2_image SDL2_ttf glesv2 egl zlib'])
    # The Windows-mounted checkout has a different owner than the dedicated Linux user.
    # Trust this checkout only; never use safe.directory=*.
    repo = Path(__file__).resolve().parents[1]
    prefix = [WSL, '-d', DISTRO, '-u', 'nuvio', '--']
    linux_repo = run(prefix + ['wslpath', '-u', str(repo)], capture_output=True, text=True).stdout.strip()
    trusted = subprocess.run(prefix + ['git', 'config', '--global', '--get-all', 'safe.directory'], capture_output=True, text=True).stdout.splitlines()
    if linux_repo not in trusted:
        run(prefix + ['git', 'config', '--global', '--add', 'safe.directory', linux_repo])
    (ROOT / 'linux-ready.json').write_text(json.dumps({'distro': DISTRO, 'user': 'nuvio'}))
    print('LINUX UI ENVIRONMENT READY', flush=True)
except Exception as error:
    print('LINUX SETUP FAILED:', repr(error), flush=True)
    raise
