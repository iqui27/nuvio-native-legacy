#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -e
cd "$(dirname "$0")/.."
if [ "$(uname -s)" != Linux ]; then
  echo "queda: pulado — o registrador de queda depende de /proc e da cadeia de tratadores do Linux"
  exit 0
fi
cc tests/queda.c src/queda.c src/arranque.c -o ${TMPDIR:-/tmp}/nuvio-queda-teste -Wall -Wextra -DNV_WEBOS -DNV_ARRANQUE_SEM_CONSTRUTOR -I/opt/homebrew/include -lpthread
${TMPDIR:-/tmp}/nuvio-queda-teste
