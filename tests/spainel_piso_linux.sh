#!/bin/bash
# O fundo assentado do painel da Dock sai de uma copia da tela: tem de ser a
# mesma imagem do desenho direto, em todas as abas e nos dois materiais. Precisa
# de GL; escreve so em NUVIO_DADOS, uma pasta temporaria.
#   bash tests/spainel_piso.sh        PISO_PPM=/tmp/piso guarda as telas
set -euo pipefail
aqui="$(cd "$(dirname "$0")/.." && pwd)"
raiz="${1:-$aqui}"
cd "$raiz"
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-piso-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  if [ "$source" != src/main.c ]; then sources+=("$source"); fi
done
cc "${sources[@]}" tests/spainel_piso.c -Isrc -o "$tmp/teste" \
  -DNV_TRAKT_CLIENT_ID='"chave-de-teste"' \
  -O1 -g  \
  $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf) -lz -lGL -lm \
  -Wno-deprecated-declarations 
NUVIO_DADOS="$tmp/dados" "$tmp/teste" | grep -vE "^\[(tex|arte|cat|desc|home|salvos|txt|jpeg|t|extras|tex-trace)\]|^(reserva|fonte|catalogo: [0-9]+ (ids|episodios|titulos)|home: )"
