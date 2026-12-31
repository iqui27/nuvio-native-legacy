#!/usr/bin/env python3
"""Guarda da óptica. Sem argumentos, só inspeciona o fonte e o modelo.

bash tests/gfx_curvas.sh gl|metal|egl também liga os programas reais e mede
18 curvas isoladas mais os dois anéis desenhados em GLES2.
A monotonia do modelo não qualifica a GPU.
"""

import argparse
import ast
import math
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1] / "src"
# Limites em ordem crescente, argumento e número de usos. São os 20 casos
# do inventário óptico (ccf1119d4). Os dois ramos de foco contam em separado.
CASOS = (
    ("0.0", "0.010", "abs(d)", 2),
    ("0.15", "1.0", "sy/0.3055556", 1),
    ("0.0", "0.62", "vUv.x", 5),
    ("0.0", "0.46", "min(vUv.x,1.0-vUv.x)", 1),
    ("0.15", "1.0", "vUv.y", 1),
    ("-0.02", "0.02", "vUv.x-(1.0-dy)", 1),
    ("0.44", "0.56", "t", 1),
    ("0.160", "0.185", "length(p)", 1),
    ("0.026", "0.045", "abs(r)", 1),
    ("-0.012", "0.012", "d", 1),
    ("0.44", "0.56", "tt", 1),
    (".72", "1.02", "r.y", 1),
    ("-.85", "-.25", "r.y", 1),
    (".0", ".42", "abs(p.x*.55+p.y*.84-.40-0.*.5)", 1),
    (".66", "1.", "length(p)", 1),
)
PARES = list(dict.fromkeys((float(a), float(b)) for a, b, _, _ in CASOS))
PARES.append((0.055 * 0.45, 0.055))  # Contorno do olho.
FINS = (0.003, 0.25, 0.5, 1.0)  # 1.0 estressa a aritmética. O app usa anel cheio.
LITERAL = re.compile(
    r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.DOTALL
)
NUM = r"[+-]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][+-]?\d+)?"


def exigir(condicao, erro):
    if not condicao:
        raise ValueError(erro)


def glsl(c):
    # Ignorar inclusive exemplos históricos em comentários do C e do GLSL.
    trechos = []
    for m in LITERAL.finditer(c):
        if m[0].startswith('"'):
            trechos.append(ast.literal_eval(m[0]))
    s = re.sub(r"//[^\n]*|/\*.*?\*/", "", "".join(trechos), flags=re.DOTALL)
    return "".join(s.split())


def conferir(c):
    s = glsl(c)
    for nome, fonte in (
        ("gfx.c", s),
        ("boot.c", glsl((SRC / "boot.c").read_text())),
        ("gfx_aurora.inc", glsl((SRC / "gfx_aurora.inc").read_text())),
    ):
        for a, b in re.findall(rf"smoothstep\(({NUM}),({NUM}),", fonte):
            exigir(
                float(a) < float(b),
                f"{nome}: smoothstep({a},{b},...) sem ordem estrita",
            )
    for a, b, x, n in CASOS:
        termo = f"(1.0-smoothstep({a},{b},{x}))"
        exigir(s.count(termo) == n, f"esperava {n} vezes {termo}")
    for termo, n in (
        ("NV_HPfloatesp=0.055;floatm=1.0-smoothstep(esp*0.45,esp,abs(d));", 1),
        ("m*=smoothstep(0.0,0.003,ta)*smoothstep(0.0,0.003,-uPar.y-ta);", 2),
        ("NV_HPfloatta=fract(atan(q.x,-q.y)/6.2831853-uDesliza);", 1),
        ("NV_HPfloatta=fract(atan(p.x,-p.y)/6.2831853-uDesliza);", 1),
        ("NV_HPfloatdy=abs(vUv.y-0.5)*2.0;", 1),
        ("NV_HPfloatsy=1.0-vAmb.y;", 1),
        ("NV_HPfloatd=sdf(vUv,", 2),
        ("NV_HPfloatsdf(NV_HPvec2uv,", 1),
        (
            "#ifdefNV_INICIO_ARCOuniformNV_HPfloatuDesliza;#elseuniformfloatuDesliza;#endif",
            1,
        ),
    ):
        exigir(s.count(termo) == n, f"esperava {n} vezes {termo}")
    cabeca = glsl(
        c[
            c.index("static const char *FS_CABECA =") : c.index(
                "static const char *FS_SDF ="
            )
        ]
    )
    exigir(
        "#ifdefGL_FRAGMENT_PRECISION_HIGH#defineNV_HPhighp#else#defineNV_HPmediump#endif"
        in cabeca,
        "rever o recuo de NV_HP para mediump",
    )
    compacto = "".join(c.split())
    exigir(
        '(m==GFX_ANEL||m==GFX_ANEL_GRAD)?"#defineNV_INICIO_ARCO1' in compacto,
        "a precisão do início do arco deve ser local aos dois anéis",
    )
    arco = compacto.split("voidgfx_arco(", 1)[-1].split("}", 1)[0]
    exigir(
        "if(r.h<=0.0f||frac<=0.0f)return;" in arco
        and "frac>=0.999f?0.0f:-frac" in arco,
        "rever limites vazio/cheio de gfx_arco",
    )


