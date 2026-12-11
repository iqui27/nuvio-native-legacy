#!/bin/bash
# Capturas do Fluxo 02 · Lote 1 (hero [spec] + More + overlays) em PNG
# 1920x1080, locale en, pela PAGINA de producao (entrada, eventos e desenho), com
# o foco medido conferido contra o expectedFocus do CAPTURE-MAP. Ver o cabecalho de
# tests/fluxo02_lote1_shot.c. Fica fora da suite (*_shot.sh): precisa de GL.
# Linux: o build headless de tests/farol_shot.sh (GLES2 + xvfb-run + FBO); sem
# SDL no host, roda no Docker nuvio-build:2.1. Depois confere estado/locale e
# o arquivo de cada uma das 14 entradas do CAPTURE-MAP do pacote do lote.
#
#   bash tests/fluxo02_lote1_shot.sh [pasta]
#   (padrao: /home/ubuntu/nuvio-pencil-lotes/fluxo02-lote-1-hero-more/app)
set -eu -o pipefail
cd "$(dirname "$0")/.."
lote="${FLUXO02_LOTE1_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo02-lote-1-hero-more}"
saida="${1:-$lote/app}"
mapa="${FLUXO02_LOTE1_MAPA:-$lote/CAPTURE-MAP.json}"
assets="$lote/assets/componentes2.lib-assets-2"
[ -f "$mapa" ] || { echo "fluxo02_lote1_shot.sh: sem o CAPTURE-MAP ($mapa)"; exit 1; }
[ -d "$assets" ] || { echo "fluxo02_lote1_shot.sh: sem os assets do pacote ($assets)"; exit 1; }
mkdir -p "$saida"
saida="$(cd "$saida" && pwd)"
assets="$(cd "$assets" && pwd)"
# Uma captura velha nunca passa por nova: as 14 saem antes da rodada.
python3 - "$mapa" <<'PY' | while read -r f; do rm -f "$saida/$f"; done
import json, sys
for e in json.load(open(sys.argv[1], encoding="utf-8"))["entries"]: print(e["expectedAppFile"])
PY
log="$(mktemp "${TMPDIR:-/tmp}/nuvio-fluxo02-lote1-shot.XXXXXX")"
# Os ganchos de captura e o gancho de catalogo existente (CAT_TESTE_ANTES_TRAVA,
# o mesmo de tests/catcorrida.sh): a prova do progresso do player pela
# identidade da sessao com a republicacao entre o arquivo e a trava.
defs="-DNV_SHOT_HOOKS -DNV_CAT_TEST_ANTES_TRAVA=nv_cat_teste_antes_trava"
trap 'rm -f "$log"' EXIT
if [ "$(uname -s)" = Darwin ] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2 2>/dev/null \
   || [ -n "${NUVIO_SEM_DOCKER:-}" ]; then
  FLUXO02_LOTE1_ASSETS="$assets" FAROL_SHOT_FONTE=tests/fluxo02_lote1_shot.c FAROL_SHOT_DEFS="$defs" \
    bash tests/farol_shot.sh "$saida" | tee "$log"
else
  # --network none: a fixture nunca fala com a rede (credencial falsa do Trakt).
  docker run --rm --network none -v "$PWD":/work -v "$saida":/saida -v "$assets":/assets:ro -w /work \
    --user "$(id -u):$(id -g)" -e NUVIO_SEM_DOCKER=1 -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp \
    -e FLUXO02_LOTE1_ASSETS=/assets -e FAROL_SHOT_DEFS="$defs" nuvio-build:2.1 \
    bash -c 'FAROL_SHOT_FONTE=tests/fluxo02_lote1_shot.c bash tests/farol_shot.sh /saida' | tee "$log"
fi
grep -q '^fluxo02_lote1_shot: ok' "$log" || { echo "fluxo02_lote1_shot.sh: FALHOU"; exit 1; }
python3 - "$mapa" "$log" "$saida" <<'PY2'
import json, re, sys, os, struct
mapa, log, saida = sys.argv[1:4]
entradas = json.load(open(mapa, encoding="utf-8"))["entries"]
vistos = {}
for l in open(log, encoding="utf-8"):
    m = re.match(r'estado=(\S+) locale=(\S+) foco="(.*)"$', l.strip())
    if m: vistos[m.group(1)] = (m.group(2), m.group(3))
erros = okn = 0
for e in entradas:
    st, arq = e["state"], os.path.join(saida, e["expectedAppFile"])
    if st not in vistos or not os.path.exists(arq):
        print("  FALHA: %-28s sem captura do harness (%s)" % (st, arq)); erros += 1; continue
    with open(arq, "rb") as f: cab = f.read(24)
    w, h = struct.unpack(">II", cab[16:24]) if cab[:8] == b"\x89PNG\r\n\x1a\n" else (0, 0)
    loc, foco = vistos[st]
    # O foco MEDIDO na pagina (detail_shot_foco) contra o expectedFocus do mapa:
    # o mapa diz o alvo em prosa ("Save (+)", "More («…»)", "nenhum (...)");
    # vale o rotulo antes do parentese, e "nenhum"/"sem foco" = nada focado.
    esp = re.sub(r"\s*[\(«].*$", "", e["expectedFocus"]).strip()
    if esp.lower().startswith(("nenhum", "sem foco")): esp = ""
    # Identificadores do observador para o que nao tem rotulo na pagina.
    foco = {"#ilha-relogio": "ilha do relógio"}.get(foco, foco)
    focoOk = (foco == esp) if not esp else foco.startswith(esp)
    ok = loc == e["locale"] and (w, h) == (1920, 1080) and focoOk
    print("  %s %-28s %-6s %dx%d foco=%-22r esperado=%-20r %s" % ("ok:" if ok else "FALHA:", st, e["specId"], w, h,
                                                  foco, esp, e["expectedAppFile"]))
    erros += not ok
    okn += ok
# O FUNDO DO HERO contra a prancha (arte limpa + veus da prancha): o centro da
# arte e um ponto do lado direito, nos estados com o hero por cima. O-01 tem a
# ilha do More no centro: so o lado direito. Tolerancia por canal.
TOL = 8
lote = os.path.dirname(os.path.abspath(mapa))
try:
    from PIL import Image
except ImportError:
    Image = None
if Image is None:
    print("  FALHA: sem PIL para conferir o fundo"); erros += 1
else:
    for e in entradas:
        if not (e["code"].startswith("H-") or e["code"] in ("O-01", "O-02")): continue
        r = Image.open(os.path.join(lote, e["refFile"])).convert("RGB")
        a = Image.open(os.path.join(saida, e["expectedAppFile"])).convert("RGB")
        pts = [(1380, 400)] if e["code"] == "O-01" else [(960, 540), (1380, 400)]
        for p in pts:
            pr, pa = r.getpixel(p), a.getpixel(p)
            d = max(abs(x - y) for x, y in zip(pr, pa))
            ok = d <= TOL
            print("  %s fundo %-5s %-11s ref=%-15s app=%-15s d=%d" % ("ok:" if ok else "FALHA:", e["code"], p, pr, pa, d))
            erros += not ok
extras = sorted(set(vistos) - {e["state"] for e in entradas})
if extras: print("  FALHA: estados fora do mapa: %s" % extras); erros += 1
print("mapa: %d/%d conferidos" % (okn, len(entradas)))
sys.exit(1 if erros else 0)
PY2
echo "fluxo02_lote1_shot.sh: ok ($saida)"
