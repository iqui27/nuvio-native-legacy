#!/bin/bash
# OSD novo da TV, desenhado pelo player de verdade: cinco grupos de botoes,
# foco em cada botao, tres veus, Vidro e Solido. Fora da suite (*_shot.sh).
#   bash tests/player_osd_novo_shot.sh <dir>
# Compila por objeto (rapido na segunda vez) em $NV_OBJ.
# Revela em 1920x1080: esquerda/direita × ao lado/acima, cada foco e fim da serie.
# CENA, LOGO e THUMB aceitam imagens locais. NUVIO_SHOT_IDIOMA usa o indice IDIOMA_*.
# NUVIO_SHOT_TEMA usa selected_theme. NUVIO_SHOT_HDR_UI=1 desliga a redução de brilho.
# VIDRO=1 inclui o material de vidro. O padrao e Solido.
set -eu
cd "$(dirname "$0")/.."
flags="-O1 -w -DNV_SHOT_HOOKS -DNV_PLAYER_DEBUG -Isrc"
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
cc "${objects[@]/#/$obj/}" -o "$obj/shot" "${libs[@]}"

dados=$(mktemp -d "$obj/dados.XXXXXX")
trap 'rm -rf "$dados"' EXIT
printf '1\t0\t1\t0\t#643F93\tAna\t\t\t0\n' > "$dados/perfis.txt"
printf '1\n' > "$dados/perfil.txt"
NUVIO_SHOT_VIDRO="${VIDRO:-0}" NUVIO_DADOS="$dados" NUVIO_TESTE_DIR="$dados" \
  "${runner[@]+"${runner[@]}"}" "$obj/shot" "$1"
