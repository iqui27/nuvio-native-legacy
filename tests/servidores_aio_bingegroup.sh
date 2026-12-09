#!/bin/bash
# Verify AIOStreams bingeGroup preserves server origin, filter isolation,
# automatic DirectPlay selection over 4K addons, and playinfo detection on
# both Jellyfin and Emby fixtures (zero network, zero SDL window).
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-aio-binge.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc="${CC:-cc}"
flags=(-O1 -g -std=gnu11 -Wall -Wextra -Werror -Wno-unused-function -Wno-misleading-indentation -DPLAYINFO_MODEL_ONLY -Isrc -pthread)
if "$cc" --version 2>/dev/null | grep -qi 'gcc'; then
  flags+=(-Wno-format-truncation)
fi
flags+=(-I/opt/homebrew/include)
if command -v sdl2-config >/dev/null; then
  # shellcheck disable=SC2207
  flags+=($(sdl2-config --cflags) -I"$(sdl2-config --prefix)/include")
elif command -v pkg-config >/dev/null; then
  # shellcheck disable=SC2207
  flags+=($(pkg-config --cflags sdl2))
fi
flags+=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-Wl,-dead_strip)
else
  flags+=(-ldl -Wl,--gc-sections)
fi
if [ "${SANITIZE:-${NV_SANITIZERS:-0}}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
"$cc" "${flags[@]}" tests/servidores_aio_bingegroup.c \
  src/jellyfin.c src/plex.c src/servidores.c src/srvidx.c src/rede.c src/redeurl.c \
  src/js.c src/jsw.c src/srvcache.c src/srvsetup_net.c src/playinfo.c \
  src/badges.c src/fontefiltro.c src/fonteauto.c src/fontenota.c src/vazao.c src/linguas.c \
  src/streamfit.c src/fontefalha.c src/farolacao_fonte.c src/limpa.c src/dobra.c src/addonmodo.c src/focus.c src/vaitocar.c \
  -lz -lm -o "$dir/teste"
"$dir/teste"
