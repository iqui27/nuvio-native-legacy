#!/bin/sh
set -eu
ccache_dir="${CCACHE_DIR:-$HOME/.ccache}"
mkdir -p "$ccache_dir" 2>/dev/null || true
if [ "${SANITIZE:-0}" = 1 ]; then
  flags="-fsanitize=address,undefined -fno-omit-frame-pointer"
else
  flags=
fi
out="$(mktemp "${TMPDIR:-/tmp}/nuvio-diario-restart-bin-XXXXXX")"
# shellcheck disable=SC2086
cc $flags src/diario.c src/diarionomes.c src/jsw.c tests/diario_restart.c \
  -Isrc -o "$out" -O1 -g -Wall -Wextra -Wno-unused-parameter -Wno-deprecated-declarations -lpthread
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-diario-restart-XXXXXX")"
trap 'rm -rf "$tmp" "$out"' EXIT
export NUVIO_DIARIO_RESTART_DADOS="$tmp"
"$out" gravar
sha256sum "$tmp"/diario-u*-p2.txt 2>/dev/null || true
"$out" ler
echo prova-depois-reinicio:
sha256sum "$tmp"/diario-u*-p2.txt "$tmp"/diario-u*-p2-novo.txt 2>/dev/null || true
"$out" gravar-legado
sha256sum "$tmp"/diario-p3.txt 2>/dev/null || true
"$out" ler-legado
echo prova-legado-depois-reinicio:
sha256sum "$tmp"/diario-p3.txt "$tmp"/diario-u*-p3.txt 2>/dev/null || true
