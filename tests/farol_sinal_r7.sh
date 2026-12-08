#!/bin/bash
# Regressao do estado persistido. Cada invocacao do binario equivale a um reinicio.
# SANITIZE=0 CC=gcc bash tests/farol_sinal_r7.sh volume mede o GCC -O1 puro.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
flags=()
if [[ ${SANITIZE:-1} == thread ]]; then
  flags+=(-fsanitize=thread -fno-omit-frame-pointer)
  export TSAN_OPTIONS="halt_on_error=1${TSAN_OPTIONS:+:$TSAN_OPTIONS}"
elif [[ ${SANITIZE:-1} != 0 ]]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer)
  export ASAN_OPTIONS="detect_leaks=1${ASAN_OPTIONS:+:$ASAN_OPTIONS}"
  export UBSAN_OPTIONS="halt_on_error=1${UBSAN_OPTIONS:+:$UBSAN_OPTIONS}"
else
  flags+=(-DFSIN_TESTE_TEMPO)
fi
"${CC:-gcc}" "${flags[@]}" -Wall -Wextra -O1 -g -DNV_MAPA_PURO \
  -ffunction-sections -fdata-sections -Isrc tests/farol_sinal_r7.c \
  src/simkl.c src/farolgosto.c src/farolficha.c src/farolanel.c src/mapa.c src/js.c \
  -Wl,--gc-sections,--wrap=realloc,--wrap=malloc,--wrap=fopen,--wrap=rename,--wrap=link \
  -no-pie -lpthread -lm -o "$tmp/r7"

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
    fs2-legado)
      run prepara-510 "$1"
      mkdir "$tmp/$1-meta"
      cp "$tmp/$1/"* "$tmp/$1-meta/"
      # A base 6f4de2b1b gravava os creditos sem metadados separados e sem rodape.
      sed -i -e '1s/^FS [23] /FS 2 /' -e '/^[mz] /d' "$tmp/$1/farol-sinal-p1.txt"
      sed -i -e '1s/^FS [23] /FS 2 /' -e '/^z /d' "$tmp/$1-meta/farol-sinal-p1.txt"
      local falhou=0
      run fs2-legado "$1" || falhou=1
      run fs2-legado-meta "$1-meta" || falhou=1
      return "$falhou"
      ;;
    atomica-grava-estado|atomica-grava-fichas)
      run prepara-510 "$1"
      mkdir "$tmp/$1-rename"
      cp "$tmp/$1/"* "$tmp/$1-rename/"
      local falhou=0
      run "$1-diretorio" "$1" && run reinicio-510 "$1" || falhou=1
      run "$1-rename" "$1-rename" && run reinicio-510 "$1-rename" || falhou=1
      return "$falhou"
      ;;
    atomica-concorrente-*)
      run prepara-510 "$1"
      run "$1" "$1"
      if [[ $1 == *-falha ]]; then run reinicio-511 "$1"; else run reinicio-516 "$1"; fi
      ;;
    flush-antigo)
      run prepara-510 "$1"
      run "$1" "$1"
      run reinicio-516 "$1"
      ;;
    calibracao-alias|calibracao-alias-serie)
      local sufixo=${1#calibracao-alias} falhou=0
      run "prepara-510-alias$sufixo" "$1"
      run "$1" "$1" || falhou=1
      run "reinicio-alias$sufixo" "$1" || falhou=1
      return "$falhou"
      ;;
    alias-conflitante)
      run prepara-510 "$1"
      local estado="$tmp/$1/farol-sinal-p1.txt" aliases qtd falhou=0
      cp "$estado" "$estado.valido"
      for aliases in $'a 123 456\na 123 789' 'a 123 123' 'a 0 123' 'a 123 0'; do
        qtd=1
        [[ $aliases != *$'\n'* ]] || qtd=2
        printf 'FS 3 1 1 0 0\no 123\n%s\nz 0 0 0 1 %s 0\n' "$aliases" "$qtd" > "$estado"
        run "$1" "$1" || falhou=1
      done
      mv "$estado.valido" "$estado"
      run reinicio-510 "$1"
      return "$falhou"
      ;;
    backup-fora-trava|backup-destino-alterado)
      run prepara-510 "$1"
      run "$1" "$1"
      run reinicio-510 "$1"
      ;;
    atomica*|kitsu|sd|rodape|rodape-alias|legado|indice-opcional|volume|volume-sem-data|troca-perfil-alias|normalizar-comprimento) run "$1" "$1" ;;
    *) echo "Cenario desconhecido: $1" >&2; return 2 ;;
  esac
}
if (($# == 0)); then
  set -- estado-truncado estado-truncado-linha estado-enomem tmdb kitsu datada \
    atomica atomica-clone atomica-modelo atomica-estado atomica-fichas atomica-despejo atomica-grava \
    indice-opcional sd rodape legado volume volume-sem-data fs2-legado troca-perfil-alias \
    atomica-grava-estado atomica-grava-fichas atomica-concorrente-falha atomica-concorrente-sucesso \
    normalizar-comprimento flush-antigo calibracao-alias calibracao-alias-serie alias-conflitante \
    rodape-alias backup-fora-trava backup-destino-alterado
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
