#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Pisca e atraso da legenda ASS no overlay (#92). Ver tests/ass_pisca.c.
# Precisa do libass do Homebrew; sem ele, pula.
set -eu
cd "$(dirname "$0")/.."
if ! command -v pkg-config >/dev/null 2>&1 || ! pkg-config --exists libass; then
  echo "ass_pisca: libass ausente (teste ignorado)"; exit 0
fi
cc -DNV_ASS_LIBASS -include tests/ass_pisca_gl.h -Isrc tests/ass_pisca.c src/assrender.c src/fontefamilias.c src/asssinais.c src/assperf.c src/assfios.c src/memlog.c tests/ass_render_stub.c tests/ass_grupo_stub.c src/asspeso.c \
  -o ${TMPDIR:-/tmp}/nuvio-ass-pisca-test \
  $(pkg-config --cflags --libs libass) -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -framework OpenGL -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-ass-pisca-test 2>/dev/null
