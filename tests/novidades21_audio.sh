#!/usr/bin/env bash
# Sem conta, rede, saída física ou gravação fora do diretório temporário.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-guia-audio.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/ritmo21"
export SDL_AUDIODRIVER=dummy
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  read -r -a sdl <<< "-I$(pkg-config --variable=includedir sdl2) $(pkg-config --cflags --libs sdl2)"
else
  read -r -a sdl <<< "-I$(sdl2-config --prefix)/include $(sdl2-config --cflags --libs | tr '\n' ' ')"
fi
fl=(-std=c11 -Wall -Wextra -Werror -Isrc -g -O1)
if [[ ${SANITIZE:-0} == 1 || ${SANITIZE:-0} == thread ]]; then
  if [[ $SANITIZE == thread ]]; then
    fl+=(-fsanitize=thread -fno-omit-frame-pointer)
  else
    fl+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
  fi
  # O sdl2-compat do Homebrew carrega sua biblioteca em tempo de execução.
  # O sanitizer no macOS omite esse diretório da busca padrão do dyld.
  if [[ $(uname -s) == Darwin ]] && command -v sdl2-config >/dev/null; then
    export DYLD_FALLBACK_LIBRARY_PATH="$(sdl2-config --prefix)/lib${DYLD_FALLBACK_LIBRARY_PATH:+:${DYLD_FALLBACK_LIBRARY_PATH}}"
  fi
fi
for alvo in local tpk tpk40 webos; do
  case "$alvo" in
    local) defs=() ;;
    tpk) defs=(-DNV_TPK) ;;
    tpk40) defs=(-DNV_TPK -DNV_TPK40) ;;
    webos) defs=(-DNV_WEBOS) ;;
  esac
  "${CC:-cc}" "${fl[@]}" ${defs[@]+"${defs[@]}"} tests/novidades21_audio.c "${sdl[@]}" -lm -o "$tmp/audio"
  printf '%s ' "$alvo"
  "$tmp/audio" "$tmp" "$tmp/ritmo21/amanhecer.wav" deploy/app/art/ritmo21/amanhecer.wav
done
