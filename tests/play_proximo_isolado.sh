#!/bin/bash
# Linux. A árvore usada pelo teste só vê o loopback, com HOME e dados efêmeros.
set -euo pipefail
cd "$(dirname "$0")/.."
if [[ ${1:-} != --isolado ]]; then
  exec bwrap --die-with-parent --unshare-net --unshare-pid --unshare-ipc \
    --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin \
    --ro-bind-try /lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
    --dev /dev --proc /proc --tmpfs /tmp --ro-bind "$PWD/src" /lab/src \
    --ro-bind "$PWD/tests/app_next_manual.c" /lab/tests/app_next_manual.c \
    --ro-bind "$PWD/tests/play_proximo_isolado.c" /lab/tests/play_proximo_isolado.c \
    --ro-bind "$PWD/tests/play_proximo_isolado.sh" /lab/tests/play_proximo_isolado.sh \
    --chdir /lab --clearenv --setenv PATH /usr/bin:/bin --setenv LC_ALL C \
    --setenv HOME /tmp --setenv TMPDIR /tmp --setenv NJOBS "${NJOBS:-1}" \
    -- /bin/bash /lab/tests/play_proximo_isolado.sh --isolado
fi
shift
umask 077
ulimit -c 0
python3 -B -c 'import socket,sys;sys.exit({name for _,name in socket.if_nameindex()} != {"lo"})'
dir=$(mktemp -d /tmp/nuvio-proximo.XXXXXXXX)
trap 'rm -rf "$dir"' EXIT
if [[ ${1:-} == --rodar ]]; then
  # Também aceita os dois binários prontos dentro do namespace do laboratório.
  controle=${2:?}; matriz=${3:?}
else
  controle="$dir/controle"; matriz="$dir/matriz"
  [[ ${NJOBS:-1} =~ ^[12]$ ]]
  mkdir "$dir/obj"
  deps=(sdl2 SDL2_image SDL2_ttf glesv2 zlib)
  pkg-config --print-errors --exists "${deps[@]}"
  read -r -a sdk <<< "$(pkg-config --cflags "${deps[@]}")"
  read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
  libs+=(-pthread -lm -ldl)
  flags=(-std=gnu11 -O1 -g -Isrc -DNV_LINUX_DESKTOP -Wno-deprecated-declarations "${sdk[@]}")
  printf '%s\0' "${flags[@]}" > "$dir/flags"
  printf '%s\n' src/*.c src/dts/*.c | grep -vE '^src/(app|main|streams|player)\.c$' | \
    xargs -P "${NJOBS:-1}" -n 1 bash -ec '
      mapfile -d "" -t flags < "$1/flags"
      cc "${flags[@]}" -c "$2" -o "$1/obj/${2//\//_}.o"
    ' _ "$dir" 2>"$dir/cc.log" || { tail -60 "$dir/cc.log" >&2; exit 1; }
  cc "${flags[@]}" -Ddebrid_resolver_cache=nextCache -Ddebrid_resolver_servico_cache=nextServico \
    -c src/streams.c -o "$dir/obj/streams.o"
  cc "${flags[@]}" -Dvideo_tocar=nextVideo -c src/player.c -o "$dir/obj/player.o"
  cc "${flags[@]}" -DPROXIMO_ORIGINAL tests/play_proximo_isolado.c "$dir/obj"/*.o -o "$controle" "${libs[@]}"
  cc "${flags[@]}" tests/play_proximo_isolado.c "$dir/obj"/*.o -o "$matriz" "${libs[@]}"
fi

n=0
falhas=0
rodar() {
  local bin=$1 pasta="$dir/dados-$n" codigo=0
  shift
  mkdir "$pasta"
  HOME="$pasta" NUVIO_DADOS="$pasta" TMPDIR="$pasta" timeout 30 "$bin" "$@" > "$pasta/saida" 2>&1 || codigo=$?
  grep -E '^(PROX |PASS|FAIL)' "$pasta/saida" || true
  if [[ $codigo != 0 ]]; then
    echo "Falhou $* ($codigo)" >&2
    grep -E 'Assertion |assertion |runtime error:' "$pasta/saida" | tail -3 >&2 || true
    falhas=$((falhas+1))
  fi
  n=$((n+1))
}
rodar "$controle"
for manual in 0 1; do
  for gravada in 0 1; do
    for politica in 0 1; do
      # Todos os subconjuntos não vazios e as ordens possíveis em E1–E3.
      for prioridade in 0 3; do
        for ordem in 1 2 3 12 21 13 31 23 32 123 132 213 231 312 321; do
          rodar "$matriz" proximo "$manual" "$gravada" "$ordem" "$politica" "$prioridade"
        done
      done
      for caso in continuar retomar tardio; do
        rodar "$matriz" "$caso" "$manual" "$gravada" 132 "$politica" 0
      done
    done
    for caso in perfil sessao fim; do
      rodar "$matriz" "$caso" "$manual" "$gravada" 2 0 0
    done
  done
done
printf 'PROX total %d falhas %d\n' "$n" "$falhas"
[[ $falhas == 0 ]]
