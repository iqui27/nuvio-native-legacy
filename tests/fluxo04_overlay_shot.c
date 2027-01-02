// FLUXO 04 · FASE 4B — capturas 1:1 do Sense Overlay (O1-O7) + motion O1-M1.
//
// ZERO REUSO: cada um dos 42 specs sai com o PROPRIO PNG 1920x1080, dirigido
// ao seu estado pelo roteiro abaixo. Os blocos de leitura (texto, titulos,
// comparar, acao, pergunta, diagnostico) sao fabricados com os dados dos
// refs Pencil em INGLES via senseacao_shot_definir_estado; os blocos
// interativos (escolha5, sofa, tv, mix) passam pelo fluxo de producao
// (senseui_abrir_pedido + alternar/pagina/aplicar) com o catalogo fixture.
//
// locale=en de ponta a ponta: os textos estruturais saem por i18n() e os
// literais do fixture ja nascem em ingles. Proibido vazamento de PT.
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "farolconsent.h"
#include "idioma.h"
#include "layout.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "salvos.h"
#include "salvosorg.h"
#include "senseacao.h"
#include "sensesofa.h"
#include "senseui.h"
#include "sensesaude.h"
#include "ilha.h"
#include "salvospainel.h"
#include "tex_cache.h"
#include "video.h"
#include "fluxo00_shot_common.h"
#include <sys/stat.h>
#include <sys/types.h>

#ifdef AJUSTES_TESTE
void ajustes_teste_sense_falha_etapa(int etapa);
#endif

#include "fluxo04_dock_contract.c"

#ifdef NV_SHOT_HOOKS
void senseacao_shot_definir_estado(SenseEstado estado, const SenseResposta *resp);
void senseacao_shot_resp(SenseResposta *out);
void senseui_shot_aplicar_resp(const SenseResposta *resp);
void senseui_shot_set_ouvindo(int on);
void senseui_shot_limpar_frase(void);
void senseui_shot_set_parcial(const char *txt);
int  senseui_shot_definir_foco(int tipo, int idx);
int  senseui_shot_foco_idx(void);
const char *senseui_shot_foco_id(void);
void senseui_shot_hora(const char *hhmm);
void senseui_shot_definir_frase(const char *txt);
int  senseui_shot_wash_passes(void);
int  senseui_shot_dot_overflow(void);
int  senseui_shot_acionar(int tipo, int idx);
int  senseui_shot_targ_bloco(int tipo, int idx);
int  senseui_shot_sofa_pills_visiveis(void);
int  senseui_shot_wash_modo(void);
#endif
void farolsinal_iniciar(void);
void stream_definir_tela(int hdr, int dv);
void stream_definir_decoder4k(int hevc, int avc, int vp9, int av1);
void stream_definir_audio_capacidades(int truehd, int dts, int dtshd, int eac3, int ac3);
long mapa_hash_nome(const char *nome);
void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo_);

// ---------------------------------------------------------------------------
// MAQUINA DE CAPTURA
// ---------------------------------------------------------------------------
static Fluxo00Shot QUADRO;
static char APPDIR[512];
static Uint32 RELOGIO = 1000;

// Tipos da malha de foco do overlay (mesma ordem do enum interno de
// senseui.c — o harness nao inclui o .c, os numeros tem de casar).
enum {
  SHOT_TARG_NENHUM = 0, SHOT_TARG_INPUT, SHOT_TARG_CENTRAL, SHOT_TARG_LIMPAR,
  SHOT_TARG_DESFAZER, SHOT_TARG_ACAO_NAV, SHOT_TARG_RETOMAR_ADDON,
  SHOT_TARG_COMPARAR, SHOT_TARG_TITULO, SHOT_TARG_E5_CARD, SHOT_TARG_E5_CONCLUIR,
  SHOT_TARG_SOFA_PERFIL, SHOT_TARG_SOFA_COMBINAR, SHOT_TARG_SOFA_ENCERRAR,
  SHOT_TARG_TV_APLICAR, SHOT_TARG_TV_DESFAZER, SHOT_TARG_MIX_TIPO,
  SHOT_TARG_MIX_CARD, SHOT_TARG_MIX_SORTEAR, SHOT_TARG_MIX_FIXAR,
  SHOT_TARG_MIX_DESFAZER, SHOT_TARG_PAG_ANT, SHOT_TARG_PAG_PROX,
  SHOT_TARG_CANCELAR, SHOT_TARG_TENTAR, SHOT_TARG_VER_SAUDE, SHOT_TARG_ACAO_SEC,
  SHOT_TARG_PERGUNTA, SHOT_TARG_PERGUNTA_PULAR, SHOT_TARG_IDLE_PAG_ANT,
  SHOT_TARG_IDLE_PAG_PROX, SHOT_TARG_SUG_IDLE, SHOT_TARG_SUG_RESP
};

static int fotoComIlha = 0;
static void desenharCenaBase(void) {
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, GFX_TOK_RGB(NV_C_BG), 1.0f);
  gfx_luz_canto((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
                NV_TELA_W * 0.65f, 180.0f, 920.0f, GFX_TOK_RGB(NV_C_HERO_PURPLE), 0.34f);
}

static void bombearOverlay(int quadros) {
  for (int i = 0; i < quadros; i++) {
    RELOGIO += 20;
    senseui_atualizar(0.02f, RELOGIO);
    tex_novo_quadro();
    tex_bombear(8);
  }
}

// AQUECIMENTO DE ARTE: o pedido de textura so NASCE no desenho e o decode e
// assincrono — desenha+bombeia ate a fila zerar antes da foto de verdade.
static void aquecerArte(int rodadas) {
  int i;
  for (i = 0; i < 80; i++) {
    int pend = 0;
    fluxo00_shot_quadro(QUADRO, RELOGIO);
    desenharCenaBase();
    senseui_desenhar(RELOGIO);
    tex_novo_quadro();
    tex_bombear(8);
    SDL_Delay(8);
    tex_estatisticas(NULL, &pend, NULL, NULL, NULL);
    if (!pend && i >= rodadas - 1) break;
  }
}


// A frase exata da prancha por spec (extraida dos refs do lote) — entra na
// pilula pelo gancho, sem digitar. unHGa usa o parcial, entao fica de fora.
static const struct { const char *code, *frase; } FRASES_SPEC[] = {
  { "O1-02", "something short for tonight" },
  { "O1-03", "something short for tonight" },
  { "O1-04", "save Arrival" },
  { "O1-05", "save Arrival" },
  { "O1-06", "something short for tonight" },
  { "O1-07", "short horror I haven't seen" },
  { "O2-01", "is Severance worth watching?" },
  { "O2-02", "movies my friends loved" },
  { "O2-03", "movies my friends loved" },
  { "O2-04", "compare Arrival and Past Lives" },
  { "O2-05", "compare Arrival, Past Lives and Everything Everywhere" },
  { "O3-01", "continue Severance" },
  { "O3-02", "open Dune Part Two" },
  { "O3-03", "open Oppenheimer" },
  { "O3-04", "Pick 5" },
  { "O3-05", "Pick 5" },
  { "O3-06", "Pick 5" },
  { "O4-01", "who's on the couch?" },
  { "O4-02", "who's on the couch?" },
  { "O4-03", "who's on the couch?" },
  { "O4-04", "what should we watch?" },
  { "O4-05", "end the session" },
  { "O4-06", "end the session" },
  { "O5-01", "check my TV" },
  { "O5-02", "check my TV" },
  { "O5-03", "check my TV" },
  { "O5-04", "check my TV" },
  { "O5-05", "check my TV" },
  { "O5-06", "check my TV" },
  { "O6-01", "make a mix for tonight" },
  { "O6-02", "make a mix for tonight" },
  { "O6-03", "pin this mix" },
  { "O6-04", "make a mix for tonight" },
  { "O6-05", "what fits before 23:30?" },
  { "O6-06", "what fits before 22:00?" },
  { "O7-01", "Help me pick?" },
  { "O7-02", "Help me pick?" },
  { "O7-03", "Help me pick?" },
  { "O7-04", "Why won't the video open?" },
  { "O7-05", "Why is the video stuttering?" },
  { "O7-06", "How's playback on this TV?" },
  { "O7-08", "Me ajuda a escolher?" },
  { "O7-07", "" },
  { "F-27", "Me ajuda a escolher?" },
  { "F-28", "Me ajuda a escolher?" },
};

// A FOTO: o arquivo leva o nome do spec, "O1-01-unHGa.png" — 1 para 1 com o
// CAPTURE-MAP e sem reuso de captura alguma entre specs.
static void fotoOverlay(const char *code, const char *specId) {
  char png[1024];
  for (size_t k = 0; k < sizeof FRASES_SPEC / sizeof FRASES_SPEC[0]; k++)
    if (!strcmp(FRASES_SPEC[k].code, code)) {
      senseui_shot_definir_frase(FRASES_SPEC[k].frase);
      break;
    }
  for (int i = 0; i < 14; i++) senseui_atualizar(0.02f, RELOGIO + (Uint32)(i * 20));
  aquecerArte(7);
  RELOGIO += 400;
  snprintf(png, sizeof png, "%s/%s-%s.png", APPDIR, code, specId);
  fluxo00_shot_quadro(QUADRO, RELOGIO);
  desenharCenaBase();
  senseui_desenhar(RELOGIO);
  if (fotoComIlha) {   /* unHGa: a escuta compacta mora na pilula do relogio */
    for (int q = 0; q < 60; q++) {   /* a mola da ilha assenta antes da foto */
      RELOGIO += 20;
      senseui_atualizar(0.02f, RELOGIO);
      fluxo00_shot_quadro(QUADRO, RELOGIO);
      desenharCenaBase();
      ilha_relogio_visivel(1);
      ilha_posicionar(0);
      ilha_desenhar(RELOGIO);
      senseui_desenhar(RELOGIO);   /* como no app: a faixa de luz por cima da pilula */
    }
  }
  fluxo00_shot_png(QUADRO, png);
  printf("[shot] %s\n", png);
}

