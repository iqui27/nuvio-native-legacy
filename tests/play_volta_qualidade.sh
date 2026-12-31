#!/usr/bin/env bash
# Linux, sem aparelho. Somente a interface local é visível aos processos.
set -euo pipefail
cd "$(dirname "$0")/.."
lab=tools/play-lab/retomada-qualidade
if [[ "${1:-}" != --isolado ]]; then
  exec bwrap --die-with-parent --unshare-net --unshare-pid \
    --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin \
    --ro-bind-try /lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
    --dev /dev --proc /proc --tmpfs /tmp --ro-bind "$PWD/src" /lab/src \
    --ro-bind "$PWD/tests/fontepref_auto.c" /lab/tests/fontepref_auto.c \
    --ro-bind "$PWD/tests/play_volta_qualidade.c" /lab/tests/play_volta_qualidade.c \
    --ro-bind "$PWD/tests/play_volta_qualidade.sh" /lab/tests/play_volta_qualidade.sh \
    --ro-bind "$PWD/$lab/simular.py" "/lab/$lab/simular.py" \
    --chdir /lab --clearenv --setenv PATH /usr/bin:/bin --setenv LC_ALL C \
    --setenv HOME /tmp --setenv TMPDIR /tmp --setenv NJOBS "${NJOBS:-2}" \
    --setenv REPETICOES "${REPETICOES:-1}" \
    -- /bin/bash /lab/tests/play_volta_qualidade.sh --isolado
fi
umask 077
ulimit -c 0
[[ "$REPETICOES" =~ ^[1-9][0-9]*$ && "$NJOBS" =~ ^[1-9][0-9]*$ ]]
dir=$(mktemp -d /tmp/volta-qualidade.XXXXXXXX)
trap 'rm -rf "$dir"' EXIT
mkdir "$dir/obj" "$dir/dados"
deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
pkg-config --print-errors --exists "${deps[@]}"
read -r -a sdk <<< "$(pkg-config --cflags "${deps[@]}")"
read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
libs+=(-ldl -pthread -lm -Wl,--gc-sections)
flags=(-std=gnu11 -O0 -g0 -Isrc -ffunction-sections -fdata-sections -DNV_LINUX_DESKTOP
       -Wno-deprecated-declarations "${sdk[@]}")
printf '%s\0' "${flags[@]}" > "$dir/flags"

# Compartilha o custo de compilar o app entre o caso de filme e o teste
# existente de séries. Cada fonte incluída pela fixture sai da respectiva lista.
printf '%s\n' src/*.c src/dts/*.c | grep -v '^src/main\.c$' | \
  xargs -P "$NJOBS" -n 1 bash -ec '
    mapfile -d "" -t f < "$1/flags"
    cc "${f[@]}" -c "$2" -o "$1/obj/${2//\//_}.o"
  ' _ "$dir" 2>"$dir/log" || { tail -80 "$dir/log" >&2; exit 1; }
filme=()
serie=()
for obj in "$dir"/obj/*.o; do
  [[ $obj =~ /src_(app|player)\.c\.o$ ]] || filme+=("$obj")
  [[ $obj == */src_fontepref.c.o ]] || serie+=("$obj")
done
cc "${flags[@]}" -DVOLTA_PLAYER -c tests/play_volta_qualidade.c -o "$dir/player.o"
cc "${flags[@]}" tests/play_volta_qualidade.c "$dir/player.o" "${filme[@]}" -o "$dir/filme" "${libs[@]}"
cc "${flags[@]}" tests/fontepref_auto.c "${serie[@]}" -o "$dir/serie" "${libs[@]}"
NUVIO_DADOS="$dir/dados" "$dir/serie" > "$dir/serie.log" || { cat "$dir/serie.log" >&2; exit 1; }
tail -1 "$dir/serie.log" >&2
for ((i=1; i<=REPETICOES; i++)); do
  python3 "$lab/simular.py" "$dir/filme" > "$dir/rodada.csv"
  if [[ $i == 1 ]]; then cp "$dir/rodada.csv" "$dir/base.csv"
  else cmp "$dir/base.csv" "$dir/rodada.csv"; fi
done
cat "$dir/base.csv"
