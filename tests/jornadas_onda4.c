#define _GNU_SOURCE
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "caca.h"
#include "spotpessoa.h"
#include "cacavisto.h"
#include "catalogo.h"
#include "colecoes.h"
#include "conquista.h"
#include "conquistas.h"
#include "conquistasarte.h"
#include "conquistasdados.h"
#include "conquistasregra.h"
#include "dados.h"
#include "descoberta.h"
#include "diario.h"
#include "farolficha.h"
#include "farolsinal.h"
#include "gfx.h"
#include "ilhaacao.h"
#include "perfis.h"
#include "ponteiro.h"
#include "progresso.h"
#include "rede.h"
#include "sessao.h"
#include "text.h"
#include "trilhas.h"

// ------------------------------------------------------------ ambiente de teste
typedef struct {
  int alvo, revisao;
  PonteiroFn focar, ativar;
} Clique;

#ifndef ONDA4_STUBS
extern char gDir[256];
extern Clique clique;
extern char mensagem[256];
extern const char *chaveTeste;
extern char gConta[64];
extern int  gPerfil;
extern int  gConqLig, gAvisoLig;
extern int  gIlhaAvisos;
extern char gUltIlhaTitulo[128];
void mock_reset_films(void);
void mock_add_film(int perfil, const char *imdb, const char *titulo, int ano,
                   const char *pais, const char *lang2);
#endif

#ifdef ONDA4_STUBS
char gDir[256];
Clique clique;
char mensagem[256];
const char *chaveTeste = "";
char gConta[64] = "onda4user";
int  gPerfil = 0;
int  gConqLig = 1, gAvisoLig = 1;
static unsigned gTicksMs = 1000;
int  gIlhaAvisos = 0;
char gUltIlhaTitulo[128];

