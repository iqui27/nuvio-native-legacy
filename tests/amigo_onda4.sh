#!/bin/bash
# Onda 4 tests: friend profile, reviews/spoiler, UTF-8 short names, salvos, + Adicionar.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-amigo-onda4-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT

sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/recomenda.c|src/amigoperfil.c) continue;; esac
  sources+=("$source")
done

san=()
if [ "${SANITIZE:-0}" = 1 ]; then
  san=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="detect_leaks=0"
fi

if [ "$(uname -s)" = "Darwin" ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  ldflags=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  cflags=($(pkg-config --cflags sdl2 SDL2_image SDL2_ttf 2>/dev/null || echo "-I/usr/include/SDL2"))
  ldflags=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf 2>/dev/null || echo "-lSDL2 -lSDL2_image -lSDL2_ttf") -lGLESv2 -lz -lm -lpthread -ldl)
fi

common_flags=(-Isrc -DNV_REC_URL="\"http://127.0.0.1:8799\"" -O1 -g ${san[@]+"${san[@]}"} "${cflags[@]}" -w)
mkdir -p "$tmp/obj"

export TMP_OBJ="$tmp/obj"
export COMMON_FLAGS="$(printf '%q ' "${common_flags[@]}")"
printf '%s\n' "${sources[@]}" tests/amigo_onda4.c | xargs -P "${NUVIO_JOBS:-6}" -I{} bash -c '
  f="$1"
  obj="$TMP_OBJ/$(echo "$f" | tr "/." "__").o"
  eval cc -c "\"$f\"" $COMMON_FLAGS -o "\"$obj\""
' _ {}

cc "$tmp"/obj/*.o -o "$tmp/teste" ${san[@]+"${san[@]}"} "${ldflags[@]}"

mkdir -p "$tmp/dados"
NUVIO_DADOS="$tmp/dados" "$tmp/teste"

# Compile-check without NV_REC_URL as well (and zero warnings on our files)
for srcf in src/recomenda.c src/socialvis.c src/amigoperfil.c src/amigostitulo_ui.c src/amigosfil.c; do
  cc -c "$srcf" -Isrc -O1 -Wall -Wextra -Wno-unused-parameter "${cflags[@]}" -o "$tmp/$(basename "$srcf" .c).o"
done

echo "OK: amigo_onda4.sh"
