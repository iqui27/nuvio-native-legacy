// Testes unitarios e de interacao do Diario Visual (Proposta B: Revista do Mes).
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "diario.h"
#include "diarioui.h"
#include "dormiu.h"
#include "ajustes.h"
#include "corviva.h"
#include "gfx.h"
#include "idioma.h"
#include "menu.h"
#include "perfis.h"
#include "plrui.h"
#include "ponteiro.h"
#include "simkl.h"
#include "tex_cache.h"
#include "text.h"
#include "trakt.h"
#include "perftv.h"

#ifndef DIARIO_ORIG_SIMKL
#define DIARIO_ORIG_SIMKL 's'
#endif

#ifdef NV_DIARIOUI_SEM_NUVEM_H
typedef struct {
  int disponivel, ligado, sincronizando, pendentes, erro;
  long long ultimaSync, revisao;
} DiarioNuvemStatus;
void diarionuvem_status(DiarioNuvemStatus *s);
void diarionuvem_sincronizar_agora(void);
#else
#include "diarionuvem.h"
#endif

// Test hooks expostos apenas sob -DNV_DIARIOUI_TEST
extern long long diarioui_relogio_teste;
int diarioui_teste_n(void);
int diarioui_teste_item(int i, DiarioEntrada *s);
void diarioui_teste_mes(int *ano, int *mes);
int diarioui_teste_filtro(void);
int diarioui_teste_pagina(void);
int diarioui_teste_paginas_total(void);
int diarioui_teste_folha(void);
int diarioui_teste_zona(int *foco);
int diarioui_teste_mural_sel(void);
int diarioui_teste_filtro_contagem(int f);
unsigned diarioui_teste_alternar_tag(unsigned tags, int idx, int lim);
int diarioui_teste_acoes_folha(int *ids, int max);

// ------------------------------------------------------------------ stubs

typedef struct {
  char nome[128];
  char *dados;
} ArqMem;

static ArqMem fsArqs[32];
static int fsN;
static int gPerfil = 1;
static int gMenuTopo = 0;
static float gEscalaTxt = 1.0f;
static int gTraktAtivo = 1, gTraktAg = 0, gTraktRec = 0, gTraktMorta = 0;
static int gSimklAtivo = 1, gSimklAg = 0;
static DiarioNuvemStatus gNuvemSt = { 1, 1, 0, 2, 0, 1700000000LL, 1 };
static int gSyncChamadas = 0;
static int gPonteiroOcultarChamadas = 0;
static int gPonteiroCamadas = 0;
static int gFalharNovo = 0;
static int gIlhaAvisos = 0;
static char gIlhaTexto[256];

typedef struct {
  float x, y, w, h;
  int camada;
  PonteiroFn focar, ativar;
  int dadoA, dadoB;
} AlvoPtr;

static AlvoPtr gAlvos[256];
static int gNAlvos;
static int gCapturarAlvos;
static float gMaxHdrDir = 0.0f;

static void fsZerar(void) {
  int i;
  for (i = 0; i < fsN; i++) free(fsArqs[i].dados);
  memset(fsArqs, 0, sizeof fsArqs);
  fsN = 0;
}

int perfis_ativo(void) { return gPerfil; }

char *dados_ler(const char *nome) {
  int i;
  if (!nome) return NULL;
  for (i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome) && fsArqs[i].dados) {
      size_t n = strlen(fsArqs[i].dados);
      char *c = malloc(n + 1);
      if (c) memcpy(c, fsArqs[i].dados, n + 1);
      return c;
    }
  }
  return NULL;
}

static int gGravDiario;
int dados_gravar(const char *nome, const char *conteudo) {
  int i;
  size_t n;
  char *c;
  if (!nome || !conteudo) return 0;
  if (!strncmp(nome, "diario-u", 8)) gGravDiario++;
  if (gFalharNovo && strstr(nome, "-novo")) return 0;
  n = strlen(conteudo);
  c = malloc(n + 1);
  if (!c) return 0;
  memcpy(c, conteudo, n + 1);
  for (i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome)) {
      free(fsArqs[i].dados);
      fsArqs[i].dados = c;
      return 1;
    }
  }
  if (fsN >= 32) { free(c); return 0; }
  snprintf(fsArqs[fsN].nome, sizeof fsArqs[fsN].nome, "%s", nome);
  fsArqs[fsN].dados = c;
  fsN++;
  return 1;
}

int dados_gravar_leve(const char *nome, const char *conteudo) {
  return dados_gravar(nome, conteudo);
}

int dados_apagar(const char *nome) {
  int i;
  if (!nome) return 0;
  for (i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome)) {
      free(fsArqs[i].dados);
      fsArqs[i] = fsArqs[--fsN];
      return 1;
    }
  }
  return 0;
}

void diarionuvem_status(DiarioNuvemStatus *s) {
  if (s) *s = gNuvemSt;
}

void diarionuvem_sincronizar_agora(void) {
  gSyncChamadas++;
}

