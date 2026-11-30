#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
quota_dir=$(mktemp -d ${TMPDIR:-/tmp}/nuvio-seekrquota-settings.XXXXXX)
trap 'rm -rf "$quota_dir"' EXIT
# -undefined dynamic_lookup: o ajustes.c inteiro entra e o dead_strip nao
# corta tudo o que as telas novas (#311, #312) alcancam; o que a parte do Seekr
# nao chama fica sem resolver em vez de pedir dezenas de dubles.
if [ "$(uname -s)" = Darwin ]; then
  cc src/dados.c tests/seekrquota_settings.c -Isrc -I/opt/homebrew/include \
    -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2 \
    -O1 -g -ffunction-sections -fdata-sections -Wl,-dead_strip -Wl,-undefined,dynamic_lookup \
    -Wno-deprecated-declarations -Wno-macro-redefined -o ${TMPDIR:-/tmp}/nuvio-seekrquota-settings
else
  # Linux: --gc-sections corta o que o Seekr nao alcanca; o resto do ajustes.c
  # fica sem resolver (o equivalente do dynamic_lookup).
  # shellcheck disable=SC2046
  cc src/dados.c tests/seekrquota_settings.c -Isrc $(pkg-config --cflags sdl2) \
    -O1 -g -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -Wl,--unresolved-symbols=ignore-in-object-files \
    -Wno-deprecated-declarations -o ${TMPDIR:-/tmp}/nuvio-seekrquota-settings \
    $(pkg-config --libs sdl2) -lm -lpthread
fi
NUVIO_DADOS="$quota_dir" ${TMPDIR:-/tmp}/nuvio-seekrquota-settings
