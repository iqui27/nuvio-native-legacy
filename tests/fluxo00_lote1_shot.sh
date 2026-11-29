#!/bin/bash
# Capturas do Login [spec] (Fluxo 00, Lote 1) em PNG 1920x1080, locale en, pela
# funcao de producao. Ver o cabecalho de tests/fluxo00_lote1_shot.c. Fica fora
# da suite (*_shot.sh): precisa de GL. Linux: o build headless de
# tests/farol_shot.sh (GLES2 + xvfb-run + FBO); sem SDL no host, roda no
# Docker nuvio-build:2.1. Depois confere estado/foco/locale contra o
# CAPTURE-MAP do pacote do lote (FLUXO00_LOTE1_MAPA) quando ele existe.
#
#   bash tests/fluxo00_lote1_shot.sh [pasta]
#   (padrao: /home/ubuntu/nuvio-pencil-lotes/fluxo00-lote-1-login-spec/app)
set -eu
cd "$(dirname "$0")/.."
lote="${FLUXO00_LOTE1_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo00-lote-1-login-spec}"
saida="${1:-$lote/app}"
mapa="${FLUXO00_LOTE1_MAPA:-$lote/CAPTURE-MAP.json}"
mkdir -p "$saida"
saida="$(cd "$saida" && pwd)"
log="$(mktemp "${TMPDIR:-/tmp}/nuvio-fluxo00-lote1-shot.XXXXXX")"
trap 'rm -f "$log"' EXIT
if [ "$(uname -s)" = Darwin ] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2 2>/dev/null \
   || [ -n "${NUVIO_SEM_DOCKER:-}" ]; then
  FAROL_SHOT_FONTE=tests/fluxo00_lote1_shot.c bash tests/farol_shot.sh "$saida" | tee "$log"
else
  docker run --rm -v "$PWD":/work -v "$saida":/saida -w /work --user "$(id -u):$(id -g)" \
    -e NUVIO_SEM_DOCKER=1 -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp nuvio-build:2.1 \
    bash -c 'FAROL_SHOT_FONTE=tests/fluxo00_lote1_shot.c bash tests/farol_shot.sh /saida' | tee "$log"
fi
grep -q '^fluxo00_lote1_shot: ok' "$log" || { echo "fluxo00_lote1_shot.sh: FALHOU"; exit 1; }
if [ -f "$mapa" ]; then
  python3 - "$mapa" "$log" "$saida" <<'PY'
import json, re, sys, os
mapa, log, saida = sys.argv[1:4]
vistos = {}
for l in open(log, encoding="utf-8"):
    m = re.match(r'estado=(\S+) locale=(\S+) foco="(.*)"$', l.strip())
    if m: vistos[m.group(1)] = (m.group(2), m.group(3))
def norm(f):
    if f.startswith("nenhum"): return ""
    m = re.match(r'primeiro campo vazio \((.*)\)', f)
    if m: return m.group(1)
    return re.sub(r' input$', '', f)
erros = 0
for e in json.load(open(mapa, encoding="utf-8"))["entries"]:
    if e["state"] not in vistos: continue
    loc, foco = vistos[e["state"]]
    ok = loc == e["locale"] and foco == norm(e["expectedFocus"]) and \
         os.path.exists(os.path.join(saida, e["expectedAppFile"]))
    print("  %s %-34s %-6s foco=%-34r %s" % ("ok:" if ok else "FALHA:", e["state"], e["specId"], foco, e["expectedAppFile"]))
    erros += not ok
print("mapa: %d estados do harness conferidos, %d fora (cap.py)" % (len(vistos), sum(1 for e in json.load(open(mapa))["entries"] if e["state"] not in vistos)))
sys.exit(1 if erros else 0)
PY
fi
echo "fluxo00_lote1_shot.sh: ok ($saida)"
