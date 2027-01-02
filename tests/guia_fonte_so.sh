#!/bin/bash
# Atualizar uma fonte vai a rede so por ela.
#   bash tests/guia_fonte_so.sh
#   TSAN=1 / SANITIZE=1 bash tests/guia_fonte_so.sh
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-guia-fonte-so.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-ffunction-sections -fdata-sections -O1 -g -w -Isrc)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wl,-dead_strip)
else
  read -r -a sdl_flags <<< "$(pkg-config --cflags sdl2)"
  flags+=("${sdl_flags[@]}" -Wl,--gc-sections)
fi
if [ "${TSAN:-0}" = 1 ]; then flags+=(-fsanitize=thread); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
backup_extra=()
if [ -f src/backupcategories.c ]; then backup_extra+=(src/backupcategories.c); fi
${CC:-cc} ${backup_extra[@]+"${backup_extra[@]}"} "${flags[@]}" tests/guia_fonte_so.c \
  src/ltv.c src/canalarquivo.c src/js.c src/idcanal.c src/dados.c src/marco.c src/guiaaddons.c src/guiafiltro.c \
  src/epg.c src/xtepg.c src/lembrete.c src/guialembrete.c \
  src/fontecache.c src/cachearte.c src/cachedisco.c src/xmltv.c \
  -lpthread -lz -lm -o "$work/test"
NUVIO_DADOS="$work/dados" "$work/test" "$work/dados"
