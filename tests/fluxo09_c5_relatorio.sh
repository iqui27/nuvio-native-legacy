#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."

saida=$(realpath -e "${1:?informe o diretório de saída}")
work=$(mktemp -d /tmp/fluxo09-c5-relatorio.XXXXXX)
servidor=''
xvfb=''
limpar() {
  for processo in "$servidor" "$xvfb"; do
    if [[ -n $processo ]]; then kill "$processo" 2>/dev/null || true; wait "$processo" 2>/dev/null || true; fi
  done
  rm -rf "$work"
}
trap limpar EXIT
ulimit -c 0
export CCACHE_DISABLE=1 LIBGL_ALWAYS_SOFTWARE=1 SDL_VIDEODRIVER=x11 SDL_AUDIODRIVER=dummy LP_NUM_THREADS=4
export NUVIO_SHOT_VIDRO_FOSCO=1 NUVIO_SHOT_VIDRO_QUAL=2
export NUVIO_DADOS="$work/dados"
export FLUXO09_REFS="${2:?informe os arquivos de referência}"
Xvfb -displayfd 3 -nolisten tcp -screen 0 1920x1080x24 3>"$work/display" &
xvfb=$!
for _ in $(seq 100); do
  [[ ! -s $work/display ]] || break
  sleep .05
done
test -s "$work/display"
export DISPLAY=":$(cat "$work/display")"
mkdir -p "$NUVIO_DADOS" "$work/obj" "$work/antes"

read -ra cflags <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
read -ra libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
flags=(-O0 -Isrc -Itests -I"$work" -DNV_LINUX_DESKTOP -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO
       -DRESOLVER_TESTE -Wno-deprecated-declarations -Wno-macro-redefined
       "${cflags[@]}")
printf '%s\0' "${flags[@]}" > "$work/flags"
export work
find src -maxdepth 1 -name '*.c' ! -name main.c -print0 > "$work/fontes"
find src/dts -maxdepth 1 -name '*.c' -print0 >> "$work/fontes"
xargs -0 -P "${FLUXO09_JOBS:-8}" -n 1 bash -c '
  mapfile -d "" -t argumentos < "$work/flags"
  cc "${argumentos[@]}" -c "$1" -o "$work/obj/${1//\//_}.o"
' bash < "$work/fontes"

python3 -B tests/fluxo09_c5_relatorio_mock.py "$work/porta" &
servidor=$!
for _ in $(seq 100); do
  [[ ! -s $work/porta ]] || break
  sleep .05
done
test -s "$work/porta"
base="http://127.0.0.1:$(cat "$work/porta")"

python3 - "${3:-$saida/i18n.json}" "$work/fluxo09_c5_idioma.h" <<'PY_I18N'
import json
import sys
from pathlib import Path

origem, destino = map(Path, sys.argv[1:])
traducoes = json.loads(origem.read_text()) if origem.is_file() else {}
with destino.open('w') as arquivo:
    for chave, idiomas in traducoes.items():
        campos = [chave, idiomas['en'], idiomas['es']]
        print('  {' + ', '.join(json.dumps(texto, ensure_ascii=False) for texto in campos) + '},', file=arquivo)
PY_I18N

linkar() {
  cc "${flags[@]}" "$@" tests/fluxo09_c5_relatorio.c "${objetos[@]}" \
    -Wl,--wrap=ajustes_animacoes_reduzidas -Wl,--wrap=ajustes_idioma -Wl,--wrap=i18n \
    -Wl,--wrap=perfis_item_ativo -Wl,--wrap=player_ultimo_titulo -Wl,--wrap=time \
    "${libs[@]}" -lz -pthread -lm -ldl
}
objcopy --weaken-symbol=avisos_registro_cabecalhos --weaken-symbol=avisos_enviar_registro_atual "$work/obj/src_avisos.c.o"
objcopy --weaken-symbol=rede_saude_offline "$work/obj/src_redesaude.c.o"
objetos=("$work/obj/"*.o)
linkar -o "$work/relatorio"
"$work/relatorio" "$saida" "$base"

# B17 antes usa o arquivo de produção original e a mesma entrada por D-pad.
for modulo in farolenvioui farolconsentui; do
  git -c safe.directory="$PWD" show "cb5a6136:src/$modulo.c" > "$work/antes/$modulo.c"
  cc "${flags[@]}" -c "$work/antes/$modulo.c" -o "$work/obj/src_$modulo.c.o"
done
linkar -DFLUXO09_BASELINE -o "$work/relatorio-antes"
"$work/relatorio-antes" "$saida" "$base"
