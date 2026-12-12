#!/bin/bash
# Ajuste Teclado "Do sistema" no .tpk: a ponte do Voz.cs contra sistexto. Ver o .c.
#   bash tests/tpk_teclado_sistema.sh
set -euo pipefail
cd "$(dirname "$0")/.."
if ! pkg-config --exists sdl2 2>/dev/null && ! command -v sdl2-config >/dev/null &&
   [[ -z ${NUVIO_SEM_DOCKER:-} ]] && command -v docker >/dev/null; then
  exec docker run --rm -v "$PWD":/work -w /work --user "$(id -u):$(id -g)" \
    -e NUVIO_SEM_DOCKER=1 -e SANITIZE nuvio-build:2.1 bash tests/tpk_teclado_sistema.sh
fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-tpk-teclado-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
read -r -a SDL_FLAGS <<< "$(pkg-config --cflags --libs sdl2 2>/dev/null || sdl2-config --cflags --libs)"
flags=(-O1 -g -Isrc -DNV_TPK -Wall -Wextra -Wno-unused-parameter)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" src/sistexto.c src/entrada_texto.c tests/tpk_teclado_sistema.c -o "$tmp/t" "${SDL_FLAGS[@]}"
SDL_VIDEODRIVER=dummy "$tmp/t" | grep -E '^(PASS|Assert)|\[texto\] (host|microfone)'
