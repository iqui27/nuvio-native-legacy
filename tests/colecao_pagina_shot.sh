#!/usr/bin/env bash
# CAPTURA DA PAGINA DA COLECAO (src/colecaopag.inc), sem rede.
# Uso: tests/colecao_pagina_shot.sh <artes> <saida> <objs> [cena ...]
#   <artes>: pasta com <slug>.jpg, <slug>-h.jpg, <slug>-logo.png (fixtures)
#   <objs>:  pasta persistente; so recompila o que mudou.
set -euo pipefail
cd "$(dirname "$0")/.."
artes=$(realpath -e "$1"); mkdir -p "$2" "$3"; saida=$(realpath -e "$2"); objs=$(realpath -e "$3"); shift 3
docker run --rm --network none --tmpfs /tmp:rw,exec,mode=1777,size=2g \
  --user "$(id -u):$(id -g)" -e CCACHE_DISABLE=1 -e TZ=America/Sao_Paulo -e CENAS="$*" -e JOBS="${JOBS:-8}" \
  -e NUVIO_SHOT_VIDRO_FOSCO="${CP_FOSCO:-}" \
  -v "$PWD":/repo:ro -v "$artes":/artes:ro -v "$saida":/saida -v "$objs":/objs -w /repo \
  nuvio-build:2.1 bash -euc '
export NUVIO_DADOS=/tmp/dados LIBGL_ALWAYS_SOFTWARE=1 SDL_VIDEODRIVER=x11; mkdir -p /tmp/dados
cat > /tmp/M <<"MK"
CC=clang
PC=sdl2 SDL2_image SDL2_ttf glesv2
F=-O1 -g1 -Isrc -Itests -DNV_LINUX_DESKTOP -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO -DRESOLVER_TESTE -DNV_SHOT_HOOKS -Wno-deprecated-declarations -Wno-macro-redefined $(shell pkg-config --cflags $(PC))
S=$(filter-out src/main.c src/vertudo.c,$(wildcard src/*.c)) $(wildcard src/dts/*.c)
O=$(patsubst %.c,/objs/%.o,$(S))
/objs/pagina: /objs/tests/colecao_pagina_shot.o $(O)
	@$(CC) $^ -o $@ -Wl,--wrap=ajustes_animacoes_reduzidas,--wrap=time,--wrap=SDL_GetTicks $(shell pkg-config --libs $(PC)) -lz -pthread -lm -ldl
/objs/%.o: %.c
	@mkdir -p $(@D); $(CC) $(F) -MMD -c $< -o $@
-include $(shell find /objs -name "*.d")
MK
make -k -s -f /tmp/M -j"$JOBS" /objs/pagina
[ -n "$CENAS" ] || exit 0
printf "%s\n" $CENAS | xargs -P "$JOBS" -I{} bash -c "mkdir -p /tmp/d-{}; NUVIO_DADOS=/tmp/d-{} xvfb-run -a -s \"-screen 0 1920x1080x24\" /objs/pagina /artes /saida {} 2>/saida/{}.log || { echo FALHOU {}; tail -5 /saida/{}.log; }"
'