int trakt_ativo(void) { return gTraktAtivo; }
int trakt_aguardando(void) { return gTraktAg; }
int trakt_recusada(void) { return gTraktRec; }
int trakt_sessao_e_morta(void) { return gTraktMorta; }
static int gSyncTrakt, gSyncSimkl, gSyncReacao;
static int outboxTem(const char *destino, const char *imdb, int nota) {
  // a intencao duravel agora vive no journal do Diario: linha da ocorrencia
  // com a nota E revisao/bit de provedor gravados no mesmo registro
  char chave[160], notaStr[10];
  int i;
  snprintf(chave, sizeof chave, "%s\t", imdb);
  snprintf(notaStr, sizeof notaStr, "\t%d\t", nota);
  for (i = 0; i < fsN; i++)
    if (!strncmp(fsArqs[i].nome, "diario-pend-u", 13) && fsArqs[i].dados &&
        strstr(fsArqs[i].dados, chave) && strstr(fsArqs[i].dados, notaStr)) {
      char *pb = strstr(fsArqs[i].dados, "\tP");
      char *pr = strstr(fsArqs[i].dados, "\tR");
      if (pb && pr && pb[2] != '0') {
        int bits = atoi(pb + 2);
        int quer = !strcmp(destino, "trakt") ? 1 : 2;
        if (bits & quer) return 1;
      }
    }
  return 0;
}
// Prova de ordenacao do write-ahead: no instante em que o provedor e
// chamado, a intencao ja esta duravel — fechar o app antes desta chamada
// nao perde a nota. Conta tambem quantas vezes o outbox ainda NAO tinha a
// intencao quando o provedor foi chamado (tem de ser zero no fluxo da ficha).
static int gForaDeOrdem;
int trakt_avaliar(const char *imdb, const char *tipo, int nota) {
  (void)tipo; (void)imdb; (void)nota;
  gSyncTrakt++; return 1;
}
int trakt_avaliar_rev(const char *imdb, const char *tipo, int nota, int perfil, unsigned long long rev,
                      const char *hexDono, const char *vinculo) {
  (void)tipo; (void)perfil; (void)hexDono; (void)vinculo;
  // prova de ordenacao: quando o Diario despacha, a intencao ja esta duravel
  // no journal com ESTA revisao — o id aqui pode vir com ":T:E"
  { char base[64]; snprintf(base, sizeof base, "%s", imdb);
    { char *c = strchr(base, ':'); if (c) *c = 0; }
    if (!outboxTem("trakt", base, nota) || !rev) gForaDeOrdem++; }
  gSyncTrakt++; return 1;
}
int simkl_ativo(void) { return gSimklAtivo; }
int simkl_aguardando(void) { return gSimklAg; }
int simkl_avaliar(const char *imdb, const char *tipo, int nota) {
  (void)tipo; (void)imdb; (void)nota;
  gSyncSimkl++; return 1;
}
int simkl_avaliar_rev(const char *imdb, const char *tipo, int nota, int perfil, unsigned long long rev,
                      const char *hexDono, const char *vinculo) {
  (void)tipo; (void)perfil; (void)hexDono; (void)vinculo;
  { char base[64]; snprintf(base, sizeof base, "%s", imdb);
    { char *c = strchr(base, ':'); if (c) *c = 0; }
    if (!outboxTem("simkl", base, nota) || !rev) gForaDeOrdem++; }
  gSyncSimkl++; return 1;
}

// diarioui.c importa reacao_nota_sincronizar como opcional (weak_import no
// Mach-O). O ld do macOS ainda exige o simbolo ao ligar este executavel de
// teste, que nao liga reacao.c; o stub cobre os dois sistemas.
void reacao_nota_sincronizar(const char *imdb, int nota) { (void)imdb; (void)nota; gSyncReacao++; }

void ilha_avisar(const char *chave, int tipo, const char *icone,
                 const char *texto, unsigned ms, int tecla) {
  (void)chave; (void)tipo; (void)icone; (void)ms; (void)tecla;
  gIlhaAvisos++;
  snprintf(gIlhaTexto, sizeof gIlhaTexto, "%s", texto ? texto : "");
}

const char *i18n(const char *s) { return s ? s : ""; }

void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
void ajustes_acento_marca(float *r, float *g, float *b) { *r = 0.4f; *g = 0.8f; *b = 1.0f; }
int ajustes_tinta_foco(void) { return 20; }
int ajustes_animacoes_reduzidas_usuario(void) { return 1; }
int ajustes_idioma(void) { return 0; }
int ajustes_menu_topo(void) { return gMenuTopo; }
int ajustes_vidro(void) { return 0; }
float ajustes_vidro_opacidade(void) { return 0.78f; }
int ajustes_foco_acento(void) { return 0; }
void ajustes_area_conteudo(float padEsq, float padDir, float *x, float *w) {
  if (x) *x = padEsq;
  if (w) *w = 1920.0f - padEsq - padDir;
}

int menu_pilula_rect(float *x, float *y, float *w, float *h) {
  if (x) *x = 1640.0f;
  if (y) *y = 32.0f;
  if (w) *w = 216.0f;
  if (h) *h = 60.0f;
  return 1;
}
float menu_pilula_alfa(void) { return 1.0f; }

int perftv_enabled = 0, perftv_uploads = 0;
float gfx_tex_aspect_atual = 0.0f;
int gfx_vidro_camada = 0;

void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco,
              float cr0, float p0, float p1, float r0, float g0, float b0, float a) {
  (void)r; (void)tex; (void)modo; (void)foco; (void)cr0;
  (void)p0; (void)p1; (void)r0; (void)g0; (void)b0; (void)a;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance,
                   float cr, float cg, float cb, float a) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alcance;
  (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_vidro(GfxRect r, float raio, int tipo, float cinza, float dens, float a) {
  (void)r; (void)raio; (void)tipo; (void)cinza; (void)dens; (void)a;
}
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
void gfx_vidro_cobrir(void) {}
void gfx_vidro_elevacao(GfxRect r, float foco, float a) { (void)r; (void)foco; (void)a; }
void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio,
                    float cr, float cg, float cb, float ca,
                    GfxRect painel, float raioPx, float alfaPainel) {
  (void)s; (void)foco; (void)parx; (void)raio;
  (void)cr; (void)cg; (void)cb; (void)ca;
  (void)painel; (void)raioPx; (void)alfaPainel;
}
void gfx_veu_base(GfxRect card, float raio, float fracao, float alfa) {
  (void)card; (void)raio; (void)fracao; (void)alfa;
}
float gfx_vidro_opacidade(void) { return 0.78f; }
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)r; (void)nome; (void)cr; (void)cg; (void)cb; (void)ca;
}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  GfxRecorteAnt a;
  (void)x; (void)y; (void)w; (void)h;
  memset(&a, 0, sizeof a);
  return a;
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_txt(void) { return gEscalaTxt; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
float gfx_escala_tela_txt(void) { return 1.0f; }
void gfx_escala_sair(float anterior) { (void)anterior; }

int txt_largura(TxtEstilo estilo, const char *s) {
  (void)estilo;
  return s ? (int)strlen(s) * 11 : 0;
}
static TxtLinha linhaFalsa(const char *s) {
  TxtLinha l;
  memset(&l, 0, sizeof l);
  l.tex = 1;
  l.w = s ? (int)strlen(s) * 11 : 0;
  l.h = 28;
  return l;
}
TxtLinha txt_linha(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  return linhaFalsa(s);
}
TxtLinha txt_linha_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  return linhaFalsa(s);
}
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float maxW) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  TxtLinha l = linhaFalsa(s);
  if ((float)l.w > maxW && maxW > 0) l.w = (int)maxW;
  return l;
}
TxtLinha txt_linha_corta_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float maxW) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  TxtLinha l = linhaFalsa(s);
  if ((float)l.w > maxW && maxW > 0) l.w = (int)maxW;
  return l;
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) {
  (void)l; (void)x; (void)y; (void)alpha;
}
void txt_desenhar_tom(TxtLinha l, float x, float y, float cr, float cg, float cb, float alpha) {
  (void)l; (void)x; (void)y; (void)cr; (void)cg; (void)cb; (void)alpha;
}
float txt_bloco(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b;
  (void)x; (void)y; (void)larg; (void)alpha;
  return leading * (float)(maxLinhas > 0 ? 1 : 1);
}
float txt_bloco_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b;
  (void)x; (void)y; (void)larg; (void)alpha; (void)maxLinhas;
  return leading;
}
float txt_bloco_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b;
  (void)x; (void)y; (void)larg; (void)alpha; (void)maxLinhas;
  return leading;
}

