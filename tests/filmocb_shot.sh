#!/bin/bash
# Ficha da pessoa no Cinema B (Conquistas CF-11/CS-06). Mac, sem rede. Precisa de node.
set -euo pipefail
cd "$(dirname "$0")/.."
out="$(mkdir -p "${1:-/Volumes/Cache - 2/nuvio-fotos/cinema-b-todas}" && cd "${1:-/Volumes/Cache - 2/nuvio-fotos/cinema-b-todas}" && pwd)"
work=$(mktemp -d "${TMPDIR:-/tmp}/nv-filmocb.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir "$work/dados"
node tests/filmografia_fixture.mjs > "$work/person.json"
src=(tests/filmocb_shot.c)
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/filmo.c|src/filmodados.c) continue;; esac
  src+=("$f")
done
flags='-O1 -DAJUSTES_TESTE -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined'
make -s -f tools/native-objects.mk -j "${JOBS:-4}" CC=cc OBJDIR="$work" SOURCES="${src[*]}" NATIVE_FLAGS="$flags"
objects=("${src[@]/%.c/.o}")
cc "${objects[@]/#/$work/}" -o "$work/test" -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL
NUVIO_DADOS="$work/dados" FILMO_FIXTURE="$work/person.json" "$work/test" "$out"
