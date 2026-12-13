#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
task_dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-app-next.XXXXXX")
trap 'rm -rf "$task_dir"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/app.c|src/streams.c|src/player.c) continue;; esac
  sources+=("$source")
done
flags=(-std=gnu11 -O1 -g -Isrc)
if [[ $(uname -s) == Darwin ]]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib)
  libs=(-lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=(-DNV_LINUX_DESKTOP)
  sdk_flags=$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)
  sdk_libs=$(pkg-config --libs sdl2 SDL2_image SDL2_ttf)
  read -r -a sdk_flags <<< "$sdk_flags"
  read -r -a sdk_libs <<< "$sdk_libs"
  flags+=("${sdk_flags[@]}")
  libs=("${sdk_libs[@]}" -lz -lGLESv2 -pthread -lm -ldl)
fi
if [[ ${SANITIZE:-0} == 1 ]]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" -Ddebrid_resolver_cache=nextCache -Ddebrid_resolver_servico_cache=nextServico \
  -c src/streams.c -o "$task_dir/streams.o"
cc "${flags[@]}" -Dvideo_tocar=nextVideo -c src/player.c -o "$task_dir/player.o"
cc "${sources[@]}" "$task_dir/streams.o" "$task_dir/player.o" tests/app_next_manual.c "${flags[@]}" -o "$task_dir/test" \
  "${libs[@]}" -Wno-deprecated-declarations -Wno-macro-redefined
if [[ $(uname -s) == Darwin ]]; then
  env -i PATH=/usr/bin:/bin HOME="$task_dir" NUVIO_DADOS="$task_dir" \
    sandbox-exec -p '(version 1)(allow default)(deny network*)' "$task_dir/test"
else
  env -i PATH=/usr/bin:/bin HOME="$task_dir" NUVIO_DADOS="$task_dir" "$task_dir/test"
fi
