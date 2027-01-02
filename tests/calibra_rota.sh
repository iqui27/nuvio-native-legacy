#!/bin/bash
# Quem recebe as teclas com a calibracao aberta. Ver tests/calibra_rota.c.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-calibra-rota.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work" <<'PY'
from pathlib import Path
import re, sys
s = Path('src/app.c').read_text()
def corte(ini, fim, desde=0):
    a = s.index(ini, desde)
    return s[a:s.index(fim, a)]
codigo = (corte('int app_central_pode(void) {', '\n}\n') + '\n}\n'
    'static void rotear(const SDL_Event *e) {\n'
    + corte('  if (registro_evento(e)) return;', '  if (comecar_aberto()) {') + '  quem = "resto";\n}\n'
    'static int calibraDesenha(void) {\n'
    + corte('  if (calibra_aberta() && !registro_aberto()', '{', s.index('void app_desenhar(Uint32 agora)'))
    + 'return 1;\n  return 0;\n}\n')
# Toda funcao que o teste nao define vira um duble que devolve 0.
nomes = set(re.findall(r'\b([A-Za-z_]\w*)\(', re.sub(r'//[^\n]*|/\*.*?\*/', '', codigo, flags=re.S)))
proprias = set(re.findall(r'static \w+ \*?(\w+)\(', Path('tests/calibra_rota.c').read_text()))
nomes -= proprias | {'if', 'while', 'switch', 'return', 'sizeof', 'defined', 'app_central_pode', 'rotear', 'calibraDesenha',
                    'layout_tv_ativo'}   # layout.h
Path(sys.argv[1], 'rota.h').write_text(''.join(f'static int {n}() {{ return 0; }}\n' for n in sorted(nomes)) + codigo)
PY
cc -std=gnu11 -Isrc -I"$work" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  tests/calibra_rota.c -o "$work/teste" -w
"$work/teste"
