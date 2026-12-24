#!/bin/bash
# Sem conta, saída física ou processo de reprodução.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f07-audio.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
python3 - "$tmp/ganho.inc" <<'PY'
from pathlib import Path
import sys
p = Path('src/player.c').read_text()
a = p.index('static int conquistaDuckAtivo;')
b = p.index('static double credEfetivo(void);', a)
Path(sys.argv[1]).write_text(p[a:b])
PY
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdl <<< "$(pkg-config --cflags --libs sdl2)"
else
  read -r -a sdl <<< "-I$(sdl2-config --prefix)/include $(sdl2-config --cflags --libs | tr '\n' ' ')"
fi
args=(-std=c11 -Wall -Wextra -Werror -Isrc -I"$tmp" -g -O1)
if [ "${SANITIZE:-0}" = 1 ]; then
  args+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  export ASAN_OPTIONS=detect_leaks=0:halt_on_error=1
fi
"${CC:-cc}" "${args[@]}" tests/f07_platina_som.c "${sdl[@]}" -lm -o "$tmp/teste"
SDL_AUDIODRIVER=dummy "$tmp/teste" "$@"
# O TPK abre e fecha o driver no fio auxiliar. Exercite também esse caminho.
"${CC:-cc}" "${args[@]}" -DNV_TPK tests/f07_platina_som.c "${sdl[@]}" -lm -o "$tmp/tpk"
SDL_AUDIODRIVER=dummy "$tmp/tpk"
