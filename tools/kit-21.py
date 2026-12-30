#!/usr/bin/env python3
"""Confere Samsung publicada e monta localmente o complemento da v2.1.0."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
from release import ROOT, digest, expected_files, verify_sums

VERSION = '2.1.0'
RELEASE_COMMIT = '645b9231377cdf46f09b0d50586bc5815d203d11'
SUMS = 'SHA256SUMS-samsung'
# SHA-256 exibido pelo GitHub e tamanhos medidos em 30/12/2026.
SAMSUNG_HASH = '07e9dc37e41315b6e0bc9ecaf92149abc3cd13de761f44fcfdd8a66eaed1591f'
SAMSUNG = {
    'Nuvio-2.1.0-NuvioTpk.tpk': 62214492,
    'Nuvio-2.1.0-NuvioTpk40.tpk': 59764675,
    'Nuvio-2.1.0-NuvioTpk60.tpk': 62213474,
    'Nuvio-2.1.0-NuvioTpk65.tpk': 62213577,
    'libnuvio-2.1.0-tpk-arm.so': 49391796,
    'libnuvio-2.1.0-tpk40-arm.so': 44290100,
    SUMS: 556,
}


def check_size(path, size):
    if not path.is_file() or size <= 0 or path.stat().st_size != size:
        raise ValueError(f'ausente ou tamanho divergente: {path}')


def check_samsung(folder):
    for name, size in SAMSUNG.items():
        check_size(folder / name, size)
    if digest(folder / SUMS) != SAMSUNG_HASH:
        raise ValueError(f'hash divergente: {SUMS}')
    verify_sums(folder / SUMS)


def assemble(stage, samsung, build):
    report = json.loads((build / 'verification.json').read_text())
    if report['version'] != VERSION or report['dirty'] or report['ensaio']:
        raise ValueError('exigido build limpo de 2.1.0')
    tag = f'refs/tags/v{VERSION}'
    commit = subprocess.check_output(
        ['git', 'rev-parse', '--verify', tag + '^{commit}'], cwd=ROOT, text=True
    ).strip()
    if commit != RELEASE_COMMIT:
        raise ValueError(f'{tag} diverge do commit publicado {RELEASE_COMMIT}')
    if report.get('commit') != commit:
        raise ValueError(f'commit LG/Android deve corresponder a v{VERSION} ({commit})')
    print('Commit LG/Android:', commit)
    for name in SAMSUNG:
        shutil.copyfile(samsung / name, stage / name)
    check_samsung(stage)

    for name in expected_files(VERSION):
        if name in SAMSUNG:
            continue
        package = report['packages'][name]
        target = stage / name
        shutil.copyfile(build / name, target)
        check_size(target, package['bytes'])
        if digest(target) != package['sha256']:
            raise ValueError(f'hash divergente: {name}')

    normal = stage / f'space.nuvio.native.legacy_{VERSION}_arm.ipk'
    subprocess.run(['bash', ROOT / 'tools/hb-repo.sh', normal, stage], check=True)
    for name in ('repo.json', 'webosbrew.manifest.json'):
        if (stage / name).read_bytes() != (build / name).read_bytes():
            raise ValueError(f'{name} diverge da geração com o IPK normal')
    sums = stage / 'SHA256SUMS'
    sums.write_text(''.join(f'{digest(p)}  {p.name}\n' for p in sorted(stage.iterdir())))
    verify_sums(sums)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('samsung', type=Path)
    parser.add_argument('--montar', nargs=2, type=Path, metavar=('BUILD', 'KIT'))
    args = parser.parse_args()
    samsung = args.samsung.resolve()
    if not args.montar:
        check_samsung(samsung)
        print('Samsung OK (7 anexos)')
        return

    build, kit = args.montar
    with tempfile.TemporaryDirectory(dir=kit.parent) as tmp:
        stage = Path(tmp).resolve() / 'kit'
        stage.mkdir()
        assemble(stage, samsung, build)
        if kit.exists():
            if sorted(p.name for p in kit.iterdir()) != sorted(p.name for p in stage.iterdir()):
                raise ValueError('lista de arquivos divergente no kit existente')
            for source in stage.iterdir():
                target = kit / source.name
                check_size(target, source.stat().st_size)
                if target.is_symlink() or digest(target) != digest(source):
                    raise ValueError(f'kit divergente: {target}')
        else:
            stage.rename(kit)
    print('Kit OK:', kit)


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, KeyError, RuntimeError, subprocess.CalledProcessError) as error:
        sys.exit(f'kit-21: {error}')
