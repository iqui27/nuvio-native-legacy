#!/bin/bash
# OSD novo da TV, desenhado pelo player de verdade: cinco grupos de botoes,
# foco em cada botao, tres veus, Vidro e Solido. Fora da suite (*_shot.sh).
#   bash tests/player_osd_novo_shot.sh <dir>
# Compila por objeto (rapido na segunda vez) em $NV_OBJ.
set -eu
cd "$(dirname "$0")/.."
obj="${NV_OBJ:-${TMPDIR:-/tmp}/nv-osd-obj}"; mkdir -p "$obj" "$1"
export F="-O1 -w -DNV_SHOT_HOOKS -DNV_PLAYER_DEBUG -DNV_LINUX_DESKTOP -Isrc $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)" O="$obj"
printf '%s\n' src/*.c src/dts/*.c | grep -v -e '^src/main.c$' -e '^src/player.c$' -e '^src/pausao.c$' | xargs -P "$(nproc)" -I{} bash -c '
  o="$O/$(echo {} | tr / _).o"; if [ ! -f "$o" ] || [ {} -nt "$o" ] || [ -n "$(find src -name "*.h" -newer "$o" -print -quit)" ]; then cc $F -c {} -o "$o"; fi'
rm -f "$obj/src_pausao.c.o"; cc $F -c tests/player_osd_novo_pausa.c -o "$obj/pausa.o" & cc $F -c tests/player_osd_novo_shot.c -o "$obj/teste.o"; wait
cc "$obj"/*.o -o "$obj/shot" $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm
rm -rf "$obj/dados"; mkdir -p "$obj/dados"
NUVIO_SHOT_VIDRO="${VIDRO:-0}" NUVIO_DADOS="$obj/dados" NUVIO_TESTE_DIR="$obj/dados" xvfb-run -a -s "-screen 0 1920x1080x24" "$obj/shot" "$1"
