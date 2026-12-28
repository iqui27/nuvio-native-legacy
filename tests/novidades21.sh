#!/usr/bin/env bash
# Exercita a navegação sem janela SDL, sessão, servidor ou dados de perfil.
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-novidades21.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
fl=(-std=gnu11 -Wall -Wextra -Werror -Wno-deprecated-declarations -Isrc)
if pkg-config --exists sdl2 2>/dev/null; then
  read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
  fl+=("${sdl[@]}" -I"$(pkg-config --variable=includedir sdl2)")
elif command -v sdl2-config >/dev/null; then
  read -r -a sdl <<< "$(sdl2-config --cflags)"
  fl+=("${sdl[@]}" -I"$(sdl2-config --prefix)/include")
elif [[ $(uname -s) == Darwin ]]; then
  fl+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
fi
if [ "${SANITIZE:-0}" = 1 ]; then fl+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
for alvo in local tpk tpk40 webos; do
  case "$alvo" in
    local) defs=() ;;
    tpk) defs=(-DNV_TPK) ;;
    tpk40) defs=(-DNV_TPK -DNV_TPK40) ;;
    webos) defs=(-DNV_WEBOS) ;;
  esac
  for teste in novidades21 ritmo21 ritmo21_mural; do
    "${CC:-cc}" "${fl[@]}" ${defs[@]+"${defs[@]}"} "tests/$teste.c" -o "$tmp/controle" -lm
    printf '%s ' "$alvo"
    "$tmp/controle"
  done
done