void plrui_material(GfxRect r, float raioPx, int modal, float a) {
  (void)r; (void)raioPx; (void)modal; (void)a;
}
void plrui_material_plano(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; }
void plrui_linha_foco(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; }
void plrui_pilula_foco(GfxRect r, float a) { (void)r; (void)a; }
void plrui_botao_repouso(GfxRect r, float a) { (void)r; (void)a; }
float plrui_botao_largura(const char *rotulo, const char *icone) {
  return (float)txt_largura(TXT_G21B, rotulo) + (icone ? 82.0f : 56.0f);
}
float plrui_botao(float x, float y, const char *rotulo, const char *icone, float foco, float a) {
  (void)x; (void)y; (void)foco; (void)a;
  return plrui_botao_largura(rotulo, icone);
}
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  (void)s; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a;
  return 24.0f;
}
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n,
                  float xDir, float yc, int mostrar, float a) {
  (void)teclas; (void)rotulos; (void)n; (void)xDir; (void)yc; (void)mostrar; (void)a;
  return 0.0f;
}
float plrui_seg_ex(const char *const *rotulos, const int *contagem, int n, int escolhido,
                   float sel, float ed, float x, float y, float a, int fundo) {
  (void)rotulos; (void)contagem; (void)n; (void)escolhido; (void)sel; (void)ed;
  (void)x; (void)y; (void)a; (void)fundo;
  return 720.0f;
}
void plrui_decimal(char *s) { (void)s; }
int plrui_tinta(void) { return 20; }

GLuint tex_obter_larg(const char *caminho, float largLayout) {
  (void)largLayout;
  return (caminho && caminho[0]) ? 1u : 0u;
}
float tex_aspecto(const char *caminho) { (void)caminho; return 2.0f / 3.0f; }

int ponteiro_mouse(void) { return 0; }
void ponteiro_ocultar(void) { gPonteiroOcultarChamadas++; }
void ponteiro_camada(void) { gPonteiroCamadas++; }
void ponteiro_alvo(float x, float y, float w, float h,
                   PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (!gCapturarAlvos || gNAlvos >= 256) return;
  gAlvos[gNAlvos++] = (AlvoPtr){ x, y, w, h, gPonteiroCamadas, focar, ativar, a, b };
  if (y < 110.0f && w < 1900.0f && x + w > gMaxHdrDir) gMaxHdrDir = x + w;
}

// ------------------------------------------------------------------ helpers

static long long dataLocal(int ano, int mes, int dia, int h, int m) {
  struct tm tm;
  memset(&tm, 0, sizeof tm);
  tm.tm_year = ano - 1900;
  tm.tm_mon = mes - 1;
  tm.tm_mday = dia;
  tm.tm_hour = h;
  tm.tm_min = m;
  tm.tm_isdst = -1;
  return (long long)mktime(&tm);
}

static void tecla(SDL_Keycode k) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = k;
  diarioui_evento(&ev);
}

static void desenharQuadro(void) {
  gNAlvos = 0;
  gPonteiroCamadas = 0;
  gMaxHdrDir = 0.0f;
  gCapturarAlvos = 1;
  diarioui_atualizar(0.016f, 100);
  diarioui_desenhar(100);
  gCapturarAlvos = 0;
}

static const AlvoPtr *acharAlvoCab(int cabId) {
  int i;
  for (i = 0; i < gNAlvos; i++) {
    if (gAlvos[i].y < 110.0f && gAlvos[i].dadoA == 0 && gAlvos[i].dadoB == cabId && gAlvos[i].ativar)
      return &gAlvos[i];
  }
  return NULL;
}

static void addEntrada(const char *id, char tipo, int t, int e, long long q,
                       unsigned char nota10, unsigned short flags,
                       unsigned short tags, int dormiuSeg, int durSeg,
                       char origem, unsigned cor, unsigned comPerfis,
                       const char *titulo) {
  DiarioEntrada d;
  memset(&d, 0, sizeof d);
  snprintf(d.id, sizeof d.id, "%s", id);
  d.tipo = tipo;
  d.temporada = t;
  d.episodio = e;
  d.quando = q;
  d.nota10 = nota10;
  d.flags = flags;
  d.tags = tags;
  d.dormiuSeg = dormiuSeg;
  d.durSeg = durSeg;
  d.origem = origem;
  d.cor = cor;
  d.comPerfis = comPerfis;
  assert(diario_adicionar(0, &d) >= 0);
  if (titulo) diario_nome_definir(id, titulo, 2024, "https://img/p.jpg");
}

static void iniciarCenario(const char *dono) {
  diario_esquecer();
  fsZerar();
  gPerfil = 1;
  gMenuTopo = 0;
  gEscalaTxt = 1.0f;
  gSyncChamadas = 0;
  gFalharNovo = 0;
  gIlhaAvisos = 0;
  gIlhaTexto[0] = 0;
  diario_dono(dono);
  diario_iniciar();
  diarioui_relogio_teste = dataLocal(2026, 10, 30, 18, 0);
}

