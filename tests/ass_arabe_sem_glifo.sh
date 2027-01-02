#!/bin/sh
# Host regression for #751: a partial attached Arabic font must not leave the
# whole line as NO GLYPH boxes. Uses the real libass message callback plus the
# production repair helper; render output is checked for continued glyph loss.
set -eu
cd "$(dirname "$0")/.."

if [ -n "${NV_LIBASS_PKGCONFIG:-}" ]; then
  export PKG_CONFIG_PATH="$NV_LIBASS_PKGCONFIG${PKG_CONFIG_PATH:+:$PKG_CONFIG_PATH}"
fi
if ! pkg-config --exists libass fribidi sdl2 SDL2_ttf 2>/dev/null ||
   ! pkg-config --atleast-version=0.17.0 libass 2>/dev/null; then
  echo "ass_arabe_sem_glifo: skip (precisa de libass >= 0.17, fribidi, SDL2)"
  exit 0
fi

work="${TMPDIR:-/tmp}/nuvio-ass-arabe-sem-glifo.$$"
trap 'rm -rf "$work"' EXIT HUP INT TERM
mkdir -p "$work"
python3 tests/fonte_arabe_parcial.py "$work/NuvioArabicPartialTest-Regular.ttf" >/dev/null

if [ "$(uname -s)" = Darwin ]; then GL_LIBS="-framework OpenGL"; else GL_LIBS="-lGLESv2"; fi

"${CC:-cc}" -std=gnu11 -D_DEFAULT_SOURCE -DNV_ASS_LIBASS -O1 -g -Wall -Wextra -fsanitize=address,undefined \
  -Isrc $(pkg-config --cflags libass fribidi sdl2 SDL2_ttf) \
  -o "$work/test" tests/ass_arabe_sem_glifo.c \
  src/assperf.c src/assfios.c src/memlog.c tests/farol_ev_stub.c \
  src/legfontes.c src/bidi.c src/plainass.c src/asspeso.c src/fontefamilias.c \
  $(pkg-config --libs libass fribidi sdl2 SDL2_ttf) -lm -lpthread $GL_LIBS

if [ -n "${NV_LIBASS_LIBRARY_PATH:-}" ]; then
  export LD_LIBRARY_PATH="${LD_LIBRARY_PATH:+${LD_LIBRARY_PATH}:}$NV_LIBASS_LIBRARY_PATH"
fi
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" "$work/test" "$work/NuvioArabicPartialTest-Regular.ttf" >"$work/out.txt" 2>"$work/err.txt"
cat "$work/out.txt"
grep -q "glifo arabe ausente na fonte escolhida" "$work/err.txt"

python3 - <<'PY'
from pathlib import Path
s = Path("src/assrender.c").read_text()
assert "ass_aplicar_fontes_locked();\n    ass_trilha_arabe_refazer_locked();" in s, \
    "o download tardio do Noto Naskh precisa reprocessar a trilha ja carregada"
assert "reparouArabe = ass_glifo_arabe_reparar_locked();" in s
assert "if (reparouArabe) {" in s and "++assEpoch;" in s and "assPedidoPendente = 1;" in s, \
    "o worker precisa invalidar e refazer o quadro com caixas NO GLYPH"
PY

echo "ass_arabe_sem_glifo: PASS"
