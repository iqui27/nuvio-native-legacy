#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
out=${1:-/home/ubuntu/nuvio-capturas-privado/hub-aiostreams-lote1}
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-hub1-shot.XXXXXX")
trap 'rm -rf "$work"' EXIT

objdir="${HUB1_SHOT_OBJ_CACHE:-$work/objs}"
mkdir -p "$objdir"

sources=()
for source in src/*.c src/dts/*.c; do
  [ "$source" != src/main.c ] && sources+=("$source")
done
sources+=(tests/hub_aiostreams_lote1_shot.c)

if [ "$(uname -s)" = "Darwin" ]; then
  flags=(-DNV_SHOT_HOOKS -O1 -g -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL -Wno-deprecated-declarations -Wno-macro-redefined)
else
  DEPS=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -r -a DEP_CFLAGS <<< "$(pkg-config --cflags "${DEPS[@]}")"
  read -r -a DEP_LIBS <<< "$(pkg-config --libs "${DEPS[@]}")"
  flags=(-DNV_LINUX_DESKTOP -DNV_SHOT_HOOKS -O1 -g -Isrc -std=gnu11 -Wno-deprecated-declarations "${DEP_CFLAGS[@]}")
  libs=("${DEP_LIBS[@]}" -ldl -pthread -lm)
fi

todo=()
objs=()
for src in "${sources[@]}"; do
  obj="$objdir/${src//\//__}.o"
  objs+=("$obj")
  if [ "$src" = "src/aiostreamsui.c" ] || [ "$src" = "tests/hub_aiostreams_lote1_shot.c" ] || [ ! -f "$obj" ] || [ "$src" -nt "$obj" ] || [ src/aiostreamsui.h -nt "$obj" ]; then
    todo+=("$src")
  fi
done

if [ "${#todo[@]}" -gt 0 ]; then
  jobs=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
  printf '%s\0' "${todo[@]}" | xargs -0 -P "$jobs" -I{} sh -c '
    src="$1"
    shift
    obj="'"$objdir"'/$(printf "%s" "$src" | sed "s|/|__|g").o"
    exec "$@" -c "$src" -o "$obj"
  ' _ {} "${CC:-cc}" "${flags[@]}"
fi

"${CC:-cc}" "${objs[@]}" -o "$work/shot" "${libs[@]}"
mkdir -p "$out"
printf 'idioma 0\nvidroLocal 0\nfonteInterface 0\n' > "$work/ajustes.txt"

if [ "$(uname -s)" != "Darwin" ] && [ -z "${DISPLAY:-}" ]; then
  LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}" \
  SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy \
  NUVIO_DADOS="$work" NUVIO_TESTE_DIR="$work" \
    xvfb-run -a -s "-screen 0 1920x1080x24" "$work/shot" "$out"
else
  NUVIO_DADOS="$work" NUVIO_TESTE_DIR="$work" "$work/shot" "$out"
fi

if command -v sha256sum >/dev/null 2>&1; then
  (cd "$out" && sha256sum *.png > SHA256SUMS.txt && sha256sum -c SHA256SUMS.txt)
fi
