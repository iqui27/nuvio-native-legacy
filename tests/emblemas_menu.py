"""Toda linha de menu dos Ajustes precisa de um emblema que exista.

Sem emblema, emDesenhar pinta so o fundo e a linha aparece com o icone vazio.
Segue a regra de emDoItem: um submenu sem emblema proprio usa o do primeiro
grupo de dentro que tenha um. Cada grupo tambem aparece como linha.
"""
import re
import sys

tela = open("src/ajustes_ux_tela.inc", encoding="utf-8").read()
dados = open("src/ajustes_pecas_dados.inc", encoding="utf-8").read()
ini = dados.index("EMBLEMAS[] = {")
nomes = set(re.findall(r'\{\s*"([^"]+)"', dados[ini:dados.index("\n};", ini)]))
nomes.add("revela")  # emDoItem escolhe o desenho pelo lado atual dos botoes

menus = []  # [linha, titulo, emblema]
aberto = None
for n, linha in enumerate(tela.splitlines(), 1):
    m = re.match(r"\s*(SEC|SUB|GRU)\((.*)\)\s*,", linha)
    if not m:
        continue
    if m.group(1) == "SEC":
        aberto = None
        continue
    titulo, _, _, emblema = re.findall(r'"((?:[^"\\]|\\.)*)"', m.group(2))
    menus.append([n, titulo, emblema])
    if m.group(1) == "SUB":
        aberto = menus[-1]
    elif aberto and not aberto[2]:
        aberto[2] = emblema

assert len(menus) > 40 and len(nomes) > 100, "leitura das tabelas falhou"
faltam = [m for m in menus if m[2] not in nomes]
for n, titulo, emblema in faltam:
    print(f'src/ajustes_ux_tela.inc:{n}: "{titulo}" pede o emblema "{emblema}", que nao existe')
if faltam:
    sys.exit(1)
print(f"emblemas_menu: {len(menus)} linhas de menu com emblema")