// ------------------------------------------------------------------ testes

static void testeFiltragemOrdenacaoPaginacao(void) {
  int i, ano = 0, mes = 0;
  DiarioEntrada it, ant;

  iniciarCenario("conta-1");

  // Outubro 2026: 11 entradas (mistura de filmes, series, notas, sono, juntos e origens)
  addEntrada("tt1001", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 1, 20, 0),
             8, DIARIO_F_DORMIU | DIARIO_F_PARCIAL, 0, 4320, 7200,
             DIARIO_ORIG_PLAYER, 0xD28A42u, 0, "Filme Sono Um");
  addEntrada("tt1002", DIARIO_SERIE, 2, 5, dataLocal(2026, 10, 2, 21, 0),
             0, DIARIO_F_JUNTOS, 0, 0, 2800,
             DIARIO_ORIG_TRAKT, 0, (1u << 1), "Serie Juntos");
  addEntrada("tt1003", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 3, 22, 0),
             9, DIARIO_F_CORACAO | DIARIO_F_REVER, (1u << 0) | (1u << 3), 0, 6000,
             DIARIO_ORIG_SIMKL, 0x3A88F0u, 0, "Filme Coracao Simkl");
  addEntrada("tt1004", DIARIO_SERIE, 1, 1, dataLocal(2026, 10, 5, 19, 0),
             6, DIARIO_F_DORMIU_SUS, 0, 1800, 3200,
             DIARIO_ORIG_CONTA, 0, 0, "Serie Sono Sus");
  addEntrada("tt1005", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 7, 23, 0),
             10, 0, 0, 0, 5400,
             DIARIO_ORIG_LETTERBOXD, 0, 0, "Filme Letterboxd");
  addEntrada("tt1006", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 10, 20, 0),
             0, DIARIO_F_DATA_APROX, 0, 0, 5000,
             DIARIO_ORIG_MANUAL, 0, 0, "Filme Data Aprox");
  addEntrada("tt1007", DIARIO_SERIE, 3, 4, dataLocal(2026, 10, 12, 21, 0),
             7, 0, 0, 0, 3000, DIARIO_ORIG_PLAYER, 0, 0, "Serie A");
  addEntrada("tt1008", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 15, 22, 0),
             0, 0, 0, 0, 6100, DIARIO_ORIG_PLAYER, 0, 0, "Filme Sem Nota");
  addEntrada("tt1009", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 18, 20, 0),
             5, 0, 0, 0, 5900, DIARIO_ORIG_TRAKT, 0, 0, "Filme Trakt");
  addEntrada("tt1010", DIARIO_SERIE, 1, 8, dataLocal(2026, 10, 22, 21, 0),
             0, 0, 0, 0, 2700, DIARIO_ORIG_PLAYER, 0, (1u << 2), "Serie ComPerfis");
  addEntrada("tt1011", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 30, 16, 0),
             8, DIARIO_F_CORACAO, 0, 0, 7000, DIARIO_ORIG_PLAYER, 0xFF7733u, 0, "Filme Mais Recente");

  // Setembro 2026: 3 entradas
  addEntrada("tt0901", DIARIO_FILME, 0, 0, dataLocal(2026, 9, 10, 20, 0),
             9, 0, 0, 0, 6200, DIARIO_ORIG_PLAYER, 0, 0, "Setembro 1");
  addEntrada("tt0902", DIARIO_SERIE, 1, 2, dataLocal(2026, 9, 20, 21, 0),
             7, DIARIO_F_DORMIU, 0, 900, 2900, DIARIO_ORIG_PLAYER, 0, 0, "Setembro 2");
  addEntrada("tt0903", DIARIO_FILME, 0, 0, dataLocal(2026, 9, 25, 22, 0),
             0, 0, 0, 0, 5800, DIARIO_ORIG_CONTA, 0, 0, "Setembro 3");

  diarioui_abrir();
  assert(diarioui_aberto() == 1);
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 10);
  assert(diarioui_teste_filtro() == 0);
  assert(diarioui_teste_n() == 11);
  assert(diarioui_teste_paginas_total() == 2);
  assert(diarioui_teste_pagina() == 0);

  // Ordenacao decrescente por quando
  assert(diarioui_teste_item(0, &ant));
  assert(!strcmp(ant.id, "tt1011"));
  for (i = 1; i < diarioui_teste_n(); i++) {
    assert(diarioui_teste_item(i, &it));
    assert(ant.quando >= it.quando);
    ant = it;
  }

  // Contagens dos 6 chips em Outubro 2026
  assert(diarioui_teste_filtro_contagem(0) == 11); // Tudo
  assert(diarioui_teste_filtro_contagem(1) == 7);  // Filmes
  assert(diarioui_teste_filtro_contagem(2) == 4);  // Series
  assert(diarioui_teste_filtro_contagem(3) == 7);  // Com nota
  assert(diarioui_teste_filtro_contagem(4) == 2);  // Sono
  assert(diarioui_teste_filtro_contagem(5) == 2);  // Juntos

  // Paginacao teclado e mouse wheel
  tecla(SDLK_PAGEDOWN);
  assert(diarioui_teste_pagina() == 1);
  assert(diarioui_teste_mural_sel() == 8);
  tecla(SDLK_PAGEUP);
  assert(diarioui_teste_pagina() == 0);

  {
    SDL_Event w;
    memset(&w, 0, sizeof w);
    w.type = SDL_MOUSEWHEEL;
    w.wheel.y = -1;
    diarioui_evento(&w);
    assert(diarioui_teste_pagina() == 1);
    w.wheel.y = 1;
    diarioui_evento(&w);
    assert(diarioui_teste_pagina() == 0);
  }

  // Navegacao Mural -> Z_PAG -> pagina 1 via Enter
  tecla(SDLK_DOWN); // slot 0 -> slot 4
  tecla(SDLK_DOWN); // slot 4 -> Z_PAG (foco 1: Proxima)
  assert(diarioui_teste_zona(NULL) == 4);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_pagina() == 1);

  // Cabecalho nao invade Ilha do Relogio (top-right >= 1640)
  desenharQuadro();
  assert(gMaxHdrDir < 1640.0f);

  // Filtrar todos os 6 chips via teclado
  tecla(SDLK_UP); // volta para mural pag 1
  tecla(SDLK_UP); // slot 0 -> filtros
  assert(diarioui_teste_zona(NULL) == 1);

  // Filtro Filmes (7 itens -> <= 7: tem 8o cartao "Mes anterior")
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 1);
  assert(diarioui_teste_n() == 7);
  for (i = 0; i < 7; i++) {
    assert(diarioui_teste_item(i, &it));
    assert(it.tipo == DIARIO_FILME);
  }

  // Filtro Series (4 itens)
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 2);
  assert(diarioui_teste_n() == 4);
  for (i = 0; i < 4; i++) {
    assert(diarioui_teste_item(i, &it));
    assert(it.tipo == DIARIO_SERIE);
  }

  // Filtro Com nota (7 itens)
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 3);
  assert(diarioui_teste_n() == 7);
  for (i = 0; i < 7; i++) {
    assert(diarioui_teste_item(i, &it));
    assert(it.nota10 > 0);
  }

  // Filtro Sono (2 itens)
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 4);
  assert(diarioui_teste_n() == 2);
  for (i = 0; i < 2; i++) {
    assert(diarioui_teste_item(i, &it));
    assert((it.flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)) != 0);
  }

  // Filtro Juntos (2 itens)
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 5);
  assert(diarioui_teste_n() == 2);
  for (i = 0; i < 2; i++) {
    assert(diarioui_teste_item(i, &it));
    assert((it.flags & DIARIO_F_JUNTOS) != 0 || it.comPerfis != 0);
  }

  // 8o cartao "Mes anterior" quando n <= 7: vai para Z_MURAL slot 1 -> DOWN/RIGHT -> slot 7 -> OK -> Setembro
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT);
  tecla(SDLK_RETURN); // DF_TUDO (11 itens), foco no filtro 0
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); // DF_FILMES (7 itens)
  tecla(SDLK_DOWN); // vai para Z_ACOES (filtro <= 1)
  assert(diarioui_teste_zona(NULL) == 2);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); // entra Z_MURAL slot 0
  assert(diarioui_teste_zona(NULL) == 3);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); // slot 3
  tecla(SDLK_DOWN); // slot 3 -> 8o cartao (slot 7, pois linha 2 so tem slots 4,5,6!)
  tecla(SDLK_RETURN); // ativa "Mes anterior" -> vai para 2026-09
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 9);
  assert(diarioui_teste_n() == 2); // Setembro tem 2 filmes sob DF_FILMES

  // Nao pode avancar alem do mes atual (2026-10)
  tecla(SDLK_UP); // filtros
  tecla(SDLK_UP); // cabecalho CAB_MES_ANT
  assert(diarioui_teste_zona(NULL) == 0);
  tecla(SDLK_RIGHT); // CAB_MES_PROX (permitido estando em 2026-09)
  tecla(SDLK_RETURN); // volta para 2026-10
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 10);

  // Estando em 2026-10 (mes atual), RIGHT de CAB_MES_ANT pula CAB_MES_PROX direto para CAB_COFRE
  {
    int foco = -1;
    tecla(SDLK_LEFT); // CAB_MES_ANT
    assert(diarioui_teste_zona(&foco) == 0 && foco == 1);
    tecla(SDLK_RIGHT);
    assert(diarioui_teste_zona(&foco) == 0 && foco == 3); // pulou CAB_MES_PROX (2)!
  }

  // Estado calmo vazio: 1) com filtro != Tudo restaura Tudo; 2) em Tudo vai ao mes anterior
  tecla(SDLK_LEFT); // CAB_MES_ANT
  tecla(SDLK_RETURN); // 2026-09
  tecla(SDLK_RETURN); // 2026-08 (vazio)
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 8);
  assert(diarioui_teste_n() == 0);
  assert(diarioui_teste_filtro() == 1);
  desenharQuadro();
  tecla(SDLK_DOWN); // filtros
  tecla(SDLK_DOWN); // CTA estado vazio (filtro ativo)
  tecla(SDLK_RETURN); // restaura filtro DF_TUDO em 2026-08
  assert(diarioui_teste_filtro() == 0);
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 8 && diarioui_teste_n() == 0);
  desenharQuadro();
  tecla(SDLK_RETURN); // agora CTA "Mes anterior" -> vai para 2026-07
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 7);

  diarioui_fechar();
  diarioui_atualizar(0.1f, 200);
}