// Conta os pixels saturados (matiz da matriz elV7Z) numa faixa do quadro —
// a medida REAL de vazamento do pontilhado O1-M1, lida do framebuffer com a
// mesma inversao vertical de fluxo00_shot_png. 0 = recorte estrito.
static int medirVazamentoPontilhado(int y0, int y1) {
  const size_t passo = SHOT_W * 4u;
  unsigned char *pixels = malloc(passo * SHOT_H);
  int leak = 0;
  assert(pixels);
  glBindFramebuffer(GL_FRAMEBUFFER, QUADRO.fbo);
  glReadPixels(0, 0, SHOT_W, SHOT_H, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  for (int y = y0; y < y1; y++) {
    int fy = SHOT_H - 1 - y;
    for (int x = 404; x < 1860; x++) {
      const unsigned char *p = pixels + (size_t)fy * passo + (size_t)x * 4u;
      int mx = p[0] > p[1] ? (p[0] > p[2] ? p[0] : p[2]) : (p[1] > p[2] ? p[1] : p[2]);
      int mn = p[0] < p[1] ? (p[0] < p[2] ? p[0] : p[2]) : (p[1] < p[2] ? p[1] : p[2]);
      if (mx - mn > 30 && mx > 42) leak++;
    }
  }
  free(pixels);
  return leak;
}

// ---------------------------------------------------------------------------
// FIXTURE — catalogo em ingles com posters do deploy (mesma base da fase 4A)
// ---------------------------------------------------------------------------
typedef struct {
  const char *imdb, *tipo, *titulo, *genero;
  int arte, ano, min, nota, progresso, temporada, episodio, restante;
} FxObra;

static const FxObra OBRAS[] = {
  { "tt6710474", "movie",  "Everything Everywhere All at Once", "Comedy, Sci-Fi", 30, 2022, 139, 78, 0, 0, 0, 0 },
  { "tt2382320",  "movie",  "No Time to Die", "Action, Adventure",                    21, 2021, 163, 73, 0, 0, 0, 0 },
  { "tt11280740", "series", "Severance", "Drama, Mystery",                         22, 2022, 0,   87, 62, 2, 4, 22 },
  { "tt7660850",  "series", "Succession", "Drama",                        23, 2018, 0,   88, 0, 0, 0, 0 },
  { "tt1119646",  "movie",  "The Hangover", "Comedy, Drama",                      24, 2009, 100, 77, 0, 0, 0, 0 },
  { "tt1160419",  "movie",  "Dune: Part Two", "Action, Adventure",                    25, 2024, 166, 82, 0, 0, 0, 0 },
  { "tt1190634",  "series", "The Boys", "Action, Comedy",                          26, 2019, 0,   86, 41, 4, 2, 31 },
  { "tt2543312",  "series", "The Bear", "Comedy, Drama",                          27, 2022, 0,   85, 0, 0, 0, 0 },
  { "tt0182576",  "series", "Friends", "Comedy, Romance",                            30, 1994, 0,   90, 0, 0, 0, 0 },
  { "tt2861424",  "series", "Brooklyn Nine-Nine", "Comedy, Crime",               32, 2013, 0,   85, 0, 0, 0, 0 },
  { "tt10919420", "series", "What We Do in the Shadows", "Comedy, Fantasy",        33, 2019, 0,   86, 0, 0, 0, 0 },
  { "tt0386676",  "series", "The Office", "Comedy",                                34, 2005, 0,   88, 0, 0, 0, 0 },
  { "tt0212671",  "movie",  "Superbad", "Comedy",                                  35, 2007, 113, 76, 0, 0, 0, 0 },
  { "tt1517451",  "movie",  "Game Night", "Comedy, Crime",                         36, 2018, 100, 69, 0, 0, 0, 0 },
  { "tt7949218",  "series", "See", "Action, Drama",                               28, 2019, 0,   76, 0, 0, 0, 0 },
  { "tt0084787",  "movie",  "The Thing", "Horror, Sci-Fi",                         29, 1982, 109, 82, 0, 0, 0, 0 },
  { "tt15239678", "movie",  "Dune", "Action, Adventure",                              31, 2021, 155, 80, 88, 0, 0, 19 },
  { "tt0083658",  "movie",  "Blade Runner", "Sci-Fi",                      32, 1982, 117, 81, 0, 0, 0, 0 },
  { "tt0088847",  "movie",  "Jurassic Park", "Adventure, Sci-Fi",                     33, 1993, 127, 81, 0, 0, 0, 0 },
  { "tt0477348",  "movie",  "No Country for Old Men", "Crime, Drama",            34, 2007, 122, 81, 0, 0, 0, 0 },
  { "tt0137523",  "movie",  "Fight Club", "Drama",                        35, 1999, 139, 88, 0, 0, 0, 0 },
  { "tt0816692",  "movie",  "Interstellar", "Adventure, Drama",                      36, 2014, 169, 87, 0, 0, 0, 0 },
  { "tt0133093",  "movie",  "The Matrix", "Action, Sci-Fi",                        37, 1999, 136, 87, 0, 0, 0, 0 },
  { "tt1375666",  "movie",  "Inception", "Action, Sci-Fi",                         38, 2010, 148, 88, 0, 0, 0, 0 },
  { "tt1853728",  "movie",  "Django Unchained", "Drama, Western",                  39, 2012, 165, 84, 0, 0, 0, 0 },
  { "tt0407887",  "movie",  "The Departed", "Crime, Drama",                      20, 2006, 151, 85, 0, 0, 0, 0 },
};
#define N_OBRAS ((int)(sizeof OBRAS / sizeof OBRAS[0]))

static CatItem CAT[N_OBRAS];
static CatFileira FILS[2];

static void seedCatalogo(void) {
  int i;
  memset(CAT, 0, sizeof CAT);
  memset(FILS, 0, sizeof FILS);
  for (i = 0; i < N_OBRAS; i++) {
    CatItem *c = &CAT[i];
    const FxObra *o = &OBRAS[i];
    snprintf(c->imdb, sizeof c->imdb, "%s", o->imdb);
    snprintf(c->tipo, sizeof c->tipo, "%s", o->tipo);
    snprintf(c->titulo, sizeof c->titulo, "%s", o->titulo);
    /* o catalogo real separa os generos com " · " (mapa.c conta os climas assim) */
    { const char *g = o->genero; size_t k = 0;
      for (; *g && k + 4 < sizeof c->genero; g++) {
        if (g[0] == ',' && g[1] == ' ') { memcpy(c->genero + k, " \xc2\xb7 ", 4); k += 4; g++; }
        else c->genero[k++] = *g;
      }
      c->genero[k] = 0; }
    snprintf(c->poster, sizeof c->poster, "deploy/app/art/poster/%02d.jpg", o->arte);
    snprintf(c->backdrop, sizeof c->backdrop, "deploy/app/art/%02d.jpg", o->arte);
    snprintf(c->logo, sizeof c->logo, "deploy/app/art/logo/%02d.png", o->arte);
    c->nota = o->nota;
    c->progresso = o->progresso;
    c->temporada = o->temporada;
    c->episodio = o->episodio;
    c->restanteMin = o->restante;
    c->naLista = 0;
    if (o->tipo[0] == 's') snprintf(c->meta, sizeof c->meta, "%d · Series", o->ano);
    else snprintf(c->meta, sizeof c->meta, "%d · %d min", o->ano, o->min);
  }
  snprintf(FILS[0].chave, sizeof FILS[0].chave, "pop_movie");
  snprintf(FILS[0].titulo, sizeof FILS[0].titulo, "Popular movies");
  snprintf(FILS[0].tipo, sizeof FILS[0].tipo, "movie");
  FILS[0].ini = 0; FILS[0].n = 12;
  snprintf(FILS[1].chave, sizeof FILS[1].chave, "pop_series");
  snprintf(FILS[1].titulo, sizeof FILS[1].titulo, "Popular series");
  snprintf(FILS[1].tipo, sizeof FILS[1].tipo, "series");
  FILS[1].ini = 12; FILS[1].n = 8;
  cat_definir_tudo(CAT, N_OBRAS, FILS, 2);
}

// Modelo de gosto minimo por perfil (FG 2): 5 titulos vistos e afinidade
// positiva a um genero — sem ele o escolha-5 bloqueia (recomendar nunca
// liga) e o sofa combina em "Taste unavailable" (W9f8qA mostra a combinacao
// real). O id e o mapa_hash_nome do genero, a convencao da reserva local.
static void seedGostos(void) {
  struct { int perfil; const char *genero; int peso; } seeds[3] = {
    { 1, "Comedy", 512 }, { 2, "Drama", 448 }, { 3, "Comedy", 384 }
  };
  int dia = 320;
  for (int k = 0; k < 3; k++) {
    char nome[64], txt[256];
    long gid = mapa_hash_nome(seeds[k].genero);
    snprintf(nome, sizeof nome, "farol-gosto-p%d.txt", seeds[k].perfil);
    snprintf(txt, sizeof txt,
             "FG 2 %d 5 %d 0 0\ng %ld %d 3 %d 0\nh 0 0 0 0 0 0\n",
             seeds[k].perfil, dia, gid, seeds[k].peso, dia);
    dados_gravar(nome, txt);
  }
}

// As medicoes da TV do kMHPu/J9lLHH: HEVC+AV1 no decoder, sem HDR/DV na
// tela (gera a proposta "HDR source: Prefer -> Avoid") e AC-3/E-AC-3 sem
// TrueHD/DTS no audio.
static void seedTvMedicoes(void) {
  stream_definir_decoder4k(1, -1, -1, 1);
  stream_definir_tela(0, 0);
  stream_definir_audio_capacidades(0, 0, 0, 1, 1);
}

static void limparFixturesContrato(void) {
  for (int i = 0; i < 12; i++) {
    CatItem lixo = {0};
    snprintf(lixo.imdb, sizeof lixo.imdb, "tt111%04d", i);
    salvos_definir(&lixo, 0);
  }
}

// ---------------------------------------------------------------------------
// AJUDANTES DE FABRICACAO — preenchem SenseResposta/SenseTitulo com os dados
// em ingles dos refs Pencil.
// ---------------------------------------------------------------------------
static void stitle(SenseTitulo *st, int obra, const char *motivo) {
  const FxObra *o = &OBRAS[obra];
  memset(st, 0, sizeof *st);
  snprintf(st->imdb, sizeof st->imdb, "%s", o->imdb);
  snprintf(st->tipo, sizeof st->tipo, "%s", o->tipo);
  snprintf(st->titulo, sizeof st->titulo, "%s", o->titulo);
  snprintf(st->ano, sizeof st->ano, "%d", o->ano);
  if (o->nota) snprintf(st->nota, sizeof st->nota, "%d%%", o->nota);
  snprintf(st->poster, sizeof st->poster, "deploy/app/art/poster/%02d.jpg", o->arte);
  if (motivo) snprintf(st->motivo, sizeof st->motivo, "%s", motivo);
  st->catIndice = obra;
  st->temporada = o->temporada;
  st->episodio = o->episodio;
}


// Legenda da grade de titulos coerente com a obra (o ref mostra
// "100 min · comedy" em minusculas).
static void capObra(char *dst, size_t cap, int obra) {
  const FxObra *o = &OBRAS[obra];
  char gen[64] = "";
  snprintf(gen, sizeof gen, "%s", o->genero);
  char *virg = strchr(gen, ',');
  if (virg) *virg = 0;
  if (gen[0] >= 'A' && gen[0] <= 'Z') gen[0] = (char)(gen[0] - 'A' + 'a');
  if (o->tipo[0] == 's') snprintf(dst, cap, "%d · series", o->ano);
  else snprintf(dst, cap, "%d min · %s", o->min, gen);
}

static void fato(SenseBloco *bl, const char *k, const char *v) {
  if (bl->nFatos >= SENSE_FATOS_MAX) return;
  snprintf(bl->fatos[bl->nFatos][0], sizeof bl->fatos[0][0], "%s", k);
  snprintf(bl->fatos[bl->nFatos][1], sizeof bl->fatos[0][1], "%s", v);
  bl->nFatos++;
}

static void sugestao(SenseResposta *r, const char *txt) {
  if (r->nSugestoes >= SENSE_SUGESTOES_MAX) return;
  snprintf(r->sugestoes[r->nSugestoes], sizeof r->sugestoes[0], "%s", txt);
  r->nSugestoes++;
}

// Indice dinamico da pilula "See other sources" no bloco de diagnostico —
// chart:/pauses: entram antes dela no padeP, entao um numero fixo herdado do
// V0kx8c cai no primeiro no da cadeia (idx 100) pelo fallback do gancho.
static int idxPillSecVerFontes(void) {
  SenseResposta cur = {0};
  senseacao_shot_resp(&cur);
  for (int b = 0; b < cur.nBlocos; b++) {
    const SenseBloco *bl = &cur.blocos[b];
    if (bl->tipo != SENSE_B_DIAG) continue;
    for (int k = 0; k < bl->nFatos; k++)
      if (!strcmp(bl->fatos[k][0], "pill:sec") &&
          !strcmp(bl->fatos[k][1], "See other sources")) return k;
  }
  return -1;
}

// Confere a serie medida "chart:" e as pausas: todo indice marcado como
// pausa e um slot realmente vazio (a fita ambar nunca nasce sob barra azul).
static void conferirSeriePausas(const char *serie, const char *pausas) {
  int vals[64] = {0}, n = 0;
  assert(serie && pausas);
  for (const char *s = serie; *s; s++) {
    assert(n < 64);
    if (*s >= '0' && *s <= '9') vals[n++] = *s - '0';
    else if (*s == '-') vals[n++] = 0;
  }
  assert(n == 30);
  for (const char *s = pausas; *s;) {
    while (*s == ',' || *s == ' ') s++;
    int idx = atoi(s);
    assert(idx >= 0 && idx < n);
    assert(vals[idx] == 0);
    while (*s >= '0' && *s <= '9') s++;
    if (*s != ',' && *s != ' ') break;
    if (*s) s++;
  }
}

static uint64_t GEN = 200;

// Fabrica e publica a resposta no motor + frase na pilula (digitada, como
// se a pessoa tivesse acabado de enviar o pedido).
static void publicar(SenseResposta *r, const char *frase) {
  r->geracao = ++GEN;
  senseui_shot_limpar_frase();
  senseacao_shot_definir_estado(SENSE_EST_PRONTO, r);
  if (!senseui_aberto()) senseui_abrir(0);
  if (frase && frase[0]) senseui_shot_definir_frase(frase);
  bombearOverlay(10);
}

// Abre o overlay limpo para um novo spec (sem herdar frase nem cena).
static void abrirLimpo(void) {
  if (senseui_aberto()) {
    senseui_fechar();
    for (int i = 0; i < 30; i++) {
      RELOGIO += 30;
      senseui_atualizar(0.03f, RELOGIO);
    }
  }
  senseui_shot_limpar_frase();
  senseui_abrir(0);
  bombearOverlay(8);
}
// ---------------------------------------------------------------------------
// PERFIS DO SOFA — 8 perfis fixture (O4-01..O4-03): You ativo; Ana, Bruno,
// Carla, Diego, Elisa, Fabio elegiveis; Gabi indisponivel (sem consentimento
// granular registrado nesta TV — o caminho real de producao).
// ---------------------------------------------------------------------------
static const char *const SOFA_NOMES_PADRAO[8] = {
  "You", "Ana", "Bruno", "Carla", "Diego", "Elisa", "Fabio", "Gabi"
};

// Semeia `quantos` perfis com `nomes` (ou o padrao) e deixa o perfil de
// indice `semConsent` (1-base, 0 = nenhum) SEM o consentimento granular —
// o caminho real que marca o slot indisponivel na TV (caso da Gabi).
static void seedPerfisSofaLista(const char *const *nomes, int quantos, int semConsent) {
  if (quantos > 8) quantos = 8;
  perfis_teste_definir(nomes ? nomes : SOFA_NOMES_PADRAO, NULL, quantos, 1);
  for (int p = 1; p <= 8; p++) {
    char consentPath[64];
    snprintf(consentPath, sizeof consentPath, "farol-consent-p%d.txt", p);
    dados_apagar(consentPath);
  }
  for (int p = 1; p <= quantos; p++)
    if (p != semConsent) farolconsent_definir_perfil(p, FAROL_CONSENT_SO_TV);
  farolconsent_invalidar();
}

static void seedPerfisSofaN(int quantos) {
  seedPerfisSofaLista(NULL, quantos, quantos >= 8 ? 8 : 0);
}

static void seedPerfisSofa(void) {
  seedPerfisSofaN(8);
}

// ---------------------------------------------------------------------------
// FABRICADOS — O1/O2/O3 leitura, O7 pergunta e diagnostico
// ---------------------------------------------------------------------------

// O1-02 pensando (nX81D): titulo do pedido, subtitulo, esqueletos, Cancelar.
static void fabricarPensando(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "Looking for titles under 2 h…");
  r.nBlocos = 1;
  r.blocos[0].tipo = SENSE_B_TEXTO;
  snprintf(r.blocos[0].corpo, sizeof r.blocos[0].corpo,
           "Checking what you haven't seen on your services.");
  r.geracao = ++GEN;
  senseui_shot_limpar_frase();
  senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
  if (!senseui_aberto()) senseui_abrir(0);
  {
    const char *frase = "something short for tonight";
    for (size_t i = 0; i < strlen(frase); i++) {
      SDL_Event texto = { .text = { .type = SDL_TEXTINPUT } };
      texto.text.text[0] = frase[i];
      texto.text.text[1] = 0;
      senseui_evento(&texto);
    }
  }
  senseacao_shot_definir_estado(SENSE_EST_PENSANDO, &r);
  {
    SenseResposta copia = {0};
    senseacao_shot_resp(&copia);
    senseui_shot_aplicar_resp(&copia);
  }
  bombearOverlay(10);
}

