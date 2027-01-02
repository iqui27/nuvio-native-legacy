#!/bin/bash
# Capturas da Agenda da TV (Fluxo 02, AG-01 a AG-11) em Linux, com Xvfb e dados
# sinteticos. Sem conta e sem rede.
#   bash tests/f02_agenda_shot.sh <saida> [objetos ja compilados de src/]
# Nao entra na suite: precisa de GL e de olho humano. Para o solido:
# NUVIO_SHOT_VIDRO=0 NUVIO_SHOT_SUFIXO=-solido.
set -eu
cd "$(dirname "$0")/.."
OUT="${1:?pasta de saida}"; OBJ="${2:-}"
mkdir -p "$OUT"
W=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f02-agenda.XXXXXX")
trap 'rm -rf "$W"' EXIT
FL="-O1 -w -std=gnu11 -Isrc -Itests -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DRESOLVER_TESTE -DNV_SHOT_HOOKS -DNV_SOCIALVIS_DEMO -DNV_LINUX_DESKTOP -DGL_UNPACK_ROW_LENGTH=0x0CF2 $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
if [ -z "$OBJ" ]; then
  OBJ="$W/obj"; mkdir -p "$OBJ"
  export FL OBJ
  ls src/*.c src/dts/*.c | grep -v '/main\.c$' | xargs -P "${JOBS:-3}" -I{} sh -c 'cc $FL -c "{}" -o "$OBJ/$(echo "{}" | tr / _).o"'
fi
cc $FL tests/f02_agenda_shot.c "$OBJ"/*.o -o "$W/t" $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2) -lz -pthread -lm -ldl
mkdir -p "$W/dados"
export NUVIO_DADOS="$W/dados"
export NUVIO_SHOT_VIDRO_FOSCO="${NUVIO_SHOT_VIDRO_FOSCO-1}"
export LP_NUM_THREADS="${LP_NUM_THREADS:-3}"
unset SDL_VIDEODRIVER || true
# O relogio da ilha marca 20:14 como nas pranchas: so o fuso do processo muda.
D=$(( (20 * 60 + 14) - (10#$(date -u +%H) * 60 + 10#$(date -u +%M)) ))
if [ "$D" -ge 0 ]; then export TZ="AGE-$((D / 60)):$((D % 60))"; else D=$((-D)); export TZ="AGE+$((D / 60)):$((D % 60))"; fi
xvfb-run -a -s "-screen 0 1920x1080x24" "$W/t" "$OUT"
