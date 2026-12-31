#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-memoria-sala.XXXXXX")
trap 'rm -rf "$work"' EXIT
ccbin="${CC:-cc}"
flags=(-std=gnu11 -O1 -g)
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
source tests/f10_sdl.sh
awk '/^void player_ciclo_evento\(/ {f=1} f {print} f && /^}/ {exit}' src/player.c > "$work/player_ciclo.h"
test -s "$work/player_ciclo.h"
for platform in desktop NV_ANDROID NV_TPK; do
  def=()
  if [ "$platform" != desktop ]; then def=("-D$platform"); fi
  "$ccbin" "${flags[@]}" ${def[@]+"${def[@]}"} "${sdl_cf[@]}" -I"$work" \
    tests/player_memoria_sala.c "${sdl_lf[@]}" -lm -o "$work/sala"
  printf 'plataforma: %s\n' "$platform"
  "$work/sala"
done