// O1-03/O2-02: pronto com 5 titulos.
static void fabricarTitulos5(const char *fala, const char *cab, const int *idx,
                             const char **motivos, const char *sug1, const char *sug2) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "%s", fala);
  r.nBlocos = 1;
  SenseBloco *bt = &r.blocos[0];
  bt->tipo = SENSE_B_TITULOS;
  snprintf(bt->cabecalho, sizeof bt->cabecalho, "%s", cab);
  bt->nTitulos = 5;
  for (int i = 0; i < 5; i++) {
    char cap[80] = "";
    if (!motivos || !motivos[i]) capObra(cap, sizeof cap, idx[i]);
    stitle(&bt->titulos[i], idx[i], motivos && motivos[i] ? motivos[i] : cap);
  }
  if (sug1) sugestao(&r, sug1);
  if (sug2) sugestao(&r, sug2);
  publicar(&r, NULL);
}

// O1-04 feito (b4bJ5z): acao executada com Desfazer disponivel.
static void fabricarFeitoSalvos(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "Arrival is in your list");   /* b4bJ5z */
  r.nBlocos = 1;
  SenseBloco *ba = &r.blocos[0];
  ba->tipo = SENSE_B_ACAO;
  ba->acaoTipo = SENSE_AC_CRIAR_LISTA;
  ba->acaoExecutada = 1;
  snprintf(ba->cabecalho, sizeof ba->cabecalho, "%s", r.fala);
  snprintf(ba->acaoResumo, sizeof ba->acaoResumo,
           "Find it in Saved under To watch on any of your devices.");
  ba->nTitulos = 1; stitle(&ba->titulos[0], 21, "");  /* capa (SENSE.md 7/8) */
  fato(ba, "pill:desfazer", "Undo");
  fato(ba, "pill:nav", "Open Saved");
  r.temUndo = 1;
  r.undoDisponivel = 1;
  snprintf(r.undoResumo, sizeof r.undoResumo, "Takes Arrival off your list");
  publicar(&r, NULL);
}

// O1-05 desfeito-de-salvos (ZtwJg): a reversao ja aconteceu.
static void fabricarDesfeitoSalvos(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "Undone: Arrival left your list");
  r.nBlocos = 1;
  SenseBloco *ba = &r.blocos[0];
  ba->tipo = SENSE_B_ACAO;
  ba->acaoTipo = SENSE_AC_CRIAR_LISTA;
  ba->acaoExecutada = 1;
  ba->acaoDesfeita = 1;
  snprintf(ba->cabecalho, sizeof ba->cabecalho, "%s", r.fala);
  snprintf(ba->acaoResumo, sizeof ba->acaoResumo, "Nothing else changed. Ask again if you want.");
  fato(ba, "pill:desfazer-voltar", "Back to the answer");
  r.temUndo = 1;
  r.undoDisponivel = 0;
  r.undoDesfeito = 1;
  publicar(&r, NULL);
}

// O1-06 erro (xC9fh).
static void fabricarErro(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "The answer didn't arrive");
  r.nBlocos = 1;
  r.blocos[0].tipo = SENSE_B_TEXTO;
  snprintf(r.blocos[0].corpo, sizeof r.blocos[0].corpo,
           "The request took too long or the network failed midway. Try again.");
  r.geracao = ++GEN;
  senseui_shot_limpar_frase();
  senseacao_shot_definir_estado(SENSE_EST_ERRO, &r);
  if (!senseui_aberto()) senseui_abrir(0);
  {
    SenseResposta copia = {0};
    senseacao_shot_resp(&copia);
    senseui_shot_aplicar_resp(&copia);
  }
  {
    const char *frase = "something short for tonight";
    for (size_t i = 0; i < strlen(frase); i++) {
      SDL_Event texto = { .text = { .type = SDL_TEXTINPUT } };
      texto.text.text[0] = frase[i];
      texto.text.text[1] = 0;
      senseui_evento(&texto);
    }
  }
  bombearOverlay(12);
}

// O1-07 vazio/pronto-sem-titulos (lSR68): zero titulo + 3 sugestoes com glifo.
static void fabricarVazio(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "I found no horror under 1 h 30 that you haven't seen");
  r.nBlocos = 1;
  r.blocos[0].tipo = SENSE_B_TEXTO;
  snprintf(r.blocos[0].corpo, sizeof r.blocos[0].corpo,
           "From your history, you've seen all 4 on your services. I can loosen the request a bit:");
  sugestao(&r, "Allow up to 2 h");
  sugestao(&r, "Include ones I've seen");
  sugestao(&r, "Thriller instead of horror");
  publicar(&r, NULL);
}

// O2-01 texto (ECIpi).
static void fabricarTexto(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "Yes, if you like slow-burn mystery");
  r.nBlocos = 1;
  r.blocos[0].tipo = SENSE_B_TEXTO;
  snprintf(r.blocos[0].corpo, sizeof r.blocos[0].corpo,
           "Severance follows employees who split their work memories from their life outside. "
           "Season 1 has 9 episodes of about 50 minutes and ends on a strong cliffhanger. "
           "You rated Arrival and Past Lives highly, and they share the same pace.");
  sugestao(&r, "Where did I stop?");
  sugestao(&r, "Something similar but shorter");
  (&r.blocos[0])->nTitulos = 1; stitle(&(&r.blocos[0])->titulos[0], 2, "");  /* capa (SENSE.md 7/8) */
  publicar(&r, NULL);
}

// O2-04/O2-05 comparar (UWCYc/nS9qV) — 2 ou 3 colunas.
static void fabricarComparar(int nCols) {
  static const int IDX[3] = { 15, 16, 17 };   // The Thing, Dune, Blade Runner
  SenseResposta r = {0};
  // nS9qV: a manchete do comparar-3 fala dos TRES titulos — repetir a fala
  // do comparar-2 aqui e o deslize que o spec cobra.
  // UWCYc/nS9qV: a fala cita os titulos EXATOS das colunas exibidas — The
  // Thing (109 min, 82%) e Dune (155 min, 80%) no par, e o mais curto dos
  // tres e The Thing (109 min contra 117 de Blade Runner e 155 de Dune).
  if (nCols == 3)
    snprintf(r.fala, sizeof r.fala,
             "All three are well rated; the shortest is The Thing");
  else
    snprintf(r.fala, sizeof r.fala,
             "Dune is longer and faster-paced; The Thing is shorter and more cerebral");
  r.nBlocos = 1;
  SenseBloco *bc = &r.blocos[0];
  bc->tipo = SENSE_B_COMPARAR;
  bc->nTitulos = nCols;
  for (int i = 0; i < nCols; i++) stitle(&bc->titulos[i], IDX[i], "");
  {
    // fatos[linha*cols+col]: Why/Rating/Where/Pace por coluna
    static const char *ROT[4] = { "Rating", "Where", "Pace", "Why" };
    static const char *VAL[3][4] = {
      { "8.7 on TMDB", "Prime Video", "Slow, cerebral", "You loved Arrival" },
      { "8.7 on TMDB", "Netflix", "Fast, dense", "Ana gave it 5 stars" },
      { "8.8 on TMDB", "Netflix", "Layered, tense", "3 friends finished it" }
    };
    for (int linha = 0; linha < 4; linha++)
      for (int col = 0; col < nCols; col++)
        fato(bc, ROT[linha], VAL[col][linha]);
  }
  sugestao(&r, "Open in Compare");
  if (nCols < 3) sugestao(&r, "Which fits before 23:00?");   /* nS9qV: so Comparar */
  publicar(&r, NULL);
}

// O3-01 acao-retomar-episodio (WKvNe): hero com progresso e 2 pilulas.
static void fabricarRetomarEpisodio(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "Severance");
  r.nBlocos = 1;
  SenseBloco *ba = &r.blocos[0];
  ba->tipo = SENSE_B_ACAO;
  ba->acaoTipo = SENSE_AC_RETOMAR_ADDON;
  snprintf(ba->cabecalho, sizeof ba->cabecalho, "Severance");
  snprintf(ba->acaoResumo, sizeof ba->acaoResumo,
           "Season 2, episode 4 · 22 min left. You stopped yesterday at 23:10.");
  fato(ba, "progresso", "62");
  fato(ba, "pill:retomar", "Resume S2 E4");
  fato(ba, "pill:inicio", "From the start of the episode");
  ba->nTitulos = 1; stitle(&ba->titulos[0], 2, "");  /* capa (SENSE.md 7/8) */
  publicar(&r, NULL);
}

