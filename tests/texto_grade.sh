#!/bin/bash
# Janela menor que 1080p (1366x768, 1280x720): a linha de texto cai na grade fisica
# da tela, em posicao E tamanho, sem perder cobertura nem mudar de forma ao andar.
#   bash tests/texto_grade.sh [pasta_png]
set -euo pipefail
cd "$(dirname "$0")/.."
work="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-texto-grade.XXXXXX")"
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
"${CC:-cc}" "${fl[@]}" tests/texto_grade.c "$work"/obj/*.o -o "$work/teste" "${libs[@]}"
NUVIO_DADOS="$work/dados" "${runner[@]+"${runner[@]}"}" "$work/teste" "$@"
