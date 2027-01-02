#!/bin/bash
# #458: dedup por copia DEPOIS dos chips em "Todas" — chama passaFiltro de
# streams.c de verdade (incluido no TU do teste), com stubs gerados a partir
# dos simbolos que o linker nao resolve. Portatil: o formato do erro difere
# entre ld (Linux) e ld64 (macOS), entao a leitura e em python.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-d1-458.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then gcflags=(-Wl,-dead_strip); sdlinc=(-I/opt/homebrew/include); else gcflags=(-Wl,--gc-sections); sdlinc=(); fi
gcc -Isrc "${sdlinc[@]}" -ffunction-sections -fdata-sections -c tests/d1_fontes_duplicadas.c -o "$work/d458.o"
# Simbolos realmente usados = os que o linker pede DEPOIS de dead-strip/gc
# (secoes mortas nao entram; gerar stub para elas quebrava tipos/dados).
python3 - "$work" "${gcflags[@]}" <<'PY'
import re, subprocess, sys
work, gcflags = sys.argv[1], sys.argv[2:]
def link_err():
    r = subprocess.run(['gcc', f'{work}/d458.o', '-o', '/dev/null', *gcflags, '-lm', '-lpthread'],
                       capture_output=True, text=True)
    return r.stderr + r.stdout
err = link_err()
syms = set(re.findall(r"undefined reference to [`]([^']+)'", err))
syms |= {m.lstrip('_') for m in re.findall(r'"(_[A-Za-z0-9_]+)", referenced from', err)}
special = {
    'SDL_GetTicks': 'Uint32 SDL_GetTicks(void){return 0;}',
}
ret1 = {'addonmodo_permite','fontefiltro_permite','perfis_sessao_atual','nv_perfil_sessao_atual',
        'nv_perfil_sessao_travar','fonteregra_no_escopo','stream_filtro_permite'}
lines = ['#include <stddef.h>', 'typedef unsigned int Uint32;']
for s in sorted(syms):
    if s in special:
        lines.append(special[s])
    elif s in ret1:
        lines.append(f'int {s}(void) {{ return 1; }}')
    else:
        lines.append(f'int {s}(void) {{ return 0; }}')
open(f'{work}/stubs.c', 'w').write('\n'.join(lines) + '\n')
PY
gcc "$work/d458.o" "$work/stubs.c" -o "$work/d458" "${gcflags[@]}" -lm -lpthread
"$work/d458"
printf 'd1_fontes_duplicadas.sh: ok
'
