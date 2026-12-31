#!/usr/bin/env python3
"""Todo buffer de Authorization de recomenda_cabecalhos e NV_AUT_TAM.

Le o codigo, sem compilar (cerca de 1 s). O token da conta Nuvio e um JWT que
chega perto de 3000 caracteres; com o prefixo "Authorization: Bearer " o
cabecalho passa de 3020. Um chamador com buffer menor fica mudo — bearerSessao
devolve 0 e a rota nem sai: foi o defeito do Companion, do grupo, da IA de
fontes e da caca para contas Nuvio (aut[512]/aut[600]).

Regra: num arquivo que chama recomenda_cabecalhos ou recomenda_cabecalhos_local,
toda declaracao de buffer `aut`/`fioAut` e NV_AUT_TAM (nunca um numero, nem
menor nem maior — a constante e unica para nao divergir de novo).
"""
import pathlib
import re
import sys

RAIZ = pathlib.Path(__file__).resolve().parent.parent
SRC = RAIZ / "src"

erros = []
for arq in sorted(SRC.glob("*.c")) + sorted(SRC.glob("*.inc")):
    texto = arq.read_text(errors="replace")
    if "recomenda_cabecalhos" not in texto:
        continue
    for m in re.finditer(r"\b(?:char\s+(?:static\s+)?|static\s+char\s+)(\w*(?:aut|auth))\[([^\]]+)\]", texto, re.I):
        nome, tam = m.group(1), m.group(2).strip()
        # buffers de Authorization de outros servicos (trakt, simkl) nao entram:
        # o que vale e quem alimenta recomenda_cabecalhos. Como o nome do buffer
        # e sempre aut/fioAut nesses chamadores, a regra pega qualquer aut com
        # tamanho numerico nesse arquivo.
        if tam != "NV_AUT_TAM":
            linha = texto[:m.start()].count("\n") + 1
            erros.append(f"{arq.name}:{linha}: {nome}[{tam}] nao e NV_AUT_TAM")

# A constante existe e vale pelo menos 3023 (token de 3000 + prefixo de 22).
h = (SRC / "recomenda.h").read_text()
m = re.search(r"#define\s+NV_AUT_TAM\s+(\d+)", h)
if not m:
    erros.append("recomenda.h: NV_AUT_TAM nao definida")
elif int(m.group(1)) < 3023:
    erros.append(f"recomenda.h: NV_AUT_TAM={m.group(1)} menor que 3023")

if erros:
    for e in erros:
        print(e)
    print(f"FAIL: cabecalho_aut_regra ({len(erros)} buffers)")
    sys.exit(1)
print("PASS: cabecalho_aut_regra (todos os buffers de Authorization sao NV_AUT_TAM)")
