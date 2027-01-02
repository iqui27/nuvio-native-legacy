#!/bin/bash
# ?profile=N no deep link com o app.c e o seletor de verdade (#1659).
#
#   bash tests/deeplink_perfil.sh        (SANITIZE=1 para ASan/UBSan)
set -euo pipefail
cd "$(dirname "$0")/.."
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-deeplink-perfil-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
if [ "$(uname)" = Darwin ]; then
  cflags="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  cflags="$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  # shellcheck disable=SC2207
  libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf zlib) -lm -lpthread -ldl -lGLESv2 -lEGL -lcurl)
fi
flags=""
if [ "${SANITIZE:-0}" = 1 ]; then flags="-fsanitize=address,undefined -fno-omit-frame-pointer"; fi
# app.c e perfis.c entram pelos dois .c do teste. Um objeto por fonte, em paralelo.
for source in src/*.c src/dts/*.c tests/deeplink_perfil.c tests/deeplink_perfil_conta.c; do
  case "$source" in src/main.c|src/app.c|src/perfis.c) continue;; esac
  echo "$source"
done | CFLAGS_T="$flags $cflags -Isrc -O1 -g -w" OUT="$tmp" xargs -P "$(getconf _NPROCESSORS_ONLN)" -I{} \
  sh -c 'cc $CFLAGS_T -c {} -o "$OUT/$(echo {} | tr / _).o"'
cc $flags "$tmp"/*.o -o "$tmp/teste" "${libs[@]}"
mkdir -p "$tmp/dados"
# Sessao de mentira (JWT sem assinatura valida): o teste nao fala com a rede.
printf 'eyJhbGciOiJub25lIn0.eyJzdWIiOiJ0ZXN0ZSJ9.x\nx\n0\n' > "$tmp/dados/sessao.txt"
NUVIO_DADOS="$tmp/dados" "$tmp/teste"
echo "deeplink perfil: tudo ok"
