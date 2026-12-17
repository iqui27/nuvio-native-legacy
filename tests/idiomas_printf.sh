#!/bin/bash
# Regressão do lexer printf das tabelas i18n: `%.*s` consome dois argumentos,
# `%lld` não é `%d`, `%%` é literal e um `%` solto em linha de formato é UB.
set -euo pipefail
cd "$(dirname "$0")/.."

python3 - <<'PY'
import sys
sys.path.insert(0, "tools")
import idiomas

def scan(s):
    return idiomas.printf_scan(s.encode("utf-8"))

assert scan("%.*s/…")[:3] == (True, [b"%.*s"], 0)
assert scan("%*d")[:3] == (True, [b"%*d"], 0)
assert scan("%lld")[:3] == (True, [b"%lld"], 0)
assert scan("%d%%")[:3] == (True, [b"%d"], 1)
# Turco e algumas línguas podem escrever o percentual antes do número. O
# literal %% muda de lugar, mas a assinatura e a quantidade de literais não.
assert scan("%%%d") == scan("%d%%")
assert scan("%d")[:3] != scan("%d%%")[:3]
assert scan("%d%")[3] == [b"%"]
assert scan("%d%5%")[3] == [b"%5%"]
assert scan("%d%-%")[3] == [b"%-%"]
assert scan("%1$s")[3] == [b"%1$s"]
assert scan("%n")[3] == [b"%n"]
# Prosa com porcentagem não vira formato sozinha; numa linha que já é
# formato, `% d` consumiria um int e precisa ser escrito como `%% d`.
assert scan("80% dos títulos")[0] is False
assert scan("%s · 80% dos títulos")[3] == [b"% d"]

chave = "%.*s/… (caminho cortado)"
mestra = {pt: en for _, pt, en in idiomas.ler_mestra()}
assert chave in mestra, "fixture mestre da precisão dinâmica sumiu"
esperado = idiomas.printf_scan(idiomas.decodificar(chave))
assert esperado[1] == [b"%.*s"]
for cod in idiomas.IDIOMAS:
    val = {pt: v for _, pt, v in idiomas.ler_irma(cod)}[chave]
    if not idiomas.decodificar(val).strip():
        val = mestra[chave]
    assert idiomas.printf_scan(idiomas.decodificar(val)) == esperado, cod
print("idiomas printf: lexer dinâmico, %%, %lld e percentual solto ok")
PY
