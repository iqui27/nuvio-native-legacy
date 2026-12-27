"""Marcas de formato em vetor para a linha de informacoes do player.

Le os desenhos de assets/marcas-formato/origem (Wikimedia Commons) e o Montserrat
embarcado, e escreve assets/marcas-formato/<id>.svg, todas brancas, com a mesma altura
de letra e a mesma linha de base. Depois um navegador (Edge ou Chrome) exporta os PNG de
deploy/app/art/marcas/formato/. A linha desenha a metade: 72 px de imagem = 36 px na tela (1:1 em saida 4K).
Uso: python tools/marcas-formato.py <navegador.exe>      (precisa de fonttools e Pillow no PATH)
"""
import base64, html, pathlib, re, subprocess, sys, tempfile
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.boundsPen import BoundsPen
from fontTools.svgLib.path import parse_path

RAIZ = pathlib.Path(__file__).resolve().parent.parent
ORI, SAI, PNG = RAIZ/'assets/marcas-formato/origem', RAIZ/'assets/marcas-formato', RAIZ/'deploy/app/art/marcas/formato'
ALT, BASE, CAP = 72.0, 53.0, 34.0
REFORCO = 0.8   # o traco fino nao pode sumir a 17 px de altura, na distancia do sofa
FONTE = {p: TTFont(next(RAIZ.glob(f'deploy/app/**/Montserrat-{p}.ttf'))) for p in ('Bold', 'Regular')}

def ler(nome): return (ORI/nome).read_text(encoding='utf8')
def ds(s): return [mover(m.group(1), 1, 0, 0) for m in re.finditer(r'\sd="([^"]+)"', s)]   # cada um vira absoluto antes de juntar
def poli(p):
    n = re.findall(r'-?\d*\.?\d+(?:e-?\d+)?', p); return 'M' + ' L'.join(f'{a},{b}' for a, b in zip(n[::2], n[1::2])) + 'Z'
def caixa(d):
    b = BoundsPen(None); parse_path(d, b); return b.bounds
def mover(d, esc, dx, dy):
    p = SVGPathPen(None, ntos=lambda v: f'{v:.3f}'.rstrip('0').rstrip('.')); parse_path(d, TransformPen(p, (esc, 0, 0, esc, dx, dy))); return p.getCommands()

def desenho(d, topo, base, cap=CAP):
    """`d` com letras entre topo e base -> encostado em x = 0, na linha de base comum."""
    e = cap / (base - topo); x0 = caixa(d)[0]
    r = mover(d, e, -x0 * e, BASE - base * e); return r, caixa(r)[2]
def texto(t, peso, cap=CAP, aperto=-0.012):
    f = FONTE[peso]; gs, cm = f.getGlyphSet(), f.getBestCmap(); e = cap / f['OS/2'].sCapHeight; em = f['head'].unitsPerEm
    x, out = 0.0, []
    for c in t:
        g = cm[ord(c)]; p = SVGPathPen(gs, ntos=lambda v: f'{v:.3f}'.rstrip('0').rstrip('.'))
        gs[g].draw(TransformPen(p, (e, 0, 0, -e, x, BASE))); out.append(p.getCommands()); x += (gs[g].width + aperto * em) * e
    d = ' '.join(out); b = caixa(d); return mover(d, 1, -b[0], 0), b[2] - b[0]
def junta(*partes, vao=9.0):
    x, out = 0.0, []
    for k, p in enumerate(partes):
        if isinstance(p, (int, float)): x += p - vao; continue
        out.append(mover(p[0], 1, x, 0)); x += p[1] + vao
    return ' '.join(out), x - vao

