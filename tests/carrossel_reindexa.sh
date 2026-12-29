#!/bin/bash
# A tira da pagina do titulo depois de o catalogo reordenar. Ver tests/carrossel_reindexa.c.
set -euo pipefail
cd "$(dirname "$0")/.."
run=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-carrossel-reindexa.XXXXXX")
trap 'rm -rf "$run"' EXIT
export NUVIO_DADOS="$run/dados"
mkdir -p "$NUVIO_DADOS" "$run/obj"
if [ "$(uname)" = Darwin ]; then
  gl=(-L/opt/homebrew/lib -framework OpenGL); inc=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
else
  # As mesmas opcoes de tools/linux.sh.
  deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  gl=($(pkg-config --libs "${deps[@]}") -ldl -pthread -lm); inc=(-DNV_LINUX_DESKTOP $(pkg-config --cflags "${deps[@]}"))
fi
raiz=$PWD
for s in "$raiz"/src/*.c "$raiz"/src/dts/*.c; do
  case "$s" in */main.c|*/detail.c) continue;; esac
  printf '%s\n' "$s"
done | (cd "$run/obj" && xargs -P "${NVQ_CC_JOBS:-$(getconf _NPROCESSORS_ONLN)}" -I{} \
  cc -c {} -O1 -g -w "${inc[@]}" -I"$raiz/src")
cc -O1 -g -w "${inc[@]}" -Isrc ${NV_TESTE_DEFS:-} tests/carrossel_reindexa.c "$run"/obj/*.o \
  -o "$run/teste" -lSDL2 -lSDL2_image -lSDL2_ttf -lz "${gl[@]}" ${NV_TESTE_LIBS:-}
"$run/teste"
echo "PASS: a tira segue os titulos quando o catalogo reordena"
