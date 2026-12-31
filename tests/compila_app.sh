#!/usr/bin/env bash
# O app inteiro compila e liga no Linux: todos os src/*.c e src/dts/*.c,
# com main.c, ate o binario. Falha em qualquer erro — implicit-function-declaration
# e erro fatal sempre (foi assim que bibFundo-antes-de-declarar passou pelos
# gates portateis, que compilam so partes, e quebrou a integracao entre merges).
#
#   bash tests/compila_app.sh
set -euo pipefail
cd "$(dirname "$0")/.."
if [ "$(uname -s)" != Linux ]; then
  echo "compila_app: gate do Linux; neste host so a sintaxe e conferida"
fi
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-compila-app.XXXXXX")
trap 'rm -rf "$work"' EXIT
read -r -a nvsdl <<< "$(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf)"
defs=(-DNV_LINUX_DESKTOP -DNV_TRAKT_CLIENT_ID='"chave-de-teste"')
cflags=(-O1 -Isrc -Werror=implicit-function-declaration -Wno-deprecated-declarations -Wno-macro-redefined -w)
compila_um() {
  src="$1"
  obj="$2/$(echo "$src" | tr '/.' '__').o"
  cc -DNV_LINUX_DESKTOP -DNV_TRAKT_CLIENT_ID='"chave-de-teste"' -O1 -Isrc \
    -Werror=implicit-function-declaration -Wno-deprecated-declarations -Wno-macro-redefined -w \
    $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf 2>/dev/null) -c "$src" -o "$obj"
}
export -f compila_um
# Um objeto por arquivo, em paralelo; qualquer erro aborta o lote.
printf '%s\n' src/*.c src/dts/*.c | xargs -P "$(nproc 2>/dev/null || echo 4)" -I{} bash -c 'compila_um "$@"' _ {} "$work"
# E liga de verdade: um simbolo faltando em qualquer combinacao quebra aqui.
cc "$work"/*.o -o "$work/nuvio" -O1 $(pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lz -lGLESv2 -lm -ldl -lpthread
echo "PASS: compila_app ($(ls src/*.c src/dts/*.c | wc -l) fontes compilados e o app ligado)"
