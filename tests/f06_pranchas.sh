#!/bin/bash
# Capturas do Fluxo 06 (Biblioteca) com os dados das pranchas de 22/12, para
# sobrepor "prancha | app". Dados sinteticos; nenhuma conta, nenhuma rede.
#   ARTE=<pasta com os posteres numerados> SAIDA=<pasta> tests/f06_pranchas.sh [B1-01 B4-06 ...]
# Precisa de um DISPLAY (Xvfb :77 -screen 0 1920x1080x24). SOLIDO=1 e REDUZIDO=1
# trocam o material e o movimento. OBJ guarda os objetos entre uma rodada e outra.
set -euo pipefail
cd "$(dirname "$0")/.."
ARTE=${ARTE:?pasta dos posteres numerados}
SAIDA=${SAIDA:-build/f06-pranchas}
OBJ=${OBJ:-build/f06-pranchas-obj}
mkdir -p "$SAIDA" "$OBJ"
export FLAGS="-O1 -g0 -std=gnu11 -Isrc -Itests -DAJUSTES_TESTE -DNV_SHOT_HOOKS -DNV_LINUX_DESKTOP \
$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)" OBJ
export VAZIOS="NV_SUPABASE_URL NV_SUPABASE_ANON_KEY NV_TV_LOGIN_BASE NV_TRAKT_CLIENT_SECRET NV_SIMKL_CLIENT_ID NV_SIMKL_APP NV_TMDB_API_KEY"
compila() {
  local o="$OBJ/$(tr '/.' '__' <<< "$1").o" d=() v
  for v in $VAZIOS; do d+=("-D$v=\"\""); done
  if [ -s "$o" ] && [ -s "$o.d" ] && [ -z "$(find $(sed 's/^[^:]*://; s/\\$//' "$o.d") -newer "$o" 2>/dev/null | head -1)" ]; then return 0; fi
  ${CC:-cc} -MMD -MF "$o.d" $FLAGS "${d[@]}" -DNV_TRAKT_CLIENT_ID='"chave-shot-f06"' $2 -c "$1" -o "$o"
}
export -f compila
ls src/*.c src/dts/*.c | grep -v -e '^src/main\.c$' -e '^src/biblioteca\.c$' |
  xargs -P "${JOBS:-3}" -I{} bash -c 'compila {} -w'
compila tests/f06_pranchas.c -DNV_J1_SHOT
W=()
for s in trakt_ativo trakt_recusada extras_mdblist_tem_chave ajustes_animacoes_reduzidas time perfis_item_ativo \
  desc_watchlist_estado desc_repetir_silencioso lst_n lst_lista lst_n_fonte lst_n_fixadas desc_genero_opcoes \
  lst_carregando lst_aviso lst_previa lst_pedir lst_pedir_fixadas lst_abrir lst_buscar lst_itens_carregando \
  desc_vertudo_n desc_vertudo_n_bruto desc_vertudo_item desc_vertudo_carregando desc_vertudo_fim desc_vertudo_erro \
  desc_vertudo_revisao desc_vertudo_filtro_desde desc_vertudo_fonte_desde desc_vertudo_mais; do W+=("-Wl,--wrap=$s"); done
${CC:-cc} "$OBJ"/src_*.o "$OBJ"/tests_f06_pranchas_c.o "${W[@]}" \
  $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm -o "$OBJ/pranchas"
dados=$(mktemp -d); trap 'rm -rf "$dados"' EXIT
TZ=UTC HOME="$dados" NUVIO_DADOS="$dados" SDL_AUDIODRIVER=dummy LIBGL_ALWAYS_SOFTWARE=1 \
  "$OBJ/pranchas" "$SAIDA" "$ARTE" "$@"
