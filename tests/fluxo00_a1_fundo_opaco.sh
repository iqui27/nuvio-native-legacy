#!/usr/bin/env bash
# Teste GLES2 1920x1080 da otimizacao A1 (Login: fundo em uma passada opaca).
# Roda dentro do container nuvio-build:2.1 (--network none) com SANITIZE=0 ou SANITIZE=1.
# Uso:
#   bash tests/fluxo00_a1_fundo_opaco.sh [dir_capturas]
#   CC=clang SANITIZE=1 bash tests/fluxo00_a1_fundo_opaco.sh
set -euo pipefail
cd "$(dirname "$0")/.."

cap_dir="${1:-}"
cc_bin="${CC:-cc}"
sanitize="${SANITIZE:-0}"

if [ -n "$cap_dir" ]; then
  mkdir -p "$cap_dir"
  cap_dir="$(cd "$cap_dir" && pwd)"
fi

run_inner() {
  unset SDL_VIDEODRIVER
  work=$(mktemp -d /tmp/nuvio-a1-fbo.XXXXXX)
  trap 'rm -rf "${work:-}"' EXIT
  export NUVIO_DADOS="$work/dados"
  mkdir -p "$NUVIO_DADOS" "$work/obj"

  read -r -a cf <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  read -r -a lf <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
  local fl=(-O1 -g -Isrc -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DRESOLVER_TESTE
            -Wno-deprecated-declarations "${cf[@]}" -DNV_LINUX_DESKTOP)
  if [ "$sanitize" = "1" ]; then
    fl+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
    export ASAN_OPTIONS="detect_leaks=0:halt_on_error=1:abort_on_error=1"
    export UBSAN_OPTIONS="print_stacktrace=1:halt_on_error=1"
  fi
  local libs=("${lf[@]}" -lz -pthread -lm -ldl)

  ls src/*.c src/dts/*.c | grep -v "/main\.c$" > "$work/fontes"
  export objdir="$work/obj"
  export cc_worker="$cc_bin"
  printf "%s\0" "${fl[@]}" -w > "$work/flags"
  local jobs
  jobs="${FAROL_SHOT_JOBS:-$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 4)}"
  xargs -P "$jobs" -I{} bash -c '
    f=(); while IFS= read -r -d "" x; do f+=("$x"); done < "$0"
    o="$objdir/$(echo "{}" | tr / _).o"
    "$cc_worker" "${f[@]}" -c "{}" -o "$o"' "$work/flags" < "$work/fontes"

  "$cc_bin" "${fl[@]}" -Wall -Wextra -Werror -Wl,--wrap=SDL_GetTicks \
    tests/fluxo00_a1_fundo_opaco.c "$work/obj"/*.o -o "$work/a1-fbo" "${libs[@]}"

  if [ -n "${CAP_MOUNT:-}" ]; then
    xvfb-run -a -s "-screen 0 1920x1080x24" "$work/a1-fbo" "$CAP_MOUNT"
  else
    xvfb-run -a -s "-screen 0 1920x1080x24" "$work/a1-fbo"
  fi
}

if [ -n "${NUVIO_SEM_DOCKER:-}" ] || pkg-config --exists sdl2 SDL2_image SDL2_ttf glesv2 2>/dev/null; then
  export LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}"
  CAP_MOUNT="$cap_dir" run_inner
  exit 0
fi

docker_args=(--rm --network none -v "$PWD":/work -w /work --user "$(id -u):$(id -g)"
  -e LIBGL_ALWAYS_SOFTWARE=1 -e HOME=/tmp -e NUVIO_SEM_DOCKER=1
  -e CC="$cc_bin" -e SANITIZE="$sanitize")
if [ -n "$cap_dir" ]; then
  docker_args+=(-v "$cap_dir":/capturas)
  exec docker run "${docker_args[@]}" nuvio-build:2.1 bash tests/fluxo00_a1_fundo_opaco.sh /capturas
else
  exec docker run "${docker_args[@]}" nuvio-build:2.1 bash tests/fluxo00_a1_fundo_opaco.sh
fi
