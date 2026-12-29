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

# 12 listas x 2 rotas x 2 respostas. Um processo por caso isola as exclusões e o histórico.
for ((id=0; id<48; id++)); do
  "$dir/teste" "$id" >> "$dir/log" || { echo "Falha na combinação $id" >&2; exit 1; }
done

# A previsão segura permite o prazo curto. A decisão final usa a resposta real.
awk 'BEGIN { n = 0 }
     $1 == "CASO" {
       if (NF != 7 || $2 != n || $7 !~ /^(ok|altura|dv|edicao)$/) { ruim = 1; exit }
       n++
       if ($6 == 15000) {
         curtos++
         if ($7 == "ok") aceitos++
         else if ($7 == "altura") altura++
         else if ($7 == "edicao") edicao++
         else ruim = 1
       } else if ($6 == 30000) normais++
       else if ($6 == 60000) { pesados++; if ($7 == "dv") dv++ }
       else ruim = 1
     }
     END {
       printf "troca_fonte: %d casos, %d normais, %d pesados, %d curtos\n", n, normais, pesados, curtos
       printf "Prazo curto: %d aceitos, %d bloqueados (%d por resolução, %d por edição)\n", aceitos, altura + edicao, altura, edicao
       if (ruim || n != 48 || normais != 22 || pesados != 8 || dv != 2 ||
           curtos != 18 || aceitos != 11 || altura != 5 || edicao != 2) exit 1
     }' "$dir/log"
