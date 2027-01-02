#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
pacote="${FLUXO00_LOTE2_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo00-lote-2-teclado-spec}"
mapa="$pacote/CAPTURE-MAP.json"
saida="${1:-$pacote/app}"
test -f "$mapa"
mkdir -p "$saida"
saida=$(cd "$saida" && pwd)
tmp=$(mktemp -d "$saida/.lote2.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

if [[ $(uname -s) == Darwin ]] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2; then
  FAROL_SHOT_FONTE=tests/fluxo00_lote2_shot.c bash tests/farol_shot.sh "$tmp" | tee "$tmp/log"
else
  docker run --rm -v "$PWD":/work -v "$tmp":/saida -w /work --user "$(id -u):$(id -g)" \
    -e FAROL_SHOT_FONTE=tests/fluxo00_lote2_shot.c -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp \
    nuvio-build:2.1 bash tests/farol_shot.sh /saida | tee "$tmp/log"
fi
grep -q '^fluxo00_lote2_shot: ok$' "$tmp/log"
python3 - "$mapa" "$tmp" "$saida" "$(git rev-parse HEAD)" "$(git status --porcelain)" <<'PY'
import json
import re
import struct
import sys
from pathlib import Path

mapa, temporario, destino = map(Path, sys.argv[1:4])
log = (temporario / "log").read_text(encoding="utf-8")
capturados = re.findall(r'^estado=(\S+) locale=(\S+) foco="(.*)"$', log, re.M)
vistos = {estado: (locale, foco) for estado, locale, foco in capturados}
entradas = json.loads(mapa.read_text(encoding="utf-8"))["entries"]
assert len(capturados) == len(vistos) == len(entradas) == 8
assert set(vistos) == {entrada["state"] for entrada in entradas}
for entrada in entradas:
    estado = entrada["state"]
    assert vistos[estado] == (entrada["locale"], entrada["expectedFocus"]), entrada
    assert entrada["captureSlot"] == "teste", entrada
    arq = temporario / entrada["expectedAppFile"]
    with arq.open("rb") as png:
        cab = png.read(24)
    assert cab[:8] == b"\x89PNG\r\n\x1a\n"
    assert struct.unpack(">II", cab[16:24]) == (1920, 1080), arq
    print(f'{entrada["specId"]:6s} {estado:20s} en 1920×1080 {entrada["expectedFocus"]}')
for entrada in entradas:
    arq = temporario / entrada["expectedAppFile"]
    arq.replace(destino / arq.name)
(destino / "harness.json").write_text(json.dumps({
    "sha": sys.argv[4], "dirty": bool(sys.argv[5]), "resolution": [1920, 1080],
    "ime": {"backend": "seam sistexto", "regiaoVisivelNaReferencia": [0, 0, 1920, 640]},
    "capPy": ["osk-email", "osk-senha-letras", "osk-senha-shift", "osk-senha-simbolos", "osk-senha-show"],
    "escalas": re.findall(r"^escala=(\S+) viewport=(\S+)$", log, re.M),
    "captures": entradas
}, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
PY
echo "fluxo00_lote2_shot.sh: ok ($saida)"
