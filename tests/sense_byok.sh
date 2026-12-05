#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes do BYOK opcional do Nuvio Sense (Onda 3 F1): armazenamento 0600,
# IPC privado, pareamento HTTPS/TLS real, 4 provedores, fallbacks e cancelamento.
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

flags=(-std=gnu11 -O1 -g -Isrc -DNV_CEL_TEST_LOOPBACK -pthread -lm
       -Wall -Wextra -Werror -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

bin="$(mktemp "$TMPDIR/nuvio-sense-byok.XXXXXX")"
trap 'rm -f "$bin"' EXIT

cc "${flags[@]}" tests/sense_byok.c src/sensebyok.c src/senseacao.c src/celular.c src/js.c src/qr.c -o "$bin"
"$bin"
echo "sense_byok: tudo ok (SANITIZE=${SANITIZE:-0})"
