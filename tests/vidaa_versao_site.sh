#!/bin/bash
# Issue #961: o site /tv/ ainda serve 2.0.0. O empacotador lia a versão em
# deploy/app/appinfo.json e copiava o HTML do build sem conferir NV_APP_VERSAO.
# Um HTML antigo (2.0.0) passava, e versao.txt anunciava a versão da árvore.
# Este teste monta artefatos MT/ST de mentira e exige recusa quando o HTML
# não bate com o appinfo. Não publica o site.
set -eu
cd "$(dirname "$0")/.."

python3 - <<'PY'
from pathlib import Path
import hashlib, json, os, re, shutil, subprocess, tempfile

raiz = Path('.').resolve()
appinfo = json.loads((raiz / 'deploy/app/appinfo.json').read_text())
versao = appinfo['version']
assert versao, 'deploy/app/appinfo.json sem version'
assert versao != '2.0.0', 'conteúdo versionado ainda aponta para 2.0.0 em appinfo.json'

shell = (raiz / 'tools/vidaa-shell.html').read_text()
assert "@NUVIO_APP_VERSION@" in shell, 'tools/vidaa-shell.html perdeu o marcador de versão'
assert 'NV_APP_VERSAO = \'2.0.0\'' not in shell
assert 'NV_APP_VERSAO = "2.0.0"' not in shell

ARQUIVOS = [
    'index.html', 'index.js', 'index.wasm', 'index.data',
    'fontes.js', 'fontes.data', 'decodificador.js', 'hls.min.js',
]

def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def montar_entrada(destino, html_versao, aspas='"'):
    destino = Path(destino)
    wasm = b'\0asm-vidaa-teste'
    html = (
        '<!doctype html><script>'
        f'var NV_APP_VERSAO={aspas}{html_versao}{aspas};'
        '</script>\n'
    )
    for modo in ('mt', 'st'):
        pasta = destino / modo
        pasta.mkdir(parents=True)
        for nome in ARQUIVOS:
            alvo = pasta / nome
            if nome == 'index.html':
                alvo.write_text(html)
            elif nome == 'index.wasm':
                alvo.write_bytes(wasm)
            else:
                alvo.write_text(f'{modo}-{nome}\n')
        stamp = (
            'format=1\n'
            'config-fingerprint=teste-vidaa-961\n'
            f'wasm-sha256={sha256(pasta / "index.wasm")}\n'
        )
        (pasta / '.nuvio-build-stamp').write_text(stamp)

def empacotar(entrada, saida):
    env = os.environ.copy()
    env['VIDAA_ENTRADA'] = str(entrada)
    env['VIDAA_SAIDA'] = str(saida)
    env['TMPDIR'] = env.get('TMPDIR') or '/tmp'
    return subprocess.run(
        ['bash', 'tools/vidaa-site.sh'],
        cwd=raiz, env=env, capture_output=True, text=True,
    )

tmpdir = Path(tempfile.mkdtemp(prefix='nuvio-vidaa-versao-', dir=os.environ.get('TMPDIR') or '/tmp'))
try:
    # HTML alinhado com o appinfo: o pacote sai e versao.txt / HTML concordam.
    ok_in = tmpdir / 'ok-in'
    ok_out = tmpdir / 'ok-out'
    montar_entrada(ok_in, versao, aspas="'")
    r = empacotar(ok_in, ok_out)
    assert r.returncode == 0, f'pacote alinhado deveria passar:\n{r.stdout}\n{r.stderr}'
    lida = (ok_out / 'tv' / 'versao.txt').read_text()
    assert lida == versao, f'versao.txt={lida!r} appinfo={versao!r}'
    assert lida != '2.0.0', 'versao.txt do pacote ainda aponta para 2.0.0'
    for modo in ('mt', 'st'):
        html = (ok_out / 'tv' / versao / modo / 'index.html').read_text()
        m = re.search(r'''NV_APP_VERSAO\s*=\s*['"]([^'"]+)['"]''', html)
        assert m, f'{modo}: HTML empacotado sem NV_APP_VERSAO'
        assert m.group(1) == versao, f'{modo}: HTML={m.group(1)!r} appinfo={versao!r}'
        assert m.group(1) != '2.0.0', f'{modo}: HTML empacotado ainda aponta para 2.0.0'

    # HTML antigo 2.0.0 com appinfo atual: o empacotador tem de recusar.
    velho_in = tmpdir / 'velho-in'
    velho_out = tmpdir / 'velho-out'
    montar_entrada(velho_in, '2.0.0', aspas='"')
    r = empacotar(velho_in, velho_out)
    assert r.returncode != 0, (
        'vidaa-site.sh aceitou HTML com NV_APP_VERSAO=2.0.0 '
        f'enquanto appinfo={versao}'
    )
    assert not (velho_out / 'tv' / 'versao.txt').exists(), (
        'recusa tardia: versao.txt foi escrito apesar do HTML 2.0.0'
    )

    # Marcador sem substituição: também recusa.
    marc_in = tmpdir / 'marc-in'
    marc_out = tmpdir / 'marc-out'
    montar_entrada(marc_in, '@NUVIO_APP_VERSION@', aspas="'")
    r = empacotar(marc_in, marc_out)
    assert r.returncode != 0, 'vidaa-site.sh aceitou HTML ainda com @NUVIO_APP_VERSION@'
finally:
    shutil.rmtree(tmpdir, ignore_errors=True)

print('vidaa_versao_site: ok')
PY
