#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes do Lote E (Avaliar TV, capacidade de audio, aplicar e desfazer tudo).
#   bash tests/sense_tv.sh
#   SANITIZE=1 bash tests/sense_tv.sh [--unit]
set -euo pipefail
cd "$(dirname "$0")/.."

if grep -n '_Thread_local' src/sensetv.c src/sensetv.h src/senseacao.c src/senseacao.h; then
  echo "sense_tv: FALHA (_Thread_local encontrado)" >&2
  exit 1
fi
if grep -nE '\b(printf|fprintf|puts|fputs|syslog|NSLog|__android_log|LOGD|nv_log)[[:space:]]*\(' \
     src/sensetv.c src/sensetv.h src/senseacao.c src/senseacao.h; then
  echo "sense_tv: FALHA (log encontrado em sensetv/senseacao)" >&2
  exit 1
fi

san="${SANITIZE:-0}"
strict_flags=(-O1 -g -Isrc -pthread -Wall -Wextra -Werror -Wno-deprecated-declarations)
base_flags=(-std=gnu11 -O1 -g -DAJUSTES_TESTE -Isrc)
if [ "$san" = "1" ]; then
  strict_flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
  base_flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

work="$(mktemp -d "$TMPDIR/nuvio-sense-tv.XXXXXX")"
mkdir -p "$work/objs"
trap 'rm -rf "$work"' EXIT

# Matriz passiva + motor conversacional: regras genericas e politica webOS.
unit_flags=()
if [ "$(uname -s)" = Darwin ]; then
  unit_flags+=(-I/opt/homebrew/include -Wl,-undefined,dynamic_lookup)
else
  read -r -a unit_flags <<< "$(pkg-config --cflags sdl2)"
fi
cc "${strict_flags[@]}" "${unit_flags[@]}" tests/sense_tv.c src/sensetv.c src/senseacao.c src/js.c -lm -o "$work/bin1"
"$work/bin1"
cc "${strict_flags[@]}" "${unit_flags[@]}" -DNV_WEBOS tests/sense_tv.c src/sensetv.c src/senseacao.c src/js.c -lm -o "$work/bin1-webos"
"$work/bin1-webos"
if [ "${1:-}" = "--unit" ]; then exit 0; fi

# Binario 2: streams.c + sensetv.c + ajustes.c real com persistencia atomica em ajustes.txt
sensetv_flags=("${strict_flags[@]}")
if [ "$(uname -s)" = Darwin ]; then
  base_flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  sensetv_flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  pkg-config --exists sdl2 SDL2_image SDL2_ttf
  base_flags+=(-DNV_LINUX_DESKTOP)
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a sdk_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)"
  base_flags+=("${sdk_flags[@]}")
  sensetv_flags+=("${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi

cc "${sensetv_flags[@]}" -c src/sensetv.c -o "$work/sensetv.o"

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c|src/sensetv.c) continue ;; esac
  sources+=("$source")
done

jobs=4
if command -v nproc >/dev/null 2>&1; then jobs="$(nproc)"; fi
export SENSE_TV_OBJ="$work/objs"
printf '%s\0' "${sources[@]}" | xargs -0 -P "$jobs" -I{} bash -c '
  src="$1"
  shift
  obj="$SENSE_TV_OBJ/${src//\//_}.o"
  exec cc "$@" -Wno-deprecated-declarations -Wno-macro-redefined -c "$src" -o "$obj"
' _ {} "${base_flags[@]}"

cc "${base_flags[@]}" tests/sense_tv_ajustes.c "$work/sensetv.o" "$work"/objs/*.o \
  -o "$work/bin2" "${libs[@]}" -Wno-deprecated-declarations -Wno-macro-redefined
"$work/bin2"

echo "sense_tv: tudo ok (SANITIZE=$san)"
