#!/usr/bin/env python3
"""Check Pencil's ordered capture map and preserve the paired images."""

import hashlib
import json
from os.path import relpath
import re
import sys
from pathlib import Path

from PIL import Image, ImageChops, ImageDraw, ImageStat


def expected_focus(description):
    label = description.split(" (")[0]
    if label.startswith("nenhum"):
        return ""
    if "S2 E2" in description or label == "nota do episódio de hoje":
        return "S2 E2"
    if label.startswith("frase central"):
        return description.split("(")[1].rstrip(")")
    for prefix in ("chip ", "aba ", "comentário de "):
        label = label.removeprefix(prefix)
    return label


def sha_record(path, root):
    digest = hashlib.sha256(path.read_bytes()).hexdigest()
    return f"{digest}  {relpath(path, root)}\n"


def main(lot, app, log):
    manifest = json.loads((lot / "MANIFEST.json").read_text())
    entries = json.loads((lot / "CAPTURE-MAP.json").read_text())["entries"]
    observed = re.findall(r'^estado=(\S+) locale=(\S+) foco="(.*)"$', log.read_text(), re.M)
    if len(entries) != 17 or [e["specId"] for e in entries] != manifest["ids"]:
        raise SystemExit("MANIFEST e CAPTURE-MAP devem listar os mesmos 17 estados em ordem")
    if [m[0] for m in observed] != [e["state"] for e in entries]:
        raise SystemExit("A ordem ou o conjunto de estados do log diverge do CAPTURE-MAP")
    if {p.name for p in app.glob("after-*.png")} != {e["expectedAppFile"] for e in entries}:
        raise SystemExit("Os PNGs de app divergem do CAPTURE-MAP")

    proof = app.parent
    side = proof / "lado"
    side.mkdir(exist_ok=True)
    diagnostics = proof / "diagnostico"
    diagnostics.mkdir(exist_ok=True)
    sums = []
    for state in ("ratings-numeros", "ratings-numeros-sem-audiencia", "more-like-this", "details",
                  "trilha-baixa-focada", "trilha-pico-focado", "ratings-reacoes-focadas", "ratings-voto-salvo",
                  "comments-spoiler-protegido", "comments-leitor-protegido", "comments-leitor-revelado"):
        source = app / f"prova-{state}.png"
        with Image.open(source) as image:
            if image.size != (1920, 1080):
                raise SystemExit(f"Dimensões inválidas em {source}")
        result = diagnostics / f"{state}.png"
        source.replace(result)
        sums.append(sha_record(result, proof))
    grid = Image.new("RGB", (960, len(entries) * 296), "#111215")
    labels = ImageDraw.Draw(grid)
    report = []
    for i, (e, (state, locale, focus)) in enumerate(zip(entries, observed)):
        want = expected_focus(e["expectedFocus"])
        if locale != e["locale"] or focus.replace("’", "'") != want.replace("’", "'"):
            raise SystemExit(f'{state}, observado {locale} {focus!r}, esperado {e["locale"]} {want!r}')
        ref, actual = lot / e["refFile"], app / e["expectedAppFile"]
        pencil, rendered = (Image.open(p).convert("RGB") for p in (ref, actual))
        if pencil.size != (1920, 1080) or rendered.size != (1920, 1080):
            raise SystemExit(f"Dimensões inválidas em {state}")
        pair = Image.new("RGB", (3840, 1080))
        pair.paste(pencil, (0, 0))
        pair.paste(rendered, (1920, 0))
        pair_file = side / f'{e["code"]}-{state}.png'
        pair.save(pair_file)
        y = i * 296
        labels.text((10, y + 6), f'{e["code"]}  {state}  |  Pencil', fill="white")
        labels.text((490, y + 6), f'App  |  {locale}  |  {focus or "sem foco"}', fill="white")
        grid.paste(pencil.resize((480, 270), Image.Resampling.LANCZOS), (0, y + 25))
        grid.paste(rendered.resize((480, 270), Image.Resampling.LANCZOS), (480, y + 25))
        sums += [sha_record(p, proof) for p in (ref, actual, pair_file)]
        delta = sum(ImageStat.Stat(ImageChops.difference(pencil, rendered)).mean) / 3
        report.append(f'{e["code"]} {state} 1920x1080 locale={locale} foco="{focus}" diferença média RGB={delta:.2f}/255')
        print(f"  ok: {report[-1]}")
    grid.save(proof / "grade.png")
    sums.append(sha_record(proof / "grade.png", proof))
    (proof / "pares.txt").write_text("\n".join(report) + "\n")
    sums.append(sha_record(proof / "pares.txt", proof))
    (proof / "SHA256SUMS.txt").write_text("".join(sums))
    print("mapa: 17/17 pares na ordem, locale, foco e dimensões esperados")


if __name__ == "__main__":
    main(*(Path(arg) for arg in sys.argv[1:]))
