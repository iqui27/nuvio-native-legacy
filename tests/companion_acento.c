// Real native palette cache, Companion selection and debounce, in-memory playback.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "companion.h"
#include "corviva.h"
#include "nv_tokens.h"
#include "progresso.h"

char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_gravar_leve(const char *nome, const char *valor) { (void)nome; (void)valor; return 1; }

typedef struct { char backdrop[16], logo[16], poster[16]; } CatItem;
static const CatItem itens[] = { {"anterior", "", ""}, {"tocando", "logo", ""}, {"novo", "", ""} };
static int indice = 1;
static uint32_t agora;
static int reproduz, visto, leituras, usarLogo, modo = CORVIVA_IMERSIVA;
static uint64_t sessao = 1;
static uint32_t SDL_GetTicks(void) { return agora; }
static uint64_t nv_perfil_sessao_ler(void) { return sessao; }
static int ajustes_cor_viva(void) { return modo; }
static int ajustes_cor_logo(void) { return usarLogo; }
static void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 1.f; }
static void ajustes_acento_marca(float *r, float *g, float *b) { ajustes_acento(r, g, b); }
static unsigned ajustes_tinta_sobre_acento(void) { return 0x0b0c0e; }
static int player_aberto(void) { return reproduz; }
static int player_tocou_real(double *pos) { (void)pos; return reproduz; }
static int detail_aberto(void) { return 1; }
static int player_indice(void) { return indice; }
static const CatItem *cat_item(int i) { return &itens[i]; }
static const char *artehero_url(const CatItem *c) { return c->backdrop; }
static const char *artehero_logo_sessao(const CatItem *c) { return c->logo; }
static int cat_indice_por_imdb_tipo(const char *id, const char *tipo) {
  assert(!strcmp(id, "tt100") && !strcmp(tipo, "movie"));
  return 0;
}
int prog_ler(ProgRegistro *r, int n) {
  leituras++;
  if (!visto) return 0;
  assert(n >= 2);
  r[0] = (ProgRegistro){ .contentId = "tt000", .posSeg = 0 };
  r[1] = (ProgRegistro){ .contentId = "tt100", .tipo = "movie", .posSeg = 300, .durSeg = 300 };
  return 2;
}

#include "companion_acento.inc"

static void conferir(int perfil, const char *cor) {
  CompEstadoTela st = { .perfil = perfil };
  companionAcento(&st);
  assert(!strcmp(st.acento, cor));
  if (cor[0]) {
    assert(strlen(st.acentoTinta) == 6 && strlen(st.acentoMarca) == 6);
    assert(st.acentoImersivo == (modo == CORVIVA_IMERSIVA));
  }
  agora += 100;
}

int main(void) {
  corviva_anotar("anterior", &(CorvivaPaleta){ .ok=1, .acento={0,0,1} });
  corviva_anotar("tocando", &(CorvivaPaleta){ .ok=1, .acento={1,0,0} });
  corviva_anotar("logo", &(CorvivaPaleta){ .ok=1, .acento={0,1,0} });
  // An open detail, with no playback and no history, must not set an accent.
  for (int i = 0; i < 40; i++) conferir(1, "");
  assert(leituras == 1);
  visto = 1;
  agora += 5000;
  conferir(1, "0000ff");
  reproduz = 1;
  conferir(1, "ff0000");
  usarLogo = 1;
  agora += 600;
  conferir(1, "00ff00");
  reproduz = 0;
  agora += 6000;
  conferir(1, "00ff00");  // progress has not caught up, keep actual playback
  assert(leituras == 2);
  // The next title is loading. The old palette is not its own.
  reproduz = 1;
  indice = 2;
  conferir(1, "");
  corviva_anotar("novo", &(CorvivaPaleta){ .ok=1, .acento={1,0,1} });
  agora += 600;
  conferir(1, "ff00ff");
  reproduz = 0;
  indice = 1;
  visto = 0;
  conferir(2, "");
  reproduz = 1;
  conferir(2, "00ff00");
  sessao++;
  reproduz = 0;
  conferir(2, "");        // same index on a different account
  modo = CORVIVA_DESLIGADA;
  conferir(2, "");
  agora += 600;
  conferir(2, "ffffff");
  modo = CORVIVA_IMERSIVA;
  conferir(2, "");
  puts("COMPANION_PLAYBACK_ACCENT_PASSED");
  return 0;
}