// O3-02 acao-abrir (tNHPB): hero do titulo com Open primaria + Save.
static void fabricarAcaoAbrir(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "Dune: Part Two");
  r.nBlocos = 1;
  SenseBloco *ba = &r.blocos[0];
  ba->tipo = SENSE_B_ACAO;
  ba->acaoTipo = SENSE_AC_ABRIR_TELA;
  snprintf(ba->cabecalho, sizeof ba->cabecalho, "Dune: Part Two");
  snprintf(ba->acaoResumo, sizeof ba->acaoResumo,
           "2024 · 166 min · Max. Not watched yet. Portuguese audio and 4K available.");
  fato(ba, "hero", "");
  fato(ba, "pill:nav", "Open");
  fato(ba, "pill:sec", "Save");
  ba->nTitulos = 1; stitle(&ba->titulos[0], 5, "");  /* capa (SENSE.md 7/8) */
  publicar(&r, NULL);
}

// O3-03 acao-indisponivel-com-data (z0ztCB).
static void fabricarAcaoIndisponivel(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "Oppenheimer");
  r.nBlocos = 1;
  SenseBloco *ba = &r.blocos[0];
  ba->tipo = SENSE_B_ACAO;
  ba->acaoTipo = SENSE_AC_RETOMAR_ADDON;
  ba->acaoBloqueada = 1;
  snprintf(ba->cabecalho, sizeof ba->cabecalho, "Oppenheimer");
  snprintf(ba->acaoResumo, sizeof ba->acaoResumo,
           "It's not on any of your services right now. The Max date (December 12) is only for "
           "reference: the alert comes when one of your add-ons has a source.");
  fato(ba, "pill:sec", "Open");
  fato(ba, "pill:sec", "Alert me when there's a source");
  fato(ba, "pill:sec", "See similar");
  ba->nTitulos = 1; stitle(&ba->titulos[0], 22, "");  /* capa (SENSE.md 7/8) */
  publicar(&r, NULL);
}

// O7-01/O7-02 pergunta guiada (xenpq/JJRj8) — passo 2 ou 3 de 3.
static void fabricarPergunta(int passo, int aposPular) {
  SenseResposta r = {0};
  if (!aposPular) {
    snprintf(r.fala, sizeof r.fala, "How much time do you have?");
  } else {
    snprintf(r.fala, sizeof r.fala, "Who's watching with you?");
  }
  r.nBlocos = 1;
  SenseBloco *bp = &r.blocos[0];
  bp->tipo = SENSE_B_PERGUNTA;
  snprintf(bp->cabecalho, sizeof bp->cabecalho, "%s", r.fala);
  snprintf(bp->acaoValor, sizeof bp->acaoValor, "%d,3", passo);
  /* O7 ligado ao motor: a pergunta carrega a marca da escolha guiada */
  snprintf(bp->acaoAlvo, sizeof bp->acaoAlvo, "%s", aposPular ? "escolha guiada|" : "escolha guiada|tempo");
  if (!aposPular) {
    fato(bp, "Under 1 h", "Episode or short");
    fato(bp, "Up to 2 h", "A movie");
    fato(bp, "All night", "Binge or epic");
    fato(bp, "Doesn't matter", "Up to you");
  } else {
    fato(bp, "Just me", "Your taste only");
    fato(bp, "With someone", "Blend both tastes");
    fato(bp, "The family", "Safe for everyone");
    fato(bp, "Doesn't matter", "Up to you");
    // JJRj8: a nota "You skipped ..." sob a pilula Pular.
    snprintf(bp->corpo, sizeof bp->corpo, "%s",
             i18n("Você pulou “Quanto tempo você tem?”."));
  }
  publicar(&r, NULL);
}

// O7-08 novidade (Ywqy5): passo 1 de 3, duas opcoes e Tanto faz largo.
static void fabricarNovidade(void) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "Algo novo ou já conhecido?");
  snprintf(r.intencao, sizeof r.intencao, "escolha_guiada");
  r.nBlocos = 1;
  SenseBloco *bp = &r.blocos[0];
  bp->tipo = SENSE_B_PERGUNTA;
  snprintf(bp->cabecalho, sizeof bp->cabecalho, "%s", r.fala);
  snprintf(bp->acaoValor, sizeof bp->acaoValor, "1,3");
  snprintf(bp->acaoAlvo, sizeof bp->acaoAlvo, "escolha guiada|novidade");
  snprintf(bp->corpo, sizeof bp->corpo, "Os títulos que você já começou também entram em “Já conheço”.");
  fato(bp, "Algo novo", "255 títulos");
  fato(bp, "Já conheço", "119 títulos");
  fato(bp, "Tanto faz", "Pode misturar os dois");
  publicar(&r, NULL);
}

// F-27/F-28 (lsUsf/Fc5Pp): resultado guiado com dois titulos ou vazio.
static void fabricarGuiadaResultado(int n) {
  static const int IDX[2] = { 13, 12 };
  SenseResposta r = {0};
  snprintf(r.intencao, sizeof r.intencao, "escolha_guiada");
  snprintf(r.fala, sizeof r.fala, n ? "Para os seus 90 minutos" : "Para os seus 30 minutos");
  r.nBlocos = 1;
  SenseBloco *bt = &r.blocos[0];
  bt->tipo = SENSE_B_TITULOS;
  snprintf(bt->cabecalho, sizeof bt->cabecalho, "%s", r.fala);
  snprintf(bt->corpo, sizeof bt->corpo, "%s", n ? "Comédia · Filmes" : "Nada no seu catálogo cabe. Tente mais tempo ou outro clima.");
  bt->nTitulos = n;
  for (int i = 0; i < n; i++) stitle(&bt->titulos[i], IDX[i], NULL);
  sugestao(&r, "Me ajuda a escolher de novo");
  publicar(&r, NULL);
}

// I1/I2 (ilha): o pedido recolhido na pilula do relogio. Abre o overlay com
// a frase, poe o estado, Voltar recolhe e a foto e da ilha sobre a cena.
static void fotoIlha(const char *nome, SenseEstado est, const SenseResposta *r, const char *frase) {
  char png[1024];
  abrirLimpo();
  senseui_shot_definir_frase(frase);
  senseacao_shot_definir_estado(est, r);
  bombearOverlay(8);
  { SDL_Event ev; SDL_zero(ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_ESCAPE; senseui_evento(&ev); }
  for (int q = 0; q < 60; q++) {
    RELOGIO += 20;
    senseui_atualizar(0.02f, RELOGIO);
    fluxo00_shot_quadro(QUADRO, RELOGIO);
    desenharCenaBase();
    ilha_relogio_visivel(1);
    ilha_posicionar(0);
    ilha_desenhar(RELOGIO);
    senseui_desenhar(RELOGIO);
    tex_novo_quadro(); tex_bombear(8);
  }
  snprintf(png, sizeof png, "%s/%s.png", APPDIR, nome);
  fluxo00_shot_png(QUADRO, png);
  printf("[shot] %s\n", png);
}

// O7-03 fallback (SfyXN): a pergunta falhou e caiu numa resposta de titulos.
static void fabricarPerguntaFallback(void) {
  static const int IDX[4] = { 9, 14, 18, 19 };   // The Thing, Fight Club, Django, Departed
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "I couldn't narrow it down — here are 4 solid picks");
  snprintf(r.intencao, sizeof r.intencao, "escolha_guiada");
  r.nBlocos = 1;
  SenseBloco *bt = &r.blocos[0];
  bt->tipo = SENSE_B_TITULOS;
  snprintf(bt->cabecalho, sizeof bt->cabecalho, "4 solid picks for tonight");
  // SfyXN: a legenda explica POR QUE a pergunta caiu no fallback — sem ela
  // a prancha nao fecha (subtitulo explicativo do pergunta-guiada-fallback).
  snprintf(bt->corpo, sizeof bt->corpo,
           "You only answered the mood (Light). For something more on target, redo the questions.");
  bt->nTitulos = 4;
  for (int i = 0; i < 4; i++) stitle(&bt->titulos[i], IDX[i], NULL);
  sugestao(&r, "Try the guided questions again");
  sugestao(&r, "Something lighter");
  publicar(&r, NULL);
}

// O7-04/05/06 diagnostico em cadeia (V0kx8c/padeP/wQKcx).
static void fabricarDiag(const char *fala, const char *amostraRot, const char *amostraTxt,
                         const char *avisoTitulo, const char *avisoCorpo,
                         const char *n1r, const char *n1d, const char *n2r, const char *n2d,
                         const char *n3r, const char *n3d, int comPilulas,
                         const char *chartSerie, const char *chartPausas) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "%s", fala);
  r.nBlocos = 1;
  SenseBloco *bd = &r.blocos[0];
  bd->tipo = SENSE_B_DIAG;
  snprintf(bd->cabecalho, sizeof bd->cabecalho, "%s", fala);
  snprintf(bd->corpo, sizeof bd->corpo, "%s", avisoCorpo);
  fato(bd, amostraRot, amostraTxt);
  fato(bd, n1r, n1d);
  fato(bd, n2r, n2d);
  fato(bd, n3r, n3d);
  if (chartSerie) {
    // padeP: o painel so desenha barras de leituras MEDIDAS — o fixture da
    // sessao com stall alimenta a serie realista (24 leituras de 1 s, com os
    // mergulhos que esvaziaram a reserva duas vezes) em vez da janela
    // sintetica que o caminho real nao fabrica mais.
    char serie[64], pbuf[64];
    snprintf(serie, sizeof serie, "chart:%s", chartSerie);
    fato(bd, serie, "");
    if (chartPausas) {
      snprintf(pbuf, sizeof pbuf, "pauses:%s", chartPausas);
      fato(bd, pbuf, "");
    }
  }
  if (comPilulas) {
    fato(bd, "pill:sec", "See other sources");
    fato(bd, "pill:tentar", "Try again");
  }
  (void)avisoTitulo;
  publicar(&r, NULL);
}
// ---------------------------------------------------------------------------
// ROTEIRO INTERATIVO — escolha5, sofa, tv e mix pelo fluxo de producao
// ---------------------------------------------------------------------------

// O3-04..06 escolha5: abre o fluxo real e navega pelas paginas. Devolve o
// numero de itens na pagina atual (para alternar marcas de verdade).
static int abrirEscolha5(void) {
  abrirLimpo();
  senseui_fechar();
  senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_ESCOLHA5 });
  bombearOverlay(8);
  return senseacao_escolha5_ativo();
}

// Marca os primeiros `n` titulos da pagina corrente pelos ids da resposta.
static void marcarEscolha5NaPagina(SenseResposta *resp, int n) {
  if (!resp || resp->nBlocos < 1) return;
  SenseBloco *bl = &resp->blocos[0];
  for (int i = 0; i < bl->nTitulos && n > 0; i++) {
    if (!senseacao_escolha5_selecionado(bl->titulos[i].tipo, bl->titulos[i].imdb)) {
      if (senseacao_escolha5_alternar(bl->titulos[i].tipo, bl->titulos[i].imdb)) n--;
    }
  }
  bombearOverlay(6);
}

static void abrirSofa(void) {
  abrirLimpo();
  senseui_fechar();
  senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_SOFA });
  bombearOverlay(8);
}

static void abrirTv(void) {
  abrirLimpo();
  senseui_fechar();
  senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_AVALIAR_TV });
  bombearOverlay(8);
}

static void abrirMix(int tipo) {
  abrirLimpo();
  senseui_fechar();
  senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_MIX, .arg = tipo });
  bombearOverlay(8);
}

