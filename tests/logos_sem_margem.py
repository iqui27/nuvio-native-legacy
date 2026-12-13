#!/usr/bin/env python3
"""Logos de bancada (deploy/app/art/logo) sem borda transparente.

O hero [spec] encaixa o logo em 640x122 (contain). Um PNG com 700x271 de
tela e o desenho numa faixa de 68 px (The Prestige) saia com ~315x31 e 46 px
de vazio em cima: o titulo "boiava" longe da meta (H-01, srj7l). Os logos do
TMDB ja chegam recortados; os do pacote precisam do mesmo recorte.
"""
import pathlib
import struct
import sys
import zlib


def alpha_bbox(path):
    data = path.read_bytes()
    assert data[:8] == b"\x89PNG\r\n\x1a\n", path
    pos, idat, w = 8, b"", 0
    while pos < len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        if kind == b"IHDR":
            w, h, depth, color, _, _, interlace = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            idat += body
        pos += 12 + n
    if color != 6 or depth != 8 or interlace:
        return None
    raw, bpp, stride = zlib.decompress(idat), 4, w * 4
    prev, rows, i = bytearray(stride), [], 0
    for _ in range(h):
        ft, line = raw[i], bytearray(raw[i + 1:i + 1 + stride])
        i += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b, c = prev[x], prev[x - bpp] if x >= bpp else 0
            if ft == 1:
                line[x] = (line[x] + a) & 255
            elif ft == 2:
                line[x] = (line[x] + b) & 255
            elif ft == 3:
                line[x] = (line[x] + ((a + b) >> 1)) & 255
            elif ft == 4:
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(line)
        prev = line
    ys = [y for y, r in enumerate(rows) if any(r[3::4])]
    xs = [x for x in range(w) if any(r[x * 4 + 3] for r in rows)]
    return (min(xs), min(ys), max(xs) + 1, max(ys) + 1, w, h) if ys else None


def main():
    repo = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else pathlib.Path(__file__).resolve().parent.parent
    raiz = repo / "deploy/app/art/logo"
    ruins = []
    for png in sorted(raiz.glob("*.png")):
        caixa = alpha_bbox(png)
        if not caixa:
            continue
        x0, y0, x1, y1, w, h = caixa
        if max(x0, y0, w - x1, h - y1) > 2:
            ruins.append(f"{png.name}: {w}x{h}, desenho em ({x0},{y0})-({x1},{y1})")
    for linha in ruins:
        print("  FALHOU:", linha)
    print("logos_sem_margem:", "FALHOU" if ruins else "ok")
    return 1 if ruins else 0


if __name__ == "__main__":
    sys.exit(main())