def subida(t):
    t = min(1.0, max(0.0, t))
    return t * t * (3.0 - 2.0 * t)


def modelo():
    faixas = [(a, b, 0) for a, b in PARES] + [(b - 0.003, b, 1) for b in FINS]
    exigir(len(faixas) == 18, "a matriz de óptica mudou")
    for a, b, arco in faixas:
        anterior = 255
        for i in range(1024):
            t = (i + 0.5) * 1.5 / 1024 - 0.25
            x = a + (b - a) * t
            y = subida((b - x) / 0.003) if arco else 1.0 - subida((x - a) / (b - a))
            valor = math.floor(y * 255 + 0.5)
            esperado = math.floor(subida(1.0 - t) * 255 + 0.5)
            exigir(valor == esperado and valor <= anterior, (a, b, i, valor, esperado))
            anterior = valor
    # Entrada e saída se sobrepõem nos arcos menores que 0,006 volta.
    for inicio in (0.0, 0.998, -0.002):
        for fim in (0.0005, 0.003, 0.005, 0.25, 0.998):
            for d in (-0.0001, 0.0, fim / 2, fim, fim + 0.0001):
                ta = ((inicio + d) % 1.0 - inicio) % 1.0
                m = subida(ta / 0.003) * subida((fim - ta) / 0.003)
                ref = subida(d / 0.003) * subida((fim - d) / 0.003)
                exigir(abs(m - ref) < 1e-10, ("virada", inicio, fim, d))
    return faixas


def incluir(c, faixas, arquivo):
    # Reutilizar a montagem de progMontarDef, inclusive as opções por modo.
    def trecho(ini, fim, depois=""):
        a = c.index(ini, c.index(depois))
        return c[a : c.index(fim, a) + len(fim)]

    tabelas = [
        trecho("enum { PV_CARD,", "\n};"),
        trecho("static const char *VS =", '"}\\n";'),
        trecho("#define NV_DESF_W ", "\n};"),
        trecho("static const struct { int sdf, cover; } PRECISA", "\n};"),
    ]
    montar = trecho(
        "char fonte[",
        "FS_CORPO[m == GFX_CARD_HERO ? GFX_CARD : m]);",
        "static int progMontarDef(",
    )
    exigir(montar.count("snprintf(fonte,") == 1, "rever montagem de progMontarDef")
    montar = montar.replace("char fonte[", "static char fonte[", 1)
    montar = montar.replace("snprintf(fonte,", "int n = snprintf(fonte,", 1)
    linhas = "\n".join(f"  {{{a:.17g}, {b:.17g}, {arco}}}," for a, b, arco in faixas)
    with arquivo.open("x", encoding="utf-8") as out:
        print(*tabelas, sep="\n", file=out)
        # A função pública decide se desenha e qual é o comprimento. Usar
        # também a troca de programa por acento, o quad e o blend de gfx.c.
        print(trecho("void gfx_arco(GfxRect", "\n}"), file=out)
        print(
            "static GfxModo modo_anel(GfxModo modo, int nv_grad_ativo,"
            " const float nv_acento_viva[3], float cr, float cg, float cb) {",
            trecho(
                "if (nv_grad_ativo && (modo == GFX_COR || modo == GFX_ANEL)",
                ";",
                "void gfx_rect(GfxRect",
            ),
            "return modo;\n}",
            "static void configurar_anel(void) {",
            trecho("static const GLfloat quad[]", ";", "int gfx_iniciar(void)"),
            "glBufferData(GL_ARRAY_BUFFER, sizeof quad, quad, GL_STATIC_DRAW);",
            "glEnable(GL_BLEND);",
            trecho("glBlendFuncSeparate(", ";", "int gfx_iniciar(void)"),
            "}",
            sep="\n",
            file=out,
        )
        print("static char *fonte_modo(int m, const char *defs) {", file=out)
        print("  const int gfxVtex = 0, usarBayer = 0;", montar, file=out)
        print(
            "  return n < 0 || (size_t)n >= sizeof fonte ? NULL : fonte;\n}", file=out
        )
        print("static const double faixas[][3] = {", linhas, "};", sep="\n", file=out)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--fonte", default=str(SRC / "gfx.c"), help="gfx.c ou - para stdin"
    )
    parser.add_argument("--incluir", type=Path, help="gerar trecho para a sonda GLES2")
    args = parser.parse_args()
    c = sys.stdin.read() if args.fonte == "-" else Path(args.fonte).read_text()
    conferir(c)
    faixas = modelo()
    if args.incluir:
        incluir(c, faixas, args.incluir)
    print(
        "PASS fonte e CPU: 20 literais, 1 espessura, 2 arcos, 18 × 1024 amostras, 75 viradas"
    )


if __name__ == "__main__":
    try:
        main()
    except ValueError as erro:
        sys.exit(f"FAIL gfx_curvas: {erro}")
