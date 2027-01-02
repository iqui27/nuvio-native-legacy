#!/usr/bin/env bash
# Provas da Ilha (Fluxo 01, Lotes 5/6/7) em PNG 1920x1080, pelo harness
# determinístico tests/fluxo01_ilha_shot.c — mesmas funções de desenho de
# produção, fixtures offline, relógio enrolado (--wrap). Ver o .c.
#
# Saída (padrão: swarm-provas/track2b-ilha/<HEAD>/; aceita um diretório no $1):
#   app/          capturas do harness (specId.png, motion-*.png, motion.log)
#   lado/         referências do Pencil (refs/<specId>.png dos dois lotes)
#   pares.txt     tabela 1:1 specId · estado · locale · foco esperado
#   grade.png     comparativo lado a lado (Pencil × App) dos 76 specIds
#   SHA256SUMS.txt  hashes dos PNGs do harness, por nome de arquivo
#
# Os 6 estados do Lote 6 cujos painéis pertencem ao Track 4 (salvospainel.c,
# avisos.c) usam os renderers da base como âncora visual e ficam sinalizados
# [track4] em pares.txt: o que se prova aqui é a parte da Ilha nos contextos.
set -euo pipefail
cd "$(dirname "$0")/.."
raiz_lotes="${FLUXO01_ILHA_LOTES:-/home/ubuntu/nuvio-pencil-lotes}"
lote5="$raiz_lotes/fluxo01-lote-5-ilha-avisos"
lote6="$raiz_lotes/fluxo01-lote-6-ilha-painel-player"
sha="$(git rev-parse HEAD)"
saida="${1:-$raiz_lotes/swarm-provas/track2b-ilha/$sha}"
test -f "$lote5/CAPTURE-MAP.json"
test -f "$lote6/CAPTURE-MAP.json"
mkdir -p "$saida/app" "$saida/lado"
saida=$(cd "$saida" && pwd)
rm -f "$saida/app"/*.png "$saida/app/motion.log" "$saida/lado"/*.png "$saida/pares.txt" "$saida/grade.png" "$saida/SHA256SUMS.txt"
tmp=$(mktemp -d "$saida/.ilha.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
# O build de referência é o docker nuvio-build:2.1 (GCC da imagem): o GCC 15
# do host compila em C23 e a base não fecha nele (ATOMIC_VAR_INIT). Com
# NUVIO_SEM_DOCKER=1 ou no Mac, usa o caminho local de tests/farol_shot.sh.
if [[ -n "${NUVIO_SEM_DOCKER:-}" ]] || [[ $(uname -s) == Darwin ]] || ! command -v docker >/dev/null 2>&1; then
  FAROL_SHOT_FONTE=tests/fluxo01_ilha_shot.c \
  FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS \
  FAROL_SHOT_CFLAGS="-Wl,--wrap=SDL_GetTicks -Wl,--wrap=time" \
    bash tests/farol_shot.sh "$tmp" | tee "$tmp/log"
else
  # Os wraps do relogio deterministico sao obrigatorios; FAROL_SHOT_CFLAGS de
  # fora entra junto (padrao: o dialeto C do resto da base).
  shot_cflags="${FAROL_SHOT_CFLAGS:--std=gnu11} -Wl,--wrap=SDL_GetTicks -Wl,--wrap=time"
  docker run --rm -v "$PWD":/work -v "$tmp":/saida -w /work --user "$(id -u):$(id -g)" \
    -e FAROL_SHOT_FONTE=tests/fluxo01_ilha_shot.c -e FAROL_SHOT_DEFS=-DNV_SHOT_HOOKS \
    -e FAROL_SHOT_CFLAGS="$shot_cflags" \
    -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp \
    nuvio-build:2.1 bash tests/farol_shot.sh /saida | tee "$tmp/log"
fi
python3 -I - "$lote5" "$lote6" "$tmp" "$saida" <<'PY'
import hashlib
import json
import struct
import sys
from pathlib import Path

lote5, lote6, tmp, saida = map(Path, sys.argv[1:])
log = (tmp / "log").read_text(encoding="utf-8")
assert "fluxo01_ilha_shot: ok" in log, "harness não terminou (ver log)"

TRACK4 = {"TrLuV", "z3ZBX4", "WxfnF", "a5yzT", "qNxHT"}
entradas = []
for lote in (lote5, lote6):
    cm = json.loads((lote / "CAPTURE-MAP.json").read_text(encoding="utf-8"))
    for e in cm["entries"]:
        e["loteDir"] = lote
        entradas.append(e)
ids = {e["specId"] for e in entradas}
assert len(ids) == len(entradas) == 76, len(entradas)

pngs = {f.name: f for f in tmp.glob("*.png")}
movimento = sorted(n for n in pngs if n.startswith("motion-"))
capturados = set(ids) & {n[:-4] for n in pngs}
falta = sorted(ids - capturados)
extras = sorted(n[:-4] for n in pngs if n[:-4] not in ids and not n.startswith("motion-"))
erros = []
if falta:
    erros.append(f"specIds sem captura: {falta}")
if extras:
    erros.append(f"capturas fora do mapa: {extras}")

hashes = {}
validas = 0
for e in entradas:
    spec = e["specId"]
    imagem = tmp / f"{spec}.png"
    if not imagem.exists():
        continue
    dados = imagem.read_bytes()
    if not (dados[:8] == b"\x89PNG\r\n\x1a\n" and dados[12:16] == b"IHDR"):
        erros.append(f"{spec}: não é PNG")
        continue
    if struct.unpack(">II", dados[16:24]) != (1920, 1080):
        erros.append(f"{spec}: não é 1920x1080")
        continue
    hashes[f"{spec}.png"] = hashlib.sha256(dados).hexdigest()
    validas += 1
for n in movimento:
    dados = (tmp / n).read_bytes()
    hashes[n] = hashlib.sha256(dados).hexdigest()

# Marcos de movimento no motion.log: alternância 6 s com OK atravessando,
# cartão alternado, voos (ação e player) e reduzido de 120 ms medido.
mlog = tmp / "motion.log"
assert mlog.exists(), "sem motion.log"
mtexto = mlog.read_text(encoding="utf-8")
for marco in ("5999 ms", "6000 ms", "ação feita", "voo jogador, pouso", "reduzido: luminância",
              "contraste vidro=0", "contraste vidro=1"):
    if marco not in mtexto:
        erros.append(f"motion.log sem marco {marco!r}")

linhas = []
for e in entradas:
    spec = e["specId"]
    marca = " [track4]" if spec in TRACK4 else ""
    assert spec in e["refFile"] or spec in str(e.get("sourceMockup", "")), spec
    linhas.append("%-7s %-56s locale=%-3s %s%s" % (spec, e["state"], e["locale"], e["expectedFocus"], marca))
(saida / "pares.txt").write_text(
    "# specId  estado  locale  foco esperado   ([track4] = painel do Track 4, renderer da base como âncora)\n"
    + "\n".join(linhas) + "\n", encoding="utf-8")

# app/ recebe as capturas e o log; lado/, as referências do Pencil.
for e in entradas:
    spec = e["specId"]
    fonte = tmp / f"{spec}.png"
    if fonte.exists():
        (saida / "app" / fonte.name).write_bytes(fonte.read_bytes())
    ref = e["loteDir"] / e["refFile"]
    assert ref.exists(), ref
    (saida / "lado" / f"{spec}.png").write_bytes(ref.read_bytes())
for n in movimento:
    (saida / "app" / n).write_bytes((tmp / n).read_bytes())
(saida / "app" / "motion.log").write_text(mtexto, encoding="utf-8")

somas = "".join(f"{hashes[n]}  {n}\n" for n in sorted(hashes))
(saida / "SHA256SUMS.txt").write_text(somas, encoding="utf-8")

# grade.png: comparativo Pencil × App (metade da largura cada, etiquetado).
try:
    from PIL import Image, ImageDraw
    coluna, pad, rotulo = 960, 6, 22
    pares = []
    for e in entradas:
        app = saida / "app" / f"{e['specId']}.png"
        ref = saida / "lado" / f"{e['specId']}.png"
        if app.exists():
            pares.append((e["specId"], ref, app, e["specId"] in TRACK4))
    cols = 2
    w = cols * (coluna * 2 + pad * 3)
    celula_h = coluna * 9 // 16 + rotulo + pad
    rows = (len(pares) + cols - 1) // cols
    grade = Image.new("RGB", (w, rows * celula_h + pad), (16, 16, 18))
    desenho = ImageDraw.Draw(grade)
    for i, (spec, ref, app, t4) in enumerate(pares):
        cx = (i % cols) * (coluna * 2 + pad * 3) + pad
        cy = (i // cols) * celula_h + pad
        for k, img in enumerate((ref, app)):
            im = Image.open(img).convert("RGB")
            im.thumbnail((coluna, coluna * 9 // 16))
            grade.paste(im, (cx + k * (coluna + pad), cy + rotulo))
        legenda = f"{spec}  Pencil × App" + (" [track4]" if t4 else "")
        desenho.text((cx, cy + 2), legenda, fill=(235, 235, 235))
    grade.save(saida / "grade.png")
except ImportError:
    print("AVISO: sem PIL, grade.png não gerado", file=sys.stderr)
    erros.append("sem PIL para grade.png")

n_lado = len(list((saida / "lado").glob("*.png")))
print(f"ilha: {validas}/76 specIds conferidos, {len(movimento)} frames de movimento, "
      f"{n_lado} refs no lado/, grade={'sim' if (saida / 'grade.png').exists() else 'não'}")
if erros:
    for x in erros:
        print("FALHA:", x, file=sys.stderr)
    sys.exit(1)
PY
printf 'fluxo01_ilha_shot.sh: provas em %s\n' "$saida"
