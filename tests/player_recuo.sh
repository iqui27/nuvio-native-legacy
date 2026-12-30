#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
SO=$(uname -s)
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-player-recuo.XXXXXX")
trap 'rm -rf "$dir"' EXIT
mkdir "$dir/dados"
flags=(-O1 -g -std=gnu11 -Wno-deprecated-declarations -Wno-macro-redefined -w)
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0:abort_on_error=1}"
fi
if [ "$SO" = Darwin ]; then
  inc=(-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
  # O sdl2-compat abre SDL3 em tempo de execucao. Com ASan o carregador
  # deixa de procurar no prefixo do Homebrew e o teste para antes do main.
  if [ "${SANITIZE:-0}" = 1 ] && [ -f /opt/homebrew/lib/libSDL3.dylib ]; then
    export DYLD_LIBRARY_PATH="/opt/homebrew/lib${DYLD_LIBRARY_PATH:+:$DYLD_LIBRARY_PATH}"
  fi
else
  read -r -a dep_inc <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a dep_libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  inc=(-Isrc "${dep_inc[@]}")
  libs=("${dep_libs[@]}" -ldl -pthread -lm)
  flags+=(-DNV_LINUX_DESKTOP)
fi
obj="${TMPDIR:-/tmp}/nuvio-player-recuo-obj"
[ "${SANITIZE:-0}" = 1 ] && obj="${obj}-san"
mkdir -p "$obj"
objs=()
controle=()
pids=()
njobs=0
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/player.c) continue;; esac
  o="$obj/$(echo "$source" | tr / _).o"
  objs+=("$o")
  if [ "$source" != src/legenda.c ]; then controle+=("$o"); fi
  if [ ! -f "$o" ] || [ "$source" -nt "$o" ]; then
    cc "${flags[@]}" "${inc[@]}" -c "$source" -o "$o" &
    pids+=($!)
    njobs=$((njobs + 1))
    if [ "$njobs" -ge 8 ]; then
      for p in "${pids[@]}"; do wait "$p"; done
      pids=(); njobs=0
    fi
  fi
done
if [ "$njobs" -gt 0 ]; then
  for p in "${pids[@]}"; do wait "$p"; done
fi
cc "${flags[@]}" "${inc[@]}" "${objs[@]}" tests/player_recuo.c -o "$dir/test" "${libs[@]}"
NUVIO_DADOS="$dir/dados" "$dir/test"

mkdir "$dir/recusa"
cc "${flags[@]}" "${inc[@]}" "${objs[@]}" tests/player_seek_recusado.c -o "$dir/recusa-test" "${libs[@]}"
NUVIO_DADOS="$dir/recusa" "$dir/recusa-test"

# Os mesmos objetos, com download local da legenda e respostas em ordem
# controlada. O objeto de teste nao substitui o de producao no cache.
mkdir "$dir/controle"
cc "${flags[@]}" "${inc[@]}" -Drede_baixar_bin=controleBaixarLegenda \
  -c src/legenda.c -o "$dir/legenda.o"
cc "${flags[@]}" "${inc[@]}" "${controle[@]}" "$dir/legenda.o" \
  tests/legendas_traducao_controle.c -o "$dir/test-controle" "${libs[@]}"
NUVIO_DADOS="$dir/controle" "$dir/test-controle"