// W9f8qA/s9twd/G6MdXo: a sessao de sofa com os 3 participantes, a fileira
// de titulos em comum e as pilulas da prancha. modo 0 = ativa, 1 = sessao
// encerrada, 2 = encerrar desfeito.
static void fabricarSofaSessao(int modo) {
  static const int IDX[4] = { 0, 11, 2, 14 };   // EEAAO, Blade Runner, Severance, Fight Club
  static const char *MOT[4] = {
    "All three rated it high", "Ana and Bruno want to watch",
    "Series · 30 min per episode", "You and Bruno loved it"
  };
  SenseResposta r = {0};
  if (modo == 1) snprintf(r.fala, sizeof r.fala, "Couch session ended");
  else if (modo == 2) snprintf(r.fala, sizeof r.fala, "You, Ana and Bruno are back together");   /* s9twd */
  else snprintf(r.fala, sizeof r.fala, "4 titles all three will like");
  r.nBlocos = 1;
  SenseBloco *ba = &r.blocos[0];
  ba->tipo = SENSE_B_ACAO;
  ba->acaoTipo = SENSE_AC_SOFA;
  ba->acaoExecutada = 1;
  if (modo == 2) ba->acaoDesfeita = 1;
  snprintf(ba->cabecalho, sizeof ba->cabecalho, "%s", r.fala);
  if (modo == 0)
    snprintf(ba->acaoResumo, sizeof ba->acaoResumo, "You, Ana and Bruno · session since 20:40");
  else if (modo == 1)
    snprintf(ba->acaoResumo, sizeof ba->acaoResumo, "Recommendations are just yours again. Ana and Bruno get nothing.");
  else
    snprintf(ba->acaoResumo, sizeof ba->acaoResumo, "You, Ana and Bruno · session since 20:40");
  if (modo != 1) {
    fato(ba, "part:Y", "You");
    fato(ba, "part:A", "Ana");
    fato(ba, "part:B", "Bruno");
  }
  if (modo == 1) {
    r.temUndo = 1;
    r.undoDisponivel = 1;
    snprintf(r.undoResumo, sizeof r.undoResumo, "End couch session");
    fato(ba, "pill:desfazer", "Undo");
    fato(ba, "pill:sec", "Close");
    // G6MdXo: a nota de validade do desfazer fecha a cena.
    snprintf(ba->corpo, sizeof ba->corpo, "Undo works until your next request");
  } else {
    fato(ba, "pill:sec", "Change who's on the couch");
    fato(ba, "pill:encerrar", "End session");
  }
  if (modo != 1) {
    SenseBloco *bt = &r.blocos[r.nBlocos++];
    bt->tipo = SENSE_B_TITULOS;
    bt->nTitulos = 4;
    for (int i = 0; i < 4; i++) stitle(&bt->titulos[i], IDX[i], MOT[i]);
  }
  publicar(&r, NULL);
}

// ---------------------------------------------------------------------------
// CABE NA SUA NOITE — fabricado (a motor nao emite o formato dedicado)
// ---------------------------------------------------------------------------
static void fabricarCabeNoite(int comTitulos) {
  SenseResposta r = {0};
  snprintf(r.fala, sizeof r.fala, "3 titles fit before 23:30 · it's 21:40 now");
  r.nBlocos = 1;
  SenseBloco *bt = &r.blocos[0];
  bt->tipo = comTitulos ? SENSE_B_TITULOS : SENSE_B_TEXTO;
  if (comTitulos) {
    static const int IDX[4] = { 4, 13, 18, 2 };   // Hangover, No Country, Django, Severance
    static const char *MOT[4] = {
      "100 min · 10 min to spare", "106 min · tight but fits",
      "110 min · fits exactly", "Unknown length"
    };
    // HIAFt: a manchete e a fala ("3 titles fit ..."); a linha "I counted
    // 1 h 50 free ..." sai como legenda sob o titulo.
    snprintf(bt->cabecalho, sizeof bt->cabecalho, "%s", r.fala);
    snprintf(bt->corpo, sizeof bt->corpo, "I counted 1 h 50 free. Sorted from most spare time to least.");
    bt->nTitulos = 4;
    for (int i = 0; i < 4; i++) stitle(&bt->titulos[i], IDX[i], MOT[i]);
    snprintf(r.fala, sizeof r.fala, "3 titles fit before 23:30 · it's 21:40 now");
  } else {
    snprintf(r.fala, sizeof r.fala, "Nothing fits before 22:00 · it's 21:40 now");
    snprintf(bt->corpo, sizeof bt->corpo,
             "You have 20 minutes. The shortest one you haven't seen is 42 minutes.");
    sugestao(&r, "Until 22:30");
    sugestao(&r, "A short episode");
    sugestao(&r, "Continue Severance tomorrow");
    publicar(&r, NULL);
    return;
  }
  sugestao(&r, "Movies only");
  sugestao(&r, "Until midnight");
  publicar(&r, NULL);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados);
  dados_iniciar("deploy/app/art");
  assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n"));
  ajustes_dir(dados);
  QUADRO = fluxo00_shot_iniciar("Fluxo 04 Overlay");
  gfx_icones_dir("deploy/app/art");
  salvos_iniciar();
  sorg_carregar();
  seedCatalogo();
  seedPerfisSofa();
  seedGostos();
  seedTvMedicoes();
  farolsinal_iniciar();
  sensesofa_teste_sincrono(1);

  {
    char appDir[512];
    snprintf(appDir, sizeof appDir, "%s/app", argv[1]);
    mkdir(argv[1], 0775);
    mkdir(appDir, 0775);
    snprintf(APPDIR, sizeof APPDIR, "%s", appDir);
  }

  // O CONTRATO DO LOTE segue passando no MESMO binario (run-gates o exige).
  fluxo04_testar_dock();
  fluxo04_testar_sense_overlay();
  fluxo04_testar_diagnostico_sem_amostras();
  fluxo04_testar_lote5_blocos();
  fluxo04_testar_fileira_e_mix();
  fluxo04_testar_motion_e_explorar(dados);
  fluxo04_testar_revisao_p1(dados);
  limparFixturesContrato();
#ifdef NV_SHOT_HOOKS
  senseui_shot_limpar_frase();
  senseui_shot_hora("20:14");
