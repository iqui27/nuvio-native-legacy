#!/bin/bash
# Duas camadas com a Inter no mesmo tamanho em pixels usam o mesmo glifo do atlas;
# fechar camada, fontes ou contexto GL refaz sem mudar um pixel.
#   bash tests/texto_glifo_id.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-glifo-id.XXXXXX")"
trap 'rm -rf "$work"' EXIT
fl=(-O1 -g -Isrc -w)
runner=()
if [ "$(uname -s)" = Darwin ]; then
  fl+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  fl+=("${cf[@]}" -DNV_LINUX_DESKTOP)
  libs=(-lSDL2 -lSDL2_image -lSDL2_ttf -lGLESv2 -lz -pthread -lm -ldl)
  [ -n "${DISPLAY:-}" ] || runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
fi
mkdir "$work/obj" "$work/dados"
export work
printf '%s\0' "${fl[@]}" > "$work/flags"
# shellcheck disable=SC2016
ls src/*.c src/dts/*.c | grep -v '/\(main\|text\)\.c$' | xargs -P "${NV_JOBS:-2}" -I{} bash -c '
  f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$work/flags"
  "${CC:-cc}" "${f[@]}" -c "{}" -o "$work/obj/$(echo "{}" | tr / _).o"'
"${CC:-cc}" "${fl[@]}" tests/texto_glifo_id.c "$work"/obj/*.o -o "$work/teste" "${libs[@]}"
com="$(NUVIO_DADOS="$work/dados" "${runner[@]+"${runner[@]}"}" "$work/teste")" || { echo "$com"; exit 1; }
sem="$(NUVIO_OPT_OFF=glifoid NUVIO_DADOS="$work/dados" "${runner[@]+"${runner[@]}"}" "$work/teste" sem)"
echo "$com" | grep '^\[glifo\]'
echo "$sem" | grep '^\[glifo\]'
# A imagem com o reuso e a mesma de sem ele.
[ "$(echo "$com" | grep -o 'hash=[0-9a-f]*')" = "$(echo "$sem" | grep -o 'hash=[0-9a-f]*')" ]
echo OK
