#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes do BYOK opcional do Nuvio Sense (Onda 3 F1): armazenamento 0600,
# IPC privado, bloqueio do QR sem identidade, 4 provedores, fallbacks e cancelamento.
#   bash tests/sense_byok.sh
#   SANITIZE=1 bash tests/sense_byok.sh
set -euo pipefail
cd "$(dirname "$0")/.."

for f in src/sensebyok.c src/sensebyok.h src/senseacao.c src/senseacao.h; do
  if grep -n '_Thread_local' "$f"; then
    echo "sense_byok: FALHA (_Thread_local encontrado em $f)" >&2
    exit 1
  fi
  if grep -nE '\b(printf|fprintf|puts|fputs|syslog|NSLog|__android_log|LOGD|nv_log)[[:space:]]*\(' "$f"; then
    echo "sense_byok: FALHA (log encontrado em $f)" >&2
    exit 1
  fi
done

flags=(-std=gnu11 -O1 -g -Isrc -DNV_CEL_TEST_LOOPBACK -pthread
       -Wall -Wextra -Werror -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

work="$(mktemp -d "$TMPDIR/nuvio-sense-byok.XXXXXX")"
trap 'rm -rf "$work"' EXIT
link=()
sistema="$(uname -s)"
if [ "$sistema" = Darwin ]; then
  flags+=(-D_DARWIN_C_SOURCE)
  if [ -f /opt/homebrew/include/SDL2/SDL.h ]; then
    flags+=(-I/opt/homebrew/include)
  fi
fi

cc "${flags[@]}" -c src/senseacao.c -o "$work/senseacao.o"
if [ "$sistema" = Darwin ]; then
  weak="$(nm -um "$work/senseacao.o" | awk '$2 == "weak" && $3 == "external" {print $4}')"
  while IFS= read -r sim; do
    if [ -n "$sim" ]; then link+=("-Wl,-U,$sim"); fi
  done <<< "$weak"
fi

cc "${flags[@]}" tests/sense_byok.c src/sensebyok.c "$work/senseacao.o" src/celular.c src/js.c "${link[@]}" -lm -o "$work/teste"
"$work/teste"
echo "sense_byok: tudo ok (SANITIZE=${SANITIZE:-0})"