static void testeNotaETags(void) {
  DiarioEntrada it, lida;
  unsigned u;

  // Testes unitarios da regra de limite 3 nas 12 tags
  u = 0;
  u = diarioui_teste_alternar_tag(u, 0, 3);
  u = diarioui_teste_alternar_tag(u, 5, 3);
  u = diarioui_teste_alternar_tag(u, 11, 3);
  assert(u == ((1u << 0) | (1u << 5) | (1u << 11)));
  assert(diarioui_teste_alternar_tag(u, 2, 3) == u); // 4a bloqueada
  u = diarioui_teste_alternar_tag(u, 5, 3);         // remove tag 5
  assert(u == ((1u << 0) | (1u << 11)));
  u = diarioui_teste_alternar_tag(u, 2, 3);         // agora entra a tag 2
  assert(u == ((1u << 0) | (1u << 2) | (1u << 11)));

  iniciarCenario("conta-nota");
  addEntrada("tt2001", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 15, 20, 0),
             0, 0, 0, 0, 6000, DIARIO_ORIG_PLAYER, 0xCC4433u, 0, "Filme Avaliar");

  diarioui_abrir();
  assert(diarioui_teste_n() == 1);

  // Abrir folha "Nota e tags" (esquerda de mural -> Z_ACOES foco 2 -> esquerda x2 -> foco 0)
  tecla(SDLK_LEFT); // Z_ACOES 2
  tecla(SDLK_LEFT); // 1
  tecla(SDLK_LEFT); // 0 ("Nota e tags")
  assert(diarioui_teste_zona(NULL) == 2);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 1);

  // Subir nota de 0 ate 10 passo a passo (meia estrela) e depois descer para 7
  for (int p = 1; p <= 10; p++) {
    tecla(SDLK_RIGHT);
    assert(diarioui_teste_item(0, &it));
    assert(it.nota10 == p);
  }
  // RIGHT com nota 10 move foco para "Limpar", OK zera nota para 0
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(0, &it));
  assert(it.nota10 == 0);

  // Define nota 7 (3.5 estrelas)
  for (int p = 0; p < 7; p++) tecla(SDLK_RIGHT);
  assert(diarioui_teste_item(0, &it));
  assert(it.nota10 == 7);

  // Ordem vertical nova: estrelas -> Limpar -> Gostei. Um DOWN vai ao
  // Limpar sem tocar na nota; outro DOWN vai ao Gostei.
  {
    int g0 = gGravDiario, s0 = gSyncTrakt + gSyncSimkl + gSyncReacao;
    tecla(SDLK_DOWN); // Limpar
    assert(diarioui_teste_item(0, &it));
    assert(it.nota10 == 7);
    tecla(SDLK_UP);   // de volta as estrelas
    tecla(SDLK_DOWN); // Limpar de novo
    tecla(SDLK_DOWN); // Gostei
    assert(gGravDiario == g0);   // navegar nao grava
    assert(gSyncTrakt + gSyncSimkl + gSyncReacao == s0);  // nem sincroniza
    // E ajustar a nota continua gravando/sincronizando a cada passo (hoje):
    // a sincronizacao sai na hora; a gravacao local e postergada ao flush.
    tecla(SDLK_UP); tecla(SDLK_UP); // estrelas
    {
      int s1 = gSyncTrakt + gSyncSimkl + gSyncReacao;
      tecla(SDLK_RIGHT);            // nota 8
      assert(gSyncTrakt + gSyncSimkl + gSyncReacao > s1);
      diario_gravar_agora();
      assert(gGravDiario > g0);
    }
    tecla(SDLK_LEFT);             // volta a 7
    tecla(SDLK_DOWN); tecla(SDLK_DOWN); // Gostei de novo
  }
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(0, &it));
  assert((it.flags & DIARIO_F_CORACAO) != 0);

  // Grade 4x3 (linhas 2..4) das 12 tags: marca tag 0, tag 1, tag 4, tenta 4a (tag 5) -> bloqueada
  tecla(SDLK_DOWN); // (lin 2, col 0) = tag 0
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT); // (lin 2, col 1) = tag 1
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);  // (lin 3, col 1) = tag 5
  tecla(SDLK_LEFT);  // (lin 3, col 0) = tag 4
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(0, &it));
  assert(it.tags == ((1u << 0) | (1u << 1) | (1u << 4)));

  tecla(SDLK_RIGHT); // (lin 3, col 1) = tag 5 (4a tag) -> rejeitada!
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(0, &it));
  assert(it.tags == ((1u << 0) | (1u << 1) | (1u << 4)));

  // Desmarca tag 4 e marca tag 11 (ultima)
  tecla(SDLK_LEFT);
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);  // lin 4, col 0 = tag 8
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); // col 3 = tag 11
  tecla(SDLK_RETURN);
  desenharQuadro();

  assert(diario_entrada(0, 0, &lida));
  assert(lida.nota10 == 7);
  assert((lida.flags & DIARIO_F_CORACAO) != 0);
  assert(lida.tags == ((1u << 0) | (1u << 1) | (1u << 11)));

  // Esc fecha soh a folha, tela segue aberta
  tecla(SDLK_ESCAPE);
  assert(diarioui_teste_folha() == 0);
  assert(diarioui_aberto() == 1);

  diarioui_fechar();
}

