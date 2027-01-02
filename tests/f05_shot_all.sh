#!/usr/bin/env bash
# Fluxo 05 · Onda 2 · Suíte headless autossuficiente de capturas 1920x1080 (51 PNGs).
# Renderiza o codigo real dos 7 modulos via Xvfb + Mesa GLES2 com fixtures sinteticas
# deterministicas (0 rede, 0 conta real) e grava PNGs + SHA256SUMS.txt no diretorio alvo.
#
# Uso:
#   bash tests/f05_shot_all.sh [dir-saida]
#   NUVIO_SHOT_SO=G-01 bash tests/f05_shot_all.sh /tmp/f05-onda2-shots
set -euo pipefail
cd "$(dirname "$0")/.."

out="${1:-/tmp/f05-onda2-shots}"
mkdir -p "$out"
out=$(cd "$out" && pwd)

work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f05-shot-all.XXXXXX")
xvfb_pid=""
cleanup() {
  if [ -n "$xvfb_pid" ]; then kill "$xvfb_pid" 2>/dev/null || true; fi
  rm -rf "$work"
}
trap cleanup EXIT

cc_bin="${CC:-clang}"
if ! command -v "$cc_bin" >/dev/null 2>&1; then cc_bin=cc; fi

cflags=(-std=gnu11 -O1 -g0 -Isrc -Wno-deprecated-declarations -Wno-macro-redefined)
if [ "$(uname -s)" = Darwin ]; then
  cflags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  cflags+=(-DNV_LINUX_DESKTOP)
  read -r -a sdk_cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  cflags+=("${sdk_cflags[@]}")
  libs=("${sdk_libs[@]}" -Wl,--wrap=time -pthread -lm -ldl)
fi

obj_dir="${F05_SHOT_OBJ_CACHE:-$work/obj}"
mkdir -p "$obj_dir"

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in
    src/main.c|src/guia.c|src/perfis.c|src/guiav5ui.c|src/esportes.c|src/app.c) continue ;;
  esac
  sources+=("$source")
done

# Compila src/qjs.c primeiro para reduzir a cauda paralela.
ordered=()
for source in "${sources[@]}"; do
  [ "$source" = "src/qjs.c" ] && ordered+=("$source")
done
for source in "${sources[@]}"; do
  [ "$source" = "src/qjs.c" ] || ordered+=("$source")
done

jobs=$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 4)
printf '%s\0' "${ordered[@]}" | xargs -0 -n 1 -P "$jobs" bash -c '
  cc_bin="$1"; obj_dir="$2"; shift 2
  src="${@: -1}"
  set -- "${@:1:$#-1}"
  obj="$obj_dir/$(echo "$src" | tr / _).o"
  if [ ! -f "$obj" ] || [ "$src" -nt "$obj" ]; then
    "$cc_bin" "$@" -c "$src" -o "$obj"
  fi
' _ "$cc_bin" "$obj_dir" "${cflags[@]}"

"$cc_bin" "${cflags[@]}" -DF05_SHOT_APP_HELPER -c tests/f05_shot_all.c -o "$work/app_helper.o"
"$cc_bin" "${cflags[@]}" -c tests/f05_shot_all.c -o "$work/main.o"

objs=()
for source in "${ordered[@]}"; do
  objs+=("$obj_dir/$(echo "$source" | tr / _).o")
done
"$cc_bin" "${objs[@]}" "$work/app_helper.o" "$work/main.o" -o "$work/f05_shot_all" "${libs[@]}"

if [ "$(uname -s)" != Darwin ]; then
  if [ -z "${DISPLAY:-}" ]; then
    disp=""
    for d in 97 96 95 94 98 99; do
      if [ ! -e "/tmp/.X11-unix/X$d" ] && [ ! -e "/tmp/.X${d}-lock" ]; then
        disp=":$d"
        break
      fi
    done
    [ -n "$disp" ] || { echo "f05_shot_all.sh: sem display livre para Xvfb" >&2; exit 2; }
    Xvfb "$disp" -screen 0 1920x1080x24 -ac +extension GLX +render -noreset >"$work/xvfb.log" 2>&1 &
    xvfb_pid=$!
    sock="/tmp/.X11-unix/X${disp#:}"
    for _ in $(seq 80); do
      [ -S "$sock" ] && break
      sleep 0.1
    done
    [ -S "$sock" ] || { echo "f05_shot_all.sh: Xvfb falhou em $disp" >&2; cat "$work/xvfb.log" >&2; exit 2; }
    export DISPLAY="$disp"
  fi
  export LIBGL_ALWAYS_SOFTWARE=1
  export SDL_VIDEODRIVER=x11
  export SDL_AUDIODRIVER=dummy
  export XDG_RUNTIME_DIR="${XDG_RUNTIME_DIR:-$work/run}"
  mkdir -p "$XDG_RUNTIME_DIR"
fi

mkdir -p "$work/dados" "$work/art" "$work/capturas"
NUVIO_DADOS="$work/dados" \
  http_proxy=http://127.0.0.1:9 \
  https_proxy=http://127.0.0.1:9 \
  no_proxy=127.0.0.1,localhost \
  "$work/f05_shot_all" "$work/capturas" "$work/art"

(
  cd "$work/capturas"
  shopt -s nullglob
  pngs=(*.png)
  esperado=${#pngs[@]}
  if [[ -n ${NUVIO_SHOT_SO:-} ]]; then esperado=1; fi
  if [[ ${#pngs[@]} -ne $esperado ]]; then
    echo "f05_shot_all.sh: esperados $esperado PNGs, gerados ${#pngs[@]}" >&2
    exit 1
  fi
  LC_ALL=C printf '%s\n' "${pngs[@]}" | sort | xargs sha256sum > SHA256SUMS.txt
  cp -- "${pngs[@]}" SHA256SUMS.txt "$out/"
  cd "$out"
  sha256sum -c SHA256SUMS.txt >/dev/null
  echo "[f05-shot] SHA256SUMS.txt verificado (${#pngs[@]} PNGs)"
)
