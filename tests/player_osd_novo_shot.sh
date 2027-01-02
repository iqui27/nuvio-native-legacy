#!/bin/bash
# OSD novo da TV, desenhado pelo player de verdade: cinco grupos de botoes,
# foco em cada botao, tres veus, Vidro e Solido. Fora da suite (*_shot.sh).
#   bash tests/player_osd_novo_shot.sh <dir>
# Compila por objeto (rapido na segunda vez) em $NV_OBJ.
# Revela em 1920x1080: esquerda/direita × ao lado/acima, cada foco e fim da serie.
# CENA, LOGO e THUMB aceitam imagens locais. NUVIO_SHOT_IDIOMA usa o indice IDIOMA_*.
# NUVIO_SHOT_TEMA usa selected_theme. NUVIO_SHOT_HDR_UI=1 desliga a redução de brilho.
# VIDRO=1 inclui o material de vidro. O padrao e Solido.
# NUVIO_SHOT_COESAO=1 percorre as folhas, o retorno, a Ilha e os créditos.
# NUVIO_SHOT_RELEASE=1 retira as variações de depuração. NUVIO_SHOT_CAPS é a
# pasta opcional com sev-cap1.jpg a sev-cap6.jpg do estudo para os episódios.
# NUVIO_SHOT_VIDEO=/caminho/novo.mp4 grava o percurso do controle com FFmpeg.
# Com <dir> --nav21, testa as setas nas oito fileiras de filmes e séries.
# Com <dir> --menus, percorre as 12 folhas do Fluxo 11 com dados locais.
# Com <dir> --outro-corte, confere e fotografa a pergunta do outro corte.
# NUVIO_SHOT_CREDITOS aceita uma imagem para o fundo da avaliação.
set -eu
cd "$(dirname "$0")/.."
if [ "${2:-}" = --menus ]; then
  export NUVIO_SHOT_COESAO=1 NUVIO_SHOT_RELEASE=1
  unset NUVIO_SHOT_VIDEO
fi
if [ "${2:-}" = --outro-corte ]; then
  export NUVIO_SHOT_COESAO=1 NUVIO_SHOT_RELEASE=1
  unset NUVIO_SHOT_VIDEO
fi
if [ "${2:-}" = --desfazer ]; then
  export NUVIO_SHOT_COESAO=1 NUVIO_SHOT_RELEASE=1
  unset NUVIO_SHOT_VIDEO
fi
if [ "${2:-}" = --nav21 ]; then
  export NUVIO_SHOT_RELEASE=1
  unset NUVIO_SHOT_VIDEO
fi
if [ -n "${NUVIO_SHOT_VIDEO:-}" ]; then
  command -v ffmpeg >/dev/null
  export NUVIO_SHOT_COESAO=1 NUVIO_SHOT_RELEASE=1
fi
flags="-O1 -w -DNV_SHOT_HOOKS -Isrc"
if [ "${NUVIO_SHOT_RELEASE:-0}" != 1 ]; then flags="-O1 -w -DNV_SHOT_HOOKS -DNV_PLAYER_DEBUG -Isrc"; fi
runner=()
if [ "$(uname -s)" = Darwin ]; then
  flags+=" -I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=" -DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -ldl -pthread -lm"
  runner=(xvfb-run -a -s "-screen 0 1920x1080x24")
fi

# Cada fixture inclui o proprio player.c ou pausao.c. O make acompanha tambem
# os .inc e .h de cada objeto, inclusive depois de uma mudanca nos ajustes.
src=(tests/player_osd_novo_shot.c tests/player_osd_novo_pausa.c tests/nav21_network.c)
if [ "${2:-}" = --menus ]; then src[0]=tests/player_menus_shot.c; fi
if [ "${2:-}" = --outro-corte ]; then src[0]=tests/player_outro_corte.c; fi
if [ "${2:-}" = --desfazer ]; then src[0]=tests/player_desfazer_shot.c; fi
if [ "${2:-}" = --nav21 ]; then src=(src/pausao.c tests/nav21_network.c); fi
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/player.c|src/pausao.c|src/rede.c) continue;; esac
  src+=("$f")
done
key=$(printf '%s\n' "$PWD" "$flags" | cksum | cut -d' ' -f1)
obj="${NV_OBJ:-${TMPDIR:-/tmp}/nv-osd-obj}/$key"
mkdir -p "$obj" "$1"
make -s -f tools/native-objects.mk -j "${NUVIO_SHOT_JOBS:-$(getconf _NPROCESSORS_ONLN)}" \
  CC=cc OBJDIR="$obj" SOURCES="${src[*]}" NATIVE_FLAGS="$flags"
objects=("${src[@]/%.c/.o}")
if [ "${2:-}" = --nav21 ]; then
  # O Nav21 inclui player.c para observar o foco no despacho de teclas real.
  # Mantenha o estado de teste separado e compartilhe os objetos da captura.
  dados=$(mktemp -d "$obj/nav.XXXXXX")
  trap 'rm -rf "$dados"' EXIT
  cc $flags -Itests -DNV_NAV21_PLAYER_ONLY tests/nav21_gate.c tests/nav21_player.c \
    "${objects[@]/#/$obj/}" -o "$dados/controle" "${libs[@]}"
  NAV21_SCREEN=Player NAV21_OUT="$1" NUVIO_DADOS="$dados" NUVIO_TESTE_DIR="$dados" \
    "${runner[@]+"${runner[@]}"}" "$dados/controle" "$1/violacoes.md"
  exit 0
fi
cc "${objects[@]/#/$obj/}" -o "$obj/shot" "${libs[@]}"

dados=$(mktemp -d "$obj/dados.XXXXXX")
trap 'rm -rf "$dados"' EXIT
printf '1\t0\t1\t0\t#643F93\tAna\t\t\t0\n' > "$dados/perfis.txt"
printf '1\n' > "$dados/perfil.txt"
if [ -n "${NUVIO_SHOT_COESAO:-}" ]; then
  # Habilita o item opcional da folha em modo offline. Nenhum pedido é enviado.
  printf 'fixture-offline\n' > "$dados/gemini.txt"
fi
rodar_player() {
  NUVIO_SHOT_VIDRO="${VIDRO:-0}" NUVIO_DADOS="$dados" NUVIO_TESTE_DIR="$dados" \
    "${runner[@]+"${runner[@]}"}" "$obj/shot" "$1"
}
if [ "${2:-}" = --menus ]; then
  # Cada processo começa com a mesma cena e o mesmo foco, sem herdar a folha anterior.
  for folha in principais estilo mais elenco resumo marcas info avaliar; do
    export NUVIO_SHOT_FOLHA="$folha"
    if [ "$folha" = avaliar ] && [ -n "${NUVIO_SHOT_CREDITOS:-}" ]; then
      export CENA="$NUVIO_SHOT_CREDITOS"
    fi
    rodar_player "$1"
  done
elif [ -n "${NUVIO_SHOT_VIDEO:-}" ]; then
  set -o pipefail
  rodar_player "$1" 3>&1 >&2 | ffmpeg -loglevel error -nostdin -n -f rawvideo \
    -pixel_format rgba -video_size 1920x1080 -framerate 30 -i pipe:0 \
    -an -vf vflip -c:v libx264 -threads 3 -crf 16 -preset veryfast -pix_fmt yuv420p \
    -movflags +faststart "$NUVIO_SHOT_VIDEO"
else
  rodar_player "$1"
fi
