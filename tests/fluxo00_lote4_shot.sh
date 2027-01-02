#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
pacote="${FLUXO00_LOTE4_DIR:-/tmp/lotes-f00/fluxo00-lote-4-perfis-spec}"
pacote=$(cd "$pacote" && pwd)
export FLUXO00_LOTE4_DIR="$pacote"
saida="${1:-$pacote/provas/$(git rev-parse HEAD)}"
mapa="$pacote/CAPTURE-MAP.json"
test -f "$mapa"
mkdir -p "$saida"
saida=$(cd "$saida" && pwd)
tmp=$(mktemp -d "$saida/.lote4.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
if [[ $(uname -s) == Darwin ]] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2; then
  FAROL_SHOT_FONTE=tests/fluxo00_lote4_shot.c bash tests/farol_shot.sh "$tmp" | tee "$tmp/log"
else
  docker run --rm -v "$PWD":/work -v "$tmp":/saida -v "$pacote":/lote:ro -w /work --user "$(id -u):$(id -g)" \
    -e FAROL_SHOT_FONTE=tests/fluxo00_lote4_shot.c -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp -e FLUXO00_LOTE4_DIR=/lote \
    nuvio-build:2.1 bash tests/farol_shot.sh /saida | tee "$tmp/log"
fi
python3 -I - "$mapa" "$tmp" "$saida" <<'PY'
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

mapa, temporario, destino = map(Path, sys.argv[1:])
log = (temporario / "log").read_text(encoding="utf-8")
assert "fluxo00_lote4_shot: ok" in log
capturas = re.findall(r'^estado=(\S+) locale=(\S+) foco="(.*)"$', log, re.M)
vistos = {estado: (locale, foco) for estado, locale, foco in capturas}
entradas = json.loads(mapa.read_text(encoding="utf-8"))["entries"]
assert len(capturas) == len(vistos) == len(entradas) == 21
assert set(vistos) == {entrada["state"] for entrada in entradas}
assert {f.name for f in temporario.glob('*.png')} == {e['expectedAppFile'] for e in entradas}
hashes = []
for e in entradas:
    assert vistos[e['state']] == (e['locale'], e['expectedFocus']), e
    imagem = temporario / e['expectedAppFile']
    dados = imagem.read_bytes()
    assert dados[:8] == b"\x89PNG\r\n\x1a\n" and dados[12:16] == b'IHDR', imagem
    assert struct.unpack('>II', dados[16:24]) == (1920, 1080), imagem
    hashes.append(f'{hashlib.sha256(dados).hexdigest()}  {imagem.name}\n')
    print(f"{e['specId']:6s} {e['locale']} 1920×1080 {e['expectedAppFile']} [{e['expectedFocus']}]")
for e in entradas:
    imagem = temporario / e['expectedAppFile']
    imagem.replace(destino / imagem.name)
(temporario / 'SHA256SUMS.txt').write_text(''.join(sorted(hashes, key=lambda linha: linha.split('  ')[1])), encoding='utf-8')
(temporario / 'SHA256SUMS.txt').replace(destino / 'SHA256SUMS.txt')
PY
printf 'fluxo00_lote4_shot.sh: 21 capturas conferidas em %s\n' "$saida"