// Sem nota, o Limpar nao existe e a ordem vertical pula a linha: um DOWN
// das estrelas cai direto no Gostei, e UP do Gostei volta as estrelas.
static void testeNavegacaoSemNota(void) {
  DiarioEntrada it;
  // Garante entrada sem nota: zera via API antes de abrir a folha.
  diarioui_abrir();
  assert(diarioui_teste_item(0, &it));
  if (it.nota10 != 0)
    diario_definir_nota(0, it.id, it.temporada, it.episodio, it.quando, 0);
  diarioui_fechar();

  diarioui_abrir();
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 1);
  assert(diarioui_teste_item(0, &it));
  assert(it.nota10 == 0);
  // Sem nota o Limpar nao existe: um DOWN das estrelas cai direto no
  // Gostei (OK alterna o coracao), e UP dele volta direto as estrelas.
  // O coracao pode vir ligado do teste anterior: o que importa e que o
  // OK no Gostei alterna — ou seja, o DOWN caiu mesmo na linha do Gostei.
  assert(diarioui_teste_item(0, &it));
  {
    unsigned short f0 = it.flags;
    tecla(SDLK_DOWN);
    tecla(SDLK_RETURN);
    assert(diarioui_teste_item(0, &it));
    assert((it.flags & DIARIO_F_CORACAO) != (f0 & DIARIO_F_CORACAO));
    tecla(SDLK_UP);
    tecla(SDLK_DOWN);
    tecla(SDLK_RETURN); // desfaz
    assert(diarioui_teste_item(0, &it));
    assert((it.flags & DIARIO_F_CORACAO) == (f0 & DIARIO_F_CORACAO));
  }
  tecla(SDLK_ESCAPE);
  diarioui_fechar();
}

