#!/bin/bash
# Guarda do vocabulario de animacao: invariancia a FPS (60/120/1000), politica
# reduzida e lint estatico de src/ (sem fracao fixa por quadro sem dt, sem token
# cruzado, dt de alta resolucao em detmais/aovivoui). Sem SDL, janela ou rede.
#   bash tests/anim_vocabulario.sh [raiz-src]
#   SAN=1 bash tests/anim_vocabulario.sh   # ASan+UBSan (clang/gcc)
set -euo pipefail
cd "$(dirname "$0")/.."
export TMPDIR="${TMPDIR:-/tmp}"
out="$(mktemp -d "${TMPDIR%/}/nuvio-anim-vocabulario.XXXXXX")"
trap 'rm -rf "$out"' EXIT
san=()
if [ "${SAN:-0}" = 1 ]; then san=(-fsanitize=address,undefined -fno-sanitize-recover=undefined -fno-omit-frame-pointer); fi
${CC:-cc} "${san[@]}" -O1 -g -Wall -Wextra -Isrc tests/anim_vocabulario.c -o "$out/anim_vocabulario" -lm
"$out/anim_vocabulario" "$@"
