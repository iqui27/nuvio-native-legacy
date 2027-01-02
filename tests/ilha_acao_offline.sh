#!/bin/bash
# A acao do usuario (Desfazer) com a rede fora: o "Sem internet" passivo nao a
# segura na fila, e um P1 de verdade nao e furado. Ver tests/ilha_acao_offline.c.
#   bash tests/ilha_acao_offline.sh              (sem sanitizador)
#   SANITIZE=1 bash tests/ilha_acao_offline.sh   (ASan+UBSan)
set -eu
cd "$(dirname "$0")/.."
flags=(-Wall -Wextra -Werror -O1 -g)
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined) ;;
esac
# macOS: os cabecalhos <SDL2/SDL.h> do Homebrew (so os cabecalhos; o teste
# nao chama a biblioteca). No Linux eles ja estao em /usr/include.
if [ "$(uname -s)" = Darwin ]; then
  if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists sdl2; then
    read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
    flags+=("${sdl[@]}")
  fi
  for d in /opt/homebrew/include /usr/local/include; do
    [ -f "$d/SDL2/SDL.h" ] && flags+=("-I$d")
  done
fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ilha-acao-offline.XXXXXX")
trap 'rm -rf "$work"' EXIT
"${CC:-cc}" "${flags[@]}" -std=c11 -D_POSIX_C_SOURCE=200809L \
  -Wno-unused-parameter -Wno-format-truncation \
  tests/ilha_acao_offline.c src/ilha.c src/ilhasinais.c src/ilhaacao.c \
  src/farolilha.c src/farolregra.c \
  -Isrc -I. -lm -o "$work/ilha-acao-offline"
"$work/ilha-acao-offline"
