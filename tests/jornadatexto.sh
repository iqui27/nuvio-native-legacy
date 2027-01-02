#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-jortxt.XXXXXX"); trap 'rm -rf "$d"' EXIT
if [[ $(uname -s) == Darwin ]]; then f=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2); else read -r -a f <<< "$(pkg-config --cflags sdl2)"; fi
cc -O1 -Wall -Isrc "${f[@]}" tests/jornadatexto.c src/notasfilmes.c -o "$d/t" && "$d/t"
