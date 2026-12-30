#!/bin/bash
# Linux. Exercita a revisão da árvore atual com um perfil descartável por processo.
set -euo pipefail
cd "$(dirname "$0")/../../.."
lab=tools/play-lab/grupo
if [[ ${1:-} != --isolado ]]; then
  exec bwrap --die-with-parent --unshare-net --unshare-pid \
    --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin \
    --ro-bind-try /lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
    --proc /proc --dev /dev --tmpfs /tmp --ro-bind "$PWD/src" /lab/src \
    --ro-bind "$PWD/tests/play_grupo_custo.c" /lab/tests/play_grupo_custo.c \
    --ro-bind "$PWD/$lab" "/lab/$lab" --chdir /lab --clearenv \
    --setenv PATH /usr/bin:/bin --setenv LC_ALL C --setenv HOME /tmp --setenv TMPDIR /tmp \
    -- /bin/bash "/lab/$lab/executar.sh" --isolado "$@"
fi
shift
[[ "$PWD" == /lab ]]
umask 077
ulimit -c 0
d=$(mktemp -d /tmp/nuvio-grupo.XXXXXXXX)
deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
pkg-config --print-errors --exists "${deps[@]}"
read -r -a sdk <<< "$(pkg-config --cflags "${deps[@]}")"
read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
libs+=(-ldl -pthread -lm -Wl,--gc-sections -fuse-ld=lld -Wl,--error-limit=0 -Wl,--threads=1)
flags=(-std=gnu11 -O2 -g0 -ffunction-sections -fdata-sections -DNV_LINUX_DESKTOP
       -Wno-deprecated-declarations -fno-sanitize=all "${sdk[@]}" -Isrc)
bancada=()
case ${1:---contar} in
  --contar) ;;
  --tempo) bancada=(-DNV_GRUPO_SO_TEMPO) ;;
  --referencia) bancada=(-DNV_CUSTO_REFERENCIA) ;;
  *) echo "Use --contar, --tempo ou --referencia" >&2; exit 2 ;;
esac
while IFS= read -r modulo; do
  [[ $modulo =~ ^src/[a-zA-Z0-9_]+\.c$ ]]
  cc "${flags[@]}" -c "$modulo" -o "$d/${modulo##*/}.o"
done <"$lab/objetos-o2.txt"
cc "${flags[@]}" -c src/fontepref.c -o "$d/fontepref.o"
printf 'lg,modo,total,indice,consultas,cpu_ns\n'
for lg in 0 1; do
  cc "${flags[@]}" "${bancada[@]}" -DNV_STREAMS_LG="$lg" tests/play_grupo_custo.c "$d"/*.o \
    -o "$d/ensaio" "${libs[@]}"
  mkdir "$d/p$lg"
  HOME="$d/p$lg" NUVIO_DADOS="$d/p$lg" "$d/ensaio" |
    awk '/^GRUPO,/ { sub(/^GRUPO,/, ""); print; n++ } END { if (n != 16) exit 1 }'
done
