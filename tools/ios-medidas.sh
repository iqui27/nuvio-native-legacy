#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
binario=$(mktemp "${TMPDIR:-/tmp}/nuvio-ios-medidas.XXXXXXXX")
trap 'rm -f "$binario"' EXIT
if [[ ${1:-} == --cartao ]]; then
  set -- -DNV_IOS -DNV_TOUCH_UI -Isrc
fi
"${CC:-cc}" -std=c11 -Wall -Wextra -Werror "$@" ios/teste_medidas.c -lm -o "$binario"
"$binario"
