#!/bin/bash
# Exercita o C real da variante VIDAA de um fio. A ponte JS e testada
# separadamente por vidaa-video-contract.cjs. Dispensa SDL e o SDK wasm.
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-vidaa-abertura.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
mkdir "$tmp/SDL2"
cat > "$tmp/SDL2/SDL_stdinc.h" <<'EOF'
#include <stdint.h>
typedef uint64_t Uint64;
typedef uint32_t Uint32;
typedef int32_t Sint32;
EOF
echo 'Uint32 SDL_GetTicks(void);' > "$tmp/SDL2/SDL.h"
echo '#define EM_JS(ret, name, args, ...) ret name args' > "$tmp/emscripten.h"
cat > "$tmp/abertura.c" <<'EOF'
#include <assert.h>
#include <stdint.h>
#define __EMSCRIPTEN__ 1
#define NV_VIDAA 1
#define NV_TICKS_H
static uint32_t agora = 100;
static uint64_t nv_ticks64(void) { return agora; }
#include "video_html5.c"

Uint32 SDL_GetTicks(void) { return agora; }
void capmkv_zerar(void) {}
const char *ling_audio_preferido(void) { return ""; }
int ling_casa(const char *a, const char *b) { return 0; }
const char *ling_nome(const char *a) { return a; }
const char *i18n(const char *a) { return a; }
static int quadros, aberturas, buscas, rejeitar, listas;
static double estado[EST_N], alvo;
void marco(const char *m) {
  if (!strcmp(m, "html5: quadro no compositor")) quadros++;
}
double nv_av(const char *cmd, const char *txt, double a, double b, double c,
             double d, char *dst, int tam) {
  if (!strcmp(cmd, "abrir")) {
    assert(a == 0 && b == 0 && c == 1920 && d == 1080);
    aberturas++;
  } else if (!strcmp(cmd, "estado")) {
    assert(tam == sizeof estado && tam == 136);
    memcpy(dst, estado, tam);
  } else if (!strcmp(cmd, "buscar")) {
    buscas++;
    alvo = a;
    estado[EST_QUADRO] = 0;
    return !rejeitar;
  } else if (!strcmp(cmd, "faixas")) {
    listas++;
    snprintf(dst, tam, "A\t0\tpor\tPT\t-1\n");
    return 1;
  } else assert(strcmp(cmd, "rect") != 0);
  return 1;
}
int main(void) {
  Uint64 t;
  assert(video_tocar("https://cdn.example.invalid/movie.mp4"));
  estado[EST_DUR] = 3600;
  estado[EST_PRONTO] = 1;
  video_bombear();
  assert(video_pronto() && !video_tocando() && !video_pausa_confirmada());
  assert(video_html5_sinal_quadro() == 0);
  assert(listas == 0);
  estado[EST_NFAIXAS] = 1;
  estado[EST_QUADRO] = 2;
  video_bombear();
  assert(video_html5_sinal_quadro() == 2);
  assert(listas == 1 && video_n_audio() == 1);
  assert(video_pos_amostra(&t) == 0 && t == 100);
  video_buscar(600);
  assert(video_html5_sinal_quadro() == 0);
  assert(buscas == 1 && alvo == 600 && video_pos() == 600);
  estado[EST_BUSCANDO] = 1;
  estado[EST_QUADRO] = 2;
  estado[EST_POS] = 600;
  agora += 400;
  video_bombear();
  assert(video_pos_amostra(&t) == 0 && t == 100 && buscas == 1);
  assert(video_html5_sinal_quadro() == 0);
  estado[EST_BUSCANDO] = 0;
  estado[EST_TOCANDO] = 1;
  estado[EST_QUADRO] = 2;
  video_bombear();
  assert(video_html5_sinal_quadro() == 2);
  assert(video_pos_amostra(&t) == 600 && t == agora && quadros == 1);
  video_buscar(610);
  assert(video_html5_sinal_quadro() == 0);
  agora += 200;
  video_bombear();
  assert(video_pos() == 610 && video_pos_amostra(&t) == 600 && t == 500);
  assert(video_html5_sinal_quadro() == 0);
  video_buscar(620);
  agora += 349;
  video_bombear();
  assert(buscas == 1 && video_pos() == 620);
  agora++;
  video_bombear();
  assert(buscas == 2 && alvo == 620 && quadros == 1 && listas == 1);
  assert(video_html5_sinal_quadro() == 0);
  estado[EST_QUADRO] = 1;
  video_bombear();
  assert(video_html5_sinal_quadro() == 1);
  video_pausar(1);
  assert(!video_pausa_confirmada());
  estado[EST_PAUSADO] = 1;
  estado[EST_TOCANDO] = 0;
  video_bombear();
  assert(video_pausa_confirmada());

  assert(video_tocar("https://cdn.example.invalid/next.mp4"));
  assert(video_html5_sinal_quadro() == 0);
  assert(!video_pronto() && !video_tocando() && !video_pausa_confirmada());
  assert(video_pos_amostra(&t) == 0 && t == 0);
  estado[EST_POS] = estado[EST_QUADRO] = estado[EST_PAUSADO] = 0;
  video_bombear();
  rejeitar = 1;
  agora = UINT32_MAX - 100;
  video_buscar(300);
  assert(buscas == 3);
  rejeitar = 0;
  agora += 349;
  video_bombear();
  assert(buscas == 3);
  agora++;
  video_bombear();
  assert(buscas == 4 && alvo == 300);

  assert(video_tocar("https://cdn.example.invalid/live.m3u8"));
  estado[EST_DUR] = 0;
  video_bombear();
  video_buscar(700);
  assert(buscas == 4);
  video_parar();
  assert(video_html5_sinal_quadro() == 0);
  agora += 500;
  video_bombear();
  assert(buscas == 4 && aberturas == 3);
  return 0;
}
EOF
cc -std=gnu11 -Wall -I"$tmp" -Isrc "$tmp/abertura.c" -o "$tmp/abertura"
"$tmp/abertura"
echo "PASS: VIDAA retoma imediatamente, agrupa setas e preserva a amostra durante o salto"
