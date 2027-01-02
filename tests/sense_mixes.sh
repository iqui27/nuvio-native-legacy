#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes do Lote F2 — Mixes reais (Onda 3 Bloco 10).
#   bash tests/sense_mixes.sh
#   SANITIZE=1 bash tests/sense_mixes.sh
set -euo pipefail
cd "$(dirname "$0")/.."

if grep -rn '_Thread_local' src/sensemix.c src/sensemix.h src/senseacao.c src/senseacao.h \
     src/farol.c src/farol.h src/farolachaui.c src/farolachaui.h; then
  echo "sense_mixes: FALHA (_Thread_local encontrado)" >&2
  exit 1
fi
if grep -rnE '\b(printf|fprintf|puts|fputs|syslog|NSLog|__android_log|LOGD|nv_log)[[:space:]]*\(' \
     src/sensemix.c src/sensemix.h src/senseacao.c src/senseacao.h \
     src/farol.c src/farol.h src/farolachaui.c src/farolachaui.h \
     | grep -vE '^[^:]+:[0-9]+:[[:space:]]*//'; then
  echo "sense_mixes: FALHA (log proibido encontrado)" >&2
  exit 1
fi

san="${SANITIZE:-0}"
strict_flags=(-std=gnu11 -O1 -g -DRESOLVER_TESTE -Isrc -pthread -Wall -Wextra -Werror
              -Wno-deprecated-declarations)
base_flags=(-std=gnu11 -O1 -g -DRESOLVER_TESTE -Isrc -pthread -Wall -Wextra
            -Wno-unused-function -Wno-unused-parameter -Wno-deprecated-declarations)
if [ "$san" = "1" ]; then
  strict_flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
  base_flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

work="$(mktemp -d "$TMPDIR/nuvio-sense-mixes.XXXXXX")"
trap 'rm -rf "$work"' EXIT

cc "${strict_flags[@]}" -c src/sensemix.c -o "$work/sensemix.o"
cc "${strict_flags[@]}" -c src/senseacao.c -o "$work/senseacao.o"
cc "${strict_flags[@]}" -c src/sensepolitica.c -o "$work/sensepolitica.o"
cc "${strict_flags[@]}" -c src/senseregras.c -o "$work/senseregras.o"

cc "${base_flags[@]}" tests/sense_mixes.c \
  "$work/sensemix.o" "$work/senseacao.o" "$work/sensepolitica.o" "$work/senseregras.o" \
  src/js.c src/catalogo.c tests/catalogo_boundary_stub.c \
  src/farol.c src/idcanal.c src/farolanel.c src/farolregra.c src/resolverregra.c src/farolerro.c src/fontesonda.c \
  -lm -o "$work/sense_mixes"

"$work/sense_mixes"
echo "sense_mixes: tudo ok (SANITIZE=$san)"
