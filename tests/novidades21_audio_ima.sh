#!/usr/bin/env bash
# Decoder local IMA/WAV das Novidades, sem saída física de áudio.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-n21-ima.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
fl=(-std=c11 -Wall -Wextra -Werror -Isrc -O1)
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdl <<< "$(pkg-config --cflags --libs sdl2)"
else
  read -r -a sdl <<< "$(sdl2-config --cflags --libs | tr '\n' ' ')"
fi
if [ "${SANITIZE:-0}" = 1 ]; then fl+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
for alvo in local tpk tpk40 webos; do
  case "$alvo" in
    local) defs=() ;;
    tpk) defs=(-DNV_TPK) ;;
    tpk40) defs=(-DNV_TPK -DNV_TPK40) ;;
    webos) defs=(-DNV_WEBOS) ;;
  esac
  "${CC:-cc}" "${fl[@]}" ${defs[@]+"${defs[@]}"} tests/novidades21_audio_ima.c "${sdl[@]}" -lm -o "$tmp/ima"
  printf '%s ' "$alvo"
  "$tmp/ima" "$tmp"
done
