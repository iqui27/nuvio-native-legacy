#!/usr/bin/env bash
# Aplique somente dentro da cópia descartável no espaço de nomes privado.
set -euo pipefail
cd "$(dirname "$0")/../../../.."
lab=tools/play-lab/retomada-qualidade
if [[ "${1:-}" != --isolado ]]; then
  [[ ${LAB_TEMPORARIA:-0} == 1 ]] || { echo "Experimento desligado" >&2; exit 2; }
  exec bwrap --die-with-parent --unshare-net --unshare-pid \
    --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin \
    --ro-bind-try /lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
    --dev /dev --proc /proc --tmpfs /tmp --ro-bind "$PWD/src" /lab/src \
    --ro-bind "$PWD/tests/play_volta_qualidade.c" /lab/tests/play_volta_qualidade.c \
    --ro-bind "$PWD/tests/fontepref_auto.c" /lab/tests/fontepref_auto.c \
    --ro-bind "$PWD/$lab" "/lab/$lab" --chdir /lab --clearenv \
    --setenv PATH /usr/bin:/bin --setenv LC_ALL C --setenv HOME /tmp --setenv TMPDIR /tmp \
    --setenv NJOBS "${NJOBS:-2}" --setenv REPETICOES "${REPETICOES:-1}" \
    -- /bin/bash "/lab/$lab/temporaria/executar.sh" --isolado
fi
[[ "$PWD" == /lab && "$REPETICOES" =~ ^[1-9][0-9]*$ && "$NJOBS" =~ ^[1-9][0-9]*$ ]]
umask 077
ulimit -c 0
dir=$(mktemp -d /tmp/lab-volta.XXXXXXXX)
trap 'rm -rf "$dir"' EXIT
cp -R src tests "$dir/"
lab="$PWD/$lab"
tmp="$lab/temporaria"
cd "$dir"
patch --batch --fuzz=0 -s -p1 < "$tmp/procedencia.patch"
mkdir obj dados
deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
pkg-config --print-errors --exists "${deps[@]}"
read -r -a sdk <<< "$(pkg-config --cflags "${deps[@]}")"
read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
libs+=(-ldl -pthread -lm -Wl,--gc-sections)
flags=(-std=gnu11 -O0 -g0 -Isrc -ffunction-sections -fdata-sections -DNV_LINUX_DESKTOP
       -DNV_LAB_VOLTA -Wno-deprecated-declarations "${sdk[@]}")
printf '%s\0' "${flags[@]}" > flags
printf '%s\n' src/*.c src/dts/*.c | grep -v '^src/main\.c$' | \
  xargs -P "$NJOBS" -n 1 bash -ec '
    mapfile -d "" -t f < flags
    cc "${f[@]}" -c "$1" -o "obj/${1//\//_}.o"
  ' _ 2>log || { grep "error:" log >&2 || tail -50 log >&2; exit 1; }
filme=()
serie=()
for obj in obj/*.o; do
  [[ $obj =~ /src_(app|player)\.c\.o$ ]] || filme+=("$obj")
  [[ $obj == */src_fontepref.c.o ]] || serie+=("$obj")
done
cc "${flags[@]}" -DVOLTA_PLAYER -c tests/play_volta_qualidade.c -o player.o
cc "${flags[@]}" tests/play_volta_qualidade.c player.o "${filme[@]}" -o controle "${libs[@]}"
cc "${flags[@]}" "$tmp/roteador.c" player.o "${filme[@]}" -o filme "${libs[@]}"
cc "${flags[@]}" tests/fontepref_auto.c "${serie[@]}" -o serie "${libs[@]}"
NUVIO_DADOS="$dir/dados" ./serie > serie.log || { cat serie.log >&2; exit 1; }
tail -1 serie.log >&2
python3 -B "$lab/simular.py" ./controle > controle.csv
cmp controle.csv "$lab/resultados.csv"
for ((i=1; i<=REPETICOES; i++)); do
  python3 -B "$tmp/casos.py" ./filme > rodada.csv
  if [[ $i == 1 ]]; then cp rodada.csv base.csv; else cmp base.csv rodada.csv; fi
done
cat base.csv
