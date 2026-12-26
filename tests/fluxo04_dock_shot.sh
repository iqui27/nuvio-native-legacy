#!/usr/bin/env bash
# Capturas da Dock contra as pranchas D1 a D8 do Fluxo 04 (ver o .c).
# Nao entra na suite: precisa de olho humano para comparar com a prancha.
#
#   bash tests/fluxo04_dock_shot.sh <saida> <artes> [id...]
#
# <artes> = pasta com os posters, heros e avatares das pranchas; sem os ids,
# captura todas. Roda na imagem nuvio-build:2.1 (Mesa + xvfb), sem rede.
# JOBS limita a compilacao (padrao 4).
set -euo pipefail
cd "$(dirname "$0")/.."
repo=$PWD
saida=${1:?uso: $0 <saida> <artes> [id...]}; artes=${2:?falta a pasta das artes}; shift 2
mkdir -p "$saida"; saida=$(cd "$saida" && pwd); artes=$(cd "$artes" && pwd)
docker run --rm --init --network none -v "$repo:/work:ro" -v "$saida:/saida" -v "$artes:/artes:ro" \
  -e JOBS="${JOBS:-4}" -e IDS="$*" -w /work nuvio-build:2.1 bash -euc '
    unset SDL_VIDEODRIVER; ulimit -c 0
    export NUVIO_DADOS=/tmp/dados FL="-O1 -w -std=gnu11 -Isrc -Itests -DGL_UNPACK_ROW_LENGTH=0x0CF2 \
      -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DRESOLVER_TESTE -DNV_SHOT_HOOKS -DNV_SOCIALVIS_DEMO \
      -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
    mkdir -p "$NUVIO_DADOS" /tmp/obj
    # salvospainel.c e avisos.c entram por inclusao no teste.
    ls src/*.c src/dts/*.c | grep -vE "/(main|salvospainel|avisos)\.c$" |
      xargs -P "$JOBS" -I{} sh -c "cc $FL -c {} -o /tmp/obj/\$(echo {} | tr / _).o"
    cc $FL tests/fluxo04_dock_shot.c tests/fluxo04_dock_avisos.c /tmp/obj/*.o -o /tmp/dockshot \
      $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2) -lz -pthread -lm -ldl
    xvfb-run -a -s "-screen 0 1920x1080x24" /tmp/dockshot /saida /artes $IDS'
