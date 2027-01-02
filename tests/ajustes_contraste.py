#!/usr/bin/env python3
"""Contraste do texto dos Ajustes.

Duas partes, sem compilar nada:
  1. Cada nivel de tinta que os Ajustes usam (AJ_A_*) tem 4,5:1 ou mais sobre as
     superficies onde aparece: as do Solido vem de nv_tokens.h e as do Vidro
     foram lidas de capturas 1920x1080 (o pior fundo de cada tipo de painel).
  2. Nenhum texto que informa volta a ser desenhado abaixo de 50%. So controle
     desligado e enfeite podem, e ficam listados em FORA. Previas (ajustes_ux_cenas*)
     sao ilustracao e ficam de fora.
"""
import re
import sys
from pathlib import Path

RAIZ = Path(__file__).resolve().parent.parent
MINIMO = 4.5
ILHA = ["NV_C_SOLID_SHEET_BG", "NV_C_SOLID_INFO", "NV_C_SOLID_SEG", "NV_C_SOLID_CHIP", "NV_C_SOLID_ROW_FOCUS"]
# Vidro: ilha, cabecalho, cartao de numero; e a linha em foco sobre o vidro.
VIDRO_ILHA = {"vidro-ilha": 0x181A1F, "vidro-cabecalho": 0x28292B, "vidro-cartao": 0x313033}
VIDRO_FOCO = {"vidro-linha-em-foco": 0x393A3E}
NIVEIS = {
    "AJ_A_DISCRETO": (ILHA, VIDRO_ILHA),
    "AJ_A_ROTULO": (ILHA + ["NV_C_SOLID_SEG_ON"], {**VIDRO_ILHA, **VIDRO_FOCO}),
    "AJ_A_APOIO": (ILHA + ["NV_C_SOLID_SEG_ON"], {**VIDRO_ILHA, **VIDRO_FOCO}),
}
BRANCO = 0xF4F2EE   # TEMA_ACENTO[0]
ESPERA = 0.74   # R2_ESPERA: a coluna que ainda nao tem o foco
FORA = (
    "indisp ? 0.4f",                       # desligado: valor acima do maximo desta TV
    "txt_desenhar_alpha(s, xx, y + (21 - s.h) * 0.5f, 0.3f * a)",   # enfeite: o sinal entre os passos do caminho
    "txt_desenhar_alpha(num, bx - 22, by + 8 - num.h, 0.25f)",      # enfeite: o 1 do cartaz Top 10
)
TEXTO = re.compile(r"\b(txt_desenhar_alpha|ajBloco|ajCapsC?|ajKickerC?|ajCelula)\(")
TERNARIO = re.compile(r"[?:,]\s*(0?\.\d+)f(?=\s*(?:[:)*,]))")

# 0.62f * 0.72f: cada fator passa, o produto nao.
PRODUTO = re.compile(r"(?<![\w.])(0?\.\d+)f\s*\*\s*(0?\.\d+)f(?=\s*[):])")


def linear(c):
    c /= 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def luz(rgb):
    return sum(k * linear(c) for k, c in zip((0.2126, 0.7152, 0.0722), rgb))


def rgb(v):
    return (v >> 16 & 255, v >> 8 & 255, v & 255)


def contraste(tinta, alfa, fundo):
    texto = [b + (t - b) * alfa for t, b in zip(tinta, fundo)]
    a, b = luz(texto), luz(fundo)
    return (max(a, b) + 0.05) / (min(a, b) + 0.05)


def main():
    falhas = []
    tokens = {m[1]: int(m[2], 16) for m in re.finditer(
        r"#define\s+(NV_C_\w+)\s+0x([0-9A-Fa-f]{8})u", (RAIZ / "src/nv_tokens.h").read_text())}
    desenho = (RAIZ / "src/ajustes_ux_desenho.inc").read_text()
    alfa = {}
    for nome, (solidas, vidro) in NIVEIS.items():
        m = re.search(r"#define\s+%s\s+GFX_TOK_A\((NV_C_\w+)\)" % nome, desenho)
        if not m:
            falhas.append(f"{nome}: nao aponta para um token $glass-fg")
            continue
        token = tokens[m[1]]
        alfa[nome] = (token & 255) / 255.0
        fundos = {s: tokens[s] >> 8 for s in solidas}
        fundos.update(vidro)
        for onde, fundo in fundos.items():
            c = contraste(rgb(token >> 8), alfa[nome], rgb(fundo))
            print(f"{nome:14s} {alfa[nome]:.0%} sobre {onde:22s} #{fundo:06X}  {c:.2f}:1")
            if c < MINIMO:
                falhas.append(f"{nome} sobre {onde}: {c:.2f}:1")
    if len(alfa) == len(NIVEIS):
        if not alfa["AJ_A_DISCRETO"] < alfa["AJ_A_ROTULO"] < alfa["AJ_A_APOIO"] < 0.85:
            falhas.append("a hierarquia discreto < rotulo < apoio < valor se perdeu")
        # Linha em foco com 14% do acento por cima: o pior e o acento Branco.
        m = re.search(r"#define\s+AJ_A_FOCO\s+GFX_TOK_A\((NV_C_\w+)\)", desenho)
        fundo = [f * 0.86 + b * 0.14 for f, b in zip(rgb(tokens["NV_C_SOLID_ROW_FOCUS"] >> 8), rgb(BRANCO))]
        c = contraste(rgb(tokens[m[1]] >> 8), (tokens[m[1]] & 255) / 255.0, fundo) if m else 0
        print(f"AJ_A_FOCO na linha em foco com acento Branco: {c:.2f}:1")
        if c < MINIMO:
            falhas.append(f"AJ_A_FOCO na linha em foco com acento Branco: {c:.2f}:1")
        c = contraste(rgb(tokens["NV_C_GLASS_FG"] >> 8), alfa["AJ_A_APOIO"] * ESPERA, rgb(tokens["NV_C_SOLID_SHEET_BG"] >> 8))
        print(f"AJ_A_APOIO na coluna em espera: {c:.2f}:1")
        if c < MINIMO:
            falhas.append(f"AJ_A_APOIO na coluna em espera: {c:.2f}:1")

    arquivos = [f for f in sorted((RAIZ / "src").glob("ajustes_ux_*.inc")) if "cenas" not in f.name]
    arquivos.append(RAIZ / "src/ajustes_tri_desenho.inc")
    vistos = 0
    for arq in arquivos:
        for n, linha in enumerate(arq.read_text().splitlines(), 1):
            m = TEXTO.search(linha)
            if not m or "static" in linha:
                continue
            vistos += 1
            resto = linha[m.start():]
            for d in FORA:
                resto = resto.replace(d, "")
            opacidades = TERNARIO.findall(resto) + [float(x) * float(y) for x, y in PRODUTO.findall(resto)]
            for v in opacidades:
                if 0 < float(v) < 0.5:
                    falhas.append(f"{arq.name}:{n}: texto a {float(v):.0%}; use AJ_A_DISCRETO, AJ_A_ROTULO ou AJ_A_APOIO")
    if vistos < 150:
        falhas.append(f"so {vistos} textos encontrados: o padrao de busca envelheceu")
    print(f"{vistos} linhas de texto conferidas")
    for f in falhas:
        print("FALHA", f)
    if not falhas:
        print("PASS contraste dos Ajustes")
    return 1 if falhas else 0


if __name__ == "__main__":
    sys.exit(main())
