#!/bin/bash
# Envio junto do atlas de texto e medida dos prefixos numa passada (src/text.c).
# NUVIO_TTF_SEM_HB="libSDL2_ttf.a libfreetype.a": o SDL_ttf sem HarfBuzz do APK, para
# conferir tambem os prefixos; sem ele, so os envios.
set -euo pipefail
cd "$(dirname "$0")/.."
work="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-envios.XXXXXX")"
trap 'rm -rf "$work"' EXIT
fl=(-O1 -g -Isrc -Wno-deprecated-declarations)
ttf=(-lSDL2_ttf)
if [ -n "${NUVIO_TTF_SEM_HB:-}" ]; then read -r -a ttf <<< "$NUVIO_TTF_SEM_HB"; fl+=(-DTXT_SEM_GSUB=1); fi
runner=()
if [ "$(uname -s)" = Darwin ]; then
  fl+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib "${ttf[@]}" -lSDL2 -lSDL2_image -lz -framework OpenGL)
else
  read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  fl+=("${cf[@]}" -DNV_LINUX_DESKTOP)
  libs=("${ttf[@]}" -lSDL2 -lSDL2_image -lGLESv2 -lz -pthread -lm -ldl)
  [ -n "${DISPLAY:-}" ] || runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
fi
mkdir "$work/obj" "$work/dados"
export work
printf '%s\0' "${fl[@]}" > "$work/flags"
# shellcheck disable=SC2016
ls src/*.c src/dts/*.c | grep -v '/\(main\|text\)\.c$' | xargs -P "$(getconf _NPROCESSORS_ONLN)" -I{} bash -c '
  f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$work/flags"
  "${CC:-cc}" "${f[@]}" -c "{}" -o "$work/obj/$(echo "{}" | tr / _).o"'
"${CC:-cc}" "${fl[@]}" tests/texto_envios.c "$work"/obj/*.o -o "$work/teste" "${libs[@]}"
NUVIO_DADOS="$work/dados" "${runner[@]+"${runner[@]}"}" "$work/teste"
