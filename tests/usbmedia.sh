#!/bin/bash
# #1286: scanner/indexador independente de midia USB contra fixture de arquivos.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${NV_TEST_OUT:-${TMPDIR:-/tmp}}/nuvio-usbmedia.XXXXXX")
trap 'rm -rf "$work"' EXIT
root="$work/usb"
mkdir -p "$root/Movies" "$root/Series/Show.Name.S01E03" "$root/p2p" \
  "$root/.hidden" "$root/System Volume Information"
printf abc > "$root/Movies/Movie.Name.2023.2160p.WEB-DL.x265.mkv"
nome_acento=$(printf 'Am\303\251lie')
printf abc > "$root/Movies/${nome_acento}.2001.1080p.mkv"
printf abc > "$root/Movies/Another.Movie.2021-SAMPLE.mkv"
printf txt > "$root/Movies/leia-me.txt"
printf abc > "$root/Series/Show.Name.S01E02.1080p.mkv"
printf abc > "$root/Series/Show.Name.S01E03/video.mkv"
printf abc > "$root/Movies/video.mkv"
printf abc > "$root/Movies/.escondido.mkv"
ln -s "$root/Movies/Movie.Name.2023.2160p.WEB-DL.x265.mkv" "$root/Movies/link.mkv" 2>/dev/null || true
printf abc > "$root/p2p/cache.mkv"
printf abc > "$root/.hidden/hidden.mkv"
printf abc > "$root/System Volume Information/system.mkv"
if [ "$(uname -s)" = Darwin ]; then flags="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib -lSDL2"; else flags="$(pkg-config --cflags --libs sdl2)"; fi
fundo="$work/fundo"
parte="$fundo"
for i in 1 2 3 4 5 6 7 8 9 10; do parte="$parte/d$i"; done
mkdir -p "$parte"
printf abc > "$parte/deep.movie.2024.mkv"
san=""
if [ "${SANITIZE:-0}" = 1 ]; then san="-fsanitize=address,undefined -fno-omit-frame-pointer"; fi
cc -O1 -g -Wall -Wextra -Isrc $san src/usbmedia.c tests/usbmedia.c -o "$work/test" $flags
"$work/test" "$root" "$fundo"

# Filho com nome de contentor na varredura por montagem: exige montagens de
# verdade — tmpfs num namespace de usuario (Linux). Sem unshare, o cenario e
# pulado (o binario sai cedo sem a variavel de ambiente). O binario precisa
# ficar fora do /tmp, que a tmpfs do namespace encobre.
if [ "$(uname -s)" = Linux ] && unshare -rm true 2>/dev/null; then
  binmount="${NV_TEST_OUT:-/dev/shm}/nuvio-usbmedia-test.$$"
  cp "$work/test" "$binmount"
  # Pendrive rotulado como contentor (media_rw montado, sem filhos): entra
  # como ultimo recurso — antes da segunda passada nao era achado por nada.
  unshare -rm bash -c "
    mount -t tmpfs none /tmp &&
    mkdir -p /tmp/usb/media_rw &&
    mount -t tmpfs none /tmp/usb/media_rw &&
    NUVIO_USB_SCAN_SOMENTE=1 NUVIO_USB_SCAN_ESPERA=/tmp/usb/media_rw '$binmount' x x
  "
  # Contentor montado ao lado de um volume de verdade: o volume vence.
  unshare -rm bash -c "
    mount -t tmpfs none /tmp &&
    mkdir -p /tmp/usb/media_rw /tmp/usb/stick &&
    mount -t tmpfs none /tmp/usb/media_rw &&
    mount -t tmpfs none /tmp/usb/stick &&
    NUVIO_USB_SCAN_SOMENTE=1 NUVIO_USB_SCAN_ESPERA=/tmp/usb/stick '$binmount' x x
  "
  # O caso real do Android: o volume montado DENTRO do contentor e o achado.
  unshare -rm bash -c "
    mount -t tmpfs none /tmp &&
    mkdir -p /tmp/usb/media_rw &&
    mount -t tmpfs none /tmp/usb/media_rw &&
    mkdir -p /tmp/usb/media_rw/sdcard &&
    mount -t tmpfs none /tmp/usb/media_rw/sdcard &&
    NUVIO_USB_SCAN_SOMENTE=1 NUVIO_USB_SCAN_ESPERA=/tmp/usb/media_rw/sdcard '$binmount' x x
  "
  rm -f "$binmount"
fi
