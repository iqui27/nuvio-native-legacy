#!/bin/bash
# Retomada do audio de outra fonte no app (#871 S7, tests/app_audioext_retomar.c):
# a tocarFonteGuardada real de src/app.c e extraida para guardada.c e roda com
# stubs; a app_iniciar tem de dar ao audioext as funcoes de arquivo de dados.h
# (memoria de serie em disco), conferida no texto e no tipo (-Werror).
#   SANITIZE=1 ASan+UBSan.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-audioextret.XXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work" <<'PY'
from pathlib import Path
import sys
out = Path(sys.argv[1])
def function(source, signature):
    start = source.index(signature)
    body = source.index('{', start)
    depth, end = 1, body + 1
    while depth:
        depth += (source[end] == '{') - (source[end] == '}')
        end += 1
    return source[start:end]
a = Path('src/app.c').read_text()
out.joinpath('guardada.c').write_text(function(a, 'static int tocarFonteGuardada(int deCw)'))
ini = function(a, 'int app_iniciar(const char *dirArte)')
call = 'audioext_definir_memoria_arquivo(dados_ler, dados_gravar, dados_apagar);'
assert call in ini, 'app_iniciar must give audioext the dados.h file functions'
assert a.count('audioext_definir_memoria_arquivo(') == 1, 'one wiring only'
PY
cat > "$work/tipos.c" <<'C'
#include "audioext.h"
#include "dados.h"
void ligar(void) { audioext_definir_memoria_arquivo(dados_ler, dados_gravar, dados_apagar); }
C
"${CC:-cc}" -fsyntax-only -Werror -Wall -Isrc "$work/tipos.c"
flags=(-O1 -g -Wall -Wextra -Wno-unused-function)
case "${SANITIZE:-0}" in
  1|asan) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer) ;;
esac
for tpk in 0 1; do
  def=(); [ "$tpk" = 1 ] && def=(-DNV_TPK)
  "${CC:-cc}" "${flags[@]}" ${def[@]+"${def[@]}"} -Isrc -I"$work" -I/opt/homebrew/include $(sdl2-config --cflags) \
    tests/app_audioext_retomar.c -o "$work/test$tpk"
  "$work/test$tpk"
done
