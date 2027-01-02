#!/bin/bash
# "Adiar por 7 dias": prazo, relogio errado, perfil, reabertura, progresso intacto.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-cwadiado-tests"
cc -O1 -g -Wall -Wextra -Isrc -Wno-macro-redefined -Wno-deprecated-declarations src/progresso.c tests/cwadiado.c -o "$out"
"$out"
# O app inteiro menos main.c: a ordem do menu do cartao no montar() de verdade
# (cwadiado_menu.c inclui ctxmenu.c) e a fileira, o foco, o destaque e as copias
# do ponto (cwadiado_home.c inclui home.c). cwadiado_portas.c inclui simkl.c: a
# temporada nova do Simkl, o Retomar do Farol e a marcacao de episodio.
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-cwadiado-menu.XXXXXX")
trap 'rm -rf "$work"' EXIT
mkdir -p "$work/dados" "$work/dados2" "$work/dados3"
flags=(-O1 -DNV_SHOT_HOOKS -std=gnu11 -ffunction-sections -fdata-sections -Isrc -pthread -DNV_TRAKT_CLIENT_ID='"chave-de-teste"' -w)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -L/opt/homebrew/lib)
  libs=(-lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL -Wl,-dead_strip)
  jobs=6
else
  deps=(sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)
  read -r -a dep_cflags <<< "$(pkg-config --cflags "${deps[@]}")"
  read -r -a dep_libs <<< "$(pkg-config --libs "${deps[@]}")"
  flags+=(-DNV_LINUX_DESKTOP "${dep_cflags[@]}")
  libs=("${dep_libs[@]}" -ldl -lm -Wl,--gc-sections)
  jobs=6
fi
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c) continue;; esac
  echo "$f"
done | xargs -P "$jobs" -I{} sh -c 'f=$1; o=$2/$(echo "$f" | tr / _).o; shift 2; cc "$@" -c "$f" -o "$o"' _ {} "$work" "${flags[@]}"
for t in menu:ctxmenu home:home portas:simkl; do
  objs=()
  for o in "$work"/*.o; do [ "${o##*/}" = "src_${t#*:}.c.o" ] || objs+=("$o"); done
  cc "${flags[@]}" "tests/cwadiado_${t%:*}.c" "${objs[@]}" "${libs[@]}" -o "$work/${t%:*}"
done
NUVIO_DADOS="$work/dados" "$work/menu"
NUVIO_DADOS="$work/dados2" "$work/home"
NUVIO_DADOS="$work/dados3" "$work/portas"
