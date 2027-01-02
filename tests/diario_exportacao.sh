#!/bin/bash
# Exportacao portatil, validada com leitores independentes de CSV e JSON.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-diario-exportacao.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" -std=gnu11 -Wall -Wextra -Werror -O1 -g -pthread ${flags[@]+"${flags[@]}"} \
  -Isrc src/diario.c src/jsw.c tests/diario_exportacao.c tests/dados_ler_estado_stub.c -o "$work/diario_exportacao"
# No macOS o link com -g emite diario_exportacao.dSYM ao lado do binario, e a
# validacao confere o conjunto exato de arquivos do diretorio (padrao dos
# demais harnesses: recresp.sh, reacao.sh).
rm -rf "$work/diario_exportacao.dSYM"
cd "$work"
TZ=UTC "$work/diario_exportacao"
python3 - <<'PY'
import csv
import json
from pathlib import Path


def ler_csv(nome):
    with open(nome, encoding='utf-8', newline='') as arquivo:
        return list(csv.reader(arquivo, strict=True))


def ler_json(nome):
    return json.loads(Path(nome).read_text(encoding='utf-8'))


cabecalho = ['Title', 'Year', 'imdbID', 'tmdbID', 'WatchedDate', 'Rating10', 'Rewatch', 'Tags', 'Review']
vazio = {'movies': [], 'shows': [], 'anime': [], 'nuvio_diario': {'version': 1, 'entries': []}}
assert Path('vazio.csv').read_bytes() == (','.join(cabecalho) + '\r\n').encode()
assert ler_json('vazio.json') == vazio
linhas = ler_csv('amostra.csv')
assert linhas[0] == cabecalho
assert len(linhas) == 11 and all(len(linha) == 9 for linha in linhas)
assert linhas[1] == ['Coração, "filme"\r\nnovo', '1994', 'tt0111161', '278', '2024-01-02',
                     '9', 'true', 'visual, soundtrack', 'Texto, "olá"\nlinha\rfinal']
assert '"Coração, ""filme""\r\nnovo"'.encode() in Path('amostra.csv').read_bytes()
assert Path('amostra.csv').read_bytes().count(b'\r\n') == 12
assert [linha[0] for linha in linhas[2:9]] == [
    "'=fórmula", "'+fórmula", "'-123", "'@fórmula", "' fórmula", "'\rfórmula", "'  =fórmula"]
assert [linha[8] for linha in linhas[2:9]] == [
    "'=review", "'+review", "'-123", "'@review", "' review", "'\rreview", "'\n=review"]
assert linhas[2][1:8] == ['2020', 'tt0111161', '278', '2024-01-02', '9', 'true', 'visual, soundtrack']
assert linhas[-2][0:2] == ['', ''] and linhas[-2][-1] == ''
assert linhas[-1] == ["' =controle", '', '', '345', '', '', 'false', '', '"texto"']

amostra = ler_json('amostra.json')
data = '2024-01-02T03:04:05Z'
assert set(amostra) == set(vazio)
assert amostra['movies'] == [
    {'ids': {'imdb': 'tt0111161', 'tmdb': 278}, 'rating': 9, 'is_rewatch': True, 'watched_at': data},
    {'ids': {'imdb': 'tt0111161', 'tmdb': 278}, 'rating': 9, 'is_rewatch': True,
     'watched_at': '2024-01-03T03:04:05Z'},
    {'ids': {'tmdb': 345}},
]
assert amostra['shows'] == [
    {'ids': {'imdb': 'tt0903747'}, 'seasons': [{'number': 0, 'episodes': [{'number': 3, 'watched_at': data}]}]},
    {'ids': {'tmdb': 123}, 'status': 'completed'},
    {'ids': {'simkl': 321}, 'seasons': [{'number': 2}], 'watched_at': data},
]
assert amostra['anime'] == [
    {'ids': {'kitsu': 456}, 'seasons': [{'number': 2, 'episodes': [{'number': 1, 'watched_at': data}]}]},
]
backup = amostra['nuvio_diario']
assert backup['version'] == 1 and len(backup['entries']) == 9
entrada = backup['entries'][0]
assert entrada == {
    'id': 'tt0111161', 'tipo': 'm', 'origem': 'p', 'temporada': 0, 'episodio': 0,
    'quando': 1704164645, 'seg': 7200, 'hora': 30, 'nota10': 9, 'comPerfis': 2,
    'flags': 1, 'tags': 3, 'tmdb': 278, 'cor': 0x102030, 'dormiuSeg': 0, 'durSeg': 7800,
}
assert all(set(item) == set(entrada) for item in backup['entries'])
assert backup['entries'][4]['id'] == 'local:ç"\\\r\n\t\x01'
assert backup['entries'][5]['dormiuSeg'] == 42

linhas = ler_csv('grande.csv')
assert len(linhas) == 20001 and linhas[-1][2] == 'tt0020000'
assert linhas[-1][0] == linhas[-1][-1] == '"' * 8192
backup_grande = ler_json('grande.json')
assert len(backup_grande['movies']) == len(backup_grande['nuvio_diario']['entries']) == 20000
assert backup_grande['nuvio_diario']['entries'][-1]['id'] == 'tt0020000'

assert ler_csv('substituido.csv') == [cabecalho]
assert ler_json('substituido.json') == vazio
assert Path('falha.csv').read_bytes() == Path('falha.json').read_bytes() == b'anterior'
assert {p.name for p in Path().iterdir()} == {
    'diario_exportacao', 'diretorio', 'vazio.csv', 'vazio.json', 'amostra.csv', 'amostra.json',
    'grande.csv', 'grande.json', 'substituido.csv', 'substituido.json', 'falha.csv', 'falha.json',
}
for base in ('vazio', 'amostra', 'grande', 'substituido'):
    for extensao in ('csv', 'json'):
        assert Path(f'{base}.{extensao}').stat().st_mode & 0o777 == 0o600
print('diario_exportacao: OK (CSV, JSON, 20000 entradas, escrita atomica e cleanup)')
PY
