#!/bin/bash
# #308: faixa ASS cujo Tracks passa de 64 KB. Ver tests/mkvass_tracks_grande.c.
#   bash tests/mkvass_tracks_grande.sh
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mkvass-tracks-grande.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
FONTES="tests/mkvass_tracks_grande.c src/mkvass.c src/fontefamilias.c src/imgsub.c src/pgs.c src/legenda.c src/asssinais.c tests/mkvass_i18n.c src/assrender.c src/dados.c src/pgs_mkv_restore.c src/assperf.c src/asspeso.c src/assfios.c"
cc -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -O1 -g -Wall -Wextra -Wno-deprecated-declarations $FONTES -o "$DIR/test" -lz -lm
mkdir "$DIR/dados"
(cd "$DIR" && NUVIO_DADOS="$DIR/dados" ./test)
