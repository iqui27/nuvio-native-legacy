#!/usr/bin/env bash
# Contrato local da malha do Ritmo 21, sem desenho, GL, rede ou áudio.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-r21-malha.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
fl=(-std=c11 -Wall -Wextra -Werror -Isrc -O1 -DNV_N21_SO_CONTROLE)
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
else
  read -r -a sdl <<< "$(sdl2-config --cflags | tr '\n' ' ')"
fi
if [ "${SANITIZE:-0}" = 1 ]; then fl+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
for alvo in local tpk tpk40 webos android; do
  case "$alvo" in
    local) defs=() ;;
    tpk) defs=(-DNV_TPK) ;;
    tpk40) defs=(-DNV_TPK -DNV_TPK40) ;;
    webos) defs=(-DNV_WEBOS) ;;
    android) defs=(-DNV_ANDROID) ;;
  esac
  "${CC:-cc}" "${fl[@]}" ${defs[@]+"${defs[@]}"} tests/ritmo21_malha.c "${sdl[@]}" -o "$tmp/malha-$alvo"
  printf '%s ' "$alvo"
  "$tmp/malha-$alvo"
done
