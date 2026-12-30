#!/bin/bash
# Compara o arquivo entregue. Casos antigos podem reproduzir o episódio
# errado ou perder resolução. A conferência da tabela cruza as revisões.
set -euo pipefail
cd "$(dirname "$0")/../../../.."
lab=tools/play-lab/proximo-episodio/resolucao
if [[ ${1:-} != --isolado ]]; then
  [[ $# == 0 || ( $# == 1 && ( $1 == --extras || $1 == --sem-id ) ) ]]
  exec bwrap --die-with-parent --unshare-net --unshare-pid --unshare-ipc \
    --ro-bind /usr /usr --ro-bind /lib /lib --ro-bind /bin /bin \
    --ro-bind-try /lib64 /lib64 --ro-bind-try /etc/alternatives /etc/alternatives \
    --dev /dev --proc /proc --tmpfs /tmp --ro-bind "$PWD/src" /lab/src \
    --ro-bind "$PWD/$lab/roteador.c" "/lab/$lab/roteador.c" \
    --ro-bind "$PWD/$lab/rodar.sh" "/lab/$lab/rodar.sh" \
    --chdir /lab --clearenv --setenv PATH /usr/bin:/bin --setenv LC_ALL C \
    --setenv HOME /tmp --setenv TMPDIR /tmp -- /bin/bash "/lab/$lab/rodar.sh" --isolado "$@"
fi
shift
umask 077
ulimit -c 0
python3 -B -c 'import socket,sys;sys.exit({n for _,n in socket.if_nameindex()} != {"lo"})'
dir=$(mktemp -d /tmp/nuvio-resolucao.XXXXXXXX)
trap 'rm -rf "$dir"' EXIT
if [[ ${1:-} == --rodar ]]; then
  bin=${2:?}  # binário já compilado no namespace isolado
  shift 2
else
  bin="$dir/roteador"
  deps=(sdl2 SDL2_image SDL2_ttf glesv2 zlib)
  pkg-config --print-errors --exists "${deps[@]}"
  read -r -a sdk <<< "$(pkg-config --cflags "${deps[@]}")"
  read -r -a libs <<< "$(pkg-config --libs "${deps[@]}")"
  flags=(-std=gnu11 -O0 -g0 -DNV_LINUX_DESKTOP -Isrc -Wno-deprecated-declarations "${sdk[@]}")
  for f in src/*.c src/dts/*.c; do
    op=()
    case "$f" in
      src/main.c|src/app.c) continue ;;
      src/streams.c) op=(-Ddebrid_resolver_cache=nextCache -Ddebrid_resolver_servico_cache=nextServico) ;;
      src/player.c) op=(-Dvideo_tocar=nextVideo) ;;
    esac
    cc "${flags[@]}" "${op[@]}" -c "$f" -o "$dir/${f//\//_}.o" 2>"$dir/cc.log" ||
      { tail -40 "$dir/cc.log" >&2; exit 1; }
  done
  cc "${flags[@]}" "$lab/roteador.c" "$dir"/*.o -o "$bin" "${libs[@]}" -pthread -lm -ldl
fi
n=0
rodada() {
  local modo=$1 prefixo=ROTA
  local -a extras=() alturas=(2160 1080)
  local -a ordens=(ABC ACB BAC BCA CAB CBA BC CB)
  if [[ -n $modo ]];then
    extras=("$modo")
    prefixo=EXTRA
  fi
  if [[ -z $modo || $modo == addon || $modo == sem_id ]];then
    ordens+=(A AB BA B AC CA C)
  else
    alturas=(2160)
  fi
  for altura in "${alturas[@]}"; do
    for ordem in "${ordens[@]}"; do
      for manual in 0 1; do
        for politica in 0 1; do
          for memoria in 0 1; do
            pasta="$dir/$n"
            mkdir "$pasta"
            HOME="$pasta" TMPDIR="$pasta" NUVIO_DADOS="$pasta" \
              timeout 30 "$bin" "$altura" "$ordem" "$manual" "$politica" "$memoria" \
              "${extras[@]}" >"$pasta/saida" 2>&1 || {
                printf 'Erro em %s %s %s %s %s %s\n' "$modo" "$altura" "$ordem" "$manual" "$politica" "$memoria" >&2
                grep -aE 'Assertion |runtime error:' "$pasta/saida" | tail -2 >&2 || true
                exit 1
              }
            [[ $(grep -ac "^$prefixo " "$pasta/saida") == 1 ]]
            grep -a "^$prefixo " "$pasta/saida"
            n=$((n+1))
          done
        done
      done
    done
  done
}
if [[ ${1:-} == --extras ]]; then
  for m in addon estendida cinema igual ingles hdr provedor outro_id outra_chave; do rodada "$m"; done
  [[ $n == 752 ]]
elif [[ ${1:-} == --sem-id ]]; then
  rodada sem_id
  [[ $n == 240 ]]
else
  [[ $# == 0 ]]
  rodada ""
  [[ $n == 240 ]]
fi
echo "TOTAL $n"
