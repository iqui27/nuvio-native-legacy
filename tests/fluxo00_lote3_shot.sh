#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
pacote="${FLUXO00_LOTE3_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo00-lote-3-comecar-spec}"
mapa="$pacote/CAPTURE-MAP.json"
saida="${1:-$pacote/work/app-$(git rev-parse --short=8 HEAD)}"
test -f "$mapa"
mkdir -p "$saida"
saida=$(cd "$saida" && pwd)
tmp=$(mktemp -d "$saida/.lote3.XXXXXX")
trap 'rm -rf "$tmp"' EXIT

if [[ $(uname -s) == Darwin ]] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2; then
  FAROL_SHOT_FONTE=tests/fluxo00_lote3_shot.c bash tests/farol_shot.sh "$tmp" | tee "$tmp/log"
else
  docker run --rm -v "$PWD":/work -v "$tmp":/saida -w /work --user "$(id -u):$(id -g)" \
    -e FAROL_SHOT_FONTE=tests/fluxo00_lote3_shot.c -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp \
    nuvio-build:2.1 bash tests/farol_shot.sh /saida | tee "$tmp/log"
fi
grep -q '^fluxo00_lote3_shot: ok$' "$tmp/log"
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
assert len(capturados) == len(vistos) == len(entradas) == 21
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
    print(f'{entrada["specId"]:6s} {estado:30s} en 1920×1080 {entrada["expectedFocus"]}')
for entrada in entradas:
    arq = temporario / entrada["expectedAppFile"]
    arq.replace(destino / arq.name)
(destino / "harness.json").write_text(json.dumps({
    "sha": sys.argv[4], "dirty": bool(sys.argv[5]), "resolution": [1920, 1080],
    "harnessOnly": {
        "comecar-1-kids-pin": "perfil com PIN (comecar_teste_estado)",
        "comecar-2-stremio-aguardando": "importarfluxo_teste: sem servidor Stremio",
        "comecar-2-stremio-importando": "importarfluxo_teste",
        "comecar-2-stremio-sucesso": "importarfluxo_teste",
        "comecar-2-stremio-erro": "importarfluxo_teste",
        "comecar-2-aio-aguardando": "OK real na AIO: celb embutido com o servidor local do celular (celular.c) e QR hospedado; gancho so se o ambiente recusar a porta (linha aio: no log)",
        "comecar-2-aio-sucesso": "importarfluxo_teste",
        "comecar-2-aio-erro": "importarfluxo_teste",
        "comecar-3-trakt-codigo": "traktauth simulado",
        "comecar-3-trakt-esperando": "traktauth simulado",
        "comecar-3-simkl-erro": "simklauth simulado",
        "comecar-4-pronto-dados": "contagens e Continuar assistindo injetados",
        "comecar-4-pronto-vazio": "sem nome: Continuar sem nome abre o teclado (so pelo gancho)"
    },
    "regras": "regras: ok" in log,
    "captures": entradas
}, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
PY
echo "fluxo00_lote3_shot.sh: ok ($saida)"
