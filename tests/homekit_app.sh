#!/bin/bash
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-homekit-app.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  cflags=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2)
  strip=-Wl,-dead_strip
else
  read -r -a cflags <<< "$(pkg-config --cflags sdl2 glesv2 egl)"
  strip=-Wl,--gc-sections
fi
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
if [ "${SANITIZE_THREAD:-0}" = 1 ]; then flags+=(-fsanitize=thread -fno-omit-frame-pointer); fi
# Interrupt the real file operations in a child process without production hooks.
${CC:-cc} "${flags[@]}" -Drename=testeRenomear -Dremove=testeRemover -Dunlink=testeDesvincular \
  -Dfwrite=testeEscrever src/dados.c \
  -Isrc -Wno-format-truncation -O1 -g -ffunction-sections -fdata-sections "${cflags[@]}" -c -o "$work/dados.o"
${CC:-cc} "${flags[@]}" src/homekitapp.c src/homekit.c src/colfileiras.c src/colecoes.c src/catordem.c \
  src/homefil.c src/fileiras.c "$work/dados.o" src/redeurl.c src/js.c tests/homekit_app.c \
  -Isrc -Wno-format-truncation -O1 -g -ffunction-sections -fdata-sections "${cflags[@]}" "$strip" -pthread -lm -o "$work/test"
if [ "$#" -eq 0 ]; then
  set -- preferencias id-explicito homonimas ids-pastas ids-pastas-mistos pasta-movida \
    migrar-ids-p1-p2 migrar-ids-p2-p1 migrar-id-compartilhado ambiguas \
    renomear-id-unico renomear-id-empatado gravar gravar-fileiras gravar-fixadas alternar-fixacao reservar-fixadas \
    interromper-reserva interromper-limpeza interromper-publicacao remover-fileiras-bloqueadas \
    concorrer-diario concorrer-diario-tmp concorrer-reservas perfil-lote-fixadas \
    perfil-lote-fixadas-bloqueadas perfil-lote-fileiras perfil-lote-kit capacidade concorrencia download \
    remover-sigkill-reserva remover-sigkill-commit remover-contencao arquivos-independentes \
    progresso-concorrente addon-novo-apos-flush cliente-ilegivel \
    cache-antigo refixar-cache-antigo reimportar-cache-antigo ler-apos-nul kit-corrompido ocultar-fileira-bloqueada \
    ocultar-vistos-bloqueado download-contencao
fi
for caso in "$@"; do
  mkdir "$work/$caso"
  NUVIO_DADOS="$work/$caso" "$work/test" "$caso"
done