#endif
  printf("[contrato] fluxo04_dock_contract ok\n");

  // O contrato e os refs usam vidroLocal 0 (Vidro ligado, ajustes_vidro() == 1);
  // o modo Solido (vidroLocal 1, ajustes_vidro() == 0) tem prova dedicada ao fim.
  assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n"));
  ajustes_dir(dados);
  assert(ajustes_vidro());
  seedPerfisSofa();
  seedGostos();
  seedTvMedicoes();
  farolsinal_iniciar();

  // ============================ O1 · estados ===============================

  // O1-01 ouvindo (unHGa) · foco no campo (microfone ativo)
  {
    abrirLimpo();
    /* unHGa: Ask Sense pela Dock = escuta compacta (sem painel), so a luz na
     * pilula do relogio da ilha. */
    senseui_fechar();
    bombearOverlay(30);
    senseui_abrir_dock();
    senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
    senseui_shot_limpar_frase();
    senseui_shot_set_ouvindo(1);
    senseui_shot_set_parcial("something short for tonight, no hor…");
    for (int i = 0; i < 30; i++) {
      RELOGIO += 30;
      senseui_atualizar(0.03f, RELOGIO);
    }
    fotoComIlha = 1;
    fotoOverlay("O1-01", "unHGa");
    fotoComIlha = 0;
    senseui_shot_set_ouvindo(0);
    senseui_shot_set_parcial("");
  }

  // O1-02 pensando (nX81D) · foco no Cancelar pedido
  {
    fabricarPensando();
    fotoOverlay("O1-02", "nX81D");
  }

  // O1-03 pronto-titulos (RTtYK) · foco no 1o poster
  {
    static const int IDX[5] = { 4, 11, 12, 13, 18 };
    fabricarTitulos5("5 titles under 2 h you haven't seen",
                     "5 titles under 2 h you haven't seen", IDX, NULL,
                     "Only comedies", "Even shorter");
    senseui_shot_definir_foco(SHOT_TARG_TITULO, -1);
    bombearOverlay(4);
    fotoOverlay("O1-03", "RTtYK");
  }

  // O1-04 feito (b4bJ5z) · foco no Desfazer
  {
    fabricarFeitoSalvos();
    senseui_shot_definir_foco(SHOT_TARG_DESFAZER, -1);
    bombearOverlay(4);
    fotoOverlay("O1-04", "b4bJ5z");
  }

  // O1-05 desfeito-de-salvos (ZtwJg) · foco no Voltar a resposta
  {
    fabricarDesfeitoSalvos();
    senseui_shot_definir_foco(SHOT_TARG_ACAO_SEC, -1);
    bombearOverlay(4);
    assert(senseui_shot_wash_modo() == 3);
    fotoOverlay("O1-05", "ZtwJg");
  }

  // O1-06 erro (xC9fh) · foco no Tentar de novo
  {
    fabricarErro();
    fotoOverlay("O1-06", "xC9fh");
  }

  // O1-07 vazio (lSR68) · foco na 1a sugestao
  {
    fabricarVazio();
    senseui_shot_definir_foco(SHOT_TARG_SUG_RESP, -1);
    bombearOverlay(4);
    fotoOverlay("O1-07", "lSR68");
  }

  // ============================ O2 · formatos ==============================

  // O2-01 texto (ECIpi) · foco na 1a sugestao
  {
    fabricarTexto();
    senseui_shot_definir_foco(SHOT_TARG_SUG_RESP, -1);
    bombearOverlay(4);
    fotoOverlay("O2-01", "ECIpi");
  }

  // O2-02 titulos-com-5 (PHXXT) · foco no 1o poster
  {
    static const int IDX[5] = { 0, 5, 10, 15, 17 };
    fabricarTitulos5("The 5 movies your friends loved most",
                     "The 5 movies your friends loved most", IDX, NULL,
                     "Only ones I haven't seen", "Compare the top three");
    senseui_shot_definir_foco(SHOT_TARG_TITULO, -1);
    bombearOverlay(4);
    fotoOverlay("O2-02", "PHXXT");
  }

  // O2-03 titulos-rota-para-sugestoes (WGjOU) · foco na 1a sugestao
  {
    static const int IDX[5] = { 2, 3, 6, 7, 8 };
    fabricarTitulos5("The 5 movies your friends loved most",
                     "The 5 movies your friends loved most", IDX, NULL,
                     "Only ones I haven't seen", "Compare the top three");
    senseui_shot_definir_foco(SHOT_TARG_SUG_RESP, -1);
    bombearOverlay(4);
    fotoOverlay("O2-03", "WGjOU");
  }

  // O2-04 comparar-2 (UWCYc) · foco no Abrir da 1a coluna
  {
    fabricarComparar(2);
    senseui_shot_definir_foco(SHOT_TARG_TITULO, -1);
    bombearOverlay(4);
    fotoOverlay("O2-04", "UWCYc");
  }

  // O2-05 comparar-3 (nS9qV) · foco na 2a coluna
  {
    fabricarComparar(3);
    senseui_shot_definir_foco(SHOT_TARG_TITULO, 1);
    bombearOverlay(4);
    fotoOverlay("O2-05", "nS9qV");
  }

  // ============================ O3 · acao e escolha 5 ======================

  // O3-01 acao-retomar-episodio (WKvNe) · foco no Retomar T2 E4
  {
    fabricarRetomarEpisodio();
    senseui_shot_definir_foco(SHOT_TARG_ACAO_SEC, -1);
    bombearOverlay(4);
    fotoOverlay("O3-01", "WKvNe");
  }

  // O3-02 acao-abrir (tNHPB) · foco na acao primaria
  {
    fabricarAcaoAbrir();
    senseui_shot_definir_foco(SHOT_TARG_ACAO_NAV, -1);
    bombearOverlay(4);
    fotoOverlay("O3-02", "tNHPB");
  }

  // O3-03 acao-indisponivel-com-data (z0ztCB) · foco no aviso de fonte
  {
    fabricarAcaoIndisponivel();
    // z0ztCB: o foco esperado e "Alert me when there's a source" — a
    // primeira pilula secundaria ("Open") e inerte na acao bloqueada.
    senseui_shot_definir_foco(SHOT_TARG_ACAO_SEC, 1);
    bombearOverlay(4);
    fotoOverlay("O3-03", "z0ztCB");
  }
  // O3-04 escolha-5-pagina-2 (QktOE) · foco no 1o poster
  {
    if (abrirEscolha5()) {
      // 2 marcas na pagina 1 (o "Finish · 2 of 5" do ref), depois avanca.
      SenseResposta cur = {0};
      senseacao_estado(&cur);
      marcarEscolha5NaPagina(&cur, 2);
      senseacao_pagina_mover(1);
      bombearOverlay(8);
      senseui_shot_definir_foco(SHOT_TARG_E5_CARD, -1);
      bombearOverlay(4);
    }
    fotoOverlay("O3-04", "QktOE");
  }

  // O3-05 ultima-pagina-concluir-bloqueado (fE6E9) · foco no Concluir
  {
    senseacao_pagina_mover(99);
    bombearOverlay(8);
    {
      // a ultima pagina do ref traz 4 marcas: completa mais 2 aqui.
      SenseResposta cur = {0};
      senseacao_estado(&cur);
      marcarEscolha5NaPagina(&cur, 2);
    }
    senseui_shot_definir_foco(SHOT_TARG_E5_CONCLUIR, -1);
    bombearOverlay(4);
    fotoOverlay("O3-05", "fE6E9");
  }

  // O3-06 quinta-marca (lPgMf) · foco no Concluir liberado
  {
    senseacao_pagina_mover(-99);
    bombearOverlay(6);
    {
      // completa as 5 marcas de verdade, varrendo as paginas
      SenseResposta cur = {0};
      senseacao_estado(&cur);
      marcarEscolha5NaPagina(&cur, 5);
      int tentativas = 0;
      while (senseacao_escolha5_contagem() < 5 && tentativas < 6) {
        senseacao_pagina_mover(1);
        bombearOverlay(6);
        memset(&cur, 0, sizeof cur);
        senseacao_estado(&cur);
        marcarEscolha5NaPagina(&cur, 5 - senseacao_escolha5_contagem());
        tentativas++;
      }
      // a prancha mostra a ultima pagina com as marcas completas
      senseacao_pagina_mover(99);
      bombearOverlay(6);
    }
    senseui_shot_definir_foco(SHOT_TARG_E5_CONCLUIR, -1);
    bombearOverlay(4);
    fotoOverlay("O3-06", "lPgMf");
    senseacao_escolha5_descartar();
  }

  // ============================ O4 · sofa ==================================

  // O4-01 sofa-com-5-perfis (swGsx) · foco no Combinar
  {
    seedPerfisSofaLista(NULL, 5, 0);
    abrirSofa();
    // You (perfil 1) ja abre marcado; marca Ana (2) de verdade para o
    // Combinar acender — as marcas do ref.
    senseacao_sofa_alternar(2);
    bombearOverlay(6);
    senseui_shot_definir_foco(SHOT_TARG_SOFA_COMBINAR, -1);
    bombearOverlay(4);
    fotoOverlay("O4-01", "swGsx");
  }

  // O4-02 sofa-com-8-perfis (o9z2A) · foco no perfil do trilho
  {
    // O ref mostra so o You marcado — o Combinar pede "mark 2" e dorme
    // (o You ativo nao conta para o minimo nas pranchas).
    seedPerfisSofaLista(NULL, 8, 0);
    abrirSofa();
    bombearOverlay(4);
    bombearOverlay(6);
    senseui_shot_definir_foco(SHOT_TARG_SOFA_PERFIL, -1);
    bombearOverlay(4);
    fotoOverlay("O4-02", "o9z2A");
  }

  // O4-03 perfil-indisponivel (pKO1L) · foco na Gabi (indisponivel)
  {
    // A prancha lista 7 perfis sem o You ativo: Ana..Fabio elegiveis e a
    // Gabi, no fim do trilho, sem consentimento registrado nesta TV. O
    // You sai da grade porque ninguem marcou nada e a conta volta para o
    // perfil 1 — aqui o trilho inteiro e de convidados.
    {
      static const char *const SEM_YOU[7] = {
        "Ana", "Bruno", "Carla", "Diego", "Elisa", "Fabio", "Gabi"
      };
      seedPerfisSofaLista(SEM_YOU, 7, 7);
    }
    abrirSofa();
    senseui_shot_definir_foco(SHOT_TARG_SOFA_PERFIL, 7);
    bombearOverlay(4);
    fotoOverlay("O4-03", "pKO1L");
  }

  // O4-04 sessao-ativa (W9f8qA) · foco no 1o titulo em comum
  {
    fabricarSofaSessao(0);
    senseui_shot_definir_foco(SHOT_TARG_TITULO, -1);
    bombearOverlay(4);
    assert(senseui_shot_sofa_pills_visiveis() == 2);
    assert(senseui_shot_targ_bloco(SHOT_TARG_ACAO_SEC, 3) == 0);
    assert(senseui_shot_targ_bloco(SHOT_TARG_ACAO_SEC, 4) == 0);
    fotoOverlay("O4-04", "W9f8qA");
  }

  // O4-05 encerrado (G6MdXo) · foco no Desfazer
  {
    fabricarSofaSessao(1);
    senseui_shot_definir_foco(SHOT_TARG_DESFAZER, -1);
    bombearOverlay(4);
    fotoOverlay("O4-05", "G6MdXo");
  }

  // O4-06 encerrar-desfeito (s9twd) · foco no 1o titulo em comum
  {
    fabricarSofaSessao(2);
    senseui_shot_definir_foco(SHOT_TARG_TITULO, -1);
    bombearOverlay(4);
    assert(senseui_shot_sofa_pills_visiveis() == 2);
    assert(senseui_shot_targ_bloco(SHOT_TARG_ACAO_SEC, 3) == 0);
    assert(senseui_shot_targ_bloco(SHOT_TARG_ACAO_SEC, 4) == 0);
    assert(senseui_shot_wash_modo() == 3);
    fotoOverlay("O4-06", "s9twd");
    senseacao_sofa_descartar();
  }

  // ============================ O5 · avaliar tv ============================

  // O5-01 pagina-1-de-2 (kMHPu) · foco no Aplicar ajustes
  {
    abrirTv();
    senseui_shot_definir_foco(SHOT_TARG_TV_APLICAR, -1);
    bombearOverlay(4);
    fotoOverlay("O5-01", "kMHPu");
  }

  // O5-02 pagina-2-de-2 (J9lLHH) · foco no Anterior
  {
    senseacao_pagina_mover(1);
    bombearOverlay(8);
    senseui_shot_definir_foco(SHOT_TARG_PAG_ANT, -1);
    bombearOverlay(4);
    fotoOverlay("O5-02", "J9lLHH");
  }

  // O5-03 aplicado (ULSpU) · foco no Desfazer tudo
  {
    senseacao_pagina_mover(-1);
    senseacao_tv_aplicar();
    bombearOverlay(8);
    senseui_shot_definir_foco(SHOT_TARG_TV_DESFAZER, -1);
    bombearOverlay(4);
    fotoOverlay("O5-03", "ULSpU");
  }

  // O5-04 conflito-ao-desfazer (lNeHX) · foco no Desfazer tudo
  {
    // Conflito: os ajustes mudaram depois da aplicacao — o caminho de
    // producao rejeita a reversao e a caixa de status aparece.
    dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\nfonteHdrLocal 0\n");
    ajustes_dir(dados);
    senseacao_tv_desfazer_tudo();
    bombearOverlay(8);
    senseui_shot_definir_foco(SHOT_TARG_TV_DESFAZER, -1);
    bombearOverlay(4);
    fotoOverlay("O5-04", "lNeHX");
  }

  // O5-05 falha-ao-reverter (TX63f) · foco no Desfazer tudo
  {
    // Falha de persistencia pelo caminho de producao: o pacote e aplicado
    // de novo e a escrita do undo falha na etapa 1 — o undo fica ativo com
    // o aviso "Failed to save." e a moldura volta ao estado aplicado.
    dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n");
    ajustes_dir(dados);
    senseacao_tv_descartar();
    abrirTv();
    bombearOverlay(4);
    senseacao_tv_aplicar();
    bombearOverlay(8);
    ajustes_teste_sense_falha_etapa(1);
    senseacao_tv_desfazer_tudo();
    ajustes_teste_sense_falha_etapa(0);
    bombearOverlay(8);
    senseui_shot_definir_foco(SHOT_TARG_TV_DESFAZER, -1);
    bombearOverlay(4);
    fotoOverlay("O5-05", "TX63f");
  }

  // O5-06 desfeito (z2rMRb) · foco no Aplicar ajustes
  {
    // desfaz a vez do pacote que ficou aplicado no O5-05 (o undo anterior
    // falhou de proposito) — a gravacao em memoria volta ao antes e o
    // ciclo aplicar/desfazer sai completo, como na prancha.
    senseacao_tv_desfazer_tudo();
    bombearOverlay(6);
    dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n");
    ajustes_dir(dados);
    senseacao_tv_descartar();
    abrirTv();
    senseacao_tv_aplicar();
    bombearOverlay(6);
    senseacao_tv_desfazer_tudo();
    bombearOverlay(8);
    senseui_shot_definir_foco(SHOT_TARG_TV_APLICAR, -1);
    bombearOverlay(4);
    fotoOverlay("O5-06", "z2rMRb");
    senseacao_tv_descartar();
  }

  // D8-09/10 Saude no painel (yBL1F pagina 1, xXvSU pagina 2): servicos
  // ficticios injetados para mostrar lento, fora em quarentena, Retomar,
  // "O que o Sense mudou" e a paginacao que o Mac real nao tem.
  {
    static SenseSaudeLinha L[8];
    static const char *NOM[8] = { "Comet", "Torrentio", "OpenSubtitles", "Trakt",
                                  "Cinemeta", "TMDB", "Real-Debrid", "AIOStreams" };
    memset(L, 0, sizeof L);
    for (int i = 0; i < 8; i++) {
      snprintf(L[i].nome, sizeof L[i].nome, "%s", NOM[i]);
      snprintf(L[i].chave, sizeof L[i].chave, "shot-%d", i);
      L[i].estado = SENSE_SAUDE_OK; L[i].medianaMs = 180u + (unsigned)i * 37u;
      L[i].amostras = 12; L[i].respostas = 12;
    }
    L[0].estado = SENSE_SAUDE_LENTO; L[0].medianaMs = 6240u;   /* lento = acima do prazo de 5 s */
    L[1].estado = SENSE_SAUDE_FORA; L[1].quarentena = 1; L[1].restamS = 1800u; L[1].respostas = 0;
    L[6].origem = SENSE_SAUDE_DEBRID; L[6].servicoDebrid = 1;
    sensesaude_shot_linhas(L, 8);
    abrirLimpo();
    senseui_fechar();
    senseui_shot_definir_frase("como está minha TV?");
    senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_SAUDE });
    bombearOverlay(10);
    senseui_shot_definir_foco(SHOT_TARG_PAG_PROX, -1);   /* yBL1F: foco no Seguinte */
    bombearOverlay(4);
    fotoOverlay("D8-09", "yBL1F");
    senseui_shot_acionar(SHOT_TARG_PAG_PROX, -1);
    bombearOverlay(10);
    fotoOverlay("D8-10", "xXvSU");
    sensesaude_shot_linhas(NULL, -1);
    senseui_fechar();
  }

  // ============================ O6 · mix e cabe na noite ===================

  // O6-01 mix-pagina-1-de-2 (Ltnmh) · foco no 1o poster
  {
    abrirMix(SENSE_MIX_COMEDIA);
    senseui_shot_definir_foco(SHOT_TARG_MIX_CARD, -1);
    bombearOverlay(4);
    fotoOverlay("O6-01", "Ltnmh");
  }

  // O6-02 sortear-outro (Z01Irc) · foco no Sortear outro
  {
    // Z01Irc: o spec e o estado DEPOIS do embaralhar — aciona o fluxo real
    // para a manchete ganhar o selo "shuffled again" e a fileira mostrar a
    // selecao nova, nunca a mesma pagina do O6-01.
    senseacao_mix_sortear_outro();
    bombearOverlay(8);
    senseui_shot_definir_foco(SHOT_TARG_MIX_SORTEAR, -1);
    bombearOverlay(4);
    fotoOverlay("O6-02", "Z01Irc");
  }

  // O6-03 fixado (D8S0lj) · foco no Desfazer
  {
    // D8S0lj/xL4PF: as pranchas do fixar e da pagina 2 continuam a selecao
    // ORIGINAL do O6-01 (sem o selo "shuffled again") — reabre o mix limpo
    // antes de fixar em vez de herdar o embaralhado do O6-02.
    senseacao_mix_descartar();
    abrirMix(SENSE_MIX_COMEDIA);
    senseacao_mix_fixar_home();
    bombearOverlay(8);
    senseui_shot_definir_foco(SHOT_TARG_MIX_DESFAZER, -1);
    bombearOverlay(4);
    fotoOverlay("O6-03", "D8S0lj");
  }

  // O6-04 mix-pagina-2-de-2 (xL4PF) · foco no 1o poster
  {
    senseacao_mix_desfazer_fixar();
    senseacao_pagina_mover(1);
    bombearOverlay(8);
    senseui_shot_definir_foco(SHOT_TARG_MIX_CARD, -1);
    bombearOverlay(4);
    fotoOverlay("O6-04", "xL4PF");
    senseacao_mix_descartar();
  }

  // O6-05 cabe-na-sua-noite (HIAFt) · foco no 1o titulo
  {
    senseacao_janela_definir(110 * 60);   /* "tenho 1 h 50" */
    fabricarCabeNoite(1);
    senseui_shot_definir_foco(SHOT_TARG_TITULO, -1);
    bombearOverlay(4);
    fotoOverlay("O6-05", "HIAFt");
  }

  // O6-06 cabe-na-sua-noite-sem-titulos (B4nOkh) · foco na 1a sugestao
  {
    senseacao_janela_definir(20 * 60);
    fabricarCabeNoite(0);
    senseui_shot_definir_foco(SHOT_TARG_SUG_RESP, -1);
    bombearOverlay(4);
    fotoOverlay("O6-06", "B4nOkh");
    senseacao_janela_definir(0);
  }
  // ============================ O7 · pergunta e diagnostico ================

  // O7-01 pergunta-passo-2 (xenpq) · foco no 1o cartao
  {
    fabricarPergunta(2, 0);
    senseui_shot_definir_foco(SHOT_TARG_PERGUNTA, -1);
    bombearOverlay(4);
    fotoOverlay("O7-01", "xenpq");
  }

  // O7-02 passo-3-apos-pular (JJRj8) · foco no 1o cartao
  {
    fabricarPergunta(3, 1);
    senseui_shot_definir_foco(SHOT_TARG_PERGUNTA, -1);
    bombearOverlay(4);
    fotoOverlay("O7-02", "JJRj8");
  }

  // F-27 resultado guiado (lsUsf) · foco no 1o titulo; F-28 vazio (Fc5Pp) · foco na sugestao
  {
    fabricarGuiadaResultado(2);
    senseui_shot_definir_foco(SHOT_TARG_TITULO, -1);
    bombearOverlay(4);
    fotoOverlay("F-27", "lsUsf");
    fabricarGuiadaResultado(0);
    bombearOverlay(4);
    fotoOverlay("F-28", "Fc5Pp");
  }

  // I1-01 / I1-02 / I2-01 (IDRAT / U6h8j / x5FexH): a pilula da ilha
  {
    SenseResposta rp = {0}, rr = {0};
    snprintf(rp.fala, sizeof rp.fala, "Something short, no horror");
    rp.geracao = ++GEN;
    fotoIlha("I1-01-IDRAT", SENSE_EST_PENSANDO, &rp, "Something short, no horror");
    snprintf(rr.fala, sizeof rr.fala, "3 short titles, no horror");
    rr.nBlocos = 1; rr.blocos[0].tipo = SENSE_B_TITULOS; rr.blocos[0].nTitulos = 3;
    for (int i = 0; i < 3; i++) stitle(&rr.blocos[0].titulos[i], 11 + i, NULL);
    rr.geracao = ++GEN;
    fotoIlha("I1-02-U6h8j", SENSE_EST_PRONTO, &rr, "Something short, no horror");
    rp.geracao = ++GEN;
    fotoIlha("I2-01-x5FexH", SENSE_EST_ERRO, &rp, "Something short, no horror");
    senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
    senseui_fechar();
    bombearOverlay(30);
  }

  // O7-07 perguntar ao Sense (rfEqe) · campo vazio em foco
  {
    abrirLimpo();
    senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
    senseui_shot_limpar_frase();
    senseui_shot_set_ouvindo(0);
    bombearOverlay(8);
    fotoOverlay("O7-07", "rfEqe");
  }

  // O7-08 novidade (Ywqy5) · foco em Algo novo
  {
    fabricarNovidade();
    senseui_shot_definir_foco(SHOT_TARG_PERGUNTA, -1);
    bombearOverlay(4);
    fotoOverlay("O7-08", "Ywqy5");
  }

  // O7-03 fallback (SfyXN) · foco no 1o titulo
  {
    fabricarPerguntaFallback();
    senseui_shot_definir_foco(SHOT_TARG_TITULO, -1);
    bombearOverlay(4);
    fotoOverlay("O7-03", "SfyXN");
  }

  // O7-04 diagnostico-sem-amostra (V0kx8c) · foco no Ver outras fontes
  {
    fabricarDiag("The video didn't start playing",
                 "no sample yet",
                 "The video never played, so there's no buffer to measure.",
                 "No chart for this session",
                 "Sense measures the buffer every second after the video starts. "
                 "The chain below shows where it stopped.",
                 "TV connection", "38 Mb/s throughput · 42 ms latency measured this session",
                 "Source response", "Responded in 0.4 s",
                 "Playback", "Didn't start",
                 1, NULL, NULL);
    senseui_shot_definir_foco(SHOT_TARG_ACAO_SEC, idxPillSecVerFontes());
    bombearOverlay(4);
    fotoOverlay("O7-04", "V0kx8c");

    // CONTRATO V0kx8c/padeP: "See other sources" nao pode ser pilula morta.
    // OK no alvo "sec" submete o pedido de continuacao pela via normal do
    // Sense — a geracao muda e o overlay acompanha a transicao da resposta
    // (Pensando -> Pronto) sem fechar nem travar a cena.
    {
      uint64_t antes = senseui_shot_resposta_geracao();
      assert(senseui_shot_acionar(SHOT_TARG_ACAO_SEC, 4) == 1);
      bombearOverlay(4);
      SenseResposta cur = {0};
      SenseEstado st = senseacao_estado(&cur);
      assert(st == SENSE_EST_PENSANDO || st == SENSE_EST_PRONTO);
      bombearOverlay(30);
      st = senseacao_estado(&cur);
      assert(st == SENSE_EST_PRONTO);
      assert(cur.geracao != antes);
      assert(senseui_aberto());
      printf("[contrato] O7-04 see-other-sources aciona geracao %llu -> %llu\n",
             (unsigned long long)antes, (unsigned long long)cur.geracao);
    }
  }

  // O7-05 no-tpk-sem-segundos (padeP) · foco no Ver outras fontes
  {
    // Leituras MEDIDAS de 1 em 1 s: a reserva rola cheia, esvazia tres vezes
    // — 30 colunas na janela "30 s ago -> now", com lacunas sem leitura nos
    // indices 3 e 11 e as tres pausas ambar nos slots vazios 7/15/23. Em vez
    // da janela deterministica inventada que o caminho real nao fabrica mais
    // (Luna P2). Digito = dezenas de por cento por barra.
    conferirSeriePausas("999-962-269-962-2699662-226622", "7,15,23");
    fabricarDiag("The video stopped 3 times to refill the buffer",
                 "EV_BUFFER 38%",
                 "On this Samsung TV the player doesn't report seconds; Sense shows the range.",
                 "Buffer too low to hold playback",
                 "The chain below shows the picture dropping frames after the buffer emptied twice.",
                 "TV connection", "41 Mb/s throughput · 38 ms latency measured this session",
                 "Source response", "Responded in 0.6 s",
                 "Playback", "3 interruptions in 30 s ·\n2 stretches without a reading (gap)",
                 1, "999-962-269-962-2699662-226622", "7,15,23");
    {
      int idxSec = idxPillSecVerFontes();
      assert(idxSec == 6);
      assert(senseui_shot_definir_foco(SHOT_TARG_ACAO_SEC, idxSec) == 1);
      assert(senseui_shot_foco_idx() == idxSec);
      assert(!strcmp(senseui_shot_foco_id(), "sec"));
      assert(senseui_shot_foco_idx() != 100);
      SenseResposta focoResp = {0};
      senseacao_shot_resp(&focoResp);
      assert(focoResp.nBlocos > 0 && senseui_shot_foco_idx() < focoResp.blocos[0].nFatos);
      assert(!strcmp(focoResp.blocos[0].fatos[senseui_shot_foco_idx()][1], "See other sources"));
      assert(strcmp(focoResp.blocos[0].fatos[1][0], "TV connection") == 0);
      assert(senseui_shot_foco_idx() != 1);
    }
    assert(senseui_shot_diag_no_tok(0) == NV_C_GREEN);
    assert(senseui_shot_diag_no_tok(1) == NV_C_GREEN);
    assert(senseui_shot_diag_no_tok(2) == NV_C_AMBER);
    bombearOverlay(4);
    fotoOverlay("O7-05", "padeP");
  }

  // O7-06 pela-dock-sem-sessao (wQKcx) · foco na conexao da TV (1o bloco)
  {
    fabricarDiag("Nothing playing now: read-only check",
                 "no session",
                 "With no video open, there's no buffer to measure.",
                 "No chart: no video open",
                 "No buffer samples this session.",
                 "TV connection", "Online · throughput not measured (nothing played)",
                 "Source response", "No request this session",
                 "Playback", "No session",
                 0, NULL, NULL);
    assert(senseui_shot_diag_no_tok(1) == NV_C_GLASS_MUT);
    assert(senseui_shot_diag_no_tok(2) == NV_C_GLASS_MUT);
    senseui_shot_definir_foco(SHOT_TARG_ACAO_SEC, 100);
    bombearOverlay(4);
    fotoOverlay("O7-06", "wQKcx");
  }

  // ============================ O1-M1 · motion =============================
  // Quadros normal & reduzido (nao contam nos 42) + motion.log medido:
  // lavagem assada em 320x180 com passes <= 2, dot fade 320 ms no pronto,
  // versao reduzida estatica com fade de 120 ms e zero vazamento de pixel.
  {
    int washNormal = 0, washRed = 0;
    int leakNormal = -1, leakRed = -1, overNormal = -1, overRed = -1;
    char png[1024], motionPath[1024];

    assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n"));
    ajustes_dir(dados);
    abrirLimpo();
    senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
    senseui_shot_limpar_frase();
    senseui_shot_set_ouvindo(1);
    for (int i = 0; i < 30; i++) {
      RELOGIO += 30;
      senseui_atualizar(0.03f, RELOGIO);
    }
    snprintf(png, sizeof png, "%s/motion-o1m1-ouvindo-normal.png", APPDIR);
    aquecerArte(3);
    fluxo00_shot_quadro(QUADRO, RELOGIO);
    desenharCenaBase();
    senseui_desenhar(RELOGIO);
    // leak REAL: pixels saturados da matriz abaixo da borda do painel (a
    // faixa 226-320 cobre o vao entre o fim da capsula e o fim do pontilhado)
    // + os centros fora da faixa util contados pelo proprio desenho.
    overNormal = senseui_shot_dot_overflow();
    // O pontilhado elV7Z saiu (patch ask-sense): a luz do Sense e um unico
    // passe do shader, 0 quando a faixa nao se aplica a este estado.
    assert(senseui_shot_dot_draw_calls() >= 0 && senseui_shot_dot_draw_calls() <= 24);
    leakNormal = medirVazamentoPontilhado(226, 320);
    fluxo00_shot_png(QUADRO, png);
    washNormal = senseui_shot_wash_passes();
    assert(washNormal >= 0 && washNormal <= 2);   /* VdQGs: sem aurora no topo */
    assert(overNormal == 0);
    assert(leakNormal == 0);
    senseui_shot_set_ouvindo(0);

    assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 1\n"));
    ajustes_dir(dados);
    senseui_shot_set_ouvindo(1);
    for (int i = 0; i < 30; i++) {
      RELOGIO += 30;
      senseui_atualizar(0.03f, RELOGIO);
    }
    snprintf(png, sizeof png, "%s/motion-o1m1-ouvindo-reduzido.png", APPDIR);
    fluxo00_shot_quadro(QUADRO, RELOGIO);
    desenharCenaBase();
    senseui_desenhar(RELOGIO);
    overRed = senseui_shot_dot_overflow();
    leakRed = medirVazamentoPontilhado(226, 320);
    fluxo00_shot_png(QUADRO, png);
    washRed = senseui_shot_wash_passes();
    assert(washRed >= 0 && washRed <= 2);
    assert(overRed == 0);
    assert(leakRed == 0);
    senseui_shot_set_ouvindo(0);

    // Restaura o modo normal para fechar limpo.
    assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n"));
    ajustes_dir(dados);

    snprintf(motionPath, sizeof motionPath, "%s/../motion.log", APPDIR);
    {
      FILE *mf = fopen(motionPath, "w");
      int fail = 0;
      assert(mf);
      fprintf(mf, "O1-M1 lavagem-sense-e-pensando-na-ilha — medido neste build\n");
      fprintf(mf, "normal\twash=320x180\tpasses=%d\tdot_fade=320ms\telV7Z=active\tleak_px=%d\toverflow=%d\n",
              washNormal, leakNormal, overNormal);
      fprintf(mf, "reduced\twash=320x180_static\tpasses=%d\tfade=%dms\telV7Z=static\tleak_px=%d\toverflow=%d\n",
              washRed, NV_MOTION_FADE_REDUCED_MS, leakRed, overRed);
      if (washNormal > 2) fail++;
      if (washRed > 2) fail++;
      if (NV_MOTION_FADE_REDUCED_MS != 120) fail++;
      if (leakNormal != 0 || leakRed != 0 || overNormal != 0 || overRed != 0) fail++;
      fprintf(mf, "RESULTADO_MOTION: %s — FAIL=%d\n", fail ? "FAIL" : "PASS", fail);
      fclose(mf);
    }
  }

  // Provas extras pos-revisao: modo Solido (P2-01) e Explorar F-04/F-05 (P1-04/P2-02/P2-10)
  {
    assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 1\nanimacoes 0\n"));
    ajustes_dir(dados);
    assert(!ajustes_vidro());
    {
      static const int IDX[5] = { 4, 11, 12, 13, 18 };
      fabricarTitulos5("5 titles under 2 h you haven't seen",
                       "5 titles under 2 h you haven't seen", IDX, NULL,
                       "Only comedies", "Even shorter");
      senseui_shot_definir_foco(SHOT_TARG_TITULO, -1);
      bombearOverlay(4);
      senseui_shot_definir_frase("something short for tonight");
      fotoOverlay("solid-o1-03", "RTtYK");
    }
    senseui_fechar();
    for (int i = 0; i < 40; i++) { RELOGIO += 20; senseui_atualizar(0.02f, RELOGIO); }
    assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n"));
    ajustes_dir(dados);
    assert(ajustes_vidro());

    /* D8 · aba Sense da Dock: a abertura (campo em foco) e Descer ate o conteudo */
    { char dpng[1024];
      extern void spainel_shot_simples(int v);
      spainel_abrir_sense();
      spainel_shot_simples(1);
      for (int i = 0; i < 60; i++) {
        int pend = 0;
        RELOGIO += 20;
        spainel_atualizar(0.02f, RELOGIO);
        fluxo00_shot_quadro(QUADRO, RELOGIO);
        desenharCenaBase();
        spainel_desenhar(RELOGIO);
        tex_novo_quadro(); tex_bombear(8); SDL_Delay(4);
        tex_estatisticas(NULL, &pend, NULL, NULL, NULL);
        if (!pend && i >= 30) break;
      }
      snprintf(dpng, sizeof dpng, "%s/dock-d8-01-spq0P.png", APPDIR);
      fluxo00_shot_png(QUADRO, dpng);
      { extern void spainel_shot_aviso_saude(int v);
        spainel_shot_aviso_saude(1);
        for (int i = 0; i < 20; i++) { RELOGIO += 20; spainel_atualizar(0.02f, RELOGIO); }
        fluxo00_shot_quadro(QUADRO, RELOGIO); desenharCenaBase(); spainel_desenhar(RELOGIO);
        snprintf(dpng, sizeof dpng, "%s/dock-d8-04-d6AEN.png", APPDIR);
        fluxo00_shot_png(QUADRO, dpng);
        spainel_shot_aviso_saude(-1); }
      for (int d = 0; d < 2; d++) {
        SDL_Event ev; SDL_zero(ev);
        ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_DOWN;
        spainel_evento(&ev);
        for (int i = 0; i < 20; i++) { RELOGIO += 20; spainel_atualizar(0.02f, RELOGIO); }
      }
      fluxo00_shot_quadro(QUADRO, RELOGIO);
      desenharCenaBase();
      spainel_desenhar(RELOGIO);
      snprintf(dpng, sizeof dpng, "%s/dock-d8-conteudo.png", APPDIR);
      fluxo00_shot_png(QUADRO, dpng);
      /* D8-11: com sinal de gosto, o Destaque */
      spainel_shot_simples(0);
      for (int u = 0; u < 3; u++) { SDL_Event ev; SDL_zero(ev); ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_UP; spainel_evento(&ev); }
      for (int i = 0; i < 30; i++) { RELOGIO += 20; spainel_atualizar(0.02f, RELOGIO); }
      fluxo00_shot_quadro(QUADRO, RELOGIO);
      desenharCenaBase();
      spainel_desenhar(RELOGIO);
      snprintf(dpng, sizeof dpng, "%s/dock-d8-11-MCmkG.png", APPDIR);
      fluxo00_shot_png(QUADRO, dpng);
      /* D8-15/16 (s2Onom/HBHMU): Destaque em Curtos para hoje e os motivos */
      { extern int spainel_shot_destaque(int why);
        static const char *const NOMES[2] = { "dock-d8-15-s2Onom", "dock-d8-16-HBHMU" };
        for (int w = 0; w < 2; w++) {
          if (!spainel_shot_destaque(w)) { printf("[dock] sem Destaque com arte\n"); break; }
          for (int i = 0; i < 40; i++) {
            int pend = 0;
            RELOGIO += 20;
            spainel_atualizar(0.02f, RELOGIO);
            fluxo00_shot_quadro(QUADRO, RELOGIO);
            desenharCenaBase();
            spainel_desenhar(RELOGIO);
            tex_novo_quadro(); tex_bombear(8); SDL_Delay(4);
            tex_estatisticas(NULL, &pend, NULL, NULL, NULL);
            if (!pend && i >= 20) break;
          }
          fluxo00_shot_quadro(QUADRO, RELOGIO);
          desenharCenaBase();
          spainel_desenhar(RELOGIO);
          snprintf(dpng, sizeof dpng, "%s/%s.png", APPDIR, NOMES[w]);
          fluxo00_shot_png(QUADRO, dpng);
        } }
      spainel_shot_simples(-1);
      spainel_fechar();
      for (int i = 0; i < 40; i++) { RELOGIO += 20; spainel_atualizar(0.02f, RELOGIO); } }

    explorar_iniciar();
    { extern void explorar_shot_inline_foco(int foco);
      extern void explorar_shot_embaralhar(void);
      extern void explorar_shot_fixar(void);
      /* F-04..F-21 (L5BhqP): cada pose com o proprio PNG */
      #define EXFOTO(nome) do { \
        for (int i_ = 0; i_ < 40; i_++) { int pend_ = 0; RELOGIO += 20; explorar_atualizar(0.02f, RELOGIO); \
          fluxo00_shot_quadro(QUADRO, RELOGIO); desenharCenaBase(); explorar_desenhar(RELOGIO); \
          tex_novo_quadro(); tex_bombear(8); SDL_Delay(8); tex_estatisticas(NULL, &pend_, NULL, NULL, NULL); \
          if (!pend_ && i_ >= 10) break; } \
        char epng_[1024]; snprintf(epng_, sizeof epng_, "%s/%s.png", APPDIR, nome); \
        fluxo00_shot_quadro(QUADRO, RELOGIO); desenharCenaBase(); explorar_desenhar(RELOGIO); \
        fluxo00_shot_png(QUADRO, epng_); printf("[shot] %s\n", epng_); } while (0)
      /* F-04M (v3vtqv): a resposta da ilha vira resultado; meio da expansao e fim */
      { static const int RI[5] = { 4, 11, 12, 13, 18 };
        char mpng[1024];
        explorar_abrir_resposta("5 títulos com menos de 2 h que você não viu", RI, 5, (GfxRect){ 1700.0f, 30.0f, 172.0f, 56.0f });
        for (int q = 0; q < 10; q++) { RELOGIO += 20; explorar_atualizar(0.02f, RELOGIO); }
        fluxo00_shot_quadro(QUADRO, RELOGIO); desenharCenaBase(); explorar_desenhar(RELOGIO);
        snprintf(mpng, sizeof mpng, "%s/explorar-f04m-200ms.png", APPDIR);
        fluxo00_shot_png(QUADRO, mpng);
        EXFOTO("explorar-f04m-fim"); }
      explorar_abrir_sense(EX_SENSE_ACHAR, 1); explorar_shot_focar_dock(3); EXFOTO("explorar-f04-zmqSv");
      explorar_abrir_sense(EX_SENSE_MIXES, 0); explorar_shot_focar_dock(5); EXFOTO("explorar-f05-dTDdm");
      explorar_abrir_sense(EX_SENSE_ACHAR, 0); explorar_shot_focar_dock(2); EXFOTO("explorar-f14-x7TvvP");
      explorar_abrir_sense(EX_SENSE_ACHAR, 3); explorar_shot_focar_dock(4); EXFOTO("explorar-f15-U39EHE");
      explorar_abrir_sense(EX_SENSE_ACHAR, 1); explorar_shot_inline_foco(10 + 8); EXFOTO("explorar-f16-p6vR4");
      explorar_abrir_sense(EX_SENSE_MIXES, 0); explorar_shot_inline_foco(5); EXFOTO("explorar-f18-jKMWG");
      explorar_shot_embaralhar(); explorar_shot_inline_foco(5); EXFOTO("explorar-f19-C5BN4U");
      explorar_shot_fixar(); explorar_shot_inline_foco(6); EXFOTO("explorar-f20-d4Ulz");
      explorar_shot_inline_foco(10 + 4); EXFOTO("explorar-f21-xZsOS");
      explorar_shot_fixar();
      { extern void explorar_shot_climas(void);
        extern void explorar_shot_tecla(int k);
        explorar_shot_climas(); EXFOTO("explorar-f06-ZHSb4");
        explorar_shot_tecla(SDLK_RIGHT); explorar_shot_tecla(SDLK_RIGHT);
        explorar_shot_tecla(SDLK_RETURN); EXFOTO("explorar-f08-W0MO5");
        explorar_shot_tecla(SDLK_RETURN); EXFOTO("explorar-f10-i1D18S");
        explorar_shot_tecla(SDLK_RIGHT); explorar_shot_tecla(SDLK_RETURN); EXFOTO("explorar-f11-zQVU5"); }
      { extern void farolconsentui_abrir(void);
        extern void farolconsentui_fechar(void);
        extern void farolconsentui_atualizar(float dt);
        explorar_shot_climas();
        farolconsentui_abrir();
        for (int q = 0; q < 30; q++) farolconsentui_atualizar(0.03f);
        EXFOTO("explorar-f23-pGpXo");
        farolconsentui_fechar();
        for (int q = 0; q < 30; q++) farolconsentui_atualizar(0.03f); }
      #undef EXFOTO
    }
    explorar_encerrar();
  }

  senseui_encerrar();
  assert(senseui_shot_mini_alocado() == 0);
  fluxo00_shot_fechar(QUADRO);
  printf("[overlay] fim do roteiro — 42 specs + motion\n");
  return 0;
}
