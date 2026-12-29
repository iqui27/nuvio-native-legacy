#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-playhistorico.XXXXXX")
trap 'rm -rf "$dir"' EXIT
flags=(-std=c11 -D_POSIX_C_SOURCE=200809L -O1 -g -Isrc -pthread -Wall -Wextra -Werror)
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
if [ -n "${CFLAGS:-}" ]; then read -r -a extra <<< "$CFLAGS"; flags+=("${extra[@]}"); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
cc "${flags[@]}" -DNV_PLAYHISTORICO_TESTE -DAQUECER_TESTE src/playhistorico.c \
  src/redemarca.c src/aquecer.c src/vazao.c tests/playhistorico.c -lm -o "$dir/teste"
"$dir/teste"

# Bancada Darwin/Linux com NV_ANDROID, sem JNI ou o produtor do histórico.
cat > "$dir/sem.c" <<'EOF'
#include "playhistorico.h"
int main(void) {
  playhistorico_abrir(0, 0);
  playhistorico_quadro(900);
  playhistorico_resultado(1);
  return playhistorico_revisao() != 0;
}
EOF
cc "${flags[@]}" -DNV_ANDROID "$dir/sem.c" -o "$dir/sem"
"$dir/sem"
cc "${flags[@]}" -DNV_PLAYHISTORICO_TESTE -DNV_PLAYHISTORICO_DESLIGADO "$dir/sem.c" -o "$dir/rollback"
"$dir/rollback"

# Compila o worker isolado sem otimização. Cada função fica em uma seção e
# a ligação mantém apenas as dependências das filas que o teste exerce.
# O dublê inclui streams.c inteiro, inclusive telas que a ligação descarta.
# No GCC, os avisos legados destas telas não devem impedir o teste das filas.
fila=()
if cc -dM -E - </dev/null | grep -q '__GNUC__' && ! cc -dM -E - </dev/null | grep -q '__clang__'; then
  fila+=(-Wno-error=misleading-indentation -Wno-error=parentheses
         -Wno-error=unused-variable -Wno-error=format-truncation)
fi
cc "${flags[@]}" ${fila[@]+"${fila[@]}"} -O0 -Wno-unused-function -ffunction-sections -fdata-sections \
  -DNV_LINUX_DESKTOP -DNV_PLAYHISTORICO_TESTE -DAQUECER_TESTE \
  tests/playhistorico_filas.c src/playhistorico.c src/aquecer.c src/vazao.c \
  src/fontefalha.c src/fonteauto.c src/limpa.c src/dobra.c src/fontenota.c \
  src/linguas.c src/fontefiltro.c tests/farol_ev_stub.c src/farolacao_fonte.c \
  "${linker[@]}" -lm -o "$dir/filas"
"$dir/filas"
