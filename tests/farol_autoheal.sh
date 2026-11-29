#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."

dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-farol-autoheal.XXXXXX")
trap 'rm -rf "$dir"' EXIT

sdl=()
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
fi

cc -O1 -g -Wall -Wextra -Isrc "${sdl[@]}" \
  tests/farol_autoheal.c src/farolconserto.c src/farolacao_fonte.c \
  src/farolanel.c src/faroltexto.c \
  -lpthread -o "$dir/teste"
"$dir/teste"
