#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

if [ -d /dev/shm ] && [ -w /dev/shm ]; then
  BASE_TMP="${TMPDIR:-/dev/shm}"
else
  BASE_TMP="${TMPDIR:-/tmp}"
fi
BASE_TMP="${BASE_TMP%/}"
WORK=$(mktemp -d "$BASE_TMP/nuvio-avatar-store.XXXXXX")
trap 'chmod -R u+rwx "$WORK" 2>/dev/null || true; rm -rf "$WORK"' EXIT

if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2 SDL2_image zlib; then
  read -r -a DEP_CFLAGS <<< "$(pkg-config --cflags sdl2 SDL2_image zlib)"
  read -r -a DEP_LIBS <<< "$(pkg-config --libs sdl2 SDL2_image zlib)"
else
  DEP_CFLAGS=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  DEP_LIBS=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lz)
fi

CC="${CC:-cc}"

FLAGS=(-std=c99 -O1 -g -Wall -Wextra -Werror -DNV_AVATAR_STORE_SEM_GL -Isrc "${DEP_CFLAGS[@]}")
if [ "${SANITIZE:-0}" = 1 ]; then
  FLAGS+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  # O ASan no macOS restringe a busca da SDL3 carregada pelo sdl2-compat.
  if [[ "$OSTYPE" == darwin* && -f /opt/homebrew/lib/libSDL3.dylib ]]; then
    export DYLD_FALLBACK_LIBRARY_PATH="${DYLD_FALLBACK_LIBRARY_PATH:-/usr/local/lib:/usr/lib}:/opt/homebrew/lib"
  fi
fi

"$CC" "${FLAGS[@]}" src/avatar_kit.c src/avatar_store.c tests/avatar_store.c "${DEP_LIBS[@]}" -lm -o "$WORK/avatar_store_test"
"$WORK/avatar_store_test" "$PWD/deploy/app/art" "$WORK"

mkdir -p "$WORK/instalacao"
"$CC" -Isrc -std=gnu11 -Wall -Wextra -Werror -pthread tests/avatar_durabilidade.c -o "$WORK/disco"
"$WORK/disco" "$WORK/instalacao"
