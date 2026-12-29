#!/bin/bash
# Campos de texto do Guia v5 na TV, nas teclas ao lado e o painel parado, com GL
# de verdade (Xvfb + Mesa). Compila como a LG/Samsung e como a Android TV
# (NV_TOUCH_UI), sempre sem NV_DESKTOP_UI.
#   bash tests/guiav5_teclado.sh [dir-das-capturas]
#   GUIAV5_BASE=<commit> usa guiav5ui.c, teclado.c e app.c daquele commit (tem de falhar)
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:-}
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-g5-teclado.XXXXXX")
xvfb=""
trap '[ -z "$xvfb" ] || kill "$xvfb" 2>/dev/null || true; rm -rf "$work"' EXIT
extra=()
if [ -n "${GUIAV5_BASE:-}" ]; then
  git show "$GUIAV5_BASE:src/guiav5ui.c" > "$work/guiav5ui_base.c"
  git show "$GUIAV5_BASE:src/app.c" > "$work/app_base.c"
  TECLADO_BASE=${TECLADO_BASE:-$GUIAV5_BASE}
  extra=(-DAPP_UNDER_TEST="\"$work/app_base.c\"" -DGUIAV5_UNDER_TEST="\"$work/guiav5ui_base.c\"" -DGUIAV5_SEM_TABELA)
fi
# TECLADO_BASE=<commit>: o teclado.c daquele commit. Com NUVIO_TECLADO_FOTOS=<dir>
# cada texto do campo vira uma imagem crua, para comparar os dois.
if [ -n "${TECLADO_BASE:-}" ]; then
  git show "$TECLADO_BASE:src/teclado.c" > "$work/teclado_base.c"
  extra+=(-DTECLADO_UNDER_TEST="\"$work/teclado_base.c\"")
fi
cflags=(-std=gnu11 -O1 -Isrc -w)
if [ "$(uname)" = Darwin ]; then
  cflags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  read -r -a sdk <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  cflags+=(-DNV_LINUX_DESKTOP "${sdk[@]}")
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lGLESv2 -lz -lm -pthread -ldl"
  if [ -z "${DISPLAY:-}" ]; then
    for d in $(seq 60 89); do [ -e "/tmp/.X11-unix/X$d" ] || [ -e "/tmp/.X$d-lock" ] || break; done
    Xvfb ":$d" -screen 0 1920x1080x24 -ac +extension GLX +render -noreset >"$work/xvfb.log" 2>&1 &
    xvfb=$!
    for _ in $(seq 80); do [ -S "/tmp/.X11-unix/X$d" ] && break; sleep .1; done
    export DISPLAY=":$d"
  fi
  export LIBGL_ALWAYS_SOFTWARE=1 SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-offscreen}" SDL_AUDIODRIVER=dummy
fi
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/guia.c|src/guiav5ui.c|src/app.c|src/teclado.c) continue;; esac
  sources+=("$source")
done
for plataforma in "" "-DNV_TOUCH_UI"; do
  obj="$work/obj$plataforma"; mkdir -p "$obj" "$work/dados"; rm -rf "$work/dados"/*
  export OBJ="$obj" FLAGS="${cflags[*]} $plataforma"
  printf '%s\n' "${sources[@]}" tests/guiav5_teclado{,_app,_te}.c | xargs -P "$(getconf _NPROCESSORS_ONLN)" -I{} bash -c '
    f=$1; shift
    case "$f" in   # text.c sobe as texturas pelo contador do teste
      src/text.c) set -- "$@" -DglTexImage2D=teste_linha_tex;;
      tests/guiav5_teclado_te.c) set -- "$@" -DAJUSTES_TESTE;;
    esac
    cc $FLAGS "$@" -c "$f" -o "$OBJ/$(echo "$f" | tr / _).o"' _ {} ${extra[@]+"${extra[@]}"}
  cc "$obj"/*.o "${libs[@]}" -o "$work/test"
  echo "== plataforma: ${plataforma:-TV sem toque}"
  NUVIO_DADOS="$work/dados" http_proxy=http://127.0.0.1:9 https_proxy=http://127.0.0.1:9 "$work/test" ${out:+"$out"}
done
