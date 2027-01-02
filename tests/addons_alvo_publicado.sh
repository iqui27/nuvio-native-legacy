#!/bin/bash
# addons_alvo_atual (R4, SN04 temporal): id, tipo e motivo da MESMA busca ja
# publicada, com o worker real de addons.c e a rede em barreira. Ver
# tests/addons_alvo_publicado.c.
#   bash tests/addons_alvo_publicado.sh
#   SANITIZE=1 bash tests/addons_alvo_publicado.sh        (ASan+UBSan)
#   SANITIZE=thread bash tests/addons_alvo_publicado.sh   (TSan)
set -eu
cd "$(dirname "$0")/.."
flags=(-std=gnu11 -Wall -Wextra -O1 -g -pthread -DRESOLVER_TESTE -Isrc -Itests
       -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
       -ffunction-sections -fdata-sections)
if [[ $(uname -s) == Darwin ]]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdk_flags <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdk_flags[@]}")
fi
ccbin="${CC:-cc}"
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer) ;;
  thread)
    flags+=(-fsanitize=thread)
    [ -z "${CC:-}" ] && command -v clang >/dev/null 2>&1 && ccbin=clang
    ;;
esac
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-addons-alvo-publicado.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/dados"
"$ccbin" "${flags[@]}" \
  tests/addons_alvo_publicado.c src/farolacao_addon.c src/js.c src/addonevent.c src/addonmodo.c src/jsw.c \
  src/stream_parse.c src/cachemarca.c src/dobra.c src/badges.c \
  src/watchstate.c src/addonstats.c src/fontefalha.c src/idcanal.c src/linguas.c \
  src/legextras.c src/aiojson.c src/fontefiltro.c src/fontesmortas.c src/redesaude.c \
  -lm -o "$work/alvo-publicado"
NUVIO_DADOS="$work/dados" "$work/alvo-publicado" "$work/fonte"
bash tests/f10_lote1_streams.sh "$work/fonte"
echo "addons_alvo_publicado: tudo ok"
