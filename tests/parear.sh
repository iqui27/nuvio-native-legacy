#!/bin/bash
# Regras do codigo de 6 digitos do login. Ver tests/parear.c.
#   bash tests/parear.sh
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-parear-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
flags=(-O1 -g -Isrc -Wall -Wextra -Werror)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
# ld64 nao tem --gc-sections; -dead_strip e o equivalente.
if [ "$(uname -s)" = Darwin ]; then gc=-Wl,-dead_strip; else gc=-Wl,--gc-sections; fi
cc "${flags[@]}" src/parear.c src/js.c tests/parear.c -o "$tmp/parear" -lm
"$tmp/parear"
if pkg-config --exists sdl2 SDL2_image 2>/dev/null; then
  flags+=($(pkg-config --cflags sdl2 SDL2_image))
elif command -v sdl2-config >/dev/null; then
  flags+=($(sdl2-config --cflags) -I"$(sdl2-config --prefix)/include")
fi
cc "${flags[@]}" -ffunction-sections -fdata-sections \
  tests/parear_login.c src/qr.c "$gc" -o "$tmp/parear-login" -lm
"$tmp/parear-login"
