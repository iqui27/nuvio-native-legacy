#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-fontefalha-playback.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-std=gnu11 -O1 -g -Isrc -pthread -Wall -Wextra -Wno-unused-function
       -ffunction-sections -fdata-sections -DNV_LINUX_DESKTOP)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  linker=(-Wl,--gc-sections)
  if pkg-config --exists sdl2; then
    read -r -a sdk <<< "$(pkg-config --cflags sdl2)"
    flags+=("${sdk[@]}")
  fi
fi
# CPU-only SDK type shims may be supplied; no SDL player/runtime is linked.
if [ -n "${CFLAGS:-}" ]; then read -r -a extra <<< "$CFLAGS"; flags+=("${extra[@]}"); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" -DFONTEFALHA_PLAYBACK_ISOLADO -DNV_PERFIL_SESSAO_FORTE tests/fontefalha_playback.c \
  src/perfis.c src/fontefalha.c src/fontefiltro.c src/linguas.c src/fonteantecipa.c src/inicio.c src/fontesonda.c \
  src/farolacao_fonte.c src/farolconserto.c src/farolanel.c src/faroltexto.c \
  "${linker[@]}" -lm -o "$dir/teste"
"$dir/teste" "$dir"
# Exercita o mesmo fluxo com os dubles usados por outros testes de app.c.
if [ "${TESTAR_PERFIL_FRACO:-0}" = 1 ]; then
  cc "${flags[@]}" -DFONTEFALHA_PLAYBACK_ISOLADO tests/fontefalha_playback.c \
    src/fontefalha.c src/fontefiltro.c src/linguas.c src/fonteantecipa.c src/inicio.c src/fontesonda.c \
    src/farolacao_fonte.c src/farolconserto.c src/farolanel.c src/faroltexto.c \
    "${linker[@]}" -lm -o "$dir/fraco"
  mkdir "$dir/duble"
  "$dir/fraco" "$dir/duble"
fi
