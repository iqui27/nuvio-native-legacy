#!/bin/bash
# Capturas do Login [spec] (Fluxo 00, Lote 1) em PNG 1920x1080, locale en, pela
# funcao de producao. Ver o cabecalho de tests/fluxo00_lote1_shot.c. Fica fora
# da suite (*_shot.sh): precisa de GL. Linux: o build headless de
# tests/farol_shot.sh (GLES2 + xvfb-run + FBO); sem SDL no host, roda no
# Docker nuvio-build:2.1. Depois confere estado/foco/locale contra o
# CAPTURE-MAP do pacote do lote (FLUXO00_LOTE1_MAPA, obrigatorio) e exige os
# 16 PNGs do subconjunto deterministico; os 4 do cap.py so sao listados.
#
#   bash tests/fluxo00_lote1_shot.sh [pasta]
#   (padrao: /home/ubuntu/nuvio-pencil-lotes/fluxo00-lote-1-login-spec/app)
set -eu
cd "$(dirname "$0")/.."
lote="${FLUXO00_LOTE1_DIR:-/home/ubuntu/nuvio-pencil-lotes/fluxo00-lote-1-login-spec}"
saida="${1:-$lote/app}"
mapa="${FLUXO00_LOTE1_MAPA:-$lote/CAPTURE-MAP.json}"
# O SUBCONJUNTO DETERMINISTICO: os 16 estados que este harness desenha pela
# funcao de producao. Os outros 4 do CAPTURE-MAP sao do cap.py (app real na
# sessao de capturas) e NAO contam como prova daqui.
ESPERADOS="login-sem-servidor login-qr-pedindo login-qr-renovando login-qr-falhou login-qr-erro-rede
  login-qr-expirado login-qr-trocando login-qr-pronto login-qr-sem-coluna-remota login-qr-falha-desenho
  login-email-erro-credencial login-email-erro-servidor login-email-limite-tentativas
  login-email-nao-confirmado login-email-recusa-http login-email-entrando"
RESERVADOS_CAP="login-qr-aguardando login-email-form login-email-preenchido login-email-vazio"
mkdir -p "$saida"
saida="$(cd "$saida" && pwd)"
# Uma captura velha nunca passa por nova: as 16 saem antes da rodada.
for e in $ESPERADOS; do rm -f "$saida/after-$e.png"; done
log="$(mktemp "${TMPDIR:-/tmp}/nuvio-fluxo00-lote1-shot.XXXXXX")"
trap 'rm -f "$log"' EXIT
if [ "$(uname -s)" = Darwin ] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2 2>/dev/null \
   || [ -n "${NUVIO_SEM_DOCKER:-}" ]; then
  FAROL_SHOT_FONTE=tests/fluxo00_lote1_shot.c bash tests/farol_shot.sh "$saida" | tee "$log"
else
  docker run --rm -v "$PWD":/work -v "$saida":/saida -w /work --user "$(id -u):$(id -g)" \
    -e NUVIO_LOGIN_MATERIAL -e NUVIO_SEM_DOCKER=1 -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp nuvio-build:2.1 \
    bash -c 'FAROL_SHOT_FONTE=tests/fluxo00_lote1_shot.c bash tests/farol_shot.sh /saida' | tee "$log"
fi
grep -q '^fluxo00_lote1_shot: ok' "$log" || { echo "fluxo00_lote1_shot.sh: FALHOU"; exit 1; }
[ -f "$mapa" ] || { echo "fluxo00_lote1_shot.sh: sem o CAPTURE-MAP ($mapa)"; exit 1; }
ESPERADOS="$ESPERADOS" RESERVADOS_CAP="$RESERVADOS_CAP" python3 - "$mapa" "$log" "$saida" <<'PY2'
import json, re, sys, os
mapa, log, saida = sys.argv[1:4]
esperados = os.environ["ESPERADOS"].split()
reservados = os.environ["RESERVADOS_CAP"].split()
entradas = {e["state"]: e for e in json.load(open(mapa, encoding="utf-8"))["entries"]}
vistos = {}
for l in open(log, encoding="utf-8"):
    m = re.match(r'estado=(\S+) locale=(\S+) foco="(.*)"$', l.strip())
    if m: vistos[m.group(1)] = (m.group(2), m.group(3))
def norm(f):
    if f.startswith("nenhum"): return ""
    m = re.match(r'primeiro campo vazio \((.*)\)', f)
    if m: return m.group(1)
    return re.sub(r' input$', '', f)
erros = okn = 0
if len(esperados) != 16 or len(reservados) != 4 or sorted(esperados + reservados) != sorted(entradas):
    print("  FALHA: 16 + 4 nao cobrem exatamente os %d estados do mapa" % len(entradas)); erros += 1
for st in esperados:
    e = entradas.get(st)
    arq = os.path.join(saida, e["expectedAppFile"]) if e else ""
    if not e or st not in vistos or not os.path.exists(arq):
        print("  FALHA: %-34s sem captura do harness (%s)" % (st, arq or "fora do mapa")); erros += 1; continue
    loc, foco = vistos[st]
    ok = loc == e["locale"] and foco == norm(e["expectedFocus"])
    print("  %s %-34s %-6s foco=%-34r %s" % ("ok:" if ok else "FALHA:", st, e["specId"], foco, e["expectedAppFile"]))
    erros += not ok
    okn += ok
extras = sorted(set(vistos) - set(esperados))
if extras: print("  FALHA: estados fora do subconjunto: %s" % extras); erros += 1
for st in reservados:
    e = entradas[st]
    print("  cap.py: %-34s %-6s foco=%r (captura interativa; nao e prova deste harness)" %
          (st, e["specId"], norm(e["expectedFocus"])))
print("mapa: %d/16 do harness conferidos; 4 reservados ao cap.py" % okn)
sys.exit(1 if erros else 0)
PY2
echo "fluxo00_lote1_shot.sh: ok ($saida)"
