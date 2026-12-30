#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-troca-fonte.XXXXXX")
trap 'rm -rf "$dir"' EXIT

flags=(-std=gnu11 -O1 -g -Isrc -pthread -Wall -Wextra -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -I/usr/local/include/SDL2)
  linker=(-Wl,-dead_strip)
else
  flags+=(-DNV_LINUX_DESKTOP)
  linker=(-Wl,--gc-sections -lm)
fi
if command -v pkg-config >/dev/null && pkg-config --exists sdl2; then
  sdk=$(pkg-config --cflags sdl2)
  if [ -n "$sdk" ]; then
    read -r -a sdkflags <<< "$sdk"
    flags+=("${sdkflags[@]}")
  fi
fi
if [ "${SANITIZE:-0}" = 1 ]; then
  flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
fi
cc "${flags[@]}" tests/troca_fonte.c src/fontesmortas.c src/fontefalha.c src/fontefiltro.c \
  src/linguas.c src/stream_parse.c src/cachemarca.c src/dobra.c src/js.c src/badges.c \
  src/streamfit.c src/naovideo.c src/fontenota.c src/vazao.c src/inicio.c src/fonteauto.c \
  "${linker[@]}" -o "$dir/teste"

# Dois conjuntos de 12 listas x 2 rotas x 2 respostas e oito filas de
# quatro fontes x 2 rotas x 2 motivos. Um processo por caso isola o histórico.
falhou=0
for ((id=0; id<128; id++)); do
  if ! "$dir/teste" "$id" >> "$dir/log"; then
    echo "Falha na combinação $id" >&2
    falhou=1
  fi
done
if ((falhou)); then exit 1; fi

# DETALHAR=1 publica somente as colunas dos testes com dados sintéticos.
# Destino -1 significa fila esgotada. Nunca contar uma recusa como sucesso.
awk -v detalhes="${DETALHAR:-0}" '
  $1 == "CASO" {
    if (NF != 13 || $2 != n || $8 != (n < 48 ? "original" : "declarada") ||
        $6 !~ /^(15000|30000|60000)$/ || ($12 < 0 ? $7 != -1 : $7 != 0 && $7 != 1) || ($6 == 15000 && $7 > 0)) { ruim = 1; exit }
    n++
    if (detalhes == 1) print
    if ($6 == 15000) curtos[$8]++
    if ($12 < 0) esgotadas[$8]++
    if ($13 != -2) reconsultas++
    if ($13 >= 0) reservas++
    if ($7 > 0) perdas[$8]++
  }
  $1 == "FILA" {
    if (NF != 8 || $2 != 96 + filas || $6 != 2 ||
        ($5 == "curta" && ($7 != 3 || $8 != 0))) { ruim = 1; exit }
    filas++
    if (detalhes == 1) print
    if ($7 == 2) recuperadas++
  }
  END {
    printf "troca_fonte: %d casos, %d/%d prazos curtos, %d/%d sem destino, %d/%d com qualidade menor após erro real (original/declarada)\n", n, curtos["original"], curtos["declarada"], esgotadas["original"], esgotadas["declarada"], perdas["original"], perdas["declarada"]
    printf "troca_fonte: %d filas, %d recuperações de metadados incertos após erro real\n", filas, recuperadas
    printf "troca_fonte: %d pedidos curtos sem destino, %d reservas disponíveis após erro real\n", reconsultas, reservas
    if (ruim || n != 96 || filas != 32 || recuperadas != 8 ||
        reconsultas != 14 || reservas != 14 ||
        # Só as listas em que a única saída era menor. Nenhuma no prazo curto.
        perdas["original"] != 18 || perdas["declarada"] != 10 ||
        curtos["original"] || curtos["declarada"] != 32 ||
        esgotadas["original"] || esgotadas["declarada"] != 14) exit 1
  }' "$dir/log"