static void testeFolhaAcoesESyncESinais(void) {
  int ids[8], na, ano = 0, mes = 0;
  DiarioEntrada it;
  char idOut[64], tipoOut = 0;
  int t = 0, e = 0, seg = 0, dur = 0;

  iniciarCenario("conta-acoes");
  // Entrada em 01 Out 2026 com sono e data aproximada
  addEntrada("tt3001", DIARIO_SERIE, 1, 4, dataLocal(2026, 10, 1, 20, 0),
             8, DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL | DIARIO_F_DATA_APROX,
             0, 4320, 3600, DIARIO_ORIG_PLAYER, 0x8855AAu, 0, "Serie Com Sono");
  // Entrada no dia de "hoje" (30 Out)
  addEntrada("tt3002", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 30, 12, 0),
             9, 0, 0, 0, 7200, DIARIO_ORIG_TRAKT, 0, 0, "Filme Hoje");

  diarioui_abrir();
  assert(diarioui_teste_n() == 2);

  // Seleciona slot 1 ("tt3001" de 01 Out) e testa folha Acoes
  tecla(SDLK_RIGHT);
  assert(diarioui_teste_mural_sel() == 1);
  tecla(SDLK_RETURN); // vai para Z_ACOES foco 0
  tecla(SDLK_RIGHT);  // foco 1 ("Acoes")
  tecla(SDLK_RETURN); // abre FOLHA_ACOES
  assert(diarioui_teste_folha() == 2);

  na = diarioui_teste_acoes_folha(ids, 8);
  assert(na == 5); // DATA, RETOMAR, NAO_DORMI, APAGAR, FECHAR
  assert(ids[0] == 0 && ids[1] == 1 && ids[2] == 2 && ids[3] == 3 && ids[4] == 4);

  // Linha 0: Mudar data (-1 dia) -> passa de 01 Out para 30 Set, limpa DATA_APROX e muda mes visto
  tecla(SDLK_RETURN);
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 9);
  assert(diarioui_teste_n() == 1);
  assert(diarioui_teste_item(0, &it));
  assert((it.flags & DIARIO_F_DATA_APROX) == 0);
  assert(it.quando == dataLocal(2026, 9, 30, 20, 0));

  // (+1 dia) -> volta para 01 Out e mes visto volta a 2026-10
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 10);
  assert(diarioui_teste_n() == 2);

  // Linha 1: Retomar de ~...
  desenharQuadro();
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 0);
  assert(diarioui_pediu_retomar(idOut, sizeof idOut, &t, &e, &seg, &dur) == 1);
  assert(!strcmp(idOut, "tt3001") && t == 1 && e == 4 && seg == 4320 && dur == 3600);
  assert(diarioui_pediu_retomar(idOut, sizeof idOut, &t, &e, &seg, &dur) == 0);

  // Reabrir Acoes e marcar como "Nao dormi" -> limpa flags de sono/parcial e dormiuSeg
  tecla(SDLK_RETURN); // ja esta em Z_ACOES foco 1!
  assert(diarioui_teste_folha() == 2);
  tecla(SDLK_DOWN); // lin 1: RETOMAR
  tecla(SDLK_DOWN); // lin 2: NAO_DORMI
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(1, &it));
  assert((it.flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL)) == 0);
  assert(it.dormiuSeg == 0);
  na = diarioui_teste_acoes_folha(ids, 8);
  assert(na == 3); // agora apenas DATA, APAGAR, FECHAR

  // S.acaoLinha (2) caiu em FECHAR (nunca pula direto em APAGAR); UP vai a APAGAR (lin 1)
  tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 0);
  assert(diarioui_teste_n() == 1); // restou apenas tt3002
  assert(diario_n(0) == 1);

  // Testar "Detalhes" no item restante ("tt3002")
  tecla(SDLK_LEFT); // vai de mural para Z_ACOES foco 2 ("Detalhes")
  tecla(SDLK_RETURN);
  assert(diarioui_pediu_titulo(idOut, sizeof idOut, &tipoOut) == 1);
  assert(!strcmp(idOut, "tt3002") && tipoOut == DIARIO_FILME);

  // Testar Folha de Sincronizacao (CAB_COFRE)
  tecla(SDLK_UP); // Z_FILTROS
  tecla(SDLK_UP); // Z_CAB
  tecla(SDLK_RIGHT); // de CAB_MES_ANT pula CAB_MES_PROX -> CAB_COFRE
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 3);
  desenharQuadro();
  tecla(SDLK_RETURN); // Sincronizar agora
  assert(gSyncChamadas == 1);
  assert(diarioui_pediu_sync() == 1);
  assert(diarioui_pediu_sync() == 0);
  tecla(SDLK_ESCAPE);
  assert(diarioui_teste_folha() == 0);

  // Seta UP no cabecalho: pede relogio quando menu_topo == 0; pede sair quando menu_topo == 1
  tecla(SDLK_UP);
  assert(diarioui_pediu_relogio() == 1);
  assert(diarioui_pediu_relogio() == 0);
  gMenuTopo = 1;
  tecla(SDLK_UP);
  assert(diarioui_quer_sair() == 1);
  assert(diarioui_quer_sair() == 0);

  // Esc na raiz pede sair
  tecla(SDLK_ESCAPE);
  assert(diarioui_quer_sair() == 1);

  // Troca de escala de texto e ponteiro alvo funcional
  gEscalaTxt = 1.5f;
  desenharQuadro();
  {
    const AlvoPtr *cofre = acharAlvoCab(3);
    assert(cofre != NULL);
    cofre->ativar(cofre->dadoA, cofre->dadoB);
    assert(diarioui_teste_folha() == 3);
    desenharQuadro();
    assert(gPonteiroCamadas >= 1); // folha chama ponteiro_camada
    tecla(SDLK_ESCAPE);
    assert(diarioui_teste_folha() == 0);
    desenharQuadro();
  }
  {
    const AlvoPtr *mesAntBtn = acharAlvoCab(1);
    const AlvoPtr *perfilBtn = acharAlvoCab(0);
    int a0 = 0, m0 = 0;
    assert(mesAntBtn != NULL && perfilBtn != NULL);
    mesAntBtn->ativar(mesAntBtn->dadoA, mesAntBtn->dadoB);
    diarioui_teste_mes(&a0, &m0);
    assert(a0 == 2026 && m0 == 9);
    perfilBtn->ativar(perfilBtn->dadoA, perfilBtn->dadoB);
    assert(diarioui_quer_sair() == 1);
  }
  assert(gPonteiroOcultarChamadas > 0);

  // Ciclo repetido abrir/fechar sem vazar memoria
  for (int r = 0; r < 4; r++) {
    diarioui_fechar();
    assert(diarioui_aberto() == 0);
    diarioui_abrir();
    desenharQuadro();
  }
  diarioui_fechar();
  diarioui_atualizar(0.1f, 300);
  diario_esquecer();
  fsZerar();
}


