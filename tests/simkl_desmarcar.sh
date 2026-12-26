#!/bin/bash
# "Not watched" on a mark that came from Simkl (visto.c, simkl.c, simklvisto.c).
# The real modules on tests/visto.c's fake network. No SDL, no network.
set -eu
cd "$(dirname "$0")/.."
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-simkl-desmarcar.XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
cc ${flags[@]+"${flags[@]}"} -O1 -g -Wall -Wextra -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -Wno-deprecated-declarations -Wno-macro-redefined \
  -Dpthread_create=visto_test_create -Dpthread_detach=visto_test_detach \
  tests/simkl_desmarcar.c src/visto.c src/contapend.c src/simklvisto.c src/simkllista.c src/simkleps.c src/simklbib.c \
  src/syncprog.c src/progresso.c src/trakt.c src/traktresenha.c tests/stub_fichameta.c src/traktscrobble.c src/metaep.c \
  src/cwordem.c src/vistoep.c src/js.c src/metaprov.c src/jsw.c -o "$tmp/t" -lpthread
"$tmp/t"
