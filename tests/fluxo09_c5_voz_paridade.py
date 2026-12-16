#!/usr/bin/env python3
"""Compara os PNGs do harness a 1× com os exports PT do Pencil."""
import argparse
import csv
import hashlib
from pathlib import Path

import numpy as np
from PIL import Image


def mapa(refs):
    nomes = {}
    for pasta in ('c5-pt-1312', 'movimento-e4', 'movimento-e4-lote2'):
        local = refs / pasta
        md5 = {arquivo: digest for digest, arquivo in pares(local / '_md5.txt')}
        for spec, rotulo in pares(local / '_map.txt'):
            if pasta == 'c5-pt-1312' and rotulo[:3] in {f'E0{i}' for i in range(1, 7)}:
                nome = rotulo
            elif pasta == 'movimento-e4' and rotulo.startswith('CMP-01_E03a_'):
                nome = rotulo.removeprefix('CMP-01_')
            elif pasta == 'movimento-e4-lote2' and rotulo.startswith('A6-'):
                nome = rotulo
            elif pasta == 'movimento-e4-lote2' and rotulo.startswith(('T5a-', 'T5b-')):
                transicao, _, _, fase = rotulo.split('-')
                nome = f'{transicao}-{fase}'
            else:
                continue
            ref = local / f'{spec}.png'
            nomes[f'{nome.replace("_", "-")}.png'] = (ref, md5[ref.name])
    assert len(nomes) == 62, len(nomes)
    return nomes


def pares(path):
    return [linha.split() for linha in path.read_text().splitlines() if linha.strip()]


def rgb(path):
    with Image.open(path) as im:
        assert im.size == (1920, 1080), path
        return np.asarray(im.convert('RGB')).astype(np.int16)


def pixel_acento(a):
    masc = (a[:, :, 0] >= 210) & (a[:, :, 1] <= 74) & (a[:, :, 2] >= 170)
    ys, xs = np.nonzero(masc[31:585, 1232:1872])
    if len(xs) == 0:
        return ''
    return f'{min(xs) + 1232},{min(ys) + 31} {max(xs) - min(xs) + 1}x{max(ys) - min(ys) + 1}'


def verificar(refs, stage, out, salvar_pares):
    nomes = mapa(refs)
    assert {p.name for p in stage.glob('*.png')} == nomes.keys()
    oficial = {arquivo: digest for digest, arquivo in pares(refs / 'md5.txt')}
    for material in ('G', 'S'):
        for estado in ('E01', 'E03', 'E03a', 'E06'):
            a, b, c, rm = (rgb(stage / f'A6-{estado}-{fase}-{material}.png')
                           for fase in ('045', '072', '100', 'RM'))
            diferenca = np.any(a != c, axis=2)
            ys, xs = np.nonzero(diferenca)
            assert len(xs) and np.ptp(xs) < 18 and np.ptp(ys) < 18, (estado, material)
            somas = [int(f[diferenca].sum()) for f in (a, rm, b, c)]
            assert somas == sorted(set(somas)), (estado, material, somas)
        for transicao in ('T5a', 'T5b'):
            a, meio, b, rm = (rgb(stage / f'{transicao}-{fase}-{material}.png')
                              for fase in ('00', '50', '100', 'RM'))
            assert all(not np.array_equal(x, y) for x, y in ((a, meio), (meio, b), (a, b)))
            assert np.array_equal(a[:, :1232], meio[:, :1232])
            assert np.array_equal(meio[:, :1232], b[:, :1232])
            if transicao == 'T5a':
                assert np.array_equal(b, rm), material
            else:
                ys, xs = np.nonzero(np.any(b != rm, axis=2))
                assert len(xs) and np.ptp(xs) < 18 and np.ptp(ys) < 18, material
    if salvar_pares:
        (out / 'pares').mkdir(exist_ok=True)
    with (out / 'paridade.csv').open('w', newline='') as f:
        w = csv.writer(f)
        w.writerow(('app', 'referencia_pt', 'md5', 'mae_rgb', 'mae_folha', 'mae_fundo_esquerdo',
                    'acento_pencil', 'acento_app'))
        for nome, (ref, md5) in sorted(nomes.items()):
            relativo = ref.relative_to(refs).as_posix()
            assert md5 == hashlib.md5(ref.read_bytes()).hexdigest(), ref
            assert relativo not in oficial or oficial[relativo] == md5, ref
            a, b = rgb(ref), rgb(stage / nome)
            erro = np.abs(a - b)
            w.writerow((nome, relativo, md5, f'{erro.mean():.4f}',
                        f'{erro[31:550, 1232:1872].mean():.4f}', f'{erro[:, :1232].mean():.4f}',
                        pixel_acento(a), pixel_acento(b)))
            if salvar_pares:
                par = Image.fromarray(np.concatenate((a, b), axis=1).astype(np.uint8))
                par.save(out / 'pares' / f'{ref.stem}-{nome}', compress_level=4)
    print('PASS: 62 PNGs 1920×1080, 62 MD5 de referência, 8 regiões de pulso e 4 cruzamentos')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('refs', type=Path)
    parser.add_argument('stage', type=Path)
    parser.add_argument('out', type=Path)
    parser.add_argument('--pares', action='store_true')
    args = parser.parse_args()
    verificar(args.refs, args.stage, args.out, args.pares)
