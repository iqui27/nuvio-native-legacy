#!/usr/bin/env python3
"""Fluxo 05 · Lote 6: comparativo Prancha Pencil x Captura App, mesma escala.

Uso: fluxo05_lote6_compara.py <ref.png> <app.png> <saida.png> [rotulo]

Monta as duas imagens 1920x1080 lado a lado (3840 x 1080 + faixa de rotulo de
48 px) sem reescalar nenhuma, e imprime a diferenca media absoluta por zona
(cabecalho, heroi, horizonte, fileiras) para orientar a revisao. A paridade
e julgada a olho contra a prancha; o numero so aponta onde olhar.
"""
import sys

from PIL import Image, ImageDraw, ImageChops, ImageStat

ZONAS = {
    "cabecalho": (0, 0, 1920, 110),
    "heroi": (0, 110, 1100, 440),
    "horizonte": (0, 440, 1920, 520),
    "fileiras": (0, 520, 1920, 1080),
    "tela": (0, 0, 1920, 1080),
}


def main():
    ref_p, app_p, out_p = sys.argv[1:4]
    rotulo = sys.argv[4] if len(sys.argv) > 4 else ""
    ref = Image.open(ref_p).convert("RGB")
    app = Image.open(app_p).convert("RGB")
    for nome, im in (("ref", ref), ("app", app)):
        if im.size != (1920, 1080):
            sys.exit(f"{nome} {im.size} != 1920x1080")
    faixa = 48
    out = Image.new("RGB", (3840, 1080 + faixa), (8, 8, 9))
    out.paste(ref, (0, faixa))
    out.paste(app, (1920, faixa))
    d = ImageDraw.Draw(out)
    d.text((16, 14), f"Prancha Pencil 1920x1080  {rotulo}", fill=(243, 242, 239))
    d.text((1936, 14), f"Captura App 1920x1080  {rotulo}", fill=(243, 242, 239))
    d.line([(1920, 0), (1920, 1080 + faixa)], fill=(255, 64, 64), width=2)
    out.save(out_p)
    diff = ImageChops.difference(ref, app)
    for nome, caixa in ZONAS.items():
        m = ImageStat.Stat(diff.crop(caixa)).mean
        print(f"{nome:10s} diff-medio {sum(m) / 3:6.2f}")


if __name__ == "__main__":
    main()