s = ler('dolby.svg'); DOLBY = desenho(' '.join(ds(s)), 0, 193.276)
s = ler('dolby-vision.svg'); VISION = desenho(' '.join(ds(s)), 0, 12.025)
s = ler('dolby-atmos.svg'); ATMOS = desenho(' '.join(ds(s)), 0, 12.025)
s = ler('dts.svg'); letras = re.search(r'id="path476".*?\sd="([^"]+)"|\sd="([^"]+)"[^>]*id="path476"', s, re.S); letras = letras.group(1) or letras.group(2)
b = caixa(letras); DTS = desenho(letras, b[1], b[3], CAP + 3)
s = ler('imax.svg'); IMAX = desenho(' '.join([poli(p) for p in re.findall(r'points="([^"]+)"', s)] + ds(s)[:1]), .573, 189.45, 30)
F, L = lambda t, **k: texto(t, 'Bold', **k), lambda t, **k: texto(t, 'Regular', **k)
MARCAS = {
    'r-4k': F('4K'), 'r-1080': junta(F('1080'), L('p'), vao=2), 'r-720': junta(F('720'), L('p'), vao=2), 'r-sd': F('SD'),
    'v-sdr': F('SDR'), 'v-hdr': F('HDR'), 'v-hdr10': junta(F('HDR'), L('10'), vao=5), 'v-hdr10plus': junta(F('HDR'), L('10+'), vao=5), 'v-hlg': F('HLG'),
    'v-dv': VISION, 'a-atmos': ATMOS, 'a-dd': junta(DOLBY, L('Digital')), 'a-ddp': junta(DOLBY, L('Digital+')), 'a-truehd': junta(DOLBY, L('TrueHD')),
    'a-dts': DTS, 'a-dtsx': junta(DTS, L(':X'), vao=5), 'a-dtshd': junta(DTS, L('HD'), vao=8),
    'v-imax': IMAX, 'v-imax-enhanced': junta(IMAX, L('Enhanced', cap=30)),
    'co-av1': F('AV1'), 'co-x265': F('HEVC'), 'co-x264': F('AVC'), 'q-remux': F('Remux'),
}

def principal(nav):
    from PIL import Image
    PNG.mkdir(parents=True, exist_ok=True); larg = {}
    for i, (d, w) in MARCAS.items():
        W = int(w + 3); W += W % 2; larg[i] = W
        (SAI/f'{i}.svg').write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {ALT:.0f}" width="{W}" height="{ALT:.0f}"><path transform="translate(1 0)" fill="#fff" stroke="#fff" stroke-width="{REFORCO}" d="{d}"/></svg>\n', encoding='utf8', newline='\n')
    y = 0; corpo = ''
    for i, W in larg.items():
        b = base64.b64encode((SAI/f'{i}.svg').read_bytes()).decode()
        corpo += f'<img style="position:absolute;left:0;top:{y}px;width:{W}px;height:72px" src="data:image/svg+xml;base64,{b}">'; y += 72
    with tempfile.TemporaryDirectory() as t:
        t = pathlib.Path(t); (t/'m.html').write_text(f'<body style="margin:0;background:#000">{corpo}', encoding='utf8')
        subprocess.run([nav, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--force-device-scale-factor=1', f'--user-data-dir={t/"p"}',
                        f'--window-size=900,{y + 200}', f'--screenshot={t/"m.png"}', (t/'m.html').as_uri()], check=True, capture_output=True)
        folha = Image.open(t/'m.png').convert('L')
        y = 0
        for i, W in larg.items():   # a luz vira o alfa: forma branca, sem fundo
            a = folha.crop((0, y, W, y + 72)); im = Image.new('RGBA', a.size, (255, 255, 255, 0)); im.putalpha(a)
            im.save(PNG/f'{i}.png', optimize=True); y += 72
        folha.close()
    (RAIZ/'src/marcas_formato.inc').write_text('// Gerado por tools/marcas-formato.py: largura de cada marca, em 72 de altura.\n'
        + ''.join(f'{{ "{i}", {W} }},\n' for i, W in larg.items()), encoding='utf8', newline='\n')
    print(len(larg), 'marcas;', sum(p.stat().st_size for p in PNG.glob('*.png')) // 1024, 'KB')

if __name__ == '__main__': principal(sys.argv[1])
