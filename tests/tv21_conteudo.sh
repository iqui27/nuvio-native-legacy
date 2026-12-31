#!/bin/bash
# Issue #961 / PR #1650: o texto de downloads por TV precisa estar na ajuda
# de instalação. A rota /tv/ continua abrindo o app VIDAA; este teste só
# confere o conteúdo editorial nas páginas que a pessoa lê.
set -eu
cd "$(dirname "$0")/.."
python3 - <<'PY'
from pathlib import Path

def exigir(texto, trechos, origem):
    faltando = [t for t in trechos if t not in texto]
    assert not faltando, f'{origem}: falta {faltando}'

tv = Path('docs/TV-2.1.md').read_text()
instalar = Path('INSTALAR.md').read_text()
install = Path('INSTALL.md').read_text()

# A fonte editorial continua registrando a abertura direta de /tv/.
exigir(tv, [
    'Preserve a abertura direta',
    'https://nuvio-tv.henriquef29.workers.dev/tv/',
    'Nuvio-2.0.8-NuvioTpk40.tpk',
    '2.1.0 foi publicada',
], 'docs/TV-2.1.md')

pt = [
    'Qual versão do Nuvio usar na sua TV?',
    '2.0.8',
    '2.1.0',
    'não deve ser instalada',
    'Nuvio-2.0.8-NuvioTpk40.tpk',
    'Nuvio-2.0.8-NuvioTpk60.tpk',
    'Nuvio-2.0.8-NuvioTpk65.tpk',
    'Nuvio-2.0.8-NuvioTpk.tpk',
    'WGT foi descontinuado',
    'space.nuvio.native.legacy_2.0.8_arm.ipk',
    'Nuvio-2.0.8-android.apk',
    'lite-armv7',
    'lite-arm64',
    'não tem o motor P2P',
    'https://nuvio-tv.henriquef29.workers.dev/tv/',
    'versão hospedada é a 2.0.0',
    'mantenha-o',
    'Apps2Samsung',
    'repo.json',
]
en = [
    'Which Nuvio version should you use on your TV?',
    '2.0.8',
    '2.1.0',
    'must not be installed',
    'Nuvio-2.0.8-NuvioTpk40.tpk',
    'Nuvio-2.0.8-NuvioTpk60.tpk',
    'Nuvio-2.0.8-NuvioTpk65.tpk',
    'Nuvio-2.0.8-NuvioTpk.tpk',
    'WGT format is discontinued',
    'space.nuvio.native.legacy_2.0.8_arm.ipk',
    'Nuvio-2.0.8-android.apk',
    'lite-armv7',
    'lite-arm64',
    'does not include the P2P engine',
    'https://nuvio-tv.henriquef29.workers.dev/tv/',
    'hosted version is 2.0.0',
    'keep using it',
    'Apps2Samsung',
    'repo.json',
]

exigir(instalar, pt, 'INSTALAR.md')
exigir(install, en, 'INSTALL.md')

# Atalhos VIDAA: as páginas de instalação mantêm a URL /tv/.
assert instalar.count('https://nuvio-tv.henriquef29.workers.dev/tv/') >= 2
assert install.count('https://nuvio-tv.henriquef29.workers.dev/tv/') >= 2

print('tv21_conteudo: ok')
PY
