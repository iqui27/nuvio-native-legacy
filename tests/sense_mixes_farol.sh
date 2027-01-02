#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Recorte executavel dos testes de fileiras do usuario/Farol, sem a camada
# senseacao (coberta pelo binario completo de sense_mixes.sh).
#   bash tests/sense_mixes_farol.sh
#   SANITIZE=1 bash tests/sense_mixes_farol.sh
set -euo pipefail
cd "$(dirname "$0")/.."

san="${SANITIZE:-0}"
flags=(-std=gnu11 -O1 -g -DRESOLVER_TESTE -DTEST_FAROL_ONLY -Isrc -pthread -Wall -Wextra
       -Wno-unused-function -Wno-unused-parameter -Wno-deprecated-declarations)
strict_flags=(-std=gnu11 -O1 -g -DRESOLVER_TESTE -DTEST_FAROL_ONLY -Isrc -pthread -Wall -Wextra -Werror
              -Wno-unused-function -Wno-unused-parameter -Wno-deprecated-declarations)
if [ "$san" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
  strict_flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

work="$(mktemp -d "$TMPDIR/nuvio-sense-mixes-farol.XXXXXX")"
trap 'rm -rf "$work"' EXIT

cc "${strict_flags[@]}" -c src/sensemix.c -o "$work/sensemix.o"
cc "${strict_flags[@]}" -c src/sensepolitica.c -o "$work/sensepolitica.o"
cc "${strict_flags[@]}" -c src/senseregras.c -o "$work/senseregras.o"
cc "${flags[@]}" tests/sense_mixes.c \
  "$work/sensemix.o" "$work/sensepolitica.o" "$work/senseregras.o" \
  src/js.c src/catalogo.c tests/catalogo_boundary_stub.c \
  src/farol.c src/idcanal.c src/farolanel.c src/farolregra.c src/resolverregra.c src/farolerro.c src/fontesonda.c \
  -lm -o "$work/sense_mixes_farol"

"$work/sense_mixes_farol"
echo "sense_mixes_farol: tudo ok (SANITIZE=$san)"
