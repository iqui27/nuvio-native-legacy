"""Valida o manifesto, as dimensões e as capturas do lote Overlay."""
import hashlib
import json
import re
import sys
from pathlib import Path

from PIL import Image, ImageChops

sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from idiomas import decodificar


def integrar(src: Path, json_path: Path) -> None:
    traducoes = json.loads(json_path.read_text())
    tabelas = {p.stem.removeprefix('idioma_'): p for p in src.glob('idioma_*.h')}
    assert len(tabelas) == 30, sorted(tabelas)
    regex = re.compile(r'^\s*(?:\{\s*|T\()"((?:[^"\\]|\\.)*)"')
    for chave, valores in traducoes.items():
        assert set(valores) == set(tabelas), (chave, set(tabelas) - set(valores))
        for idioma, valor in valores.items():
            assert isinstance(valor, str) and valor.strip(), (chave, idioma)
            assert sorted(re.findall(r'%[sd]', chave)) == sorted(re.findall(r'%[sd]', valor)), (chave, idioma)
    for idioma, caminho in tabelas.items():
        linhas = caminho.read_text().splitlines()
        entradas = [(decodificar(m[1]), linha) for linha in linhas if (m := regex.match(linha))]
        novas = {chave.encode() for chave in traducoes}
        existentes = novas.intersection(chave for chave, _ in entradas)
        assert not existentes, existentes
        for chave, idiomas in traducoes.items():
            chave_c, valor_c = (json.dumps(s, ensure_ascii=False) for s in (chave, idiomas[idioma]))
            linha = (f'  {{ {chave_c}, {valor_c} }},' if idioma == 'tab'
                     else f'  T({chave_c}, {valor_c}),')
            entradas.append((chave.encode(), linha))
        entradas.sort(key=lambda e: e[0])
        caminho.write_text('\n'.join(linha for _, linha in entradas) + '\n')


def abrir(p: Path) -> Image.Image:
    with Image.open(p) as imagem:
        assert imagem.size == (1920, 1080), (p, imagem.size)
        return imagem.convert('RGB')


def verificar_criadas(modo: str, pasta: Path) -> None:
    nomes = ['B8-busca-en-S', 'B8-lista-en-S']
    nomes += [f'{estado}-{m}' for estado in ('B9-desfeito', 'B10-lista-criada') for m in 'GS']
    nomes += [f'SN05_{m}' for m in 'GS']
    if modo == 'depois':
        nomes += [f'SN{n:02}_{m}' for n in (6, 7) for m in 'GS']
    for nome in nomes:
        abrir(pasta / f'{nome}.png')
    assert (pasta / 'estados.tsv').is_file()


def comparar(raiz: Path) -> None:
    refs = raiz / 'refs' / 'sense-r2'
    md5 = {}
    for manifesto in (raiz / 'refs' / 'md5.txt', refs / '_md5.txt', refs / 'md5.txt'):
        if not manifesto.is_file():
            continue
        for linha in manifesto.read_text().splitlines():
            m = re.search(r'\b([0-9a-f]{32})\b', linha)
            id_png = re.search(r'([A-Za-z0-9]+)\.png', linha)
            if m and id_png:
                md5[id_png[1]] = m[1]
    out = raiz / 'overlay'
    linhas = ['captura\tbase_de_comparacao\tmd5_ref\tpixels_diferentes\tmae_rgb']

    def medir(p: Path, base: Path, checksum: str = '-') -> None:
        a, b = abrir(p), abrir(base)
        delta = ImageChops.difference(a, b)
        r, g, azul = delta.split()
        max_canal = ImageChops.lighter(ImageChops.lighter(r, g), azul)
        n = 1920 * 1080 - max_canal.histogram()[0]
        soma = sum((i % 256) * v for i, v in enumerate(delta.histogram()))
        linhas.append(f'{p.name}\t{base.name}\t{checksum}\t{n}\t{soma / (1920 * 1080 * 3):.4f}')

    nomes = ['B8-busca-en-S', 'B8-lista-en-S']
    nomes += [f'{estado}-{m}' for estado in ('B9-desfeito', 'B10-lista-criada') for m in 'GS']
    for nome in nomes:
        medir(out / 'depois' / f'{nome}.png', out / 'antes' / f'{nome}.png')
    refs_sn = {'SN05_G': 'VXoR6', 'SN05_S': 'mexce', 'SN06_G': 'DoWaf',
               'SN06_S': 'WYGVN', 'SN07_G': 'uadZ7', 'SN07_S': 'dVbZl'}
    for nome, codigo in refs_sn.items():
        ref = refs / f'{codigo}.png'
        soma = hashlib.md5(ref.read_bytes()).hexdigest()
        assert soma == md5[codigo], (codigo, soma, md5.get(codigo))
        medir(out / 'depois' / f'{nome}.png', ref, soma)
    (out / 'comparativos.tsv').write_text('\n'.join(linhas) + '\n')


match sys.argv[1:]:
    case ['i18n', pasta, arquivo]:
        integrar(Path(pasta), Path(arquivo))
    case ['criadas', modo, pasta]:
        verificar_criadas(modo, Path(pasta))
    case ['comparar', raiz]:
        comparar(Path(raiz))
    case _:
        raise SystemExit('Comando inválido')
