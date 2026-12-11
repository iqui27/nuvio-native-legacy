import hashlib
import json
import os
import sys
from pathlib import Path
from PIL import Image

provas = Path(os.environ.get("PROVAS") or sys.argv[1])
lotes = Path(os.environ.get("LOTES") or (sys.argv[2] if len(sys.argv) > 2 else "/home/ubuntu/nuvio-pencil-lotes"))
app_dir = provas / "app"
lado_dir = provas / "lado"
lado_dir.mkdir(parents=True, exist_ok=True)

# Os 42 specs da Fase 4B: lote 4 inteiro (18) + lote 5 inteiro (24).
FASE4B_LOTES = [
    ("fluxo04-lote-4-overlay-estados-formatos", None),
    ("fluxo04-lote-5-overlay-sofa-tv-mix-diag", None),
]
entries = []
for lot, filtro in FASE4B_LOTES:
    mapa = json.loads((lotes / lot / "CAPTURE-MAP.json").read_text(encoding="utf-8"))
    for e in mapa["entries"]:
        if filtro and not filtro(e):
            continue
        entries.append(e)
if len(entries) != 42:
    sys.exit(f"esperava 42 specs da Fase 4B, vieram {len(entries)}")

# Index Pencil reference PNGs across fluxo04-lote-*
ref_by_id = {}
for p in lotes.glob("fluxo04-lote-*/refs/*.png"):
    ref_by_id[p.stem] = p

def app_png(e):
    return app_dir / f'{e["code"]}-{e["specId"]}.png'

# 1. Toda captura existe, e UNICA por spec, e em 1920x1080.
erros = []
for e in entries:
    p = app_png(e)
    if not p.is_file():
        erros.append(f"PNG ausente: {p.name}")
        continue
    with Image.open(p) as im:
        if im.size != (1920, 1080):
            erros.append(f"dimensao invalida em {p.name}: {im.size}")
# 1b. ZERO REUSO: os 42 app PNGs tem de ser todos distintos entre si.
digests = {}
for e in entries:
    p = app_png(e)
    if p.is_file():
        dig = hashlib.sha256(p.read_bytes()).hexdigest()
        if dig in digests:
            erros.append(f"captura reutilizada: {p.name} identica a {digests[dig]}")
        digests[dig] = p.name
# 1c. motion.log medido com PASS e zero falhas.
mlog = provas / "motion.log"
if not mlog.is_file():
    erros.append("motion.log ausente")
elif "RESULTADO_MOTION: PASS — FAIL=0" not in mlog.read_text(encoding="utf-8"):
    erros.append("motion.log sem RESULTADO_MOTION: PASS — FAIL=0")
if erros:
    sys.exit("\n".join(erros))

# 2. pares.txt — o mapeamento 1:1 dos 42 specs da fase.
pares = provas / "pares.txt"
with pares.open("w", encoding="utf-8") as f:
    f.write("# Fluxo 04 · Fase 4B — Sense Overlay O1-O7 · 42 specs 1:1 (1920x1080)\n")
    for e in entries:
        f.write(f'{e["code"]}\t{e["specId"]}\tapp/{app_png(e).name}\t{e["expectedFocus"]}\n')
    f.write("# motion: O1-M1 medido em motion.log (quadros motion-o1m1-*.png em app/)\n")

# 3. lado/ — um par 3840x1080 por spec (Ref esquerda | App direita).
for e in entries:
    ref_path = ref_by_id.get(e["specId"])
    if ref_path and ref_path.is_file():
        ref_im = Image.open(ref_path).convert("RGB").resize((1920, 1080), Image.Resampling.LANCZOS)
    else:
        ref_im = Image.new("RGB", (1920, 1080), (14, 15, 18))
    app_im = Image.open(app_png(e)).convert("RGB")
    combo = Image.new("RGB", (3840, 1080), (8, 8, 9))
    combo.paste(ref_im, (0, 0))
    combo.paste(app_im, (1920, 0))
    combo.save(lado_dir / f'{e["code"]}-{e["specId"]}.png', optimize=True)

# 4. grade.png — folha de contato 6 colunas x 7 linhas dos 42 PNGs.
cols = 6
tile_w, tile_h = 480, 270
rows = (len(entries) + cols - 1) // cols
grade = Image.new("RGB", (cols * tile_w, rows * tile_h), (9, 6, 13))
for idx, e in enumerate(entries):
    with Image.open(app_png(e)) as im:
        thumb = im.convert("RGB").resize((tile_w, tile_h), Image.Resampling.LANCZOS)
    r, c = divmod(idx, cols)
    grade.paste(thumb, (c * tile_w, r * tile_h))
grade.save(provas / "grade.png", optimize=True)

# 5. SHA256SUMS.txt — verificavel com `sha256sum -c` dentro da pasta.
files = sorted(p for p in provas.rglob("*") if p.is_file() and p.name != "SHA256SUMS.txt")
with (provas / "SHA256SUMS.txt").open("w", encoding="utf-8") as f:
    for path in files:
        digest = hashlib.sha256(path.read_bytes()).hexdigest()
        f.write(f"{digest}  {path.relative_to(provas)}\n")
print(f"Provas OK: {len(entries)} app PNGs unicos, {len(entries)} lado PNGs 3840x1080.")
