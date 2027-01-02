#include <assert.h>
#include <math.h>
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "senseui.h"
#include "senseacao.h"
#include "sensemix.h"
#include "sensepolitica.h"
#include "senseregras.h"
#include "sensesofa.h"
#include "sensetv.h"
#include "sensesaude.h"
#include "farol.h"
#include "farolacha.h"
#include "farolachaui.h"
#include "farolficha.h"
#include "farolgosto.h"
#include "farolsinal.h"
#include "faroltexto.h"
#include "farolescolha.h"
#include "agenda.h"
#include "ajustes.h"
#include "botoes.h"
#include "catalogo.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include "lembrete.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "ponteiro.h"
#include "posterprov.h"
#include "rede.h"
#include "sistexto.h"
#include "tex_cache.h"
#include "text.h"

#define MAX_ALVOS_TESTE 256
#define MAX_TEXTOS_TESTE 512

/* Prancha do Sense em 1920 × 1080. A entrada pertence ao cabeçalho. */
/* Pranchas de 22/12: palco ancorado a direita (x final 1872, y 31), largura e
 * altura por cena. O retangulo vem do desenho (dublê de gfx_sombra_caixa). */
extern GfxRect c5PalcoSense;
static const float sensePalcoDir = 1872.0f, sensePalcoY = 31.0f, sensePalcoHMax = 980.0f;
static const float senseMargemConteudo = 24.0f;
static const float senseTopoViewport = 113.0f, senseFimViewport = 1005.0f;

int senseui_shot_foco_tipo(void);
int senseui_shot_foco_idx(void);
const char *senseui_shot_rotulo_focado(void);

/* #1335: cinco curtos divididos em rir/emocionar/tensao e tres longos fazem
 * o tempo vencer a 1a pergunta; depois o passo de clima vira a grade 2x2. */
int farolescolhaui_candidatos(FarolEscCand *out, int *catIdx, int max, FarolEscCtx *ctx) {
  static const char *const gen[8] = {
    "Filme · Comédia", "Filme · Drama", "Filme · Suspense", "Filme · Comédia",
    "Filme · Comédia", "Filme · Comédia", "Filme · Comédia", "Filme · Comédia"
  };
  int i, n = max < 8 ? max : 8;
  for (i = 0; i < n; i++) {
    FarolEscFatos f;
    memset(&f, 0, sizeof f);
    f.id = i;
    f.pontos = 1000 - i;
    f.minutos = i < 5 ? 40 + (i % 2) * 5 : 150;
    f.ano = 2020 + (i % 4);
    f.andamento = (i == 0);
    f.genero = gen[i];
    farolescolha_cand_de(&out[i], &f);
    catIdx[i] = -1;
  }
  if (ctx) { ctx->hora = 20; ctx->infantil = 0; ctx->emAndamento = 1; }
  return n;
}

typedef struct {
  PonteiroAlvo alvos[MAX_ALVOS_TESTE];
  GfxRect recortes[MAX_ALVOS_TESTE];
  int nAlvos;
  int camadas;
} PonteiroReg;

typedef struct {
  float x, y, w, h;
  TxtEstilo estilo;
  int foiCortado;
  char texto[256];
} TextoDesenhado;

typedef struct {
  int ativo;
  char chave[64];
  char titulo[160];
  char mixTag[64];
  int n;
} FileiraFixadaReg;

static PonteiroReg g_pt;
GfxRect g_recorte;   /* os dublês cruzam e devolvem o recorte aninhado */
static TextoDesenhado g_txt[MAX_TEXTOS_TESTE];
static int g_nTxt = 0;

static Uint32 g_ticks = 1000u;
static int g_idioma = IDIOMA_PT;
static int g_vidro = 1;
static int g_animRed = 1;
static int g_infantil = 0;
static int g_seguro = 0;
static int g_recomendar = 1;
static int g_vozDisponivel = 0;
static int g_ajSenseAplicado = 0;
static uint64_t g_ajSenseGen = 1;
static int g_e5CalibradoCount = 0;
static int g_falhaGravarMix;

static CatItem g_cat[32];
static int g_catN = 0;
static unsigned g_catRev = 1;

static FileiraFixadaReg g_fixadas[FAROL_USR_FIL_MAX];

static ContaPerfil g_perfis[4];
static int g_perfisN = 4;
static int g_perfilAtivo = 1;

static SenseSaudeLinha g_saude[4];
static char g_dadosDir[256] = "";
static int g_saudeN = 0;

const char *dados_dir(void) { return g_dadosDir; }

float gfx_tex_aspect_atual = 0.0f;
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float a) { (void)a; }

/* ---------------- helpers UTF-8 / fonte / medida realista ---------------- */

static int estiloParaPx(TxtEstilo est) {
  switch (est) {
    case TXT_TITULO1: return 76;
    case TXT_TITULO2: return 56;
    case TXT_TITULO3: return 48;
    case TXT_NOV_TITULO: return 51;
    case TXT_HEADLINE: return 38;
    case TXT_ROW_TITULO: return 33;
    case TXT_CALLOUT: return 28;
    case TXT_V2_26: return 26;
    case TXT_BODY:
    case TXT_DET_BOTAO: return 25;
    case TXT_ILHA_NOME:
    case TXT_ILHA_CORPO: return 24;
    case TXT_ILHA_SECAO:
    case TXT_ILHA_ITEM:
    case TXT_CAPTION: return 22;
    case TXT_ILHA_SUB:
    case TXT_ILHA_SEG: return 19;
    case TXT_AJ_CHIP: return 17;
    case TXT_ILHA_APOIO: return 16;
    case TXT_ILHA_HORA: return 15;
    case TXT_AJ_CAPS13: return 13;
    case TXT_AJ_MINI9B: return 9;
    case TXT_ILHA_TITULO: return 40;
    default: return 22;
  }
}

static int contarCodepointsUtf8(const char *s, int *asciiUpper) {
  const unsigned char *p = (const unsigned char *)s;
  int cp = 0, up = 0;
  if (!s) return 0;
  while (*p) {
    unsigned char c = *p;
    if ((c & 0xC0u) != 0x80u) cp++;
    if (c >= 'A' && c <= 'Z') up++;
    p++;
  }
  if (asciiUpper) *asciiUpper = up;
  return cp;
}

static int medirTextoPx(TxtEstilo est, const char *s) {
  int up = 0;
  int cp = contarCodepointsUtf8(s, &up);
  int px = estiloParaPx(est);
  float w = ((float)cp * 0.56f + (float)up * 0.08f) * (float)px;
  int iw = (int)(w + 0.99f);
  if (cp > 0 && iw < px / 2) iw = px / 2;
  return iw;
}

static char slotsTexto[2048][256];
static GLuint guardarTexto(const char *s) {
  static int seq = 0;
  int idx = seq % 2048;
  seq++;
  if (!s) s = "";
  snprintf(slotsTexto[idx], sizeof slotsTexto[idx], "%s", s);
  return (GLuint)(idx + 1);
}

static const char *lookupTexto(GLuint tex) {
  return tex && tex <= 2048 ? slotsTexto[tex - 1] : "";
}

/* ---------------- stubs UI / GFX / Text / Ponteiro / Botoes ---------------- */

Uint32 SDL_GetTicks(void) { return g_ticks; }

int ajustes_animacoes_reduzidas(void) { return g_animRed; }
int ajustes_idioma(void) { return g_idioma; }
int ajustes_vidro(void) { return g_vidro; }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
int ajustes_fonte_hdr(void) { return 1; }
int ajustes_fonte_prioridade(void) { return 0; }
int gpun_nivel(void) { return 1; }
int player_mini_ativo(void) { return 0; }

void ponteiro_camada(void) {
  g_pt.camadas++;
  g_pt.nAlvos = 0;
}

void ponteiro_alvo(float x, float y, float w, float h,
                   PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (g_pt.nAlvos >= MAX_ALVOS_TESTE) return;
  g_pt.recortes[g_pt.nAlvos] = g_recorte;
  PonteiroAlvo *p = &g_pt.alvos[g_pt.nAlvos++];
  memset(p, 0, sizeof *p);
  p->x = x;
  p->y = y;
  p->w = w;
  p->h = h;
  p->focar = focar;
  p->ativar = ativar;
  p->a = a;
  p->b = b;
}

int txt_largura(TxtEstilo estilo, const char *s) {
  const char *t = s ? i18n(s) : "";
  return medirTextoPx(estilo, t);
}

TxtLinha txt_linha(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  TxtLinha l;
  const char *t = s ? i18n(s) : "";
  (void)r; (void)g; (void)b; (void)a;
  memset(&l, 0, sizeof l);
  l.tex = guardarTexto(t);
  l.w = medirTextoPx(estilo, t);
  l.h = estiloParaPx(estilo);
  return l;
}

TxtLinha txt_linha_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  TxtLinha l;
  const char *t = s ? s : "";
  (void)r; (void)g; (void)b; (void)a;
  memset(&l, 0, sizeof l);
  l.tex = guardarTexto(t);
  l.w = medirTextoPx(estilo, t);
  l.h = estiloParaPx(estilo);
  return l;
}

TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                         int a, float maxW) {
  TxtLinha l = txt_linha(estilo, s, r, g, b, a);
  if (maxW > 0.0f && (float)l.w > maxW) l.w = (int)maxW;
  return l;
}

TxtLinha txt_linha_corta_bruta(TxtEstilo estilo, const char *s, int r, int g,
                               int b, int a, float maxW) {
  TxtLinha l = txt_linha_bruta(estilo, s, r, g, b, a);
  if (maxW > 0.0f && (float)l.w > maxW) l.w = (int)maxW;
  return l;
}

void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) {
  (void)alpha;
  if (g_nTxt < MAX_TEXTOS_TESTE && l.w > 0 && l.h > 0) {
    TextoDesenhado *d = &g_txt[g_nTxt++];
    memset(d, 0, sizeof *d);
    d->x = x;
    d->y = y;
    d->w = (float)l.w;
    d->h = (float)l.h;
    snprintf(d->texto, sizeof d->texto, "%s", lookupTexto(l.tex));
  }
}

float txt_bloco_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading,
                      float alpha, int maxLinhas) {
  int w = medirTextoPx(estilo, s ? s : "");
  int linhas = (larg > 1.0f && w > 0) ? ((w + (int)larg - 1) / (int)larg) : 1;
  (void)r; (void)g; (void)b; (void)x; (void)y; (void)alpha;
  if (maxLinhas > 0 && linhas > maxLinhas) linhas = maxLinhas;
  if (linhas < 1) linhas = 1;
  return (float)linhas * (leading > 0.0f ? leading : (float)estiloParaPx(estilo));
}

float botao_cor_foco(float *r, float *g, float *b) {
  if (r) *r = 0.07f;
  if (g) *g = 0.94f;
  if (b) *b = 1.0f;
  return 0.07f;
}

float botao_largura(const char *rotulo, const char *icone, int primario) {
  int w = txt_largura(TXT_DET_BOTAO, rotulo ? rotulo : "");
  float pad = primario ? BOTAO_PAD_X : BOTAO_PAD_X2;
  float tot = (float)w + pad * 2.0f;
  if (icone && icone[0]) tot += BOTAO_ICONE + BOTAO_ICONE_GAP;
  return tot;
}

void botao_luz(GfxRect r, float foco, float a) { (void)r; (void)foco; (void)a; }

void botao_pilula(GfxRect r, const char *rotulo, const char *icone,
                  float foco, int primario, int alinhar, float a) {
  (void)r; (void)rotulo; (void)icone; (void)foco; (void)primario; (void)alinhar; (void)a;
}