const char *dados_dir(void) { return gDir; }
char *dados_ler(const char *nome) {
  char p[512];
  FILE *f;
  long sz;
  char *b;
  if (!nome || !nome[0]) return NULL;
  snprintf(p, sizeof p, "%s/%s", gDir, nome);
  f = fopen(p, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  sz = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (sz < 0 || sz > 2 * 1024 * 1024) { fclose(f); return NULL; }
  b = malloc((size_t)sz + 1);
  if (!b) { fclose(f); return NULL; }
  if (sz > 0 && fread(b, 1, (size_t)sz, f) != (size_t)sz) {
    fclose(f); free(b); return NULL;
  }
  b[sz] = 0;
  fclose(f);
  return b;
}
int dados_gravar(const char *nome, const char *s) {
  char p[512];
  FILE *f;
  size_t n;
  if (!nome || !nome[0] || !s) return 0;
  snprintf(p, sizeof p, "%s/%s", gDir, nome);
  f = fopen(p, "wb");
  if (!f) return 0;
  n = strlen(s);
  fwrite(s, 1, n, f);
  fclose(f);
  return 1;
}

const char *sessao_usuario(void) { return gConta; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
int ajustes_relogio_ligado(void) { return 0; }
void plrilha_hora_atual(char *s, size_t n) { snprintf(s,n,"12:00"); }
int perfis_ativo(void) { return gPerfil; }
float ajustes_acento_tinta(float *r, float *g, float *b) { *r = *g = *b = .5f; return 1; }
TxtEstilo txt_papel(int corpo, int peso) { (void)corpo; (void)peso; return TXT_BODY; }
int ajustes_conquistas(void) { return gConqLig; }
int ajustes_conquistas_aviso(void) { return gAvisoLig; }
int ajustes_animacoes_reduzidas(void) { return 1; }
int perfil_infantil_ativo(void) { return 0; }
const char *i18n(const char *s) { return s ? s : ""; }

Uint32 SDL_GetTicks(void) { gTicksMs += 16; return gTicksMs; }

// ---- Mock controlado de Diario, Catalogo e FarolFicha por perfil
#define MAX_MOCK_FILMS 32
typedef struct {
  int perfil;
  char imdb[32];
  char titulo[128];
  int ano;
  char pais[64];
  uint16_t idioma;
  long long quando;
  CatItem cat;
} MockFilm;

static MockFilm gFilms[MAX_MOCK_FILMS];
static int gNFilms = 0;
static unsigned gDiarioGen = 1;

void mock_reset_films(void) {
  gNFilms = 0;
  gDiarioGen++;
}
void mock_add_film(int perfil, const char *imdb, const char *titulo, int ano,
                   const char *pais, const char *lang2) {
  MockFilm *m = &gFilms[gNFilms++];
  memset(m, 0, sizeof *m);
  m->perfil = perfil;
  snprintf(m->imdb, sizeof m->imdb, "%s", imdb);
  snprintf(m->titulo, sizeof m->titulo, "%s", titulo);
  m->ano = ano;
  if (pais) snprintf(m->pais, sizeof m->pais, "%s", pais);
  if (lang2 && lang2[0] && lang2[1])
    m->idioma = (uint16_t)(((unsigned char)lang2[0] << 8) | (unsigned char)lang2[1]);
  m->quando = 1700000000LL + gNFilms * 100LL;
  snprintf(m->cat.imdb, sizeof m->cat.imdb, "%s", imdb);
  snprintf(m->cat.titulo, sizeof m->cat.titulo, "%s", titulo);
  snprintf(m->cat.tipo, sizeof m->cat.tipo, "movie");
  snprintf(m->cat.pais, sizeof m->cat.pais, "%s", pais ? pais : "");
  if (ano > 0) snprintf(m->cat.meta, sizeof m->cat.meta, "%d", ano);
  gDiarioGen++;
}

int diario_n_titulos(int perfil) {
  int n = 0;
  for (int i = 0; i < gNFilms; i++) if (gFilms[i].perfil == perfil) n++;
  return n;
}
int diario_titulo_i(int perfil, int idx, DiarioTitulo *saida) {
  int k = 0;
  for (int i = 0; i < gNFilms; i++) {
    if (gFilms[i].perfil != perfil) continue;
    if (k++ == idx) {
      memset(saida, 0, sizeof *saida);
      snprintf(saida->id, sizeof saida->id, "%s", gFilms[i].imdb);
      saida->tipo = DIARIO_FILME;
      saida->vezes = 1;
      saida->primeiro = gFilms[i].quando;
      saida->ultimo = gFilms[i].quando;
      return 1;
    }
  }
  return 0;
}
int diario_titulo(int perfil, const char *id, DiarioTitulo *saida) {
  if (!id) return 0;
  for (int i = 0; i < gNFilms; i++) {
    if (gFilms[i].perfil == perfil && !strcmp(gFilms[i].imdb, id)) {
      if (saida) {
        memset(saida, 0, sizeof *saida);
        snprintf(saida->id, sizeof saida->id, "%s", gFilms[i].imdb);
        saida->tipo = DIARIO_FILME;
        saida->vezes = 1;
        saida->primeiro = gFilms[i].quando;
        saida->ultimo = gFilms[i].quando;
      }
      return 1;
    }
  }
  return 0;
}
int diario_nome(const char *id, char *tit, size_t tt, int *ano, char *poster, size_t tp) {
  if (poster && tp) poster[0] = 0;
  for (int i = 0; i < gNFilms; i++) {
    if (!strcmp(gFilms[i].imdb, id)) {
      if (tit && tt) snprintf(tit, tt, "%s", gFilms[i].titulo);
      if (ano) *ano = gFilms[i].ano;
      return 1;
    }
  }
  return 0;
}
unsigned diario_geracao(int perfil) { (void)perfil; return gDiarioGen; }

int cat_n(void) { return gNFilms; }
int cat_indice_por_imdb(const char *imdb) {
  if (!imdb) return -1;
  for (int i = 0; i < gNFilms; i++) if (!strcmp(gFilms[i].imdb, imdb)) return i;
  return -1;
}
const CatItem *cat_item(int idx) {
  if (idx >= 0 && idx < gNFilms) return &gFilms[idx].cat;
  return NULL;
}
unsigned cat_revisao_itens(void) { return gDiarioGen; }
unsigned long long cat_historico_geracao(void) { return gDiarioGen; }
int cat_historico_estado_tempo(const char *imdb, const char *tipo, long long *ms) {
  (void)tipo;
  if (ms) *ms = 0;
  for (int i = 0; i < gNFilms; i++) {
    if (gFilms[i].perfil == gPerfil && !strcmp(gFilms[i].imdb, imdb)) {
      if (ms) *ms = gFilms[i].quando * 1000LL;
      return 1;
    }
  }
  return 0;
}
int cat_historico_estado_id(const char *imdb, const char *tipo) {
  (void)tipo;
  for (int i = 0; i < gNFilms; i++)
    if (gFilms[i].perfil == gPerfil && !strcmp(gFilms[i].imdb, imdb)) return 1;
  return 0;
}
int prog_por_chave(const char *imdb, ProgRegistro *r) {
  (void)imdb;
  if (r) memset(r, 0, sizeof *r);
  return 0;
}
int farolsinal_ficha_do_item(const CatItem *ci, FarolFicha *dst) {
  if (!ci || !dst) return 0;
  memset(dst, 0, sizeof *dst);
  for (int i = 0; i < gNFilms; i++) {
    if (!strcmp(gFilms[i].imdb, ci->imdb)) {
      dst->idioma = gFilms[i].idioma;
      dst->ano = (uint16_t)gFilms[i].ano;
      return 1;
    }
  }
  return 0;
}

// ---- Stubs de UI, rede, trilhas e ilha
void ilhaacao_feita(const IlhaAcao *a) {
  gIlhaAvisos++;
  if (a && a->titulo) snprintf(gUltIlhaTitulo, sizeof gUltIlhaTitulo, "%s", a->titulo);
}
int trilhas_abrir(const char *chave) { (void)chave; return 1; }
int recomenda_cabecalhos_local(const char **cab, char *aut, size_t na, char *via, size_t nv,
                               char *perfil, size_t np) {
  (void)cab; (void)aut; (void)na; (void)via; (void)nv; (void)perfil; (void)np;
  return 0;
}
int recomenda_alcance(void) { return 0; }
const char *nuvem_trakt_cliente(void) { return ""; }
const char *desc_chave_tmdb(void) { return chaveTeste; }
const char *desc_tmdb_idioma(void) { return "pt-BR"; }
int col_extra_definir_grupo(const char *grupo, const ColFolder *v, int n) {
  (void)grupo; (void)v; (void)n;
  return 0;
}
int descoberta_buscar_tmdb(const char *imdb, const char *tipo, long *tmdb, char *poster, size_t tp) {
  (void)imdb; (void)tipo; (void)tmdb;
  if (poster && tp) poster[0] = 0;
  return 0;
}
int descoberta_ficha_imdb(const char *imdb, char *titulo, size_t tt, long *data, int *dur, char *poster, size_t tp) {
  (void)imdb; if (titulo && tt) titulo[0]=0; if (data) *data=0; if (dur) *dur=0; if (poster && tp) poster[0]=0;
  return 0;
}
char *rede_baixar(const char *url, int s) { (void)url; (void)s; return NULL; }
char *rede_baixar_com(const char *url, int s, const char *const *h) { (void)url; (void)s; (void)h; return NULL; }
char *rede_postar_st(const char *url, int s, const char *const *h, const char *b, int *st) {
  (void)url; (void)s; (void)h; (void)b; if (st) *st = 0; return NULL;
}

void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int id, int t) {
  (void)x; (void)y; (void)w; (void)h;
  if (id == clique.alvo) clique = (Clique){id, t, f, a};
}
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  (void)x; (void)y; (void)r; (void)g; (void)b; (void)a;
  return s ? (float)strlen(s) * 9.0f : 0.0f;
}
void plrui_material(GfxRect r, float ra, int m, float a) { (void)r; (void)ra; (void)m; (void)a; }
void plrui_material_plano(GfxRect r, float ra, float a) { (void)r; (void)ra; (void)a; }
void plrui_linha_foco(GfxRect r, float ra, float a) { (void)r; (void)ra; (void)a; }
void plrui_trilho(GfxRect r, float f, float cr, float cg, float cb, float a) {
  (void)r; (void)f; (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_cor(GfxRect r, float ra, float cr, float cg, float cb, float a) {
  (void)r; (void)ra; (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float ra, float pa, float pb,
              float cr, float cg, float cb, float a) {
  (void)r; (void)t; (void)m; (void)f; (void)ra; (void)pa; (void)pb;
  (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float a) {
  (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_vidro_aro(GfxRect r, float ra, float e, float cr, float cg, float cb, float a) {
  (void)r; (void)ra; (void)e; (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_vidro_pilula_cheia(GfxRect r, float ra, float f, float a) {
  (void)r; (void)ra; (void)f; (void)a;
}
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
void gfx_transformar(float ox, float oy, float s, float dx, float dy) {
  (void)ox; (void)oy; (void)s; (void)dx; (void)dy;
}
void gfx_sem_transformar(void) {}
void gfx_tamanho_tela(int *w, int *h) { if (w) *w = 1920; if (h) *h = 1080; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.f; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
void  gfx_escala_sair(float anterior) { (void)anterior; }
float gfx_escala_tela_txt(void) { return 1.0f; }
float gfx_tex_aspect_atual;
float tex_aspecto(const char *p) { (void)p; return 1; }
int gfx_efeitos_minimos(void) { return 0; }
GLuint gfx_desfocado_tela(GLuint src, const char *chave, float raio) {
  (void)src; (void)chave; (void)raio; return 0;
}
int   ajustes_vidro(void) { return 0; }
void  gfx_sombra_sob(GfxRect s, float f, float p, float ra, float cr, float cg, float cb,
                     float ca, GfxRect pain, float rp, float ap) {
  (void)s; (void)f; (void)p; (void)ra; (void)cr; (void)cg; (void)cb; (void)ca;
  (void)pain; (void)rp; (void)ap;
}
void  gfx_luz_canto(GfxRect r, float ra, float cx, float cy, float alc,
                    float cr, float cg, float cb, float ca) {
  (void)r; (void)ra; (void)cx; (void)cy; (void)alc; (void)cr; (void)cg; (void)cb; (void)ca;
}
void  ajustes_area_conteudo(float padEsq, float padDir, float *x, float *w) {
  if (x) *x = padEsq;
  if (w) *w = 1920.0f - padEsq - padDir;
}
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
long long prog_agora_ms(void) { return 1700000000000LL; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0};
}
void gfx_recorte_voltar(GfxRecorteAnt a) { (void)a; }
GLuint tex_obter_larg(const char *p, float l) { (void)p; (void)l; return 0; }
int txt_largura(TxtEstilo e, const char *s) {
  int cols = 0;
  (void)e;
  if (!s) return 0;
  for (const unsigned char *p = (const unsigned char *)s; *p; p++)
    if ((*p & 0xC0u) != 0x80u) cols++;
  return cols * 11;
}
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)r; (void)g; (void)b; (void)a;
  return (TxtLinha){ 0, txt_largura(e, s), 28, txt_largura(e, s), 28 };
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  int w = txt_largura(e, s);
  if ((float)w > maxW && maxW > 0) w = (int)maxW;
  (void)r; (void)g; (void)b; (void)a;
  return (TxtLinha){ 0, w, 28, w, 28 };
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y,
                      float w, float l, float a, int m) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)l; (void)a; (void)m;
  snprintf(mensagem, sizeof mensagem, "%s", s);
  return 0.0f;
}
float t21_margem(void) { return 148.0f; }
void txt_tela_iniciar(void) {}
void txt_tela_encerrar(void) {}

#else
// Inclui conquistas.c para testar API publica + geometria + estado interno.
#include "../src/conquistas.c"

static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  for (int i = 0; i < 20; i++) SDL_GetTicks();
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  conquistas_evento(&e);
  conquistas_atualizar(1.0f / 60.0f, SDL_GetTicks());
}

static void conferir_geometria(const char *onde) {
  int ids[MAX_ITENS];
  GfxRect rs[MAX_ITENS];
  conquistas_atualizar(1.0f / 60.0f, SDL_GetTicks());
  conquistas_desenhar(SDL_GetTicks());
  conquistas_aviso_desenhar();
  int n = conquistas_teste_itens(ids, rs, MAX_ITENS);
  assert(n > 0 && n <= MAX_ITENS);
  for (int i = 0; i < n; i++) {
    if (rs[i].w < 40.0f || rs[i].h < 40.0f ||
        rs[i].x < -1.0f || rs[i].y < -1.0f ||
        rs[i].x + rs[i].w > 1921.0f || rs[i].y + rs[i].h > 1081.0f) {
      fprintf(stderr, "%s: alvo %d fora/pequeno (%.1f,%.1f %.1fx%.1f)\n",
              onde, ids[i], rs[i].x, rs[i].y, rs[i].w, rs[i].h);
      assert(0);
    }
    for (int j = i + 1; j < n; j++) {
      float ix = fminf(rs[i].x + rs[i].w, rs[j].x + rs[j].w) - fmaxf(rs[i].x, rs[j].x);
      float iy = fminf(rs[i].y + rs[i].h, rs[j].y + rs[j].h) - fmaxf(rs[i].y, rs[j].y);
      if (ix > 1.0f && iy > 1.0f) {
        fprintf(stderr, "%s: sobreposicao entre %d e %d (%.1fx%.1f)\n",
                onde, ids[i], ids[j], ix, iy);
        assert(0);
      }
    }
  }
}

static char *buscar_pessoa(const char *url) {
  if (!strstr(url, "&query=gre")) return NULL;
  return strdup("{\"results\":[{\"id\":45400,\"name\":\"Greta Gerwig\","
                "\"known_for\":[{\"id\":346698,\"media_type\":\"movie\"}]}]}");
}

static void esperar_pessoa(void) {
  for (int i = 0; i < 1000 && !nPessoas; i++) {
    conquistas_atualizar(1.f / 60, SDL_GetTicks());
    usleep(1000);
  }
  assert(nPessoas == 1 && resultados[0].tmdb == 45400);
}

#ifdef NV_DESKTOP_UI
static void buscar_texto(const char *s) {
  SDL_Event e = {.type = SDL_TEXTINPUT};
  snprintf(e.text.text, sizeof e.text.text, "%s", s);
  conquistas_evento(&e);
}

static void abrir_busca(void) {
  conquistas_abrir_jornadas(-1);
  foco = B_JOR_CACAR;
  tecla(SDLK_RETURN);
  assert(conquistas_editando_pessoa());
}

static void tecla_linux(SDL_Scancode scancode) {
  // main.c normaliza Backspace e Escape como AC_BACK e preserva o scancode.
  SDL_Event e = {.type = SDL_KEYDOWN};
  e.key.keysym.sym = SDLK_AC_BACK;
  e.key.keysym.scancode = scancode;
  conquistas_evento(&e);
}

static void teste_backspace(void) {
  abrir_busca();
  buscar_texto("Gretx");
  tecla_linux(SDL_SCANCODE_BACKSPACE);
  assert(conquistas_editando_pessoa() && !strcmp(consulta, "Gret"));
  tecla_linux(SDL_SCANCODE_ESCAPE);
  assert(view == V_HUB && foco == B_JOR_CACAR);
  abrir_busca();
  buscar_texto("Gret");
  tecla_linux(NV_SCANCODE_BACK);
  assert(view == V_HUB && foco == B_JOR_CACAR);
  puts("ok Linux Backspace Gretx -> Gret, Escape e Back remoto voltam ao hub");
}

static void clicar(int id) {
  clique = (Clique){.alvo = id};
  conferir_geometria("clique");
  assert(clique.focar && clique.ativar);
  clique.focar(id, clique.revisao);
  clique.ativar(id, clique.revisao);
}

static void teste_mouse(void) {
  conquistas_abrir_jornadas(-1);
  int antes = caca_n();
  clicar(B_JOR_NOVA);
  assert(modalNova);
  clicar(B_FECHAR);
  assert(!modalNova && aberto && foco == B_JOR_NOVA && caca_n() == antes);
  puts("ok mouse Nova trilha -> Fechar, foco restaurado e total preservado");
}

static void teste_fechar_teclado(void) {
  conquistas_teste_esquecer();
  conquistas_abrir_jornadas(-1);
  int antes = caca_n();
  int nt = caca_n_trilhas();
  foco = B_JOR_NOVA;
  tecla(SDLK_RETURN);
  assert(modalNova && foco == B_MOD_ITEM0 && modalOff == 0 && nt > 2);
  tecla(SDLK_DOWN);
  assert(modalNova && foco == B_MOD_ITEM0 + 1 && modalOff == 0);
  tecla(SDLK_UP);
  assert(modalNova && foco == B_MOD_ITEM0 && modalOff == 0);
  tecla(SDLK_UP);
  assert(modalNova && foco == B_FECHAR && caca_n() == antes);
  tecla(SDLK_DOWN);
  assert(modalNova && foco == B_MOD_ITEM0 && modalOff == 0);
  tecla(SDLK_UP);
  assert(modalNova && foco == B_FECHAR);
  tecla(SDLK_LEFT);
  tecla(SDLK_RIGHT);
  assert(modalNova && foco == B_FECHAR);
  tecla(SDLK_RETURN);
  assert(!modalNova && aberto && foco == B_JOR_NOVA && caca_n() == antes);
  foco = B_JOR_NOVA;
  tecla(SDLK_RETURN);
  for (int i = 0; i < nt - 1; i++) tecla(SDLK_DOWN);
  assert(modalNova && modalOff + (foco - B_MOD_ITEM0) == nt - 1 && foco != B_FECHAR);
  int ultimo = foco;
  tecla(SDLK_DOWN);
  assert(modalNova && foco == ultimo);
  for (int i = 0; i < nt - 1; i++) tecla(SDLK_UP);
  assert(modalNova && foco == B_MOD_ITEM0 && modalOff == 0);
  tecla(SDLK_UP);
  assert(foco == B_FECHAR);
  tecla(SDLK_ESCAPE);
  assert(!modalNova && foco == B_JOR_NOVA);
  puts("ok teclado Nova trilha -> Cima alcanca Fechar, Baixo volta a 1a trilha, OK fecha");
}

static void teste_portas(void) {
  conquistas_teste_esquecer();
  conquistas_abrir();
  assert(hubSub == HUB_CONQUISTAS);
  tecla(SDLK_TAB);
  assert(hubSub == HUB_JORNADAS);
  tecla(SDLK_ESCAPE);
  assert(!aberto);
  conquistas_abrir();
  assert(aberto && hubSub == HUB_JORNADAS);
  tecla(SDLK_ESCAPE);
  assert(!aberto);
  conquistas_abrir_grade();
  assert(aberto && hubSub == HUB_CONQUISTAS && foco == inicial_conquistas());
  puts("ok Perfil retoma Jornadas, menu abre Conquistas");
}

static void teste_transporte(void) {
  chaveTeste = "TESTE";
  abrir_busca();
  buscar_texto("xyz");
  conquistas_desenhar(SDL_GetTicks());
  assert(!strcmp(mensagem, "Procurando…"));
  for (int i = 0; i < 120; ++i) {
    conquistas_atualizar(1.f / 60, SDL_GetTicks());
    usleep(1000);
  }
  conquistas_desenhar(SDL_GetTicks());
  printf("consulta xyz, 120 quadros, disparos=%d, mensagem=%s\n", spotpessoa_disparos(), mensagem);
  fflush(stdout);
  assert(spotpessoa_disparos() == 1 && !strcmp(mensagem, "Sem conexão. Tente novamente."));
  for (int i = 0; i < 3; i++) tecla(SDLK_DELETE);
  buscar_texto("gre");
  esperar_pessoa();
  assert(spotpessoa_disparos() == 2);
  puts("ok falha de transporte, troca de termo -> Greta Gerwig no segundo disparo");
}
#endif

static void srv_cache_nome(int perfil, char *out, size_t tam) {
  char hex[128];
  size_t off = 0;
  for (const unsigned char *p = (const unsigned char *)gConta; *p && off + 3 < sizeof hex; p++)
    off += (size_t)snprintf(hex + off, sizeof hex - off, "%02x", *p);
  hex[off] = 0;
  snprintf(out, tam, "conquistas-%s-p%d-srv.txt", hex, perfil);
}

// ------------------------------------------------------------ testes
static void teste_mapa_11_decadas_e_vazio(void) {
  CqMapa m;
  snprintf(gConta, sizeof gConta, "u_mapa");
  gPerfil = 0;
  mock_reset_films();
  cqd_atualizar_local();
  cqd_mapa(&m);
  assert(m.ok == 0);
  assert(m.decadas == 0 && m.paises == 0 && m.idiomas == 0);
  for (int d = 0; d < CQD_DECADAS; d++) assert(m.decada[d] == 0 && m.decadaQtd[d] == 0);

  // Popula todas as 11 decadas (1920..2020) + idiomas e paises reais.
  mock_add_film(0, "tt0017136", "Metrópolis", 1927, "Germany", "de");
  mock_add_film(0, "tt0018578", "Wings", 1927, "United States", "en");
  mock_add_film(0, "tt0021749", "Luzes da Cidade", 1931, "United States", "en");
  mock_add_film(0, "tt0034583", "Casablanca", 1942, "United States", "en");
  mock_add_film(0, "tt0047478", "Os Sete Samurais", 1954, "Japan", "ja");
  mock_add_film(0, "tt0055852", "Cléo de 5 às 7", 1962, "France", "fr");
  mock_add_film(0, "tt0068646", "O Poderoso Chefão", 1972, "United States", "en");
  mock_add_film(0, "tt0083658", "Blade Runner", 1982, "United States", "en");
  mock_add_film(0, "tt0133093", "The Matrix", 1999, "United States", "en");
  mock_add_film(0, "tt0245429", "A Viagem de Chihiro", 2001, "Japan", "ja");
  mock_add_film(0, "tt0816692", "Interestelar", 2014, "United States, United Kingdom", "en");
  mock_add_film(0, "tt15398776", "Oppenheimer", 2023, "United States, United Kingdom", "en");

  cqd_atualizar_local();
  cqd_mapa(&m);
  assert(m.ok == 1);
  assert(m.decadas == 11);
  for (int d = 0; d < CQD_DECADAS; d++) assert(m.decada[d] == 1 && m.decadaQtd[d] >= 1);
  assert(m.decadaQtd[0] == 2); // 1920s: Metropolis + Wings (nao duplicado pelo Oscar)
  assert(!strcmp(m.decadaEx[0][0], "Metrópolis"));
  assert(!strcmp(m.decadaEx[0][1], "Wings"));
  assert(m.paises == 5);  // Germany, United States, Japan, France, United Kingdom
  assert(m.idiomas == 4); // de, en, ja, fr

  // Cache /v1/conquistas: mescla raridade, amigos e paises, isolado por perfil.
  char srvArq[160], amigos[128];
  srv_cache_nome(0, srvArq, sizeof srvArq);
  dados_gravar(srvArq,
    "{\"raridade\":{\"trilha:oscar-melhor-filme\":34,\"dir:525\":120},"
    "\"amigosNaTrilha\":{\"trilha:oscar-melhor-filme\":[{\"id\":\"u1\",\"nome\":\"Ana\",\"nivel\":2},{\"id\":\"u2\",\"nome\":\"Bruno\",\"nivel\":4}]},"
    "\"comunidade\":5,"
    "\"mapa\":{\"ok\":1,\"decadas\":[2,1,1,1,1,1,1,1,1,1,1],\"paises\":[\"Brazil\"],\"idiomas\":[\"pt\"]}}");
  assert(cqd_raridade("trilha:oscar-melhor-filme") == 34);
  assert(cqd_amigos_na_trilha_nomes("trilha:oscar-melhor-filme", amigos, sizeof amigos) == 2);
  assert(!strcmp(amigos, "Ana, Bruno"));
  assert(cqd_comunidade() == 5);
  cqd_mapa(&m);
  assert(m.paises == 6 && m.idiomas == 5);

  // Perfil 1 vazio nao vaza nada do perfil 0.
  gPerfil = 1;
  cqd_mapa(&m);
  assert(m.ok == 0);
  assert(cqd_raridade("trilha:oscar-melhor-filme") == -1);
  assert(cqd_amigos_na_trilha_nomes("trilha:oscar-melhor-filme", amigos, sizeof amigos) == 0 && !amigos[0]);
  gPerfil = 0;
  printf("ok mapa 11 decadas, vazio e isolamento\n");
}

static void teste_sugestoes_e_jornadas_hub(void) {
  snprintf(gConta, sizeof gConta, "u_sug");
  gPerfil = 0;
  mock_reset_films();
  caca_iniciar();
  while (caca_n() > 0) caca_parar(0);

  // 3 filmes vistos do Oscar Melhor Filme, 1 do Oscar Internacional.
  mock_add_film(0, "tt0068646", "O Poderoso Chefão", 1972, "United States", "en");
  mock_add_film(0, "tt0071562", "O Poderoso Chefão II", 1974, "United States", "en");
  mock_add_film(0, "tt0108052", "A Lista de Schindler", 1993, "United States", "en");
  mock_add_film(0, "tt0047528", "La Strada", 1954, "Italy", "it");

  CqSugestao sug[3];
  int ns = cqd_sugestoes_diario(sug, 3);
  assert(ns >= 2);
  assert(!strcmp(sug[0].lista, "oscar-melhor-filme") && sug[0].vistos == 3 && sug[0].total == 98);
  assert(!strcmp(sug[1].lista, "oscar-filme-internacional") && sug[1].vistos == 1 && sug[1].total == 71);

  conquistas_teste_esquecer();
  conquistas_abrir_jornadas(-1);
  assert(conquistas_aberto() && conquistas_vista() == CONQUISTAS_VISTA_HUB);
  assert(hubSub == HUB_JORNADAS);
  conferir_geometria("jornadas-0-ativas");

  // Inicia sugestao #0: adiciona em caca e foca na lista.
  foco = B_SUG0;
  ok();
  assert(caca_n() == 1);
  CacaInfo info;
  assert(caca_info(0, &info));
  assert(!strcmp(info.lista, "oscar-melhor-filme"));
  assert(info.vistos == 3 && info.total == 98);
  assert(jorIdx == 0);
  conferir_geometria("jornadas-1-ativa");

  // cqd_atualizar_local sincroniza a cacada em CqEstado.
  cqd_atualizar_local();
  CqEstado s;
  cqd_carregar(&s);
  const CqEntrada *e = cqregra_buscar(&s, "trilha:oscar-melhor-filme");
  assert(e && e->familia == CQ_FAM_PREMIO && e->vistos == 3 && e->total == 98);

  // Caminho real com controle remoto e teclado fisico, sem mudar a tela do app.
  conquistas_abrir();
  assert(foco == B_JOR_VER);
  tecla(SDLK_UP);
  assert(foco == T_HUB_CONQ);
  tecla(SDLK_RIGHT);
  assert(!strcmp(conquistas_foco_chave(), "acao:cacar"));
  assert(!conquistas_editando_pessoa());
  tecla(SDLK_RETURN);
  assert(conquistas_aberto() && conquistas_vista() == CONQUISTAS_VISTA_BUSCA);
  assert(conquistas_editando_pessoa());
  assert(!strcmp(conquistas_foco_chave(), "busca:tecla:a"));
  conferir_geometria("cacar-vazio");
  tecla(SDLK_RIGHT);
  tecla(SDLK_RIGHT);
  for (int linha = 0; linha < 3; linha++) tecla(SDLK_DOWN);
  assert(!strcmp(conquistas_foco_chave(), "busca:tecla:x"));
  tecla(SDLK_DOWN);
  assert(!strcmp(conquistas_foco_chave(), "busca:tecla:espaco"));
  for (int linha = 0; linha < 4; linha++) tecla(SDLK_UP);
  tecla(SDLK_LEFT);
  assert(!strcmp(conquistas_foco_chave(), "busca:tecla:a"));
  SDL_Event digitar = { .type = SDL_TEXTINPUT };
  snprintf(digitar.text.text, sizeof digitar.text.text, "s");
  conquistas_evento(&digitar);
  assert(!strcmp(consulta, "s"));
  tecla(SDLK_DELETE);
  assert(view == V_BUSCA && !consulta[0]);
  snprintf(digitar.text.text, sizeof digitar.text.text, "gre");
  conquistas_evento(&digitar);
  esperar_pessoa();
  for (int i = 0; i < 7; ++i) tecla(SDLK_RIGHT);
  assert(!strcmp(conquistas_foco_chave(), "pessoa:45400"));
  conferir_geometria("cacar-pessoa");
  tecla(SDLK_ESCAPE);
  assert(conquistas_aberto() && !strcmp(conquistas_foco_chave(), "acao:cacar"));
  assert(!conquistas_editando_pessoa());

  for (int papel = 0; papel < 2; papel++) {
    tecla(SDLK_RETURN);
    conquistas_evento(&digitar);
    for (int i = 0; i < 7; i++) tecla(SDLK_RIGHT);
    tecla(SDLK_RETURN);
    assert(!strcmp(conquistas_foco_chave(), "papel:direcao"));
    assert(!conquistas_editando_pessoa());
    if (papel) tecla(SDLK_RIGHT);
    tecla(SDLK_RETURN);
    assert(view == V_JDET && caca_n() == 2 + papel);
    assert(caca_info(jorIdx, &info) && info.alvo == 45400);
    assert(info.tipo == (papel ? CACA_ATUACAO : CACA_DIRECAO));
    tecla(SDLK_ESCAPE);
    assert(!strcmp(conquistas_foco_chave(), "acao:cacar"));
  }
  caca_parar(2);
  caca_parar(1);
  conquistas_atualizar(1.f / 60, SDL_GetTicks());

  // Reabre e verifica modal "+ Nova trilha / Colecao" e paginacao entre 2 ativas.
  conquistas_abrir_jornadas(-1);
  foco = B_JOR_NOVA;
  ok();
  assert(modalNova == 1);
  conferir_geometria("modal-nova-trilha");
  foco = B_MOD_ITEM0 + 2; // inicia segunda jornada do modal
  ok();
  assert(modalNova == 0 && caca_n() == 2);
  conferir_geometria("jornadas-2-ativas");
  foco = B_JOR_ANT;
  int antesJ = jorIdx;
  ok();
  assert(jorIdx != antesJ);
  foco = B_JOR_PROX;
  ok();
  assert(jorIdx == antesJ);

  foco = B_JOR_DET;
  tecla(SDLK_RIGHT);
  assert(foco == B_JOR_LATERAL);
  char lateral[192];
  snprintf(lateral, sizeof lateral, "%s", conquistas_foco_chave());
  tecla(SDLK_RETURN);
  assert(view == V_JDET && jorIdx == 0);
  tecla(SDLK_ESCAPE);
  assert(view == V_HUB && jorIdx == 1 && !strcmp(lateral, conquistas_foco_chave()));

  // A primeira caca desaparece entre quadros. A segunda muda de indice.
  conquistas_abrir_jornadas(1);
  char antes[192];
  snprintf(antes, sizeof antes, "%s", conquistas_foco_chave());
  caca_parar(0);
  assert(!strcmp(antes, conquistas_foco_chave()));
  conquistas_atualizar(1.f / 60, SDL_GetTicks());
  assert(jorIdx == 0 && view == V_JDET && !strcmp(antes, conquistas_foco_chave()));
  caca_parar(0);
  conquistas_atualizar(1.f / 60, SDL_GetTicks());
  assert(view == V_HUB && !strcmp(conquistas_foco_chave(), "acao:cacar"));

  printf("ok sugestoes do Diario, iniciar e focar jornada\n");
}

static void teste_transicoes_e_filtro_ganhas(void) {
  snprintf(gConta, sizeof gConta, "u_trans");
  CqEstado s;
  memset(&s, 0, sizeof s);
  cqregra_registrar(&s, "trilha:oscar-melhor-filme", CQ_FAM_PREMIO, "Oscar", 2, 50, 98, 1700000000L);
  cqregra_registrar(&s, "dir:525", CQ_FAM_DIRETOR, "Christopher Nolan", 3, 9, 12, 1700001000L);
  cqregra_registrar(&s, "trilha:pendente", CQ_FAM_TRILHA, "Pendente", 0, 0, 10, 0L);
  cqregra_registrar(&s, "exp:decadas", CQ_FAM_EXPLORADOR, "Entre décadas", 1, 8, 11, 1700002000L);
  cqregra_registrar(&s, "top:tmdb", CQ_FAM_TRILHA, "Top", 2, 125, 250, 1700002001L);
  for (int i = 0; i < 6; i++) {
    char chave[32];
    snprintf(chave, sizeof chave, "saga:%d", i + 10);
    cqregra_registrar(&s, chave, CQ_FAM_TRILHA, "Saga", 1, 1, 4, 1700002002L + i);
  }
  cqregra_marcar_avisados(&s);
  cqd_gravar(&s);

  conquistas_teste_esquecer();
  conquistas_abrir();
  assert(conquistas_aberto() && conquistas_vista() == CONQUISTAS_VISTA_HUB);
  assert(hubSub == HUB_CONQUISTAS && conquistas_aba() == A_TODAS);
  conferir_geometria("conquistas-todas");
  assert(nvis >= 9);
  for (int i = 1; i < nvis; i++) assert(st.e[vis[i-1]].nivel >= st.e[vis[i]].nivel);
  const CqEntrada *top = cqregra_buscar(&st, "top:tmdb");
  assert(top && pertence(top, A_PREMIOS));
  int premios[3] = {0}, direcao[3] = {0};
  marcar_regras(top, premios);
  marcar_regras(cqregra_buscar(&st, "dir:525"), direcao);
  assert(premios[1] && direcao[0]);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  assert(foco == C_CARD0 + 8 && topo == 1);
  tecla(SDLK_TAB);
  tecla(SDLK_TAB);
  assert(foco == C_CARD0 && topo == 0);

  // Filtro Ganhas exclui entradas com nivel 0.
  foco = T_ABA0 + A_GANHAS;
  ok();
  assert(conquistas_aba() == A_GANHAS);
  for (int i = 0; i < nvis; i++) assert(st.e[vis[i]].nivel >= 1);
  conferir_geometria("conquistas-ganhas");

  // O mapa e seus alvos pertencem a Sobre voce (H-08).
  int ids[MAX_ITENS]; GfxRect rects[MAX_ITENS];
  int n = conquistas_teste_itens(ids, rects, MAX_ITENS);
  for (int i = 0; i < n; i++) assert(ids[i] < 40 || ids[i] > 50);

  // Abre detalhe 5 niveis e volta.
  foco = C_CARD0;
  ok();
  assert(conquistas_vista() == CONQUISTAS_VISTA_DETALHE);
  conferir_geometria("conquistas-detalhe");
  tecla(SDLK_ESCAPE);
  assert(conquistas_vista() == CONQUISTAS_VISTA_HUB);

  // Abre Familias e volta.
  foco = B_FAMS;
  ok();
  assert(conquistas_vista() == CONQUISTAS_VISTA_FAMILIAS);
  conferir_geometria("conquistas-familias");
  tecla(SDLK_ESCAPE);
  assert(conquistas_vista() == CONQUISTAS_VISTA_HUB);

  // Alterna no topo para Jornadas via seg button.
  foco = T_HUB_JOR;
  ok();
  assert(hubSub == HUB_JORNADAS);

  tecla(SDLK_RIGHT);
  assert(hubSub == HUB_CONQUISTAS && foco == T_HUB_CONQ);
  tecla(SDLK_LEFT);
  assert(hubSub == HUB_JORNADAS && foco == T_HUB_JOR);
  conquistas_ocultar();
  conquistas_abrir();
  assert(hubSub == HUB_JORNADAS);
  printf("ok transicoes Jornadas/Conquistas/Detalhe e filtro Ganhas\n");
}

static void teste_detalhe_rail_e_switches(void) {
  snprintf(gConta, sizeof gConta, "u_det");
  gPerfil = 0;
  mock_reset_films();
  caca_iniciar();
  while (caca_n() > 0) caca_parar(0);

  // Marca os 5 primeiros filmes do Oscar (1927..1931) como vistos.
  mock_add_film(0, "tt0018578", "Wings", 1927, "United States", "en");
  mock_add_film(0, "tt0019729", "The Broadway Melody", 1929, "United States", "en");
  mock_add_film(0, "tt0020629", "All Quiet on the Western Front", 1930, "United States", "en");
  mock_add_film(0, "tt0021746", "Cimarron", 1931, "United States", "en");
  mock_add_film(0, "tt0022958", "Grand Hotel", 1932, "United States", "en");

  int idx = caca_criar(CACA_TRILHA, 0, "oscar-melhor-filme", "Oscar de Melhor Filme", "");
  assert(idx >= 0);
  CacaFilme prox;
  int pidx = caca_proximo_filme(idx, &prox);
  assert(pidx == 5);
  assert(!strcmp(prox.imdb, "tt0023876")); // Cavalcade (1933)

  conquistas_abrir_jornadas(idx);
  assert(conquistas_vista() == CONQUISTAS_VISTA_JORNADA_DETALHE);
  assert(jdetSoFalta == 0);
  assert(jdetNMap == 98);
  CatItem arte;
  arte_filme(&prox, &arte);
  assert(arte.poster[0] && arte.backdrop[0]);
  assert(strcmp(estado_lista(CACA_PRONTA), estado_lista(CACA_CARREGANDO)));
  assert(jdetProxMapIdx == 5);
  conferir_geometria("jornada-detalhe-ordem");

  // Enquadramento: proximo visivel no quadro, anterior visto a esquerda, proximo seguinte a direita.
  GfxRect rAntes = r_filme_card(jdetProxMapIdx - 1);
  GfxRect rProx  = r_filme_card(jdetProxMapIdx);
  GfxRect rDepois = r_filme_card(jdetProxMapIdx + 1);
  assert(rProx.x >= 72 && rProx.x + rProx.w <= 72 + RAIL_W);
  assert(rAntes.x < rProx.x && rAntes.x + rAntes.w > 0.0f);
  assert(rDepois.x > rProx.x);

  // Alterna para "So o que falta".
  foco = B_FIL_FALTA;
  ok();
  assert(jdetSoFalta == 1);
  assert(jdetNMap == 93);
  assert(jdetProxMapIdx == 0);
  assert(jdetScrollAlvo == 0.0f);
  for (int m = 0; m < jdetNMap; m++) {
    CacaFilme ff;
    assert(caca_filme(idx, jdetMap[m], &ff));
    assert(!ff.visto);
  }
  conferir_geometria("jornada-detalhe-so-falta");

  // Clique em "Proximo a ver" entrega tt0023876 uma unica vez.
  foco = B_DET_VER;
  ok();
  char retImdb[32] = "";
  CacaFilme retF = {0};
  assert(conquistas_pediu_titulo(retImdb, sizeof retImdb, &retF) == 1);
  assert(!strcmp(retImdb, "tt0023876"));
  assert(conquistas_pediu_titulo(retImdb, sizeof retImdb, &retF) == 0);

  // Switches reativos.
  foco = B_SW_HOME; ok();
  foco = B_SW_COL;  ok();
  foco = B_SW_AMIGOS; ok();
  CacaInfo ci;
  assert(caca_info(idx, &ci));
  assert((ci.flags & CACA_F_FILEIRA) != 0);
  assert((ci.flags & CACA_F_COLECAO) != 0);
  assert((ci.flags & CACA_F_PRIVADA) != 0);

  // Parar remove a cacada e volta para aba Jornadas.
  foco = B_SW_PARAR;
  ok();
  assert(caca_n() == 0);
  assert(conquistas_vista() == CONQUISTAS_VISTA_HUB && hubSub == HUB_JORNADAS);

  // Testa + Documentarios / + Curtas em cacada de pessoa persistida localmente.
  char lbuf[1024];
  long long agoraSec = (long long)time(NULL);
  snprintf(lbuf, sizeof lbuf,
    "v1 %lld\n"
    "374720\ttt5013056\t20170721\t0\t/p1.jpg\tDunkirk\n"
    "27205\ttt1375666\t20100716\t0\t/p2.jpg\tInception\n"
    "350000\ttt4814210\t20150819\t2\t/p3.jpg\tQuay\n"
    "900001\ttt9000001\t20180101\t1\t/p4.jpg\tMakingDoc\n", agoraSec);
  dados_gravar("caca-l-dir_525.txt", lbuf);
  char cacaTxt[256];
  snprintf(cacaTxt, sizeof cacaTxt, "v1\t1\t525\t-\t0\t0\t%lld\t0\t0\tChristopher Nolan\t-\n", agoraSec);
  char hex[128];
  size_t off = 0;
  for (const unsigned char *p = (const unsigned char *)gConta; *p; p++)
    off += (size_t)snprintf(hex + off, sizeof hex - off, "%02x", *p);
  char cname[160];
  snprintf(cname, sizeof cname, "cacas-%s-p0.txt", hex);
  dados_gravar(cname, cacaTxt);
  caca_iniciar();
  for (int t = 0; t < 100; t++) {
    CacaInfo ciCheck;
    caca_passo((unsigned)(1000 + t * 50), 1);
    if (caca_info(0, &ciCheck) && ciCheck.estado == CACA_PRONTA) break;
    usleep(5000);
  }
  assert(caca_n() == 1 && caca_n_filmes(0) == 2); // so longas inicialmente
  conquistas_abrir_jornadas(0);
  foco = B_SW_DOC; ok();
  assert(caca_n_filmes(0) == 3);
  foco = B_SW_CURTA; ok();
  assert(caca_n_filmes(0) == 4);
  conferir_geometria("jornada-detalhe-pessoa");
  caca_parar(0);

  printf("ok detalhe, switches, centralizacao do rail e filtro So o que falta\n");
}

static void teste_aviso_pos_creditos(void) {
  snprintf(gConta, sizeof gConta, "u_aviso");
  gPerfil = 0;
  gIlhaAvisos = 0;
  caca_iniciar();
  while (caca_n() > 0) caca_parar(0);
  conquistas_teste_esquecer();

  // Caso 1: conquistas_aviso_armar abre aviso com selo 3D e deixa o input passar.
  CqEstado s;
  memset(&s, 0, sizeof s);
  cqregra_registrar(&s, "trilha:oscar-melhor-filme", CQ_FAM_PREMIO,
                    "Os vencedores do Oscar de Melhor Filme", 2, 49, 98, 1710000000L);
  cqd_gravar(&s);
  conquistas_aviso_armar();
  assert(conquistas_aviso_aberto() == 1);
  assert(strstr(avTitulo, "Nível 2") && strstr(avTitulo, "Metade"));
  assert(!strstr(avSub, "Voltar dispensa"));
  conquistas_aviso_desenhar();

  // Disparo simultaneo em caca.c nao pode duplicar popup enquanto aviso estiver ativo.
  char lbuf1[256];
  snprintf(lbuf1, sizeof lbuf1,
    "v1 %lld\n"
    "77\ttt0209144\t20001011\t0\t/p0.jpg\tMemento\n", (long long)time(NULL));
  dados_gravar("caca-l-dir_525.txt", lbuf1);
  int ci = caca_criar(CACA_DIRECAO, 525, "", "Christopher Nolan", "");
  if (ci >= 0) {
    for (int t = 0; t < 200; t++) {
      CacaInfo ciCheck;
      caca_passo((unsigned)(2000 + t * 50), 1);
      if (caca_info(ci, &ciCheck) && ciCheck.estado == CACA_PRONTA) break;
      usleep(10000);
    }
    int antes = gIlhaAvisos;
    if (!conquistas_aviso_aberto() && !conquistas_aviso_recente("dir:525", 5000u)) gIlhaAvisos++;
    assert(gIlhaAvisos == antes);
    caca_parar(ci);
  }

  SDL_Event esc = {0};
  esc.type = SDL_KEYDOWN;
  esc.key.keysym.sym = SDLK_ESCAPE;
  assert(!conquistas_aviso_evento(&esc));
  esc.type = SDL_KEYUP;
  assert(!conquistas_aviso_evento(&esc));
  assert(conquistas_aviso_aberto());
  conquistas_atualizar(6.0f, SDL_GetTicks());
  assert(conquistas_aviso_aberto() == 0);

  cqd_carregar(&s);
  cqregra_registrar(&s, "dir:180", CQ_FAM_DIRETOR, "A", 2, 3, 6, 1710000001L);
  cqregra_registrar(&s, "ator:181", CQ_FAM_DIRETOR, "B", 1, 1, 6, 1710000002L);
  cqd_gravar(&s);
  conquistas_aviso_armar();
  assert(conquistas_aviso_aberto() && nAvEmblemas == 2);
  assert(strstr(avTitulo, "2 conquistas novas"));
  assert(!conquistas_aviso_evento(&esc));
  cqd_carregar(&s);
  assert(!cqregra_pendentes(&s));

  // Caso 2: se caca disparou primeiro recentemente, conquistas_aviso_armar nao duplica.
  conquistas_teste_esquecer();
  gIlhaAvisos = 0;
  char lbuf2[512];
  long long agoraSec = (long long)time(NULL);
  snprintf(lbuf2, sizeof lbuf2,
    "v1 %lld\n"
    "11660\ttt0154506\t19980912\t0\t/p1.jpg\tFollowing\n"
    "77\ttt0209144\t20001011\t0\t/p2.jpg\tMemento\n", agoraSec);
  dados_gravar("caca-l-dir_525.txt", lbuf2);
  mock_reset_films();
  mock_add_film(0, "tt0154506", "Following", 1998, "United Kingdom", "en");
  char hex[128], cname[160], line[256];
  size_t off = 0;
  for (const unsigned char *p = (const unsigned char *)gConta; *p; p++)
    off += (size_t)snprintf(hex + off, sizeof hex - off, "%02x", *p);
  snprintf(cname, sizeof cname, "cacas-%s-p0.txt", hex);
  snprintf(line, sizeof line, "v1\t1\t525\t-\t0\t%d\t%lld\t0\t0\tChristopher Nolan\t-\n",
           CACA_F_SEMEADA, agoraSec);
  dados_gravar(cname, line);
  caca_iniciar();
  for (int t = 0; t < 200; t++) {
    CacaInfo ciCheck;
    caca_passo((unsigned)(8000 + t * 50), 1);
    if (caca_info(0, &ciCheck) && ciCheck.estado == CACA_PRONTA && gIlhaAvisos > 0) break;
    usleep(10000);
  }
  assert(gIlhaAvisos == 1);
  assert(caca_aviso_recente("dir:525", 5000u) == 1);

  memset(&s, 0, sizeof s);
  cqregra_registrar(&s, "trilha:oscar-melhor-filme", CQ_FAM_PREMIO, "Oscar", 1, 1, 98, 1710000100L);
  cqd_gravar(&s);
  conquistas_aviso_armar();
  assert(conquistas_aviso_aberto() == 0); // deduplicado!
  caca_parar(0);

  printf("ok aviso pos-creditos sem duplicacao\n");
}

static void teste_tv_sem_fechar(void) {
  int ids[MAX_ITENS];
  GfxRect rs[MAX_ITENS];
  conquistas_teste_esquecer();
  conquistas_abrir_jornadas(-1);
  foco = B_JOR_NOVA;
  tecla(SDLK_RETURN);
  assert(modalNova && foco == B_MOD_ITEM0 && modalOff == 0);
  int n = conquistas_teste_itens(ids, rs, MAX_ITENS);
  for (int i = 0; i < n; i++) assert(ids[i] != B_FECHAR);
  tecla(SDLK_UP);
  assert(modalNova && foco == B_MOD_ITEM0 && modalOff == 0);
  tecla(SDLK_LEFT);
  tecla(SDLK_RIGHT);
  assert(modalNova && foco == B_MOD_ITEM0);
  tecla(SDLK_DOWN);
  assert(modalNova && foco == B_MOD_ITEM0 + 1);
  tecla(SDLK_UP);
  assert(modalNova && foco == B_MOD_ITEM0);
  puts("ok TV Nova trilha -> Cima na 1a trilha inalterado, sem Fechar");
}

int main(int argc, char **argv) {
  assert(argc >= 2);
  int n = snprintf(gDir, sizeof gDir, "%s/dados.XXXXXX", argv[1]);
  assert(n > 0 && (size_t)n < sizeof gDir);
  if (!mkdtemp(gDir)) { perror("mkdtemp"); return 1; }
  spotpessoa_teste(buscar_pessoa);
#ifdef NV_DESKTOP_UI
  assert(argc == 3);
  if (!strcmp(argv[2], "backspace")) teste_backspace();
  else if (!strcmp(argv[2], "mouse")) teste_mouse();
  else if (!strcmp(argv[2], "fechar")) teste_fechar_teclado();
  else if (!strcmp(argv[2], "portas")) teste_portas();
  else if (!strcmp(argv[2], "transporte")) teste_transporte();
  else return 2;
  return 0;
#endif
  teste_mapa_11_decadas_e_vazio();
  teste_sugestoes_e_jornadas_hub();
  teste_tv_sem_fechar();
  teste_transicoes_e_filtro_ganhas();
  teste_detalhe_rail_e_switches();
  teste_aviso_pos_creditos();
  printf("jornadas_onda4: PASS (todos os cenarios ok)\n");
  return 0;
}
#endif
