#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-regressao.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
# Casos reais do painel de resultados com o motor de foco, sem SDL/GL.
sed -n '/^    case SDLK_TAB: voltarCampo(); break;$/,/^    case SDLK_UP:/p' src/busca.c | sed '1d;$d' > "$tmp/teclas.inc"
cat > "$tmp/teste.c" <<'C'
#include <assert.h>
#include <stdio.h>
#define NV_GFX_H
typedef struct { float x, y, w, h; } GfxRect;
#include "focus.c"
enum { SDLK_LEFT, SDLK_RIGHT };
static Foco focoRes;
static int rapida, teclado;
static int ajustes_navegacao_horizontal_rapida(void) { return rapida; }
static void voltarCampo(void) { teclado = 1; }
#define motfoco_andou(...) ((void)0)
#define motfoco_limite(...) ((void)0)

static void tecla(int k, int repetir) {
  struct Evento { struct { int repeat; } key; } evento = {{repetir}};
  const struct Evento *e = &evento;
  switch (k) {
#include "teclas.inc"
  }
}

int main(void) {
  for (rapida = 0; rapida <= 1; rapida++) {
    for (int n = 3; n <= 5; n++) {
      focus_iniciar(&focoRes, 1, &n);
      teclado = 0;
      tecla(SDLK_RIGHT, 0);
      fprintf(stderr, "rapida=%d n=%d coluna=%d\n", rapida, n, focoRes.coluna);
      assert(focoRes.coluna == 1);
      tecla(SDLK_LEFT, 0);
      assert(focoRes.coluna == 0 && !teclado);
      tecla(SDLK_LEFT, 0);
      assert(teclado);
      teclado = 0;
      tecla(SDLK_RIGHT, 0);
      tecla(SDLK_RIGHT, 1);
      assert(focoRes.coluna == (rapida ? n - 1 : 2));
      focoRes.coluna = n - 1;
      tecla(SDLK_RIGHT, 1);
      assert(focoRes.coluna == n - 1 && !teclado);
    }
  }
}
C
cc -std=c11 -Isrc "$tmp/teste.c" -lm -o "$tmp/teste"
"$tmp/teste"
