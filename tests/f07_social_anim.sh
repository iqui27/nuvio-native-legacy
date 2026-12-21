#!/bin/bash
# Fluxo 07 Trilha B: provas de movimento do Social e Juntos. S0 (-O1 -Werror) e S1 (ASan + UBSan).
#   bash tests/f07_social_anim.sh          # roda S0 e S1
#   SANITIZE=1 bash tests/f07_social_anim.sh   # so S1
# Escreve so em $TMPDIR (use /dev/shm quando / estiver apertado).
set -euo pipefail
cd "$(dirname "$0")/.."
CC="${CC:-clang}"
TMP=$(mktemp -d "${TMPDIR:-/tmp}/nv-f07-anim.XXXXXX")
trap 'rm -rf "$TMP"' EXIT
export TMPDIR="$TMP"

# 0. Contratos de codigo que o teste dinamico nao enxerga (o que o modulo CHAMA).
fail() { echo "f07_social_anim: contrato violado: $1" >&2; exit 1; }
grep -q 'anim_mola2_reduzida(&pScrollV' src/travaui.c      || fail "travaui: rolagem sem mola2"
! grep -q 'anim_mola(pScroll' src/travaui.c               || fail "travaui: rolagem com mola de 1a ordem"
grep -q 'companionui_scroll_passo(&U.gerScrollV' src/companionui.c || fail "companionui: gerScroll sem mola2"
! grep -q 'anim_mola(U.gerScroll' src/companionui.c        || fail "companionui: gerScroll com constante de 2a ordem em 1a ordem"
grep -q 'grupoui_prog_passo(&G.pm' src/grupoui.c           || fail "grupoui: G.prog sem o relogio unico"
! grep -q 'mola_aproximar' src/grupoui.c                   || fail "grupoui: a mola brigando com a rampa voltou"
! grep -q 't21_entrada(G.prog' src/grupoui.c               || fail "grupoui: rampa t21_entrada em G.prog"
# A Sala virou tela Modal21 no Fluxo 09 (500 ms, curva da base); o contrato
# especifico de 320/180 ms do Fluxo 07 foi substituido por essa arquitetura.
grep -q 'NV_C_VEU_PERGUNTA_VIDRO' src/travaui.c && grep -q 'NV_C_VEU_TELA_SOLIDO' src/travaui.c || fail "travaui: veu da Pergunta"
! grep -qE '\.72f|\.60f' <(sed -n '/^void travaui_desenhar/,/^}/p' src/travaui.c) || fail "travaui: veu pesado 72%/60%"
# P-23 do player usa vidro próprio. Só essa função do Fluxo 10 pode usar
# gfx_vidro_folha. Em S-05 o teste dinâmico também conta chamadas ao desenhar.
grep -q 'return gfx_modal_blur_obter();' <(sed -n '/^static GLuint blurFixo(/,/^}/p' src/travaui.c) &&
  grep -q 'blurQuadro = blurFixo();' <(sed -n '/^void travaui_desenhar(/,/^}/p' src/travaui.c) &&
  ! grep -Eq 'gfx_vidro_folha[[:space:]]*\(' <(sed '/^static void desenhaEsperaF10(.*{[[:space:]]*$/,/^}/d' src/travaui.c) ||
  fail "travaui: blur nao e de captura fixa"
grep -q 'gfx_modal_blur_obter' src/companionui.c            || fail "companionui: blur nao e de captura fixa"
! grep -qE 'plrui_kicker|plrui_dicas' src/travaui.c src/companionui.c src/pessoas.c src/grupoui.c src/amigoperfil.c || fail "kicker/barra de dicas legados"

read -r -a SDLF < <(pkg-config --cflags sdl2 2>/dev/null || sdl2-config --cflags)
build_run() { # $1 nome, resto = flags
  local nome="$1"; shift
  "$CC" -std=gnu11 -Isrc "${SDLF[@]}" -g -Wall -Wextra -Werror -Wno-unused-function "$@" \
    tests/f07_social_anim.c src/trava.c src/dados.c src/js.c -lm -o "$TMP/$nome"
  "$TMP/$nome"
}
if [ "${SANITIZE:-0}" != 1 ]; then
  echo "[S0] -O1 -Werror"
  build_run s0 -O1
fi
echo "[S1] ASan + UBSan"
ASAN_OPTIONS="${ASAN_OPTIONS:-detect_leaks=0}" build_run s1 -O1 -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined
echo "f07_social_anim: S0/S1 ok"
