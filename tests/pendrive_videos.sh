#!/bin/bash
# O30: videos do pendrive pelo app inteiro (ponto, retirada, nada para fora).
#   bash tests/pendrive_videos.sh
set -eu
cd "$(dirname "$0")/.."
[ "$(uname -s)" = Linux ] || { echo "pendrive_videos: gate do Linux; pulado neste host"; exit 0; }
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-pendrive.XXXXXX")
trap 'rm -rf "$work"' EXIT
# Os fontes compilam como em compila_app.sh, SEM _GNU_SOURCE (com ela o `sync` do
# unistd.h colide em legendasui.c). A flag e so do teste.
cflags="-DNV_LINUX_DESKTOP -O1 -g -Isrc -w -Werror=implicit-function-declaration $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
libs="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lz -lGLESv2 -lm -lpthread -ldl"
if [ -n "${NUVIO_TEST_OBJS:-}" ]; then
  objs=$(ls "$NUVIO_TEST_OBJS"/*.o | grep -v -e src_app.o -e src_main.o -e src_ajustes.o)
  objs="$objs src/ajustes.c"
else
  printf '%s\n' src/*.c src/dts/*.c | grep -v -x -e src/main.c -e src/app.c |
    CFLAGS_O="$cflags" SAIDA="$work" xargs -P 4 -I{} sh -c '${CC:-cc} $CFLAGS_O -c "$1" -o "$SAIDA/$(echo "$1" | tr "/." "__").o"' _ {}
  objs=$(ls "$work"/*.o)
fi
${CC:-cc} $cflags -D_GNU_SOURCE -Itests tests/pendrive_videos.c $objs -o "$work/test" -Wl,--wrap=pthread_create,--wrap=legsync_passo $libs
env -i PATH=/usr/bin:/bin HOME="$work" "$work/test" > "$work/log" 2>&1 || { tail -30 "$work/log"; exit 1; }
grep -E '^(PASS|pendrive_videos)' "$work/log"
# Nem nome, nem caminho, nem id do arquivo vai para o log.
if grep -inE 'secreto|nuvio-pv-usb|usb:[0-9a-f]' "$work/log"; then echo "FAIL: nome, caminho ou id do arquivo no log"; exit 1; fi
echo "PASS: log sem nome, caminho nem id"
