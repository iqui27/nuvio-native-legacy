#!/usr/bin/env python3
"""Fluxo 02 Lotes 3-6: confere os 27 estados contra os tres CAPTURE-MAPs e
monta os comparativos lado a lado (Pencil a esquerda, aplicativo a direita),
a grade, o motion.log consolidado, pares.txt e SHA256SUMS.txt."""

import hashlib
import json
from os.path import relpath
import re
import shutil
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageStat

# A ordem dos estados no log segue a ordem dos cenarios do harness. O foco
# sintetico marca o que nao passa por detail_shot_foco: leitores de
# comentario/frase, o menu do episodio, a transicao congelada do More e a
# tela de Ajustes.
ESPERADO = [
    ("orbita-repouso", "Season 2", "E-01"),
    ("orbita-troca-temporada", "Season 1", "E-05"),
    ("orbita-meio", "S2 E4", "E-02"),
    ("menu-episodio", "menu:0", "E-08"),
    ("orbita-limite-primeiro", "S1 E1", "E-03"),
    ("orbita-episodio-visto", "S2 E1", "E-06"),
    ("orbita-sem-arte", "S2 E5", "E-07"),
    ("orbita-limite-ultimo", "S2 E7", "E-04"),
    ("comentario-leitor", "leitor:2", "C-01"),
    ("comentario-pagina-2", "leitor:3", "C-02"),
    ("spoiler-oculto", "leitor:1:protegido", "C-04"),
    ("spoiler-revelado", "leitor:1:revelado", "C-05"),
    ("frase-leitor", "frase:1", "C-03"),
    ("tabs-entrada", "Continue S2:E2", "B-01"),
    ("tabs-barra", "Episodes", "B-02"),
    ("tabs-more-50pct", "", "B-03"),
    ("tabs-more-assentado", "Sources for S2:E2", "B-04"),
    ("stage-entrada", "Continue S2:E2", "D-01"),
    ("stage-episodio-palco", "S2 E2", "D-02"),
    ("stage-more-50pct", "", "D-03"),
    ("stage-more-assentado", "Sources for S2:E2", "D-04"),
    ("showcase-entrada", "Continue S2:E2", "S-01"),
    ("showcase-episodes-proximo", "S2 E2", "S-02"),
    ("showcase-more-assentado", "Sources for S2:E2", "S-03"),
    ("tabs-aba-vazia", "Music", "B-05"),
    ("stage-palco-vazio", "Music", "D-05"),
    ("settings-page-style", "ajustes:page-style", "P-01"),
]


def sha_record(path, root):
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    return f"{digest}  {relpath(path, root)}\n"


def main(lotes, app, log):
    entries = {}
    for lote in lotes:
        for e in json.loads((lote / "CAPTURE-MAP.json").read_text())["entries"]:
            entries[e["code"]] = (lote, e)
    if len(entries) != 27:
        raise SystemExit("Os tres CAPTURE-MAPs devem somar 27 estados distintos")
    observed = re.findall(r'^estado=(\S+) locale=(\S+) foco="(.*)"$', log.read_text(), re.M)
    nomes = [state for state, _, _ in ESPERADO]
    if [m[0] for m in observed] != nomes:
        raise SystemExit(f"A ordem ou o conjunto de estados do log diverge do roteiro:\n{[m[0] for m in observed]}")
    pngs = {p.name for p in app.glob("after-*.png")}
    esperados = {entries[code][1]["expectedAppFile"] for _, _, code in ESPERADO}
    if pngs != esperados:
        raise SystemExit(f"PNGs de app divergem do CAPTURE-MAP: extras={pngs-esperados} faltam={esperados-pngs}")

    proof = app.parent
    side = proof / "lado"
    side.mkdir(parents=True, exist_ok=True)
    diagnostics = proof / "diagnostico"
    diagnostics.mkdir(exist_ok=True)
    sums = []
    for source in sorted(app.glob("prova-*.png")):
        with Image.open(source) as image:
            if image.size != (1920, 1080):
                raise SystemExit(f"Dimensões inválidas em {source}")
        result = diagnostics / source.name.removeprefix("prova-")
        source.replace(result)
        sums.append(sha_record(result, proof))

    # Os quadros de motion: o log determinístico vai para a raiz das provas.
    motion = app.parent / "motion.log"
    if not motion.exists():
        raise SystemExit("motion.log não foi gravado pelo harness")
    texto = motion.read_text()
    falhas_motion = [ln for ln in texto.splitlines() if ln.startswith("FAIL")]
    passes = [ln for ln in texto.splitlines() if ln.startswith("PASS")]
    if falhas_motion or len(passes) < 12:
        raise SystemExit(f"motion.log com {len(falhas_motion)} FAIL e {len(passes)} PASS (mínimo 12 PASS, zero FAIL)")
    sums.append(sha_record(motion, proof))

    grid = Image.new("RGB", (960, len(ESPERADO) * 296), "#111215")
    labels = ImageDraw.Draw(grid)
    report = []
    for i, (state, locale, focus) in enumerate(observed):
        want_state, want_focus, code = ESPERADO[i]
        lote, e = entries[code]
        if e["state"] != want_state or state != want_state:
            raise SystemExit(f"{state} fora da ordem do CAPTURE-MAP ({code} espera {e['state']})")
        if locale != e["locale"] or focus.replace("’", "'") != want_focus.replace("’", "'"):
            raise SystemExit(f'{state}, observado {locale} {focus!r}, esperado {e["locale"]} {want_focus!r}')
        ref, actual = lote / e["refFile"], app / e["expectedAppFile"]
        pencil, rendered = (Image.open(p).convert("RGB") for p in (ref, actual))
        if pencil.size != (1920, 1080) or rendered.size != (1920, 1080):
            raise SystemExit(f"Dimensões inválidas em {state}")
        pair = Image.new("RGB", (3840, 1080))
        pair.paste(pencil, (0, 0))
        pair.paste(rendered, (1920, 0))
        pair_file = side / f'{code}-{state}.png'
        pair.save(pair_file)
        y = i * 296
        labels.text((10, y + 6), f'{code}  {state}  |  Pencil', fill="white")
        labels.text((490, y + 6), f'App  |  {locale}  |  {focus or "sem foco"}', fill="white")
        grid.paste(pencil.resize((480, 270), Image.Resampling.LANCZOS), (0, y + 25))
        grid.paste(rendered.resize((480, 270), Image.Resampling.LANCZOS), (480, y + 25))
        refcopy = proof / "refs" / e["refFile"].split("/")[-1]
        refcopy.parent.mkdir(exist_ok=True)
        shutil.copyfile(ref, refcopy)
        sums += [sha_record(p, proof) for p in (refcopy, actual, pair_file)]
        delta = sum(ImageStat.Stat(ImageChops.difference(pencil, rendered)).mean) / 3
        report.append(f'{code} {state} 1920x1080 locale={locale} foco="{focus}" diferença média RGB={delta:.2f}/255')
        print(f"  ok: {report[-1]}")
    grid.save(proof / "grade.png")
    sums.append(sha_record(proof / "grade.png", proof))
    (proof / "pares.txt").write_text("\n".join(report) + "\n")
    sums.append(sha_record(proof / "pares.txt", proof))
    (proof / "SHA256SUMS.txt").write_text("".join(sums))
    print("mapa: 27/27 pares na ordem, locale, foco e dimensões esperados; motion.log sem FAIL")


if __name__ == "__main__":
    args = [Path(a) for a in sys.argv[1:]]
    main(args[:3], args[3], args[4])