void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco,
              float parx, float pary, float raio,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)foco; (void)parx; (void)pary;
  (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel(GfxRect r, float raio, float esp,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_recorte(float x, float y, float w, float h) {
  g_recorte = (GfxRect){x, y, w, h};
}
void gfx_sem_recorte(void) { g_recorte = (GfxRect){0}; }
void gfx_esqueleto(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)r; (void)nome; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance,
                   float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alcance;
  (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_veu_base(GfxRect card, float raio, float fracao, float alfa) {
  (void)card; (void)raio; (void)fracao; (void)alfa;
}
void gfx_vidro_borda(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
void gfx_vidro_cartao(GfxRect r, float raio, float foco, float a) {
  (void)r; (void)raio; (void)foco; (void)a;
}
void gfx_vidro_cobrir(void) {}
void gfx_vidro_foco(GfxRect r, float raio, float foco, float a) {
  (void)r; (void)raio; (void)foco; (void)a;
}
void gfx_vidro_ou_solido(GfxRect r, float raio, float dens, float a,
                         float sr, float sg, float sb, float sa) {
  (void)r; (void)raio; (void)dens; (void)a; (void)sr; (void)sg; (void)sb; (void)sa;
}
void gfx_vidro_painel(GfxRect r, float raio, float fundo, float a) {
  (void)r; (void)raio; (void)fundo; (void)a;
}
void gfx_vidro_pilula_cheia(GfxRect r, float raio, float foco, float a) {
  (void)r; (void)raio; (void)foco; (void)a;
}
int gfx_vidro_tinta(float foco) { return foco >= 0.5f ? 17 : 235; }

int   st_voz_disponivel(void) { return g_vozDisponivel; }
int   st_voz_iniciar(int dono) { (void)dono; return g_vozDisponivel; }
void  st_fechar(int dono) { (void)dono; }
int   st_estado(void) { return ST_PARADO; }
float st_nivel(void) { return 0.0f; }
int   st_ler(int dono, char *dst, size_t n) { (void)dono; (void)dst; (void)n; return ST_NADA; }
int   st_evento(const SDL_Event *e) { (void)e; return 0; }

GLuint tex_obter_larg(const char *caminho, float largLayout) {
  (void)caminho; (void)largLayout;
  return 0;
}
float tex_aspecto(const char *caminho) { (void)caminho; return 0.67f; }
int tex_falhou(const char *caminho) { (void)caminho; return 1; }
void tex_orcamento_info(int *mb, long *memTotal, int *fixo, int *slots) {
  if (mb) *mb = 64;
  if (memTotal) *memTotal = 1024L * 1024L * 1024L;
  if (fixo) *fixo = 0;
  if (slots) *slots = 64;
}
const char *posterprov_card_addon(const char *origem, const char *imdb, long tmdb,
                                  const char *tipo, const char *orig) {
  (void)origem; (void)imdb; (void)tmdb; (void)tipo;
  return orig ? orig : "";
}

/* ---------------- stubs Catalogo / Perfis / Farol / TV / Saude ---------------- */

int cat_n(void) { return g_catN; }
unsigned cat_revisao(void) { return g_catRev; }
const CatItem *cat_item(int i) { return (i >= 0 && i < g_catN) ? &g_cat[i] : NULL; }

int cat_copiar_item(int indice, CatItem *saida) {
  if (!saida || indice < 0 || indice >= g_catN) return 0;
  *saida = g_cat[indice];
  return 1;
}

int cat_indice_por_imdb(const char *imdb) {
  if (!imdb || !imdb[0]) return -1;
  for (int i = 0; i < g_catN; i++)
    if (!strcmp(g_cat[i].imdb, imdb)) return i;
  return -1;
}

int cat_copiar_por_id(const char *id, const char *tipo, CatItem *saida) {
  int i = cat_indice_por_imdb(id);
  (void)tipo;
  if (i < 0 || !saida) return 0;
  *saida = g_cat[i];
  return 1;
}

int cat_temporadas_snapshot_token(int item, int *temps, int cap, int *neps, CatEpToken *token) {
  if (item < 0 || item >= g_catN || strcmp(g_cat[item].tipo, "series") != 0) return 0;
  if (token) *token = (CatEpToken)(item + 1);
  if (temps && cap > 0) {
    temps[0] = 1;
    if (cap > 1) temps[1] = 2;
  }
  if (neps) *neps = 6;
  return (cap >= 2) ? 2 : 1;
}

int cat_episodios_copiar_token(int item, CatEp *out, int n, CatEpToken token) {
  int count = 0;
  if (item < 0 || item >= g_catN || token != (CatEpToken)(item + 1) || !out || n <= 0) return 0;
  for (int s = 1; s <= 2 && count < n; s++) {
    for (int e = 1; e <= 3 && count < n; e++) {
      CatEp *ep = &out[count++];
      memset(ep, 0, sizeof *ep);
      ep->temporada = s;
      ep->episodio = e;
      snprintf(ep->nome, sizeof ep->nome, "Ep %d.%d", s, e);
      snprintf(ep->vid, sizeof ep->vid, "%s:%d:%d", g_cat[item].imdb, s, e);
    }
  }
  return count;
}

unsigned cat_versao_episodios(void) { return 1u; }
int cacavisto_filme(const char *imdb, long tmdb, long long *quando) {
  (void)imdb; (void)tmdb;
  if (quando) *quando = 0;
  return 0;
}

int perfis_n(void) { return g_perfisN; }
const ContaPerfil *perfis_item(int i) { return (i >= 0 && i < g_perfisN) ? &g_perfis[i] : NULL; }
int perfis_ativo(void) { return g_perfilAtivo; }
const ContaPerfil *perfis_item_ativo(void) {
  for (int i = 0; i < g_perfisN; i++) {
    if (g_perfis[i].indice == g_perfilAtivo) return &g_perfis[i];
  }
  return NULL;
}
const char *perfis_dono(void) { return "dono-1"; }
PerfilAcao perfis_acao(int i) {
  return (i >= 0 && i < g_perfisN && g_perfis[i].temPin) ? PERFIL_ACAO_PIN : PERFIL_ACAO_ENTRAR;
}
int perfis_trava_confirmada(int indice) { return (indice >= 1 && indice <= g_perfisN); }
int perfis_sofa_elegivel(int indice) {
  if (indice < 1 || indice > g_perfisN) return 0;
  return !g_perfis[indice - 1].temPin && !perfil_infantil(indice);
}
int perfil_infantil(int idx) { return (idx == 4) || g_infantil; }
int perfil_infantil_ativo(void) { return g_infantil; }
int perfil_ajustes_travados(int idx) { (void)idx; return 0; }
int seguro_perfil_ativo(void) { return g_seguro; }

int farolconsent_estado(void) { return 1; }
int farolsonda_estado(void) { return 1; }
int farolsinal_recomendar(void) { return g_recomendar; }
uint16_t farolsinal_dia_atual(void) { return 200u; }

int farolsinal_calibrar_cinco(int perfil, uint64_t sessao,
                              const CatItem *itens, int n) {
  (void)perfil; (void)sessao; (void)itens;
  if (n != 5) return 0;
  g_e5CalibradoCount++;
  return 1;
}

int farolsinal_modelo(FarolGosto *dst) {
  if (!dst) return 0;
  memset(dst, 0, sizeof *dst);
  return 1;
}

int farolgosto_ler(FarolGosto *g, const char *txt, size_t len) {
  unsigned p = 0;
  (void)len;
  if (!g) return -1;
  memset(g, 0, sizeof *g);
  if (txt && sscanf(txt, "taste=%u", &p) == 1 && p > 0) {
    g->perfil = (uint16_t)p;
    g->titulos = 5;
    g->genero[0].id = 35;
    return 0;
  }
  return -1;
}

int farolgosto_nome(uint16_t perfil, char *dst, size_t cap) {
  if (!dst || cap == 0 || perfil == 0) return -1;
  snprintf(dst, cap, "taste-%u.txt", (unsigned)perfil);
  return 0;
}

int32_t farolgosto_peso(const FarolGosto *g, int dim, int32_t id, uint16_t dia) {
  (void)g; (void)dim; (void)dia;
  return (id > 0) ? 10 : 0;
}

int farolficha_ler_item(const CatItem *ci, FarolFicha *f) {
  if (!ci || !f) return 0;
  memset(f, 0, sizeof *f);
  f->nGenero = 1;
  f->genero[0] = 35;
  return 1;
}

int farol_fileira_usuario_criar_estrito(const char *titulo, const char *mixTag,
                                        const FarolUsrItem *itens, int n,
                                        char *chaveOut, size_t chaveCap,
                                        int *jaExistiaOut) {
  int freeSlot = -1;
  if (g_falhaGravarMix) return FAROL_USR_FALHA_GRAVAR;
  if (!titulo || !titulo[0] || !itens || n <= 0) return FAROL_USR_INVALIDO;
  if (jaExistiaOut) *jaExistiaOut = 0;
  for (int i = 0; i < FAROL_USR_FIL_MAX; i++) {
    if (g_fixadas[i].ativo && mixTag && mixTag[0] && !strcmp(g_fixadas[i].mixTag, mixTag)) {
      if (jaExistiaOut) *jaExistiaOut = 1;
      if (chaveOut && chaveCap) snprintf(chaveOut, chaveCap, "%s", g_fixadas[i].chave);
      return FAROL_USR_OK;
    }
    if (!g_fixadas[i].ativo && freeSlot < 0) freeSlot = i;
  }
  if (freeSlot < 0) return FAROL_USR_CHEIA;
  g_fixadas[freeSlot].ativo = 1;
  snprintf(g_fixadas[freeSlot].chave, sizeof g_fixadas[freeSlot].chave, "usr_mix_%d", freeSlot + 1);
  snprintf(g_fixadas[freeSlot].titulo, sizeof g_fixadas[freeSlot].titulo, "%s", titulo);
  snprintf(g_fixadas[freeSlot].mixTag, sizeof g_fixadas[freeSlot].mixTag, "%s", mixTag ? mixTag : "");
  g_fixadas[freeSlot].n = n;
  if (chaveOut && chaveCap) snprintf(chaveOut, chaveCap, "%s", g_fixadas[freeSlot].chave);
  return FAROL_USR_OK;
}

int farol_fileira_usuario_criar(const char *titulo, const FarolUsrItem *itens,
                                int n, char *chaveOut, size_t chaveCap) {
  return farol_fileira_usuario_criar_estrito(titulo, "", itens, n, chaveOut, chaveCap, NULL);
}

int farol_fileira_usuario_remover(const char *chave) {
  if (!chave || !chave[0]) return 0;
  for (int i = 0; i < FAROL_USR_FIL_MAX; i++) {
    if (g_fixadas[i].ativo && !strcmp(g_fixadas[i].chave, chave)) {
      g_fixadas[i].ativo = 0;
      return 1;
    }
  }
  return 0;
}

int sensesaude_listar(SenseSaudeLinha *out, int max, unsigned *revisao) {
  if (revisao) *revisao = 1u;
  int n = g_saudeN < max ? g_saudeN : max;
  for (int i = 0; i < n; i++) out[i] = g_saude[i];
  return n;
}

int ajustes_sense_aplicar(const AjSensePacote *p) {
  if (!p || p->n <= 0) return 0;
  g_ajSenseAplicado = 1;
  g_ajSenseGen++;
  return 1;
}
int ajustes_sense_desfazer(const AjSensePacote *p) {
  if (!p || p->n <= 0) return 0;
  g_ajSenseAplicado = 0;
  g_ajSenseGen++;
  return 1;
}
uint64_t ajustes_sense_geracao(void) { return g_ajSenseGen; }
const char *ajustes_sense_op_rotulo(AjSenseOp op) {
  switch (op) {
    case AJ_SENSE_OP_FONTE_HDR: return "Filtro HDR";
    case AJ_SENSE_OP_FONTE_PRIORIDADE: return "Ordem dos add-ons";
    default: return "Ajuste";
  }
}
const char *ajustes_sense_op_valor_nome(AjSenseOp op, int idx) {
  (void)op;
  return idx ? "Ativo" : "Padrão";
}

void stream_capacidades(int *hdr, int *dv, int *hevc, int *av1) {
  if (hdr) *hdr = 1;
  if (dv) *dv = 0;
  if (hevc) *hevc = 1;
  if (av1) *av1 = 1;
}

void stream_audio_capacidades(int *truehd, int *dts, int *dtshd, int *eac3, int *ac3) {
  if (truehd) *truehd = 0;
  if (dts) *dts = 0;
  if (dtshd) *dtshd = 0;
  if (eac3) *eac3 = 1;
  if (ac3) *ac3 = 1;
}

int farolsinal_dados(FarolGosto *g) { (void)g; return 0; }
int rede_saude_offline(void) { return 0; }
uint64_t perfis_sessao_geracao(void) { return 1u; }
int perfis_sessao_atual(uint64_t g) { return g == 1u; }

int rede_pedir(const RedePedido *pedido, RedeResposta *resposta) {
  (void)pedido;
  if (resposta) memset(resposta, 0, sizeof *resposta);
  return 0;
}
void rede_resposta_limpar(RedeResposta *resposta) {
  if (resposta) memset(resposta, 0, sizeof *resposta);
}
RedePararEstado rede_parar_trocar(int (*parar)(void *), void *usuario) {
  RedePararEstado st;
  memset(&st, 0, sizeof st);
  (void)parar; (void)usuario;
  return st;
}
int lembrete_achar(const char *canal, time_t ini, const char *titulo) {
  (void)canal; (void)ini; (void)titulo;
  return -1;
}
int lembrete_alternar(const char *canal, const char *nome, const char *titulo,
                      const char *base, time_t ini, time_t fim) {
  (void)canal; (void)nome; (void)titulo; (void)base; (void)ini; (void)fim;
  return 1;
}

/* ---------------- inicializacao do ambiente de teste ---------------- */

static void popularAmbiente(void) {
  int i;
  g_catN = 24;
  memset(g_cat, 0, sizeof g_cat);
  for (i = 0; i < 12; i++) {
    CatItem *c = &g_cat[i];
    snprintf(c->imdb, sizeof c->imdb, "tt91%05d", i + 1);
    snprintf(c->tipo, sizeof c->tipo, "movie");
    snprintf(c->titulo, sizeof c->titulo, "Comédia Clássica %d", i + 1);
    snprintf(c->genero, sizeof c->genero, "Comédia · Aventura");
    snprintf(c->meta, sizeof c->meta, "%d · 95 min", 1990 + (i % 9));
    snprintf(c->classificacao, sizeof c->classificacao, "12");
    c->tmdb = 91000 + i + 1;
    c->nota = 82;
  }
  for (i = 12; i < 24; i++) {
    CatItem *c = &g_cat[i];
    snprintf(c->imdb, sizeof c->imdb, "tt92%05d", i - 11);
    snprintf(c->tipo, sizeof c->tipo, "series");
    snprintf(c->titulo, sizeof c->titulo, "Série Incrível %d", i - 11);
    snprintf(c->genero, sizeof c->genero, "Drama · Suspense");
    snprintf(c->meta, sizeof c->meta, "%d · 45 min", 2018 + (i % 5));
    snprintf(c->classificacao, sizeof c->classificacao, "14");
    c->tmdb = 92000 + i + 1;
    c->nota = 86;
  }
  g_catRev++;

  memset(g_perfis, 0, sizeof g_perfis);
  g_perfisN = 4;
  g_perfilAtivo = 1;
  const char *nomes[4] = { "Ana", "Bruno", "Carla", "Davi" };
  for (i = 0; i < 4; i++) {
    g_perfis[i].indice = i + 1;
    snprintf(g_perfis[i].nome, sizeof g_perfis[i].nome, "%s", nomes[i]);
    g_perfis[i].primario = (i == 0);
    g_perfis[i].travaConfirmada = 1;
  }

  g_saudeN = 2;
  memset(g_saude, 0, sizeof g_saude);
  snprintf(g_saude[0].chave, sizeof g_saude[0].chave, "addon_ok");
  snprintf(g_saude[0].nome, sizeof g_saude[0].nome, "Torrentio OK");
  g_saude[0].estado = SENSE_SAUDE_OK;
  g_saude[0].amostras = 5;
  snprintf(g_saude[1].chave, sizeof g_saude[1].chave, "addon_quarentena");
  snprintf(g_saude[1].nome, sizeof g_saude[1].nome, "Comet Quarentena");
  g_saude[1].estado = SENSE_SAUDE_FORA;
  g_saude[1].quarentena = 1;
  g_saude[1].restamS = 1800u;

  memset(g_fixadas, 0, sizeof g_fixadas);
  g_e5CalibradoCount = 0;
  g_idioma = IDIOMA_PT;
  g_vidro = 1;
  g_animRed = 1;
  g_vozDisponivel = 0;
  sensemix_limpar_vistos(SENSE_MIX_COMEDIA);
  sensemix_limpar_vistos(SENSE_MIX_ANOS_90);
  sensemix_limpar_vistos(SENSE_MIX_SERIES);

  if (!g_dadosDir[0]) {
    const char *td = getenv("TMPDIR");
    char tmpl[256];
    snprintf(tmpl, sizeof tmpl, "%s/nuvio-onda3-ui.XXXXXX", (td && td[0]) ? td : "/tmp");
    char *mk = mkdtemp(tmpl);
    assert(mk != NULL);
    snprintf(g_dadosDir, sizeof g_dadosDir, "%s", mk);
  }
  for (i = 1; i <= 3; i++) {
    char pbuf[320];
    snprintf(pbuf, sizeof pbuf, "%s/taste-%d.txt", g_dadosDir, i);
    FILE *fp = fopen(pbuf, "wb");
    assert(fp != NULL);
    fprintf(fp, "taste=%d\n", i);
    fclose(fp);
  }
}

static SDL_Event tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  return e;
}

// Um passo e os quadros da troca de cena: a anterior apaga em 80 ms, sem alvos,
// antes de a nova entrar.
static void frameSenseUi(float dt) {
  for (int i = 0; i < (dt > 0.0f ? 5 : 1); i++) {
    g_nTxt = 0;
    senseui_atualizar(dt, g_ticks);
    senseui_desenhar(g_ticks);
    g_ticks += 33u;
  }
}

static void frameAchaUi(float dt) {
  g_nTxt = 0;
  g_pt.nAlvos = 0;
  farolachaui_atualizar(dt, g_ticks);
  farolachaui_desenhar(0.0f, 0.0f, 1.0f, g_ticks);
  g_ticks += 33u;
}

static void clicarAlvoSense(int idx) {
  assert(idx >= 0 && idx < g_pt.nAlvos);
  PonteiroAlvo a = g_pt.alvos[idx];
  assert(a.focar != NULL);
  a.focar(a.a, a.b);
  if (a.ativar) {
    a.ativar(a.a, a.b);
  } else {
    SDL_Event ev = tecla(SDLK_RETURN);
    senseui_evento(&ev);
  }
  frameSenseUi(0.05f);
}

static void clicarAlvoAcha(int idx, int *pediuVoltar, int *pediuAbrir) {
  assert(idx >= 0 && idx < g_pt.nAlvos);
  PonteiroAlvo a = g_pt.alvos[idx];
  assert(a.focar != NULL);
  a.focar(a.a, a.b);
  frameAchaUi(0.05f);
  SDL_Event ev = tecla(SDLK_RETURN);
  farolachaui_evento(&ev, pediuVoltar, pediuAbrir);
  frameAchaUi(0.05f);
}

static int rectsSobrepoem(float x1, float y1, float w1, float h1,
                          float x2, float y2, float w2, float h2) {
  if (w1 <= 0.0f || h1 <= 0.0f || w2 <= 0.0f || h2 <= 0.0f) return 0;
  if (x1 + w1 <= x2 + 0.5f || x2 + w2 <= x1 + 0.5f) return 0;
  if (y1 + h1 <= y2 + 0.5f || y2 + h2 <= y1 + 0.5f) return 0;
  return 1;
}

static void assertGeometriaSenseUi(const char *ctx) {
  for (int i = 0; i < 60; i++) frameSenseUi(0.05f);   /* a mola do palco assenta */
  const float sx0 = c5PalcoSense.x, sx1 = sx0 + c5PalcoSense.w;
  const float sy0 = c5PalcoSense.y, sy1 = sy0 + c5PalcoSense.h;
  const float vx0 = sx0 + senseMargemConteudo, vx1 = sx1 - senseMargemConteudo;

  assert(fabsf(sx1 - sensePalcoDir) < 0.5f && fabsf(sy0 - sensePalcoY) < 0.5f);
  assert(c5PalcoSense.w >= 640.0f && c5PalcoSense.w <= 1480.5f && c5PalcoSense.h <= sensePalcoHMax + 0.5f);
  assert(g_pt.nAlvos >= 2);
  for (int i = 0; i < g_pt.nAlvos; i++) {
    const PonteiroAlvo *a = &g_pt.alvos[i];
    if (!(a->w > 0.0f && a->h > 0.0f && a->y + a->h <= sy1 + 0.5f &&
          a->x >= sx0 - 0.5f && a->x + a->w <= sx1 + 0.5f &&
          a->y >= sy0 - 0.5f && a->y + a->h <= senseFimViewport + 0.5f)) {
      fprintf(stderr, "FALHA limites senseui [%s] lang=%d alvo %d (%.1f,%.1f %.1fx%.1f)\n",
              ctx, g_idioma, i, a->x, a->y, a->w, a->h);
      assert(0);
    }
    if (i == 0) {
      /* O primeiro alvo é a entrada fixa, inteiramente acima do viewport. */
      if (!((fabsf(a->x - (sx0 + 46.0f)) < 0.5f || fabsf(a->x - (sx0 + 56.0f)) < 0.5f ||
             fabsf(a->x - (sx0 + 32.0f)) < 0.5f) && fabsf(a->y - (sy0 + 16.0f)) < 0.5f &&
            fabsf(a->h - 48.0f) < 0.5f && a->y + a->h < senseTopoViewport)) {
        fprintf(stderr, "barra do pedido fora do lugar [%s]: %.1f,%.1f %.1fx%.1f\n", ctx, a->x - sx0, a->y - sy0, a->w, a->h);
        assert(0);
      }
      assert(g_pt.recortes[i].w == 0.0f && g_pt.recortes[i].h == 0.0f);
    } else {
      const GfxRect *r = &g_pt.recortes[i];
      if (!(a->x >= vx0 - 0.5f && a->x + a->w <= vx1 + 0.5f &&
            a->y >= senseTopoViewport - 0.5f && a->y + a->h <= senseFimViewport + 0.5f &&
            a->x >= r->x - 0.5f && a->x + a->w <= r->x + r->w + 0.5f &&
            a->y >= r->y - 0.5f && a->y + a->h <= r->y + r->h + 0.5f)) {
        fprintf(stderr, "FALHA recorte senseui [%s] lang=%d alvo %d (%.1f,%.1f %.1fx%.1f)\n",
                ctx, g_idioma, i, a->x, a->y, a->w, a->h);
        assert(0);
      }
    }
    for (int j = i + 1; j < g_pt.nAlvos; j++) {
      const PonteiroAlvo *b = &g_pt.alvos[j];
      if (rectsSobrepoem(a->x, a->y, a->w, a->h, b->x, b->y, b->w, b->h)) {
        fprintf(stderr,
                "FALHA sobreposicao alvos senseui [%s] lang=%d: (%d: %.1f,%.1f %.1fx%.1f) vs (%d: %.1f,%.1f %.1fx%.1f)\n",
                ctx, g_idioma, i, a->x, a->y, a->w, a->h, j, b->x, b->y, b->w, b->h);
        assert(0);
      }
    }
  }
  for (int t = 0; t < g_nTxt; t++) {
    const TextoDesenhado *tx = &g_txt[t];
    if (tx->x < sx0 - 0.5f || tx->x + tx->w > sx1 + 1.0f || tx->y < sy0 - 0.5f || tx->y + tx->h > sy1 + 1.0f) {
      fprintf(stderr, "FALHA texto fora do estagio senseui [%s] lang=%d txt %d (%.1f,%.1f %.1fx%.1f)\n",
              ctx, g_idioma, t, tx->x, tx->y, tx->w, tx->h);
      assert(0);
    }
  }
}

static void assertSugestoesRepouso(void) {
  /* rfEqe: quatro exemplos de acao numa grade 2 x 2 */
  static const char *const sugestoes[] = {
    "Crie uma lista de ficção científica.", "Me lembre de assistir às 21h.",
    "Adicione uma fileira de suspense.", "Como ajusto as legendas?"
  };
  assertGeometriaSenseUi("repouso");
  assert(g_pt.nAlvos == 1 + (int)(sizeof sugestoes / sizeof sugestoes[0]));
  for (int i = 1; i < g_pt.nAlvos; i++) {
    const PonteiroAlvo *a = &g_pt.alvos[i];
    assert(a->focar && a->ativar);
    if (i > 2) assert(a->y > g_pt.alvos[i - 2].y && fabsf(a->x - g_pt.alvos[i - 2].x) < 0.5f);
    if (i == 2 || i == 4) assert(a->x > g_pt.alvos[i - 1].x && fabsf(a->y - g_pt.alvos[i - 1].y) < 0.5f);
    int n = 0;
    for (int j = 0; j < g_nTxt; j++) {
      if (!strcmp(g_txt[j].texto, i18n(sugestoes[i - 1])) &&
          g_txt[j].y >= a->y && g_txt[j].y + g_txt[j].h <= a->y + a->h) n++;
    }
    assert(n == 1);
  }
}

static void assertGeometriaAchaUi(const char *ctx, int expandido, int temPag) {
  assert(g_pt.nAlvos >= 1);
  for (int i = 0; i < g_pt.nAlvos; i++) {
    const PonteiroAlvo *a = &g_pt.alvos[i];
    if (!(a->w > 0.0f && a->h > 0.0f &&
          a->x >= -0.5f && a->x + a->w <= 1920.5f &&
          a->y >= -0.5f && a->y + a->h <= 1080.5f)) {
      fprintf(stderr, "FALHA limites achaui [%s] lang=%d alvo %d (%.1f,%.1f %.1fx%.1f)\n",
              ctx, g_idioma, i, a->x, a->y, a->w, a->h);
      assert(0);
    }
    if (expandido && temPag && a->y >= 235.0f && a->y <= 290.0f) {
      /* Chips do topo devem terminar com folga antes do indicador em x = 120 + 1500 = 1620 */
      if (a->x + a->w > 1604.0f) {
        fprintf(stderr, "FALHA chip topo invade paginador [%s] lang=%d alvo %d end=%.1f\n",
                ctx, g_idioma, i, a->x + a->w);
        assert(0);
      }
    }
    for (int j = i + 1; j < g_pt.nAlvos; j++) {
      const PonteiroAlvo *b = &g_pt.alvos[j];
      if (rectsSobrepoem(a->x, a->y, a->w, a->h, b->x, b->y, b->w, b->h)) {
        fprintf(stderr,
                "FALHA sobreposicao alvos achaui [%s] lang=%d: (%d: %.1f,%.1f %.1fx%.1f) vs (%d: %.1f,%.1f %.1fx%.1f)\n",
                ctx, g_idioma, i, a->x, a->y, a->w, a->h, j, b->x, b->y, b->w, b->h);
        assert(0);
      }
    }
  }
}

static int contarAlvosNoIntervaloY(float yMin, float yMax) {
  int c = 0;
  for (int i = 0; i < g_pt.nAlvos; i++) {
    if (g_pt.alvos[i].y >= yMin && g_pt.alvos[i].y <= yMax) c++;
  }
  return c;
}

static int acharAlvoSensePorRotulo(const char *chave) {
  const char *rotulo = i18n(chave);
  int alvo = -1;
  for (int j = 0; j < g_nTxt; j++) {
    const TextoDesenhado *t = &g_txt[j];
    if (strcmp(t->texto, rotulo)) continue;
    for (int i = 0; i < g_pt.nAlvos; i++) {
      const PonteiroAlvo *a = &g_pt.alvos[i];
      if (t->x >= a->x && t->x + t->w <= a->x + a->w &&
          t->y >= a->y && t->y + t->h <= a->y + a->h) {
        assert(alvo == -1);
        alvo = i;
      }
    }
  }
  return alvo;
}

static void navDpadParaAcharXMaisProximo(float targetX, float targetY, SDL_Keycode passoKey) {
  (void)targetX; (void)targetY;
  SDL_Event e = tecla(passoKey);
  senseui_evento(&e);
  frameSenseUi(0.05f);
}

static SenseTitulo primeiroTituloDoMix(void) {
  SenseResposta r;
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(r.nBlocos == 1 && r.blocos[0].tipo == SENSE_B_MIX);
  assert(r.blocos[0].nTitulos == 6);
  return r.blocos[0].titulos[0];
}

/* ---------------- Teste 1: D-pad vs Mouse equivalencia + paginacao + foco ---------------- */

static void testarSenseUiFluxos(void) {
  SDL_Event ev;
  char imdb[64] = "";
  int catIdx = -1, temp = 0, ep = 0;

  /* A prancha de repouso tem quatro sugestões focáveis em uma lista. */
  senseui_fechar();
  senseacao_limpar();
  senseui_abrir(0);
  frameSenseUi(0.05f);
  assertSugestoesRepouso();

  /* Mixes: abrir por submissao, comparar D-pad vs Clique em cards e paginacao */
  senseui_abrir_frase(FT_SENSE_MIX_TITULO);
  frameSenseUi(0.05f);
  assert(senseacao_mix_ativo() == 1);
  assert(senseacao_pagina_total() == 2);
  assertGeometriaSenseUi("mixes p1");
  for (int i = 0; i < g_nTxt; i++)
    assert(strcmp(g_txt[i].texto, i18n(FT_SENSE_OV_CONCLUIDO)));
  assert(senseacao_mix_fixado() == 0);
  assert(acharAlvoSensePorRotulo(FT_SENSE_MIX_FIXAR_HOME) >= 0);

  /* D-pad: OK no card 0 deve emitir pedido de titulo identico ao clique no mesmo card */
  int mixCardsP1 = 0;
  int primeiroMixCardAlvo = -1;
  for (int i = 0; i < g_pt.nAlvos; i++) {
    if (fabs(g_pt.alvos[i].h - 361.0f) < 1.0f) {
      if (primeiroMixCardAlvo < 0) primeiroMixCardAlvo = i;
      mixCardsP1++;
    }
  }
  assert(mixCardsP1 == 6);
  assert(primeiroMixCardAlvo >= 0);

  /* Cada pedido sorteia outro Mix. Ambos os controles devem abrir o
     primeiro card da resposta exibida no momento da ação. */
  SenseTitulo esperado = primeiroTituloDoMix();
  clicarAlvoSense(primeiroMixCardAlvo);
  assert(senseui_pediu_titulo_ep(imdb, sizeof imdb, &catIdx, &temp, &ep) == 1);
  assert(imdb[0] && !strcmp(imdb, esperado.imdb) && catIdx == esperado.catIndice);
  assert(temp == esperado.temporada && ep == esperado.episodio);

  /* reabrir mixes e usar D-pad (Enter direto no foco inicial, que preserva foco no 1o TARG_MIX_CARD) */
  char imdbDpad[64] = "";
  int catIdxDpad = -1, tempDpad = 0, epDpad = 0;
  senseui_abrir(0);
  senseui_abrir_frase(FT_SENSE_MIX_TITULO);
  frameSenseUi(0.05f);
  esperado = primeiroTituloDoMix();
  ev = tecla(SDLK_RETURN);
  senseui_evento(&ev);
  frameSenseUi(0.05f);
  assert(senseui_pediu_titulo_ep(imdbDpad, sizeof imdbDpad, &catIdxDpad, &tempDpad, &epDpad) == 1);
  assert(imdbDpad[0] && !strcmp(imdbDpad, esperado.imdb) && catIdxDpad == esperado.catIndice);
  assert(tempDpad == esperado.temporada && epDpad == esperado.episodio);

  /* Mixes: paginar ate p2 (ultima pagina) e trocar para chip Series (chip 2) por clique vs D-pad */
  senseui_abrir_frase(FT_SENSE_MIX_TITULO);
  frameSenseUi(0.05f);
  int pagProxIdx = acharAlvoSensePorRotulo("Próxima");
  assert(pagProxIdx >= 0);
  clicarAlvoSense(pagProxIdx);
  assert(senseacao_pagina_atual() == 1);
  assertGeometriaSenseUi("mixes p2");

  /* Trocar para chip 2 (Series) clicando no chip 2 */
  int chipsMix[4], nChipsMix = 0;
  for (int i = 1; i < g_pt.nAlvos && nChipsMix < 4; i++) {   /* o 0 e a barra do pedido, tambem de 48 */
    if (fabs(g_pt.alvos[i].h - 48.0f) < 1.0f)
      chipsMix[nChipsMix++] = i;
  }
  assert(nChipsMix == 3);
  clicarAlvoSense(chipsMix[2]);
  assert(senseacao_mix_tipo() == SENSE_MIX_SERIES);
  assert(senseacao_pagina_atual() == 0);
  assert(senseacao_pagina_total() == 2);
  assertGeometriaSenseUi("mixes series p1");

  g_falhaGravarMix = 1;
  assert(!senseacao_mix_fixar_home());
  g_falhaGravarMix = 0;
  frameSenseUi(0.05f);
  int falha = 0;
  for (int i = 0; i < g_nTxt; i++) {
    assert(strcmp(g_txt[i].texto, i18n(FT_SENSE_OV_CONCLUIDO)));
    if (!strcmp(g_txt[i].texto, i18n(FT_SENSE_FALHA_GRAVAR))) falha++;
  }
  assert(falha == 1); // O estado da gravação aparece sob a barra de ações.
  assert(senseacao_mix_fixado() == 0);
  assert(acharAlvoSensePorRotulo(FT_SENSE_MIX_FIXAR_HOME) >= 0);

  /* Validar TV + Scroll clip + Escolha 5 + Sofa */
  senseui_fechar();
  senseui_abrir(0);
  senseui_abrir_frase(FT_SENSE_CALIBRAR_GOSTO);
  frameSenseUi(0.05f);
  assert(senseacao_escolha5_ativo() == 1);
  int e5Pags = senseacao_pagina_total();
  assert(e5Pags >= 2);
  assertGeometriaSenseUi("e5 p1");

  /* Selecionar 3 da pagina 1 clicando */
  for (int s = 0; s < 3; s++) {
    int cardIdx = -1, seen = 0;
    for (int i = 0; i < g_pt.nAlvos; i++) {
      if (fabs(g_pt.alvos[i].h - 289.0f) < 1.0f) {
        if (seen == s) { cardIdx = i; break; }
        seen++;
      }
    }
    assert(cardIdx >= 0);
    clicarAlvoSense(cardIdx);
    assert(senseacao_escolha5_contagem() == s + 1);
  }
  /* Ir ate a ultima pagina (e5Pags - 1) via cliques em Proxima pagina e selecionar mais 2 */
  for (int pg = 0; pg + 1 < e5Pags; pg++) {
    int pBtn = acharAlvoSensePorRotulo("Próxima");
    assert(pBtn >= 0);
    clicarAlvoSense(pBtn);
    assert(senseacao_pagina_atual() == pg + 1);
    assertGeometriaSenseUi("e5 pag");
  }
  assert(senseacao_pagina_atual() == e5Pags - 1);
  /* fE6E9: na ultima pagina a Escolha 5 mostra so Anterior */
  assert(acharAlvoSensePorRotulo("Próxima") == -1);
  assert(acharAlvoSensePorRotulo("Anterior") >= 0);

  for (int s = 0; s < 2; s++) {
    int cardIdx = -1, seen = 0;
    for (int i = 0; i < g_pt.nAlvos; i++) {
      if (fabs(g_pt.alvos[i].h - 289.0f) < 1.0f) {
        if (seen == s) { cardIdx = i; break; }
        seen++;
      }
    }
    assert(cardIdx >= 0);
    clicarAlvoSense(cardIdx);
  }
  assert(senseacao_escolha5_contagem() == 5);
  /* Foco automatico moveu para Concluir -> D-pad RETURN deve calibrar igual ao mouse */
  ev = tecla(SDLK_RETURN);
  senseui_evento(&ev);
  frameSenseUi(0.05f);
  assert(g_e5CalibradoCount == 1);

  /* Sofa: perfil 1 ja vem pre-selecionado -> marcar perfil 2 -> Combinar -> Encerrar */
  senseui_abrir_frase(FT_SENSE_SOFA_QUEM);
  frameSenseUi(0.05f);
  assert(senseacao_sofa_ativo() == 1);
  assert(senseacao_sofa_contagem() == 1);
  assertGeometriaSenseUi("sofa");
  {
    int slotIdx = -1, seen = 0;
    for (int i = 0; i < g_pt.nAlvos; i++) {
      if (fabs(g_pt.alvos[i].h - 184.0f) < 1.0f) {
        if (seen == 1) { slotIdx = i; break; }
        seen++;
      }
    }
    assert(slotIdx >= 0);
    clicarAlvoSense(slotIdx);
  }
  assert(senseacao_sofa_contagem() == 2);
  /* D-pad RETURN aciona Combinar (preservado como foco ao atingir 2 perfis) */
  ev = tecla(SDLK_RETURN);
  senseui_evento(&ev);
  frameSenseUi(0.05f);
  assert(sensesofa_ativo() == 1);
  /* W9f8qA/G6MdXo/s9twd: a sessao traz os participantes e as acoes; Encerrar,
     Desfazer e Trocar perfis fazem o que dizem. */
  {
    SenseResposta rs;
    int nPart = 0, ix;
    assert(senseacao_estado(&rs) == SENSE_EST_PRONTO && rs.nBlocos == 2);
    for (int k = 0; k < rs.blocos[0].nFatos; k++) nPart += !strncmp(rs.blocos[0].fatos[k][0], "part:", 5);
    assert(nPart == 2 && rs.blocos[1].nTitulos > 0 && rs.blocos[1].nTitulos <= 4);
    assert(strstr(rs.blocos[0].acaoResumo, "juntos desde"));
    assertGeometriaSenseUi("sofa sessao");
    ix = acharAlvoSensePorRotulo("Encerrar sessão");
    assert(ix >= 0);
    clicarAlvoSense(ix);
    frameSenseUi(0.05f);
    assert(sensesofa_ativo() == 0);
    assert(senseacao_estado(&rs) == SENSE_EST_PRONTO && !strcmp(rs.fala, "Sessão encerrada"));
    assertGeometriaSenseUi("sofa encerrado");
    ix = acharAlvoSensePorRotulo(FT_SENSE_OV_DESFAZER);
    assert(ix >= 0);
    clicarAlvoSense(ix);
    frameSenseUi(0.05f);
    assert(sensesofa_ativo() == 1);
    assert(senseacao_estado(&rs) == SENSE_EST_PRONTO && rs.nBlocos == 2 && rs.blocos[0].acaoDesfeita);
    assert(strstr(rs.fala, "juntos de novo"));
    ix = acharAlvoSensePorRotulo("Trocar perfis");
    assert(ix >= 0);
    clicarAlvoSense(ix);
    frameSenseUi(0.05f);
    assert(senseacao_sofa_ativo() == 1 && senseacao_sofa_contagem() == 2);
  }

  /* Reabrir Sofa -> Encerrar sofa visivel -> encerrar via clique */
  senseui_abrir_frase(FT_SENSE_SOFA_QUEM);
  frameSenseUi(0.05f);
  assertGeometriaSenseUi("sofa ativo");
  int encIdx = acharAlvoSensePorRotulo(FT_SENSE_SOFA_ENCERRAR);
  assert(encIdx >= 0);
  clicarAlvoSense(encIdx);
  assert(sensesofa_ativo() == 0);

  /* Avaliar TV: paginacao + aplicar tudo + desfazer tudo + teste de recorte com rolagem */
  senseui_abrir_frase(FT_SENSE_TV_AVALIAR);
  frameSenseUi(0.05f);
  assert(senseacao_tv_ativo() == 1);
  assertGeometriaSenseUi("tv p1");
  int pagsTv = senseacao_pagina_total();
  assert(pagsTv >= 1);
  for (int pg = 0; pg + 1 < pagsTv; pg++) {
    int proxTv = acharAlvoSensePorRotulo("Próxima");
    assert(proxTv >= 0);
    clicarAlvoSense(proxTv);
    assert(senseacao_pagina_atual() == pg + 1);
    assertGeometriaSenseUi("tv prox");
  }
  /* Clique/D-pad para aplicar ajustes e depois desfazer tudo */
  if (senseacao_tv_proposta_n() > 0) {
    int aplIdx = acharAlvoSensePorRotulo(FT_SENSE_TV_APLICAR);   /* kMHPu: dentro do cartao */
    assert(aplIdx >= 0);
    clicarAlvoSense(aplIdx);
    assert(senseacao_tv_aplicado() == 1);
    assert(g_ajSenseAplicado == 1);
    /* Foco fica em TARG_TV_DESFAZER -> RETURN desfaz */
    ev = tecla(SDLK_RETURN);
    senseui_evento(&ev);
    frameSenseUi(0.05f);
    assert(senseacao_tv_aplicado() == 0);
    assert(g_ajSenseAplicado == 0);
  }

  /* Teste explicito do invariante #4: alvos fora de [SUI_VIEW_Y, SUI_VIEW_Y + SUI_VIEW_H] */
  g_animRed = 0;
  senseui_abrir_frase("criar fileira de suspense");
  frameSenseUi(0.05f);
  senseui_abrir_frase(FT_SENSE_TV_AVALIAR);
  frameSenseUi(0.05f);
  for (int step = 0; step < 12; step++) {
    navDpadParaAcharXMaisProximo(0, 0, SDLK_DOWN);
  }
  for (int f = 0; f < 10; f++) frameSenseUi(0.05f);
  assertGeometriaSenseUi("scrolled viewport clip");
  /* Garante que nenhum alvo rolado ultrapassou SUI_VIEW_Y acima ou SUI_VIEW_Y+SUI_VIEW_H abaixo */
  assert(contarAlvosNoIntervaloY(108.5f, senseTopoViewport - 0.5f) == 0);
  assert(contarAlvosNoIntervaloY(senseFimViewport + 0.5f, 1080.0f) == 0);
  g_animRed = 1;
  senseui_fechar();
}

static void testarFarolAchaFluxos(void) {
  int voltar = 0, abrir = 0;

  /* 1) Refinar expandido (12 itens -> 2 paginas, 6 chips Refinar + Comparar top 3) */
  FarolAchaAbrir op;
  memset(&op, 0, sizeof op);
  op.tipo = FA_SURPRESA;
  op.semente = 42u;
  op.expandido = 1;
  farolachaui_abrir_op(&op);
  frameAchaUi(0.05f);
  assertGeometriaAchaUi("achaui refinar p1", 1, 1);

  /* Pagina 1 registra 6 chips + 6 cards (0..5) + Voltar + Comparar */
  int cardsP1 = 0;
  for (int i = 0; i < g_pt.nAlvos; i++) {
    if (g_pt.alvos[i].y >= 300.0f && g_pt.alvos[i].h >= 360.0f) cardsP1++;
  }
  assert(cardsP1 == 6);

  /* D-pad DOWN leva para pagina 2 (cartas 6..11) */
  SDL_Event ev = tecla(SDLK_DOWN);
  farolachaui_evento(&ev, &voltar, &abrir);
  frameAchaUi(0.05f);
  assertGeometriaAchaUi("achaui refinar p2", 1, 1);
  assert(g_pt.nAlvos >= 14); /* 6 chips + 6 cards (6..11) + Voltar + Comparar */

  /* DOWN novamente leva a VOLTAR; UP retorna foco a pagina 2 (S.ultimoPoster >= 6) */
  ev = tecla(SDLK_DOWN);
  farolachaui_evento(&ev, &voltar, &abrir);
  frameAchaUi(0.05f);
  ev = tecla(SDLK_UP);
  farolachaui_evento(&ev, &voltar, &abrir);
  frameAchaUi(0.05f);
  /* Agora RETURN abre card da pagina 2 (> 5) */
  ev = tecla(SDLK_RETURN);
  farolachaui_evento(&ev, &voltar, &abrir);
  assert(abrir == 1);
  FarolAchaPedido pedDpad;
  assert(farolachaui_pediu_abrir(&pedDpad) == 1);
  int idxDpad = farolachaui_resolver_pedido(&pedDpad, NULL);
  assert(idxDpad >= 0);

  /* Mesmo card clicado com ponteiro retorna mesmo pedido */
  farolachaui_abrir_op(&op);
  ev = tecla(SDLK_DOWN);
  farolachaui_evento(&ev, &voltar, &abrir);
  frameAchaUi(0.05f);
  int firstCardP2 = -1;
  for (int i = 0; i < g_pt.nAlvos; i++) {
    if (g_pt.alvos[i].y >= 300.0f && g_pt.alvos[i].h >= 360.0f) {
      firstCardP2 = i;
      break;
    }
  }
  assert(firstCardP2 >= 0);
  voltar = 0; abrir = 0;
  clicarAlvoAcha(firstCardP2, &voltar, &abrir);
  assert(abrir == 1);
  FarolAchaPedido pedMouse;
  assert(farolachaui_pediu_abrir(&pedMouse) == 1);
  assert(!strcmp(pedMouse.imdb, pedDpad.imdb));

  /* 2) Mixes expandido em farolachaui (3 chips, 12 itens = 2 paginas, Sortear, Fixar/Desfazer) */
  farolachaui_abrir_mix(SENSE_MIX_COMEDIA, 77u);
  frameAchaUi(0.05f);
  assertGeometriaAchaUi("achaui mixes p1", 1, 1);

  /* Clique em Fixar na Home (botao mais a direita na linha inferior) */
  int fixBtn = -1;
  float maxX = -1.0f;
  for (int i = 0; i < g_pt.nAlvos; i++) {
    if (g_pt.alvos[i].y >= 880.0f && g_pt.alvos[i].x > maxX) {
      maxX = g_pt.alvos[i].x;
      fixBtn = i;
    }
  }
  assert(fixBtn >= 0);
  voltar = 0; abrir = 0;
  clicarAlvoAcha(fixBtn, &voltar, &abrir);
  assertGeometriaAchaUi("achaui mixes fixado", 1, 1);
  /* Pelo menos 1 slot em g_fixadas ficou ativo */
  int temFix = 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) if (g_fixadas[k].ativo) temFix = 1;
  assert(temFix == 1);

  /* RETURN novamente no mesmo botao desfaz a fixacao (foco preservado) */
  ev = tecla(SDLK_RETURN);
  farolachaui_evento(&ev, &voltar, &abrir);
  frameAchaUi(0.05f);
  assertGeometriaAchaUi("achaui mixes desfeito", 1, 1);
  temFix = 0;
  for (int k = 0; k < FAROL_USR_FIL_MAX; k++) if (g_fixadas[k].ativo) temFix = 1;
  assert(temFix == 0);
}

static void testarIdiomasLongos(int lang) {
  const char *ln = (lang == IDIOMA_DE) ? "de" : "ar";
  char tag[64];
  g_idioma = lang;

  /* Repouso, Mixes (p1/p2), Escolha 5 (p1/p2), Sofa ativo e TV */
  senseui_fechar();
  senseacao_limpar();
  senseui_abrir(0);
  frameSenseUi(0.05f);
  assertSugestoesRepouso();

  senseui_abrir_frase(FT_SENSE_MIX_TITULO);
  frameSenseUi(0.05f);
  snprintf(tag, sizeof tag, "%s senseui mixes p1", ln);
  assertGeometriaSenseUi(tag);
  if (senseacao_pagina_total() > 1) {
    senseacao_pagina_mover(1);
    frameSenseUi(0.05f);
    snprintf(tag, sizeof tag, "%s senseui mixes p2", ln);
    assertGeometriaSenseUi(tag);
  }

  senseui_abrir_frase(FT_SENSE_CALIBRAR_GOSTO);
  frameSenseUi(0.05f);
  snprintf(tag, sizeof tag, "%s senseui e5 p1", ln);
  assertGeometriaSenseUi(tag);
  if (senseacao_pagina_total() > 1) {
    senseacao_pagina_mover(1);
    frameSenseUi(0.05f);
    snprintf(tag, sizeof tag, "%s senseui e5 p2", ln);
    assertGeometriaSenseUi(tag);
  }

  senseui_abrir_frase(FT_SENSE_SOFA_QUEM);
  frameSenseUi(0.05f);
  senseacao_sofa_alternar(1);
  senseacao_sofa_alternar(2);
  senseacao_sofa_combinar();
  senseui_abrir_frase(FT_SENSE_SOFA_QUEM);
  frameSenseUi(0.05f);
  snprintf(tag, sizeof tag, "%s senseui sofa ativo", ln);
  assertGeometriaSenseUi(tag);
  senseacao_sofa_encerrar();

  senseui_abrir_frase(FT_SENSE_TV_AVALIAR);
  frameSenseUi(0.05f);
  snprintf(tag, sizeof tag, "%s senseui tv", ln);
  assertGeometriaSenseUi(tag);
  if (senseacao_tv_proposta_n() > 0) {
    senseacao_tv_aplicar();
    frameSenseUi(0.05f);
    snprintf(tag, sizeof tag, "%s senseui tv aplicado", ln);
    assertGeometriaSenseUi(tag);
  }
  senseui_fechar();

  /* farolachaui Refinar expandido e Mixes expandido */
  FarolAchaAbrir op;
  memset(&op, 0, sizeof op);
  op.tipo = FA_SURPRESA;
  op.semente = 99u;
  op.expandido = 1;
  farolachaui_abrir_op(&op);
  frameAchaUi(0.05f);
  snprintf(tag, sizeof tag, "%s achaui refinar", ln);
  assertGeometriaAchaUi(tag, 1, 1);

  farolachaui_abrir_mix(SENSE_MIX_COMEDIA, 88u);
  frameAchaUi(0.05f);
  snprintf(tag, sizeof tag, "%s achaui mixes", ln);
  assertGeometriaAchaUi(tag, 1, 1);
  g_idioma = IDIOMA_PT;
}

static void testarFalhaSemSucesso(void) {
  senseui_fechar();
  senseui_abrir_frase("ligar Dolby Vision");
  for (int i = 0; i < 4; i++) frameSenseUi(0.1f);
  // A fixture não fornece um ajuste gravável. A falha deve aparecer na fala
  // da resposta sem confirmar a execução nem oferecer desfazer.
  const char *mensagem = i18n("Não foi possível agora. Tente novamente.");
  SenseResposta r;
  assert(senseacao_estado(&r) == SENSE_EST_PRONTO);
  assert(r.nBlocos > 0 && r.blocos[0].acaoTipo == SENSE_AC_MUDAR_AJUSTE);
  assert(!r.blocos[0].acaoExecutada && !r.temUndo && !r.undoDisponivel);
  assert(!strcmp(r.fala, mensagem));
  int falhas = 0;
  for (int i = 0; i < g_nTxt; i++) {
    assert(strcmp(g_txt[i].texto, "Concluído") != 0 && strcmp(g_txt[i].texto, "Feito") != 0);
    if (!strcmp(g_txt[i].texto, mensagem)) falhas++;
  }
  assert(falhas == 1);
}

/* O3-01/02, O2-04 e O7-04 pelo caminho da pessoa: a frase, o foco inicial e OK. */
static int g_playerAberto, g_salvou;
int player_aberto(void) { return g_playerAberto; }
int ilhasalvar_perguntar(const CatItem *ci, int entrar) { (void)ci; (void)entrar; return 0; }
void ilhasalvar_executar(const CatItem *ci, int entrar) { (void)ci; if (entrar) g_salvou++; }
static AgItem g_estreia;
static int g_avisoLigado;
const AgItem *agenda_registro(const char *imdb) { return g_estreia.imdb[0] && !strcmp(imdb, g_estreia.imdb) ? &g_estreia : NULL; }
int agenda_pode_lembrar(const char *imdb) { return agenda_registro(imdb) != NULL; }
int agenda_lembrete(const char *imdb) { return agenda_registro(imdb) && g_avisoLigado; }
int agenda_alternar_lembrete(const char *imdb) { return agenda_registro(imdb) ? (g_avisoLigado = !g_avisoLigado) : 0; }
static void apertar(SDL_Keycode k) { SDL_Event e = tecla(k); senseui_evento(&e); frameSenseUi(0.05f); }

/* #1335: na grade 2x2 da escolha guiada, <-/-> ficam na linha visual. A ordem
 * linear dos alvos fazia a borda direita cair na linha de baixo e a borda
 * esquerda subir diagonalmente, como se a seta nao trocasse a opcao. */
static void testarSenseGuiadaDpad(void) {
  enum { TST_INPUT = 1, TST_PERGUNTA = 27, TST_PULAR = 28, TST_DIAL = 33, TST_DIAL_OK = 34 };
  senseui_fechar();
  senseacao_limpar();
  senseui_abrir_frase("Me ajuda a escolher?");
  for (int i = 0; i < 10; i++) frameSenseUi(0.05f);
  assert(senseui_shot_foco_tipo() == TST_INPUT);
  apertar(SDLK_RIGHT);
  assert(senseui_shot_foco_tipo() == TST_DIAL);
  apertar(SDLK_DOWN);
  assert(senseui_shot_foco_tipo() == TST_PULAR);
  apertar(SDLK_LEFT);
  assert(senseui_shot_foco_tipo() == TST_DIAL_OK);
  apertar(SDLK_RETURN);
  for (int i = 0; i < 10; i++) frameSenseUi(0.05f);

  assert(senseui_shot_foco_tipo() == TST_PERGUNTA);
  assert(senseui_shot_foco_idx() == 0);
  assert(!strcmp(senseui_shot_rotulo_focado(), "Para rir"));
  apertar(SDLK_RIGHT);
  assert(senseui_shot_foco_idx() == 1);
  apertar(SDLK_RIGHT);   // borda direita: nao cai na linha de baixo
  assert(senseui_shot_foco_idx() == 1);
  apertar(SDLK_DOWN);
  assert(senseui_shot_foco_idx() == 3);
  apertar(SDLK_LEFT);
  assert(senseui_shot_foco_idx() == 2);
  apertar(SDLK_LEFT);    // borda esquerda da linha de baixo
  assert(senseui_shot_foco_idx() == 2);
  apertar(SDLK_RIGHT);
  assert(senseui_shot_foco_idx() == 3);
  apertar(SDLK_RIGHT);   // borda direita da linha de baixo
  assert(senseui_shot_foco_idx() == 3);
  apertar(SDLK_UP);
  assert(senseui_shot_foco_idx() == 1);
  apertar(SDLK_LEFT);
  assert(senseui_shot_foco_idx() == 0);
  apertar(SDLK_LEFT);    // borda esquerda da linha de cima
  assert(senseui_shot_foco_idx() == 0);

  senseui_fechar();
  senseacao_limpar();
  printf("  escolha guiada 2x2 pelo controle: ok\n");
}

static void testarObraEDiagnostico(void) {
  char imdb[64] = "", telaP[64] = "";
  int cat = -1, t = 0, e = 0, comp[3];
  CatItem *c = &g_cat[12];
  c->progresso = 55; c->temporada = 2; c->episodio = 4; c->restanteMin = 22;
  senseui_abrir_frase("Continuar Série Incrível 1");
  frameSenseUi(0.05f);
  apertar(SDLK_RETURN);
  assert(senseui_pediu_titulo_ep(imdb, sizeof imdb, &cat, &t, &e) == 1 && !strcmp(imdb, c->imdb));
  assert(senseui_pediu_tocar() == PED_RETOMAR && senseui_pediu_tocar() == 0);
  senseui_abrir_frase("Continuar Série Incrível 1");
  frameSenseUi(0.05f);
  apertar(SDLK_RIGHT); apertar(SDLK_RETURN);
  assert(senseui_pediu_titulo_ep(imdb, sizeof imdb, &cat, &t, &e) == 1 && senseui_pediu_tocar() == PED_INICIO);

  senseui_abrir_frase("Abrir Comédia Clássica 1");
  frameSenseUi(0.05f);
  assert(!senseui_pediu_titulo_ep(imdb, sizeof imdb, &cat, &t, &e) && !senseui_pediu_tela(telaP, sizeof telaP));
  apertar(SDLK_RETURN);
  assert(senseui_pediu_titulo_ep(imdb, sizeof imdb, &cat, &t, &e) == 1 && !strcmp(imdb, g_cat[0].imdb));
  assert(senseui_pediu_tocar() == PED_ABRIR);
  senseui_abrir_frase("Abrir Comédia Clássica 1");
  frameSenseUi(0.05f);
  apertar(SDLK_RIGHT); apertar(SDLK_RETURN);
  assert(g_salvou == 1 && !senseui_pediu_titulo_ep(imdb, sizeof imdb, &cat, &t, &e));

  /* z0ztCB: filme por estrear. "Abrir" fica apagado e fora do foco e do
     ponteiro; de "Avisar na estreia", ESQUERDA vai ao campo e DIREITA volta. */
  snprintf(g_estreia.imdb, sizeof g_estreia.imdb, "%s", g_cat[0].imdb);
  snprintf(g_estreia.dataProx, sizeof g_estreia.dataProx, "2099-12-12");
  senseui_abrir_frase("Abrir Comédia Clássica 1");
  frameSenseUi(0.05f);
  assert(acharAlvoSensePorRotulo("Avisar na estreia") >= 0 && acharAlvoSensePorRotulo("Abrir") < 0);
  apertar(SDLK_RETURN);
  assert(g_avisoLigado == 1);
  apertar(SDLK_LEFT); apertar(SDLK_RIGHT); apertar(SDLK_RETURN);
  assert(g_avisoLigado == 0 && senseui_aberto() && !senseui_pediu_titulo_ep(imdb, sizeof imdb, &cat, &t, &e));
  g_estreia.imdb[0] = 0;

  senseui_abrir_frase("Comparar Comédia Clássica 1 e Comédia Clássica 2");
  frameSenseUi(0.05f);
  { int alvo = acharAlvoSensePorRotulo("Abrir no Comparar");
    assert(alvo >= 0);
    clicarAlvoSense(alvo);
    assert(senseui_pediu_comparar(comp, 3) == 2 && comp[0] != comp[1]); }

  /* sem player: so consulta, os tres cartoes recebem foco e nada navega */
  senseui_abrir_frase("Por que o vídeo está travando?");
  frameSenseUi(0.05f);
  apertar(SDLK_RIGHT); apertar(SDLK_RETURN);
  assert(!senseui_pediu_tela(telaP, sizeof telaP) && senseui_aberto());
  /* com o player aberto e sem o 1o quadro: "Ver outras fontes" abre a lista dele */
  g_playerAberto = 1;
  for (int i = 0; i < 20; i++) frameSenseUi(0.05f);
  senseui_abrir_frase("Por que o vídeo não abre?");
  frameSenseUi(0.05f);
  { int alvo = acharAlvoSensePorRotulo("Ver outras fontes");
    assert(alvo >= 0);
    clicarAlvoSense(alvo);
    assert(senseui_pediu_tela(telaP, sizeof telaP) && !strcmp(telaP, "fontes")); }
  /* e "Tentar de novo" reinicia a reproducao, sem repetir a pergunta */
  for (int i = 0; i < 20; i++) frameSenseUi(0.05f);
  senseui_abrir_frase("Por que o vídeo não abre?");
  for (int i = 0; i < 20; i++) frameSenseUi(0.05f);
  { int alvo = acharAlvoSensePorRotulo("Tentar de novo");
    assert(alvo >= 0);
    clicarAlvoSense(alvo);
    assert(senseui_pediu_tela(telaP, sizeof telaP) && !strcmp(telaP, "tentar"));
    for (int i = 0; i < 20; i++) frameSenseUi(0.05f);   // a saida apaga
    assert(!senseui_aberto()); }
  g_playerAberto = 0;
  senseui_fechar();
  senseacao_limpar();
  c->progresso = c->temporada = c->episodio = c->restanteMin = 0;
  printf("  obra, comparar e diagnostico pelo controle: ok\n");
}

int main(void) {
  popularAmbiente();
  testarSenseUiFluxos();
  popularAmbiente();
  testarSenseGuiadaDpad();
  popularAmbiente();
  testarObraEDiagnostico();
  popularAmbiente();
  testarFalhaSemSucesso();
  popularAmbiente();
  testarFarolAchaFluxos();
  popularAmbiente();
  testarIdiomasLongos(IDIOMA_DE);
  popularAmbiente();
  testarIdiomasLongos(IDIOMA_AR);
  for (int i = 1; i <= 3; i++) {
    char pbuf[320];
    snprintf(pbuf, sizeof pbuf, "%s/taste-%d.txt", g_dadosDir, i);
    remove(pbuf);
  }
  if (g_dadosDir[0]) remove(g_dadosDir);
  printf("sense_onda3_ui: todos os testes passaram\n");
  return 0;
}
