#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Testes do motor conversacional e executor reversivel do Nuvio Sense (Onda 2).
#   bash tests/sense_acao.sh
#   SANITIZE=1 bash tests/sense_acao.sh
set -euo pipefail
cd "$(dirname "$0")/.."

if grep -n '_Thread_local' src/senseacao.c src/senseacao.h; then
  echo "sense_acao: FALHA (_Thread_local encontrado)" >&2
  exit 1
fi
if grep -nE '\b(printf|fprintf|puts|fputs|syslog|NSLog|__android_log|LOGD|nv_log)[[:space:]]*\(' \
     src/senseacao.c src/senseacao.h; then
  echo "sense_acao: FALHA (log encontrado em src/senseacao.c/.h)" >&2
  exit 1
fi

flags=(-O1 -g -Isrc -pthread -lm -Wall -Wextra -Werror -Wno-deprecated-declarations)
if [ "${SANITIZE:-0}" = "1" ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi

bin="$(mktemp "$TMPDIR/nuvio-sense-acao.XXXXXX")"
trap 'rm -f "$bin"' EXIT

cc "${flags[@]}" tests/sense_acao.c src/senseacao.c src/js.c src/idioma.c -o "$bin"
"$bin"
echo "sense_acao: tudo ok (SANITIZE=${SANITIZE:-0})"
