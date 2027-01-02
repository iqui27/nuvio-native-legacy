#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Capturas da Busca para revisao visual. A compilacao exclui novidades1312.c
# porque o pacote de trabalho atual tem esse arquivo em edicao por outro agente;
# os simbolos da tela ficam neutros neste harness e nenhuma fonte e revertida.
set -eu
cd "$(dirname "$0")/.."
saida="${1:-${TMPDIR:-/tmp}/nuvio-busca}"
tmp="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-shot-XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
sources=()
for source in src/*.c src/dts/*.c; do
  [ "$source" = "src/main.c" ] && continue
  [ "$source" = "src/novidades1312.c" ] && continue
  sources+=("$source")
done
if [ "$(uname -s)" = Darwin ]; then
  CFLAGS="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined"
  LIBS="-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
else
  CFLAGS="$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2)"
  LIBS="$(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2) -lz -lm -lpthread"
fi
# Quebra de palavras intencional: CFLAGS/LIBS sao listas de flags por plataforma.
# shellcheck disable=SC2086
cc "${sources[@]}" tests/busca_shot.c -x c - -Isrc -o "$tmp/shot" \
  -DNV_TRAKT_CLIENT_ID='"chave-de-teste"' -DNV_BUSCA_TESTE_CURSOR -O1 -g $CFLAGS $LIBS <<'EOF'
int novidades1312_aberto(void) { return 0; }
int novidades1312_primeira_vez(void) { return 0; }
void novidades1312_atualizar(float dt, unsigned int agora) { (void)dt; (void)agora; }
void novidades1312_desenhar(unsigned int agora) { (void)agora; }
void novidades1312_evento(const void *e) { (void)e; }
EOF
dados="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-busca-dados-XXXXXX")"
NUVIO_DADOS="$dados" "$tmp/shot" "$saida"
# JPEG de 1400 px para olhar: o BMP de 1920x1080 tem 8 MB e nao abre em todo
# visualizador.
if command -v sips >/dev/null 2>&1; then
  for b in "$saida"-*.bmp; do
    sips -s format jpeg -Z 1400 "$b" --out "${b%.bmp}.jpg" >/dev/null
  done
elif command -v convert >/dev/null 2>&1; then
  for b in "$saida"-*.bmp; do
    convert "$b" -resize 1400x "${b%.bmp}.jpg"
  done
fi
