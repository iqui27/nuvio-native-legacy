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
