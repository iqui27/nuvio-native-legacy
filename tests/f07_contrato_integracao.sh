#!/bin/bash
# Fluxo 07 · Suite dos 8 testes de integracao do contrato (README.md / perfil.md).
# Roda em S0 (-O1 -Werror) e S1 (ASan + UBSan) com 0 escrita fora de $TMPDIR.
set -euo pipefail
cd "$(dirname "$0")/.."

CC="${CC:-clang}"
TMP=$(mktemp -d "${TMPDIR:-/tmp}/nv-f07-contrato.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
export TMPDIR="$TMP"

read -r -a SDLF < <(pkg-config --cflags sdl2 2>/dev/null || sdl2-config --cflags)
if [ "$(uname -s)" = Darwin ]; then
  GC=(-Wl,-dead_strip -Wl,-undefined,dynamic_lookup)
else
  GC=(-Wl,--gc-sections)
fi

# Contrato estatico G-12 (foco inicial em Manter no modal de remocao de perfil)
grep -q 'const char \*r0 = i18n("Manter");' src/perfisedit.c || { echo "G-12: Manter nao e foco 0"; exit 1; }
grep -q 'est = PEX_CONFIRMA; foco = 0;' src/perfisedit.c || { echo "G-12: foco inicial nao e 0 (Manter)"; exit 1; }

run_modo() {
  local modo="$1"; shift
  local extra=("$@")
  echo "=== [$modo] ==="

  # Parte 1: Testes #1 e #2 (perfil.c)
  "$CC" -std=gnu11 -Isrc "${SDLF[@]}" -DF07_INTEG_PARTE=1 -ffunction-sections -fdata-sections \
    -Wall -Wextra -Werror -Wno-unused-function -Wno-format-truncation "${extra[@]}" \
    tests/f07_contrato_integracao.c tests/pn_stubs.c "${GC[@]}" -pthread -lm -o "$TMP/p1_$modo"
  "$TMP/p1_$modo"

  # Parte 2: Teste #3 (diarioui.c + diario.c)
  "$CC" -std=gnu11 -Isrc "${SDLF[@]}" -DF07_INTEG_PARTE=2 -ffunction-sections -fdata-sections \
    -Wall -Wextra -Werror -Wno-unused-function -Wno-format-truncation "${extra[@]}" \
    tests/f07_contrato_integracao.c tests/pn_stubs.c src/diario.c src/diarionomes.c src/jsw.c src/corviva.c \
    src/dormiu.c src/diarioperfil.c tests/dados_ler_estado_stub.c \
    "${GC[@]}" -pthread -lm -o "$TMP/p2_$modo"
  "$TMP/p2_$modo"

  # Parte 3: Testes #4 e #8 (conquistas.c + cristal.inc + celebracao.inc)
  "$CC" -std=gnu11 -Isrc "${SDLF[@]}" -DF07_INTEG_PARTE=30 -ffunction-sections -fdata-sections \
    -Wall -Wextra -Werror -Wno-unused-function -Wno-format-truncation "${extra[@]}" \
    -c tests/f07_contrato_integracao.c -o "$TMP/p3_hooks_$modo.o"
  "$CC" -std=gnu11 -Isrc "${SDLF[@]}" -DF07_INTEG_PARTE=3 -ffunction-sections -fdata-sections \
    -Wall -Wextra -Werror -Wno-unused-function -Wno-format-truncation "${extra[@]}" \
    tests/f07_contrato_integracao.c tests/pn_stubs.c "$TMP/p3_hooks_$modo.o" src/conquistasregra.c src/conquista.c src/notasfilmes.c \
    "${GC[@]}" -pthread -lm -o "$TMP/p3_$modo"
  "$TMP/p3_$modo"

  # Parte 4: Teste #5 (travaui.c + trava.c)
  "$CC" -std=gnu11 -Isrc "${SDLF[@]}" -DF07_INTEG_PARTE=4 -ffunction-sections -fdata-sections \
    -Wall -Wextra -Werror -Wno-unused-function -Wno-format-truncation "${extra[@]}" \
    tests/f07_contrato_integracao.c tests/pn_stubs.c src/trava.c src/dados.c src/js.c \
    "${GC[@]}" -pthread -lm -o "$TMP/p4_$modo"
  "$TMP/p4_$modo"

  # Parte 5: Teste #6 (companion.c COMP_MOTOR_PURO)
  "$CC" -std=gnu11 -Isrc -DCOMP_MOTOR_PURO -DF07_INTEG_PARTE=5 -ffunction-sections -fdata-sections \
    -Wall -Wextra -Werror -Wno-unused-function -Wno-format-truncation "${extra[@]}" \
    tests/f07_contrato_integracao.c tests/pn_stubs.c src/companion.c src/js.c src/jsw.c \
    "${GC[@]}" -lm -o "$TMP/p5_$modo"
  "$TMP/p5_$modo"

  # Parte 6: Teste #7 (perfilsel.c + G-12 perfisedit.c)
  "$CC" -std=gnu11 -Isrc "${SDLF[@]}" -DF07_INTEG_PARTE=6 -ffunction-sections -fdata-sections \
    -Wall -Wextra -Werror -Wno-unused-function -Wno-deprecated-declarations "${extra[@]}" \
    tests/f07_contrato_integracao.c tests/pn_stubs.c "${GC[@]}" -pthread -lm -o "$TMP/p6_$modo"
  "$TMP/p6_$modo"
}

if [ "${SANITIZE:-0}" != "1" ]; then
  run_modo S0 -O1 -g
fi
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" \
  run_modo S1 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined

echo "f07_contrato_integracao: 8/8 testes PASS em S0 e S1"
