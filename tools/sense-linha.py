#!/usr/bin/env python3
"""Gera as duas texturas da Linha Nuvio Sense da pausa (F11-07) a partir da prancha.

  deploy/app/art/marcas/sense-gota.png   a gota de 26 px, com alfa
  deploy/app/art/marcas/sense-malha.png  a malha de pontos e o fio da borda, 728x52

Uso: tools/sense-linha.py <prancha F11-07 exportada em 3840x2160>
Uma textura fixa sai mais barata que ~480 pontos desenhados por quadro.
"""
import os, sys
from PIL import Image, ImageDraw, ImageFilter

X, Y, W, H = 96, 761, 728, 52          # a linha na prancha (1920x1080)
RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "deploy", "app", "art", "marcas")


def mistura(a, b, t):
    return tuple(a[i] + (b[i] - a[i]) * t for i in range(3))


def gota(im):
    gx, gy, d = (X + 20) * 2, (Y + 13) * 2, 52
    cor = im.crop((gx, gy, gx + d, gy + d))
    k = 8
    m = Image.new("L", (d * k, d * k), 0)
    dr = ImageDraw.Draw(m)
    dr.ellipse((0, 0, d * k - 1, d * k - 1), fill=255)
    dr.rounded_rectangle((0, 0, d * k // 2, d * k // 2), radius=8 * k, fill=255,
                         corners=(True, False, False, False))
    alfa = m.resize((d, d), Image.LANCZOS)
    # A cor da beira vem de dentro: o pixel da borda da prancha ja traz o fundo.
    dentro = alfa.point(lambda v: 255 if v > 250 else 0).filter(ImageFilter.MinFilter(3))
    px, pm, c = cor.load(), dentro.load(), (d - 1) / 2
    fora = cor.copy()
    pf = fora.load()
    for y in range(d):
        for x in range(d):
            if pm[x, y]:
                continue
            t = 1.0
            while t > 0:
                qx, qy = round(c + (x - c) * t), round(c + (y - c) * t)
                if pm[qx, qy]:
                    break
                t -= 0.01
            pf[x, y] = px[qx, qy]
    fora.putalpha(alfa)
    fora.save(os.path.join(RAIZ, "sense-gota.png"), optimize=True)


def malha(im):
    p = im.load()
    k = 4                                # sobreamostragem dos pontos
    alto = Image.new("L", (W * 2 * k, H * 2 * k), 0)
    dr = ImageDraw.Draw(alto)
    livres = {}
    pontos = []
    for lin in range(6):
        for col in range(81):
            cx, cy = 4.5 + 9 * col, 2.5 + 9 * lin
            bx, by = round((X + cx) * 2), round((Y + cy) * 2)
            miolo = [sum(p[bx + i, by + j][c] for i in (-1, 0) for j in (-1, 0)) / 4 for c in range(3)]
            viz = [p[bx + i, by + j] for i, j in ((-8, 0), (8, 0), (-7, -5), (7, 5))]
            fundo = [sorted(v[c] for v in viz)[1] for c in range(3)]
            cor = mistura((150, 180, 255), (205, 185, 225), cx / W)
            a = sum(miolo[c] - fundo[c] for c in range(3)) / sum(cor[c] - fundo[c] for c in range(3))
            # atras do texto, da gota e da seta a prancha nao mostra o ponto
            oculto = lin in (2, 3) and (cx < 575 or cx > 690) and cx > 14 or (lin in (1, 4) and 16 < cx < 50)
            pontos.append((lin, cx, cy, a, oculto))
            if not oculto:
                livres.setdefault(lin, []).append(max(0.0, min(0.6, a)))
    media = {l: sum(v) / len(v) for l, v in livres.items()}
    for lin, cx, cy, a, oculto in pontos:
        a = media[lin] * (0.0 if 16 < cx < 50 and 0 < lin < 5 else 1.0) if oculto else max(0.0, min(0.6, a))
        r = 1.15
        dr.ellipse(((cx - r) * 2 * k, (cy - r) * 2 * k, (cx + r) * 2 * k, (cy + r) * 2 * k), fill=round(a * 255))
    alfa = alto.resize((W * 2, H * 2), Image.BOX)
    anel = Image.new("L", (W * 2 * k, H * 2 * k), 0)
    da = ImageDraw.Draw(anel)
    da.rounded_rectangle((0, 0, W * 2 * k - 1, H * 2 * k - 1), radius=H * k, outline=255, width=2 * k)
    anel = anel.resize((W * 2, H * 2), Image.BOX)
    fora = Image.new("RGBA", (W * 2, H * 2))
    pf, pa, pn = fora.load(), alfa.load(), anel.load()
    borda = []
    for x in range(W * 2):
        q = min(max(x, H), W * 2 - H - 1)
        borda.append(max((p[X * 2 + q, Y * 2 + j] for j in range(-1, 3)), key=sum))
    for x in range(W * 2):
        jan = borda[max(0, x - 40):x + 41]
        cb = tuple(sum(v[c] for v in jan) / len(jan) for c in range(3))
        cp = mistura((150, 180, 255), (205, 185, 225), x / (W * 2))
        for y in range(H * 2):
            an, ap = pn[x, y] / 255 * 0.9, pa[x, y] / 255
            a = an + ap * (1 - an)
            cor = mistura(cp, cb, an / a) if a > 0 else cp
            pf[x, y] = tuple(round(v) for v in cor) + (round(a * 255),)
    fora.save(os.path.join(RAIZ, "sense-malha.png"), optimize=True)
    print("media por linha", {l: round(v, 3) for l, v in media.items()}, "borda", borda[60], borda[700], borda[-60])


if __name__ == "__main__":
    prancha = Image.open(sys.argv[1]).convert("RGB")
    gota(prancha)
    malha(prancha)
