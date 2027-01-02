#!/bin/bash
# O30: videos do pendrive pelo app inteiro (ponto, retirada, nada para fora).
#   bash tests/pendrive_videos.sh
set -eu
cd "$(dirname "$0")/.."
[ "$(uname -s)" = Linux ] || { echo "pendrive_videos: gate do Linux; pulado neste host"; exit 0; }
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-pendrive.XXXXXX")
trap 'rm -rf "$work"' EXIT
cflags="-DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
libs=$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
if [ -n "${NUVIO_TEST_OBJS:-}" ]; then
  objs=$(ls "$NUVIO_TEST_OBJS"/*.o | grep -v -e src_app.o -e src_main.o -e src_ajustes.o)
  objs="$objs src/ajustes.c"
else
  objs=$(ls src/*.c src/dts/*.c | grep -v -x -e src/main.c -e src/app.c)
fi
${CC:-cc} $objs tests/pendrive_videos.c -Isrc -Itests -O1 -g -D_GNU_SOURCE -w $cflags -o "$work/test" $libs -lm -lpthread -ldl
env -i PATH=/usr/bin:/bin HOME="$work" "$work/test" > "$work/log" 2>&1 || { tail -30 "$work/log"; exit 1; }
grep -E '^(PASS|pendrive_videos)' "$work/log"
# Nem nome nem caminho do arquivo vai para o log.
if grep -inE 'secreto|nuvio-pv-usb' "$work/log"; then echo "FAIL: nome ou caminho do arquivo no log"; exit 1; fi
echo "PASS: log sem nome nem caminho"
