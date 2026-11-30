#!/bin/bash
# Regressao do FS 2. Cada invocacao do binario equivale a um reinicio.
# SANITIZE=0 CC=gcc bash tests/farol_sinal_r7.sh volume mede o GCC -O1 puro.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags=()
if [[ ${SANITIZE:-1} != 0 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="detect_leaks=1${ASAN_OPTIONS:+:$ASAN_OPTIONS}"
  export UBSAN_OPTIONS="halt_on_error=1${UBSAN_OPTIONS:+:$UBSAN_OPTIONS}"
else
  flags+=(-DFSIN_TESTE_TEMPO)
fi
"${CC:-gcc}" "${flags[@]}" -Wall -Wextra -O1 -g -DNV_MAPA_PURO \
  -ffunction-sections -fdata-sections -Isrc tests/farol_sinal_r7.c \
  src/simkl.c src/farolgosto.c src/farolficha.c src/farolanel.c src/mapa.c src/js.c \
  -Wl,--gc-sections,--wrap=realloc,--wrap=malloc -no-pie -lpthread -lm -o "$tmp/r7"

run() { "$tmp/r7" "$1" "$tmp/$2"; }
teste() {
  mkdir "$tmp/$1"
  case "$1" in
    estado-truncado)
      run prepara "$1"
      truncate -s -1 "$tmp/$1/farol-sinal-p1.txt"
      run estado-truncado "$1"
      ;;
    estado-truncado-linha)
      run prepara "$1"
      sed -i '2,$d' "$tmp/$1/farol-sinal-p1.txt"
      run estado-truncado-linha "$1"
      ;;
    estado-enomem)
      run prepara "$1"
      run estado-enomem "$1"
      run recupera "$1"
      ;;
    tmdb)
      run tmdb "$1"
      run tmdb-reenvio "$1"
      ;;
    datada)
      run sem-data "$1"
      run datada "$1"
      ;;
    atomica*|kitsu|sd|rodape|legado|indice-opcional|volume|volume-sem-data) run "$1" "$1" ;;
    *) echo "Cenario desconhecido: $1" >&2; return 2 ;;
  esac
}
if (($# == 0)); then
  set -- estado-truncado estado-truncado-linha estado-enomem tmdb kitsu datada \
    atomica atomica-clone atomica-modelo atomica-estado atomica-fichas atomica-despejo atomica-grava \
    indice-opcional sd rodape legado volume volume-sem-data
fi
ret=0
# Cada caso roda em um processo com errexit proprio para registrar todas as falhas.
for caso; do
  set +e
  (set -e; teste "$caso")
  status=$?
  set -e
  if ((status == 0)); then
    echo "PASS $caso"
  else
    echo "FAIL $caso ($status)" >&2
    ret=1
  fi
done
exit "$ret"
