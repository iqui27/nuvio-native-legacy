#!/usr/bin/env bash
# Copie os dois arquivos para tests/ ou indique a raiz e player.c opcionais.
set -euo pipefail
aqui=$(cd "$(dirname "$0")" && pwd)
raiz=${1:-"$aqui/.."}
fonte=${2:-"$raiz/src/player.c"}
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-prazo.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
python3 -I -B - "$raiz/src/gfx.h" "$fonte" "$work/prazo_player.inc" <<'PY'
from pathlib import Path
import sys
gfx, p, out = (Path(s) for s in sys.argv[1:])
macro, = (s for s in gfx.read_text().splitlines() if s.startswith("#define GFX_TOK_BYTES("))
texto = p.read_text()
assinatura = "static void corpoDurFonte(GfxRect r, float a, void *u) {"
if texto.count(assinatura) != 1:
    raise ValueError("Revisar assinatura da contagem do player")
inicio = texto.index(assinatura)
fim = texto.index("\n}", inicio) + 2
out.write_text(macro + "\n" + texto[inicio:fim] + "\n")
PY
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror -I"$raiz/src" -I"$work" \
  "$aqui/prazo_player.c" -o "$work/prazo"
"$work/prazo"
