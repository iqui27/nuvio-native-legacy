#!/usr/bin/env bash
# Uso: tests/fluxo09_c5_colecao.sh /caminho/do/pacote/refs /caminho/colecao
set -euo pipefail
cd "$(dirname "$0")/.."
refs=$(realpath -e "${1:?informe as referências}")
mkdir -p "${2:?informe o diretório de saída}"
saida=$(realpath -e "$2")
docker run --rm --network none --tmpfs /tmp:rw,exec,mode=1777,size=2g \
  --user "$(id -u):$(id -g)" -e CCACHE_DISABLE=1 -e TZ=UTC \
  -v "$PWD":/repo:ro -v "$refs":/refs:ro -v "$saida":/saida -w /repo \
  nuvio-build:2.1 bash -euc '
work=$(mktemp -d /tmp/fluxo09-c5-colecao.XXXXXX)
trap '\''rm -rf "$work"'\'' EXIT
mkdir -p "$work/bin" "$work/obj" "$work/dados" /saida/app /saida/comparativos
ln -s /usr/bin/clang "$work/bin/cc"
export work PATH="$work/bin:$PATH" NUVIO_DADOS="$work/dados" LIBGL_ALWAYS_SOFTWARE=1 SDL_VIDEODRIVER=x11
cc --version | sed -n "1p"
cc --version | sed -n "1p" | grep -Fq "clang version 18.1.3"
read -ra inc <<< "$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
read -ra libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2)"
flags=(-O0 -Isrc -Itests -DNV_LINUX_DESKTOP -DAJUSTES_TESTE -DAVISOS_TESTE_ENVIO
       -DRESOLVER_TESTE -DNV_SHOT_HOOKS -Wno-deprecated-declarations -Wno-macro-redefined "${inc[@]}")
printf "%s\0" "${flags[@]}" > "$work/flags"
find src -maxdepth 1 -name "*.c" ! -name main.c -print0 > "$work/fontes"
find src/dts -maxdepth 1 -name "*.c" -print0 >> "$work/fontes"
xargs -0 -P "${FLUXO09_JOBS:-8}" -n 1 bash -ec '\''
  mapfile -d "" -t args < "$work/flags"
  cc "${args[@]}" -c "$1" -o "$work/obj/${1//\//_}.o"
'\'' bash < "$work/fontes"
wrap=(-Wl,--wrap={ajustes_idioma,ajustes_animacoes_reduzidas,farolsinal_modelo,diario_percorrer,perfis_item_ativo,time})
cc "${flags[@]}" tests/fluxo09_c5_colecao.c "$work/obj/"*.o -o "$work/colecao" "${wrap[@]}" "${libs[@]}" -lz -pthread -lm -ldl
xvfb-run -a -s "-screen 0 1920x1080x24" "$work/colecao" /saida/app /refs/assets
python3 -I tests/fluxo09_c5_colecao_comparar.py /refs /saida
' 2>&1 | tee "$saida/build-capturas.log"
