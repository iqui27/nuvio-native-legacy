#!/usr/bin/env python3
# Fluxo 07 · jornada maleavel: chaves novas nas tabelas, com valor igual a
# chave (a traducao entra no merge; REGRA-i18n-no-merge). Idempotente.
import pathlib, re
SRC = pathlib.Path(__file__).resolve().parent.parent / "src"
CHAVES = ["Conclui a jornada", "Conta os curtas na jornada", "Conta os documentários na jornada",
          "Esconde o que você já viu", "Falta 1 filme para %s", "Faltam %d filmes para %s", "Filme %d de %d",
          "Libera %s", "Mostra o próximo filme na Home", "Reúne estes filmes nas suas coleções",
          "Seus amigos veem o seu progresso aqui"]
PAT = re.compile(r'^\s*(?:\{\s*|T\(\s*)"((?:[^"\\]|\\.)*)"')
def bruto(k):
    return k.replace('\\"', '"').replace("\\n", "\n").replace("\\\\", "\\").encode()
for f in sorted(SRC.glob("idioma_*.h")):
    linhas = f.read_text(encoding="utf-8").splitlines(keepends=True)
    achados = [(i, bruto(m.group(1))) for i, m in ((i, PAT.match(l)) for i, l in enumerate(linhas)) if m]
    if len(achados) < 1000:
        continue
    tem = {k for _, k in achados}
    molde = '  {{ "{0}", "{0}" }},\n' if f.name == "idioma_tab.h" else '  T("{0}", "{0}"),\n'
    novas = [(next((i for i, k in achados if k > c.encode()), achados[-1][0] + 1), c) for c in CHAVES if c.encode() not in tem]
    for pos, c in sorted(novas, reverse=True):
        linhas.insert(pos, molde.format(c))
    f.write_text("".join(linhas), encoding="utf-8")
