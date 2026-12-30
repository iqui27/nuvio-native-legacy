#!/bin/bash
# Linux em uma CPU. Mesmos objetos, opções e isolamento de ../executar.sh.
set -euo pipefail
cd "$(dirname "$0")/../../../.."
lab=tools/play-lab/grupo
if [[ ${1:-} != --isolado ]]; then
  cpu=$(awk '/Cpus_allowed_list:/ {split($2,v,/[,-]/); print v[1]}' /proc/self/status)
  exec taskset -c "$cpu" nice -n 15 bwrap --die-with-parent --unshare-net --unshare-pid \
    --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin \
    --ro-bind-try /lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
    --proc /proc --dev /dev --tmpfs /tmp --ro-bind "$PWD/src" /lab/src \
    --ro-bind "$PWD/$lab" "/lab/$lab" --chdir /lab --clearenv \
    --setenv PATH /usr/bin:/bin --setenv LC_ALL C --setenv HOME /tmp --setenv TMPDIR /tmp \
    -- /bin/bash "/lab/$lab/ordem-lg/executar.sh" --isolado
fi
[[ "$PWD" == /lab ]]
umask 077
ulimit -c 0
d=$(mktemp -d /tmp/nuvio-ordem-lg.XXXXXXXX)
deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
pkg-config --print-errors --exists "${deps[@]}"
read -r -a sdk <<< "$(pkg-config --cflags "${deps[@]}")"
read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
libs+=(-ldl -pthread -lm -Wl,--gc-sections -fuse-ld=lld -Wl,--error-limit=0 -Wl,--threads=1)
flags=(-std=gnu11 -O2 -g0 -ffunction-sections -fdata-sections -DNV_LINUX_DESKTOP
       -Wno-deprecated-declarations -fno-sanitize=all "${sdk[@]}" -Isrc)
while IFS= read -r modulo; do
  [[ $modulo =~ ^src/[a-zA-Z0-9_]+\.c$ ]]
  cc "${flags[@]}" -c "$modulo" -o "$d/${modulo##*/}.o"
done <"$lab/objetos-o2.txt"
cc "${flags[@]}" -c src/fontepref.c -o "$d/fontepref.o"
cc "${flags[@]}" -DNV_STREAMS_LG=1 "$lab/ordem-lg/medir.c" "$d"/*.o -o "$d/ensaio" "${libs[@]}"
mkdir "$d/perfil"
HOME="$d/perfil" NUVIO_DADOS="$d/perfil" "$d/ensaio" |
  awk '/^(modo|mkv|um_mp4|variado|um_mkv|mp4),/ { print; n++ } END { if (n != 21) exit 1 }'
