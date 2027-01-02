#!/bin/bash
# Canal que nao abre na previa do Guia (ou no PiP): a miniatura sai e a ilha diz
# qual canal falhou. Recorta de src/app.c a funcao de aviso e a do erro sem fonte.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-previa-falha.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work/recorte.inc" <<'PY'
from pathlib import Path
import sys
s = Path("src/app.c").read_text()
def corpo(ini):
    a = s.index(ini); return s[a:s.index("\n}\n", a) + 3]
aviso = s[s.index('#define AVISO_PREVIA'):]
Path(sys.argv[1]).write_text(aviso[:aviso.index("\n}\n") + 3] + corpo("static const char *erroSemFonte(void) {"))
# Nenhum caminho de falha fecha a miniatura calado.
assert s.count("if (player_mini_ativo()) falhaCanalMini(NULL);") == 3
assert "if (player_mini_ativo()) { falhaCanalMini(NULL); return; }" in s
assert "ilha_retirar(AVISO_PREVIA);" in corpo("static void tocarCanal(")
PY
cc -std=gnu11 -Wall -Werror -Wno-unused-function -I"$work" tests/previa_canal_falha.c -o "$work/test"
"$work/test"
