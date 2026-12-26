#!/bin/sh
# Fluxo 07 · motor de movimento + Celebracao. S0 = normal; SANITIZE=1 = ASan/UBSan (S1).
# Uso: TMPDIR=/dev/shm/tmp-f07-a CC=clang sh tests/f07_polido_anim.sh   (SANITIZE=1 para S1)
set -eu

RAIZ=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
cd "$RAIZ"

CC=${CC:-cc}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-f07-polido-anim.XXXXXX")
trap 'rm -rf "$TMP"' EXIT

SAN=""
if [ "${SANITIZE:-0}" = "1" ]; then
  SAN="-fsanitize=address,undefined -fno-sanitize-recover=undefined -g -O1"
fi

# Guardas estaticas: o que o teste de unidade nao alcanca (fontes de producao).
grep -q "anim_mola(doorFocoMola" src/perfil.c && grep -q "NV_MOLA_FOCO" src/perfil.c || { echo "perfil.c: foco sem anim_mola(NV_MOLA_FOCO)"; exit 1; }
grep -q "NV_MOTION_VEIL_K" src/perfil.c || { echo "perfil.c: entrada sem NV_MOTION_VEIL_K"; exit 1; }
grep -q "anim_mola2_reduzida(&S.diasScrollV" src/diarioui.c && grep -q "NV_MOLA2_SCROLL" src/diarioui.c || { echo "diarioui.c: diasScroll sem anim_mola2"; exit 1; }
if grep -n "dt \* spd" src/perfil.c src/diarioui.c; then echo "Euler linear manual restante"; exit 1; fi
grep -q "f07_t11_dx" src/perfilsel.c || { echo "perfilsel.c: T11 sem f07_t11_dx"; exit 1; }
grep -q "foco_vivo(sv, i" src/plrui.c || { echo "plrui.c: chip do segmentado sem foco_vivo (acende no lugar)"; exit 1; }
grep -q "travaui_transicao_ativa" src/app.c && grep -q "travaui_pediu_pessoas" src/app.c && grep -q "travaui_cobre_ilha" src/app.c || { echo "app.c: ganchos travaui ausentes"; exit 1; }
if grep -n "gfx_anel_fora" src/grupoui.c; then echo "grupoui.c: anel de foco legado"; exit 1; fi
grep -q "pthread_create(&celTarefaTid, NULL, celTarefaFio" src/app.c || { echo "app.c: gatilho de 95% fora da thread"; exit 1; }
if grep -n -E "\b(malloc|calloc|realloc|free)\(" src/celebracao.inc; then echo "celebracao.inc nao pode alocar"; exit 1; fi
if grep -n "gfx_anel(sh, raio, 1.0f, 1.0f, 1.0f, 1.0f, 0.16f" src/diarioui.c; then echo "contorno residual no Diario"; exit 1; fi

SDL_FLAGS=$(pkg-config --cflags sdl2 2>/dev/null || sdl2-config --cflags)
case $(uname -s) in
  Darwin) GC=-Wl,-dead_strip ;;
  *) GC=-Wl,--gc-sections ;;
esac
$CC -O1 -Isrc $SDL_FLAGS -std=gnu11 -Wall -Wextra -Werror $SAN -ffunction-sections -fdata-sections \
  tests/f07_polido_anim.c -o "$TMP/f07_polido_anim" "$GC" -lm
"$TMP/f07_polido_anim"