static int acharPrincipalMem(char *out, size_t tam) {
  int i;
  for (i = 0; i < fsN; i++) {
    if (!strncmp(fsArqs[i].nome, "diario-u", 8) && !strstr(fsArqs[i].nome, "-novo") &&
        strstr(fsArqs[i].nome, "-p1.txt")) {
      snprintf(out, tam, "%s", fsArqs[i].nome);
      return 1;
    }
  }
  return 0;
}

static void ciclarDono(const char *dono) {
  diario_dono("ui-outra-conta");
  diario_dono(dono);
}

static void testeRecusaComAviso(void) {
  DiarioEntrada it;
  char nomeP[128];
  char *valido, *incerto;
  long long q = dataLocal(2026, 10, 15, 20, 0);

  iniciarCenario("ui-recusa");
  addEntrada("tt6601", DIARIO_FILME, 0, 0, q,
             7, 0, 0, 0, 6000, DIARIO_ORIG_PLAYER, 0xCC4433u, 0, "Filme Recusa");
  diario_gravar_agora();
  assert(acharPrincipalMem(nomeP, sizeof nomeP));
  valido = dados_ler(nomeP);
  assert(valido != NULL);
  incerto = malloc(strlen(valido) + 1);
  assert(incerto != NULL);
  strcpy(incerto, valido);
  incerto[0] = 'X';
  assert(dados_gravar(nomeP, incerto));

  ciclarDono("ui-recusa");
  assert(diario_n(0) == 0);
  {
    DiarioEntrada d;
    memset(&d, 0, sizeof d);
    snprintf(d.id, sizeof d.id, "%s", "tt6601");
    d.tipo = DIARIO_FILME;
    d.quando = q;
    d.origem = DIARIO_ORIG_TRAKT;
    d.hora = -1;
    assert(diario_adicionar(0, &d) == 1);
  }
  diario_gravar_agora();
  assert(dados_gravar(nomeP, valido));

  ciclarDono("ui-recusa");
  assert(diario_n(0) == 1);
  gFalharNovo = 1;
  diario_gravar_agora();
  gFalharNovo = 0;

  diarioui_abrir();
  assert(diarioui_teste_n() == 1);
  assert(diarioui_teste_item(0, &it) && it.nota10 == 7);

  // Nota recusada: dados permanecem, folha segue aberta para retry e ha aviso.
  // E o provedor ficticio NAO recebe a nota recusada — nada foi salvo.
  {
    int sAntes = gSyncTrakt + gSyncSimkl + gSyncReacao;
    tecla(SDLK_LEFT);
    tecla(SDLK_LEFT);
    tecla(SDLK_LEFT);
    tecla(SDLK_RETURN);
    assert(diarioui_teste_folha() == 1);
    tecla(SDLK_RIGHT);
    assert(diarioui_teste_item(0, &it) && it.nota10 == 7);
    assert(diarioui_teste_folha() == 1);
    assert(gIlhaAvisos == 1);
    assert(strstr(gIlhaTexto, "Não foi possível salvar") != NULL);
    assert(gSyncTrakt + gSyncSimkl + gSyncReacao == sAntes);   // recusada nao sai ao provedor
    assert(!outboxTem("trakt", it.id, 8));   // nem entra no outbox:
    assert(!outboxTem("simkl", it.id, 8));   // nada vaza para um envio atrasado
    tecla(SDLK_ESCAPE);
    assert(diarioui_teste_folha() == 0);
  }

  // Remocao recusada: dados permanecem, folha segue aberta e o aviso e de apagar.
  tecla(SDLK_RIGHT);
  assert(diarioui_teste_zona(NULL) == 2);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 2);
  tecla(SDLK_DOWN); // de Data para Apagar
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 2);
  assert(diarioui_teste_n() == 1);
  assert(diarioui_teste_item(0, &it) && !strcmp(it.id, "tt6601"));
  assert(gIlhaAvisos == 2);
  assert(strstr(gIlhaTexto, "Não foi possível apagar") != NULL);

  diarioui_fechar();
  diario_esquecer();
  fsZerar();
  free(valido);
  free(incerto);
}


// Cola de bancada equivalente ao provnota.c do arranque: sem ela o Diario
// nao despacha e a prova de ordenacao ficaria vacua.
static int cbUiVinculo(int destino, int perfil, char *out) {
  (void)perfil;
  if (destino ? !simkl_ativo() : !trakt_ativo()) return 0;
  memset(out, 'a' + destino, DIARIO_PROV_VINCULO_TAM - 1);
  out[DIARIO_PROV_VINCULO_TAM - 1] = 0;
  return 1;
}
static int cbUiAplicavel(int destino, char tipo, int t, int e, int nota) {
  (void)nota; (void)t;
  if (destino == 0) return 1;
  if (destino == 1) return !(tipo == DIARIO_SERIE && e > 0);
  return 0;
}
static int cbUiEnviar(int destino, int perfil, const char *id, char tipo, int t, int e,
                      int nota, unsigned long long rev, const char *hexDono, const char *vinculo) {
  char idNota[64];
  assert(vinculo[0] == 'a' + destino);
  const char *midia = tipo == DIARIO_FILME ? "movie" : "series";
  if (tipo == DIARIO_SERIE && e > 0) snprintf(idNota, sizeof idNota, "%s:%d:%d", id, t, e);
  else snprintf(idNota, sizeof idNota, "%s", id);
  if (destino == 0) return trakt_avaliar_rev(idNota, midia, nota, perfil, rev, hexDono, vinculo);
  if (destino == 1) return simkl_avaliar_rev(id, midia, nota, perfil, rev, hexDono, vinculo);
  return 0;
}

int main(void) {
  { DiarioProvedores cb;
    extern void diario_provedores_registrar(const DiarioProvedores *);
    cb.vinculo = cbUiVinculo; cb.aplicavel = cbUiAplicavel; cb.enviar = cbUiEnviar;
    diario_provedores_registrar(&cb); }
  testeFiltragemOrdenacaoPaginacao();
  testeNotaETags();
  testeNavegacaoSemNota();
  testeFolhaAcoesESyncESinais();
  testeRecusaComAviso();
  assert(gForaDeOrdem == 0);   // write-ahead: provedor nunca chamado antes da intencao duravel
  printf("tests/diarioui: OK\n");
  return 0;
}
