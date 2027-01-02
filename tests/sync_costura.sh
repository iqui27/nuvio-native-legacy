#!/bin/bash
# A costura do blob de ajustes fora da trava da sessao. Ver tests/sync_costura.c.
#   SANITIZE=1 (ASan+UBSan) | SANITIZE=thread (acusa so `estado`, corrida antiga de sync_estado)
set -eu
cd "$(dirname "$0")/.."
flags=(-O1 -g -Isrc -Itests -pthread -Wall -Wno-misleading-indentation -Wno-format-truncation \
       -Wno-unused-function -Wno-unused-variable)
read -r -a sdl <<< "$(pkg-config --cflags sdl2)"
flags+=("${sdl[@]}")
case "${SANITIZE:-0}" in
  1) flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer);;
  thread) flags+=(-fsanitize=thread -fno-omit-frame-pointer);;
esac
bin="$(mktemp "${TMPDIR:-/tmp}/nuvio-sync-costura.XXXXXXXX")"
dir="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-sync-costura-dir.XXXXXXXX")"
trap 'rm -rf "$bin" "$dir"' EXIT
"${CC:-cc}" "${flags[@]}" src/sync.c tests/stub_contapend.c src/catordem.c src/catordemcache.c src/contacache.c \
  src/js.c src/jsw.c tests/sync_costura.c -o "$bin"
rc=0
NV_T_DIR="$dir" "$bin" > "$dir/saida" 2>&1 || rc=$?
grep -E '^(--|  |PASSOU|FALHOU)|Sanitizer|runtime error' "$dir/saida" || true
if [ "$rc" != 0 ]; then tail -40 "$dir/saida"; echo "sync_costura.sh: FALHOU"; exit 1; fi
echo "sync_costura.sh: ok"
