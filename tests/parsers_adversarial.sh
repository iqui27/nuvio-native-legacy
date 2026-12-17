#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "$TMPDIR/nuvio-parsers-adversarial.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
# A regressao existe para UB/overflow; o sanitizador nao e opcional aqui.
flags=(-O1 -g -Wall -Wextra -Wno-unused-parameter   -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all)
cc "${flags[@]}" -DESMAECER_SEM_GFX -Isrc \
  tests/parsers_adversarial.c \
  src/m3u_parse.c src/xmltv.c src/legenda.c src/asssinais.c src/assrender.c \
  src/esmaecer.c src/assperf.c src/asspeso.c src/assfios.c \
  src/seekrvtt.c src/js.c src/redeurl.c \
  -lz -pthread -lm -o "$DIR/teste"
if command -v timeout >/dev/null 2>&1; then
  timeout 60 "$DIR/teste"
elif command -v gtimeout >/dev/null 2>&1; then
  gtimeout 60 "$DIR/teste"
else
  # macOS nao traz GNU timeout; o gate ja depende de python3.
  python3 - "$DIR/teste" <<'PYEOF'
import subprocess
import sys
try:
    raise SystemExit(subprocess.run(sys.argv[1:], timeout=60).returncode)
except subprocess.TimeoutExpired:
    raise SystemExit(124)
PYEOF
fi
