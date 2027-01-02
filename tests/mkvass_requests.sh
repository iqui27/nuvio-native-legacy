#!/bin/bash
# #308: conta Ranges da leitura de legenda ASS (mesmo arquivo, antes/depois). Ver tests/mkvass_requests.c.
#   bash tests/mkvass_requests.sh
set -eu
cd "$(dirname "$0")/.."
DIR=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-mkvass-requests.XXXXXX")
trap 'rm -rf "$DIR"' EXIT
FONTES="tests/mkvass_requests.c src/mkvass.c src/fontefamilias.c src/imgsub.c src/pgs.c src/legenda.c src/asssinais.c tests/mkvass_i18n.c src/assrender.c src/dados.c src/pgs_mkv_restore.c src/assperf.c src/asspeso.c src/assfios.c"
cc -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -O1 -g -Wall -Wextra -Wno-deprecated-declarations $FONTES -o "$DIR/test" -lz -lm
mkdir "$DIR/dados"
(cd "$DIR" && NUVIO_DADOS="$DIR/dados" ./test)
