#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-momentos.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
python3 -I -B - "$tmp/capitulos_reais.inc" <<'PY'
import sys
from pathlib import Path

p = Path("src/player.c").read_text()
m = Path("src/player_momentos_tv.inc").read_text()
def funcao(s, nome):
    i = s.index(nome)
    return s[i:s.index("\n}", i) + 2] + "\n"

partes = [funcao(p, n) for n in (
    "static int capitulosDoArquivo(MkvCap *c, int max) {",
    "static int capituloEm(const MkvCap *c, int n, double pos) {",
    "static const char *capituloNome(",
)]
inicio = m.index("typedef struct", m.index("static float cenasTvAltura("))
partes.append(m[inicio:m.index("static void cenasTvFocar(", inicio)])
Path(sys.argv[1]).write_text("".join(partes))
PY
"${CC:-cc}" -std=c11 -O2 -Wall -Wextra -Werror -Isrc -I"$tmp" tests/momentos_capitulos.c -o "$tmp/prova"
"$tmp/prova"
