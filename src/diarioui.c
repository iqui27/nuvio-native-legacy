// Fluxo 07 · Perfil (Lote 1: Diário e folhas D-01..D-16)
#include "diarioui.h"
#include "diario.h"
#include "diarioperfil.h"
#include "diarionuvem.h"
#include "dormiu.h"
#include "ajustes.h"
#include "anim.h"
#include "focovivo.h"
#include "movimento.h"
#include "f07_motion.h"
#include "f07_hubdiario.h"
#include "corviva.h"
#include "gfx.h"
#include "layout.h"
#include "modal21.h"
#include "modal21_topo.h"
#include "redesaude.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "menu.h"
#include "perfis.h"
#include "plrui.h"
#include "ponteiro.h"
#include "simkl.h"
#include "tex_cache.h"
#include "text.h"
#include "fluxo00_ui.h"
#include "trakt.h"
#include "perfisessao.h"

#include "artechega.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// O executável isolado do Diário não vincula o módulo de Travas.
__attribute__((weak)) int travaui_foco_espera(void) { return 0; }
__attribute__((weak)) int travaui_foco_origem(void) { return 0; }
__attribute__((weak)) float travaui_progresso_espera(void) { return 0.f; }
__attribute__((weak)) void reacao_nota_sincronizar(const char *imdb, int nota);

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
void diarionuvem_definir(int ligado);
void diarionuvem_pedir_desligar(void);
#endif

#ifdef NV_DIARIOUI_TEST
long long diarioui_relogio_teste;
#endif

// --- Constantes de grade 1920x1080 (fluxo07.pen) -----------------------------
#define DU_PAGE_X        48.0f
#define DU_PAGE_Y        48.0f
#define DU_PAGE_W      1824.0f
#define DU_PAGE_H       984.0f
#define DU_PAGE_R        28.0f

#define DU_INSET_X       96.0f
#define DU_HDR_Y        104.0f
#define DU_MES_X        280.0f
#define DU_MES_Y        108.0f
#define DU_COFRE_X     1560.0f
#define DU_COFRE_Y      100.0f

#define DU_RITMO_X       80.0f
#define DU_RITMO_Y      176.0f
#define DU_RITMO_CEL     48.0f
#define DU_RITMO_GAP     NV_R_BADGE
#define DU_RITMO_LINHA   45.0f
#define DU_CHIP_H        56.0f
#define DU_CHIP_PAD      NV_R_PANEL
#define DU_CHIP_ICON     NV_R_CONTAINER
#define DU_CHIP_GAP      10.0f
#define DU_FILT_X        96.0f
#define DU_FILT_Y       300.0f

#define DU_EDIT_X        96.0f
#define DU_EDIT_Y       384.0f
#define DU_EDIT_W       560.0f
#define DU_ACT_Y        836.0f
// Larguras da linha editorial. O idioma pode ampliar cada botão.
#define DU_NOTA_MIN     157.0f
#define DU_ACOES_MIN    170.0f
// T-04: só a placa de origem da Pergunta sai da página.
#define DU_T04_Y        842.0f
#define DU_T04_W        164.0f
#define DU_T04_H         60.0f
#define DU_T04_RAMPA    .125f    // primeiros e últimos 1/8 do véu

#define DU_MUR_X        F07_HD_MURAL_X
#define DU_MUR_Y        374.0f
#define DU_MUR_W       1128.0f
#define DU_SLOT_PAD      10.0f
#define DU_SLOT_W       (DU_MUR_W / MURAL_COLS - 2 * DU_SLOT_PAD)
#define DU_SLOT_ART_H   147.0f
#define DU_SLOT_H       225.0f
#define DU_SLOT_GY        8.0f
#define DU_PAG_X       1640.0f
#define DU_PAG_Y        936.0f

#define MURAL_COLS        4
#define MURAL_ROWS        2
#define MURAL_PAG        (MURAL_COLS * MURAL_ROWS)
#define TAG_COLS          4
#define TAG_LIMITE        3

#define DU_FOCO_N        17
#define DU_FOCO_FILTRO    8
#define DU_FOCO_RITMO    14
#define DU_FOCO_COFRE    15
#define DU_FOCO_MES      16

enum {
  DF_TUDO = 0,
  DF_FILMES,
  DF_SERIES,
  DF_COM_NOTA,
  DF_SONO,
  DF_JUNTOS,
  DF_N
};

enum {
  Z_CAB = 0,
  Z_FILTROS,
  Z_ACOES,
  Z_MURAL,
  Z_PAG,
  Z_RITMO
};

enum {
  CAB_PERFIL = 0,
  CAB_MES_ANT,
  CAB_MES_PROX,
  CAB_COFRE,
  CAB_N
};

enum {
  FOLHA_NADA = 0,
  FOLHA_NOTA,
  FOLHA_ACOES,
  FOLHA_SYNC,
  FOLHA_DIAS
};

enum {
  ACT_DATA = 0,
  ACT_RETOMAR,
  ACT_NAO_DORMI,
  ACT_APAGAR,
  ACT_ENVIAR_TRAKT,
  ACT_ENVIAR_SIMKL,
  ACT_MAX
};

static const char *const FILTRO_ROT[DF_N] = {
  "Tudo", "Filmes", "Séries", "Com nota", "Sono", "Juntos"
};

static const char *const MESES[12] = {
  "Janeiro", "Fevereiro", "Março", "Abril", "Maio", "Junho",
  "Julho", "Agosto", "Setembro", "Outubro", "Novembro", "Dezembro"
};

static const char *const DIAS_SEM[7] = {
  "Domingo", "Segunda", "Terça", "Quarta", "Quinta", "Sexta", "Sábado"
};

static const char *const TAG_ROT[DIARIO_TAG_N] = {
  "Visual", "Trilha sonora", "Atuações", "Roteiro",
  "Final", "Ritmo lento", "Chorei", "Ri muito",
  "Assustador", "Quero rever", "Superestimado", "Subestimado"
};

typedef struct {
  int aberto, querSair, pediuRelogio;
  int retidaT01;  // lista conservada apenas para a volta da página, sem input
  int pediuTitulo, pediuRetomar, pediuSync, pediuLogin;
  char titId[DIARIO_ID_MAX];
  char titTipo;
  char retId[DIARIO_ID_MAX];
  int retT, retE, retSeg, retDur;

  int ano, mes;
  int anoAtual, mesAtual;
  int filtro;
  int pagina;
  int muralSel;
  int zona, focoIdx;

  int folha;          // folha ativa no modelo (0..4)
  int folhaVisivel;   // folha sendo desenhada durante fechamento T1
  int folhaAbrindo;
  float folhaAnim;    // 0..1 visual atual (= fT.v)
  F07Folha fT;        // T1: 320 ms expo abre / 180 ms (.4,0,1,1) fecha / 120 ms reduzido
  int cobertoAntes;   // folha ou modal da Ilha ativo no quadro anterior (marco M do foco)

  // Foco por alvo (mural 0..7, filtros 8..13, ritmo 14, cofre 15, mes 16): mola k=25.
  float focoA[DU_FOCO_N];
  // T10: editorial (0-60 / M=60 / 60-160) e PgUp/PgDn (0-120 / M=120 / 120-320).
  F07Dip edDip, pgDip;
  int edVis, pagVis;             // registro e página desenhados
  int pgOrigem, pgReverte;       // seleção anterior até M, Back antes de M
  float pgAlfa, pgAlfaEd, edAlfa;
  SDL_Keycode filaT10;           // última direção ou OK antes do marco
  float diasScrollAnim, diasScrollV;   // rolagem da folha Dias ativos: mola de 2a ordem

  DiarioEntrada folhaEnt;
  NvPerfilSessao folhaSessao;
  unsigned folhaDono;
  int folhaPerfil;
  int notaLinha, notaCol;
  int acaoLinha;
  int envioAberto, envioFoco, envioVisto;
  int syncFoco;       // 0 = botao principal, 1 = interruptor Cofre (quando conectado)

  PerfilDiaAtivo diasFolha[32];
  int nDiasFolha, diasSel, diasScroll;

  int temDataAprox;
  unsigned short ritmoDias[PERFIL_MAX_DIAS];
  int nDiasMes, diaHoje;

  DiarioEntrada *itens;
  int nItens, capItens;
  int nFiltro[DF_N];

  unsigned ultGeracao, ultDono;
  int ultPerfil;

  int focoTravaPendente;
  unsigned focoTravaQuadro;
  GfxRect focoTravaRect;

  float entrada;
  float ambR, ambG, ambB;
  char focoChave[96];

#ifdef NV_DIARIOUI_TEST
  int syncSimAtivo, syncSimDisp, syncSimLigado;
  int syncSimTraktAtivo, syncSimTraktErr, syncSimTraktSync;
  int syncSimSimklAtivo, syncSimSimklErr, syncSimSimklSync;
  int syncSimCofreErr, syncSimCofreSync, syncSimPend;
  int syncSimOffline; long long syncSimUltima;
  char syncSimTraktMsg[96], syncSimSimklMsg[96];
#endif
} Estado;

static Estado S;

typedef struct {
  unsigned seq;
  int destino, perfil;
  char vinculo[DIARIO_PROV_VINCULO_TAM];
} EnvioContaJob;

static pthread_mutex_t envioTrava = PTHREAD_MUTEX_INITIALIZER;
static struct {
  // Cada abertura ganha uma sequencia nova; respostas antigas descartam sob trava.
  int estado, destino, perfil;
  unsigned dono, seq;
  NvPerfilSessao sessao;
  DiarioEntrada nota;
  char vinculo[DIARIO_PROV_VINCULO_TAM], conta[96];
} envioNota;

static void cancelarEnvio(void) {
  S.envioAberto = 0;
  S.envioFoco = S.envioVisto = 0;
  pthread_mutex_lock(&envioTrava);
  if (++envioNota.seq == 0) envioNota.seq = 1;
  envioNota.estado = 0;
  envioNota.conta[0] = 0;
  pthread_mutex_unlock(&envioTrava);
}

typedef struct {
  int ids[ACT_MAX];
  int n;
} ListaAcoes;

// --- Helpers de token, cor e papel tipografico -----------------------------
static void tokRgba(uint32_t tok, float *r, float *g, float *b, float *a) {
  if (r) *r = (float)((tok >> 24) & 255u) / 255.0f;
  if (g) *g = (float)((tok >> 16) & 255u) / 255.0f;
  if (b) *b = (float)((tok >> 8) & 255u) / 255.0f;
  if (a) *a = (float)(tok & 255u) / 255.0f;
}

static void corTok(GfxRect rect, float raio, uint32_t tok, float alpha) {
  float r, g, b, ta;
  tokRgba(tok, &r, &g, &b, &ta);
  gfx_cor(rect, raio, r, g, b, ta * alpha);
}

static void tokRgbInt(uint32_t tok, int *r, int *g, int *b, int *a) {
  *r = (int)((tok >> 24) & 255u);
  *g = (int)((tok >> 16) & 255u);
  *b = (int)((tok >> 8) & 255u);
  *a = (int)(tok & 255u);
}

// As pranchas do Fluxo 07 usam a Inter de texto, como Comunidade, Trava e
// Assistir Juntos ja usam; a Display estreitava as frases e mudava as quebras.
static TxtEstilo papelDisplay(void) { return F00_TXT(DISPLAY); }
static TxtEstilo papelTitle(void)   { return F00_TXT(TITLE); }
static TxtEstilo papelBodyL(void)   { return F00_TXT(BODY_L); }
static TxtEstilo papelBody(void)    { return F00_TXT(BODY); }
static TxtEstilo papelCap(void)     { return F00_TXT(CAPTION); }
static TxtEstilo papelMin(void)     { return F00_TXT(MIN); }

static float escreverTok(TxtEstilo e, const char *s, uint32_t tok,
                         float x, float y, float maxW, float alpha) {
  int r, g, b, ta;
  tokRgbInt(tok, &r, &g, &b, &ta);
  TxtLinha l = maxW > 0.0f ? txt_linha_corta_bruta(e, s ? s : "", r, g, b, 255, maxW)
                           : txt_linha_bruta(e, s ? s : "", r, g, b, 255);
  float af = ((float)ta / 255.0f) * alpha;
  if (l.tex && af > 0.002f) txt_desenhar_alpha(l, floorf(x + 0.5f), floorf(y + 0.5f), af);
  return (float)l.w;
}

static float escreverTokBruta(TxtEstilo e, const char *s, uint32_t tok,
                              float x, float y, float maxW, float alpha) {
  int r, g, b, ta;
  tokRgbInt(tok, &r, &g, &b, &ta);
  TxtLinha l = maxW > 0.0f ? txt_linha_corta_bruta(e, s ? s : "", r, g, b, 255, maxW)
                           : txt_linha_bruta(e, s ? s : "", r, g, b, 255);
  float af = ((float)ta / 255.0f) * alpha;
  if (l.tex && af > 0.002f) txt_desenhar_alpha(l, floorf(x + 0.5f), floorf(y + 0.5f), af);
  return (float)l.w;
}

static float escreverDirTok(TxtEstilo e, const char *s, uint32_t tok,
                            float xDir, float y, float maxW, float alpha) {
  int r, g, b, ta;
  tokRgbInt(tok, &r, &g, &b, &ta);
  TxtLinha l = maxW > 0.0f ? txt_linha_corta_bruta(e, s ? s : "", r, g, b, 255, maxW)
                           : txt_linha_bruta(e, s ? s : "", r, g, b, 255);
  float af = ((float)ta / 255.0f) * alpha;
  if (l.tex && af > 0.002f) txt_desenhar_alpha(l, floorf(xDir - (float)l.w + 0.5f), floorf(y + 0.5f), af);
  return (float)l.w;
}

static void acento(float *r, float *g, float *b) { ajustes_acento(r, g, b); }

// --- Tempo, datas e filtros ------------------------------------------------
static long long agoraParede(void) {
#ifdef NV_DIARIOUI_TEST
  if (diarioui_relogio_teste) return diarioui_relogio_teste;
#endif
  return (long long)time(NULL);
}

static void dataDeEpoch(long long q, int *ano, int *mes, int *dia) {
  time_t t = (time_t)q;
  struct tm m;
  memset(&m, 0, sizeof m);
  localtime_r(&t, &m);
  if (ano) *ano = m.tm_year + 1900;
  if (mes) *mes = m.tm_mon + 1;
  if (dia) *dia = m.tm_mday;
}

static void diaSemanaEpoch(int ano, int mes, int dia, int *wday) {
  struct tm m;
  struct tm out;
  time_t t;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900;
  m.tm_mon = mes - 1;
  m.tm_mday = dia;
  m.tm_isdst = -1;
  t = mktime(&m);
  if (wday) *wday = localtime_r(&t, &out) ? out.tm_wday : 0;
}

static int diasNoMesLocal(int ano, int mes) {
  static const int dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  if (mes < 1 || mes > 12) return 30;
  if (mes == 2 && (ano % 4 == 0 && (ano % 100 != 0 || ano % 400 == 0))) return 29;
  return dm[mes - 1];
}

static void janelaMes(int ano, int mes, long long *de, long long *ate) {
  struct tm m;
  memset(&m, 0, sizeof m);
  m.tm_year = ano - 1900;
  m.tm_mon = mes - 1;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  *de = (long long)mktime(&m);
  memset(&m, 0, sizeof m);
  m.tm_year = mes == 12 ? ano - 1900 + 1 : ano - 1900;
  m.tm_mon = mes == 12 ? 0 : mes;
  m.tm_mday = 1;
  m.tm_isdst = -1;
  *ate = (long long)mktime(&m);
}

static int filtroCasa(const DiarioEntrada *e, int f) {
  if (!e) return 0;
  switch (f) {
    case DF_FILMES:   return e->tipo == DIARIO_FILME;
    case DF_SERIES:   return e->tipo == DIARIO_SERIE;
    case DF_COM_NOTA: return e->nota10 > 0;
    case DF_SONO:     return (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)) != 0;
    case DF_JUNTOS:   return (e->flags & DIARIO_F_JUNTOS) != 0 || e->comPerfis != 0;
    default:          return 1;
  }
}

static unsigned alternarTagComLimite(unsigned tags, int idx, int limite) {
  unsigned bit;
  int cont = 0, i;
  if (idx < 0 || idx >= DIARIO_TAG_N) return tags;
  bit = 1u << idx;
  if (tags & bit) return tags & ~bit;
  for (i = 0; i < DIARIO_TAG_N; i++) if (tags & (1u << i)) cont++;
  if (cont >= limite) return tags;
  return tags | bit;
}

static int contarTags(unsigned tags) {
  int i, c = 0;
  for (i = 0; i < DIARIO_TAG_N; i++) if (tags & (1u << i)) c++;
  return c;
}

static int paginasTotal(int n) { return n <= 0 ? 1 : (n + MURAL_PAG - 1) / MURAL_PAG; }

static int itensNaPagina(int n, int pg) {
  int rest = n - pg * MURAL_PAG;
  if (rest <= 0) return 0;
  return rest > MURAL_PAG ? MURAL_PAG : rest;
}

static int noMesAtual(void) { return S.ano == S.anoAtual && S.mes == S.mesAtual; }

static void mesAnterior(int *ano, int *mes) {
  if (*mes > 1) (*mes)--;
  else if (*ano > 2000) { (*ano)--; *mes = 12; }
}

static void mesSeguinte(int *ano, int *mes) {
  if (*mes < 12) (*mes)++;
  else { (*ano)++; *mes = 1; }
}

static const DiarioEntrada *entradaFoco(void) {
  if (!S.itens || S.nItens <= 0) return NULL;
  int indice = f07_dip_origem_ativa(&S.pgDip) ? S.pgOrigem : S.muralSel;
  if (indice < 0 || indice >= S.nItens) return NULL;
  return &S.itens[indice];
}

// Registro mostrado no editorial (T10: anda atras da logica ate o marco M).
static const DiarioEntrada *entradaVisual(void) {
  if (!S.itens || S.nItens <= 0) return NULL;
  if (S.edVis < 0 || S.edVis >= S.nItens) return entradaFoco();
  return &S.itens[S.edVis];
}

// Alfa do conteudo que troca (editorial/celulas) segundo o dip ativo.
// `ed` = editorial (entra 120-280 no PgUp/PgDn); celulas entram 120-320.
static float t10Alfa(int editorial) {
  if (editorial && S.edDip.ativo)
    return f07_dip_origem_ativa(&S.edDip) ? S.edAlfa * f07_dip_alfa_sai(&S.edDip) : f07_dip_alfa_ent(&S.edDip);
  if (S.pgDip.ativo) {
    float inicio = editorial ? S.pgAlfaEd : S.pgAlfa;
    if (S.pgReverte) return inicio + (1.0f - inicio) * f07_curva_rev(f07_dip_prog_ent(&S.pgDip));
    if (f07_dip_origem_ativa(&S.pgDip)) return inicio * f07_dip_alfa_sai(&S.pgDip);
    if (!editorial || S.pgDip.red) return f07_dip_alfa_ent(&S.pgDip);
    return f07_curva_B(f07_jan(S.pgDip.ms, S.pgDip.m, S.pgDip.m + 160.0f));
  }
  return 1.0f;
}

// Foco animado por alvo (anim_mola k=25). 0 = apagado, 1 = aceso.
static float focoValor(int id) { return S.focoA[id < 0 ? 0 : id >= DU_FOCO_N ? DU_FOCO_N - 1 : id]; }

static int paginaCoberta(void) {
  return S.folha != FOLHA_NADA || ilha_modal_aberto() ||
         travaui_foco_espera();
}

// A zona fica guardada para o retorno. As acoes sem mola tambem cedem o foco.
static int focoNaZona(int zona) {
  return S.zona == zona && !paginaCoberta();
}

// O TAMANHO sai do mesmo foco (movimento.h), com a mola que passa um pouco e volta; a luz
// fica em focoA/foco_vivo. O alvo do ponteiro e sempre o do repouso.
static AnimBorda duBordaX, duBordaY;   // seta alem do ultimo item
static float duFolhaForma, duFolhaVel;   // o tamanho da folha, na mola das folhas
static GfxTransforma duIni(GfxRect r, const void *dono, int item, int em, float max) {
  GfxTransforma t = gfx_item_ini(r, foco_vivo_escala(dono, item, em, max));
  if (em && (duBordaX.x != 0.f || duBordaY.x != 0.f)) gfx_transformar_sobre(0, 0, 1, duBordaX.x, duBordaY.x);
  return t;
}
// Cresce o padrao ate encostar no vizinho, a `vao` de distancia.
static float duMax(float w, float vao) { return fminf(NV_FOCUS_SCALE, 1.f + 2.f * vao / w); }

static int focoIdDe(int zona, int idx) {
  if (zona == Z_MURAL) return idx >= 0 && idx < 8 ? idx : -1;
  if (zona == Z_FILTROS) return idx >= 0 && idx < DF_N ? DU_FOCO_FILTRO + idx : -1;
  if (zona == Z_RITMO) return DU_FOCO_RITMO;
  if (zona == Z_CAB) return idx == CAB_COFRE ? DU_FOCO_COFRE : DU_FOCO_MES;
  return -1;
}

static int emFocoId(int id) { return !paginaCoberta() && focoIdDe(S.zona, S.focoIdx) == id; }

static int mesmoRegistro(const DiarioEntrada *a, const DiarioEntrada *b) {
  return a && b && a->quando == b->quando &&
         a->temporada == b->temporada && a->episodio == b->episodio &&
         strcmp(a->id, b->id) == 0;
}

typedef struct {
  int id;
  DiarioEntrada *itens;
  int n, cap;
  int nFiltro[DF_N];
  int temDataAprox;
  unsigned short ritmo[PERFIL_MAX_DIAS];
  int ano, mes;
} ColetaMes;

static int visitarEntradaMes(const DiarioEntrada *e, void *ctx) {
  ColetaMes *c = (ColetaMes *)ctx;
  int f;
  for (f = 0; f < DF_N; f++) if (filtroCasa(e, f)) c->nFiltro[f]++;
  if (e->flags & DIARIO_F_DATA_APROX) {
    c->temDataAprox = 1;
  } else {
    int a, m, d;
    dataDeEpoch(e->quando, &a, &m, &d);
    if (a == c->ano && m == c->mes && d >= 1 && d <= PERFIL_MAX_DIAS) {
      if (c->ritmo[d - 1] < 65535u) c->ritmo[d - 1]++;
    }
  }
  if (!filtroCasa(e, S.filtro)) return 1;
  if (c->n >= c->cap) {
    int ncap = c->cap ? c->cap * 2 : 32;
    DiarioEntrada *ni = (DiarioEntrada *)realloc(c->itens, (size_t)ncap * sizeof *ni);
    if (!ni) return 0;
    c->itens = ni;
    c->cap = ncap;
  }
  c->itens[c->n++] = *e;
  return 1;
}

static void recarregar(int preservar) {
  ColetaMes c;
  DiarioFiltro fl;
  DiarioEntrada selAnt;
  int tinhaSel = preservar && entradaFoco() != NULL;
  if (tinhaSel) selAnt = *entradaFoco();
  memset(&c, 0, sizeof c);
  c.ano = S.ano;
  c.mes = S.mes;
  memset(&fl, 0, sizeof fl);
  janelaMes(S.ano, S.mes, &fl.de, &fl.ate);
  fl.decrescente = 1;
  diario_percorrer(0, &fl, visitarEntradaMes, &c);

  free(S.itens);
  S.itens = c.itens;
  S.nItens = c.n;
  S.capItens = c.cap;
  memcpy(S.nFiltro, c.nFiltro, sizeof S.nFiltro);
  S.temDataAprox = c.temDataAprox;
  memcpy(S.ritmoDias, c.ritmo, sizeof S.ritmoDias);
  S.nDiasMes = diasNoMesLocal(S.ano, S.mes);
  if (noMesAtual()) {
    int dm;
    dataDeEpoch(agoraParede(), NULL, NULL, &dm);
    S.diaHoje = dm;
  } else {
    S.diaHoje = 0;
  }

  S.ultGeracao = diario_geracao(0);
  S.ultDono = diario_dono_geracao();
  S.ultPerfil = perfis_ativo();

  int prevSel = S.muralSel;
  S.muralSel = 0;
  S.pagina = 0;
  if (tinhaSel) {
    int i, achou = 0;
    for (i = 0; i < S.nItens; i++) {
      if (mesmoRegistro(&S.itens[i], &selAnt)) {
        S.muralSel = i;
        S.pagina = i / MURAL_PAG;
        achou = 1;
        break;
      }
    }
    if (!achou && S.nItens > 0) {
      int novoSel = prevSel < 0 ? 0 : (prevSel >= S.nItens ? S.nItens - 1 : prevSel);
      S.muralSel = novoSel;
      S.pagina = novoSel / MURAL_PAG;
    }
  }
  if (S.muralSel >= S.nItens) S.muralSel = S.nItens > 0 ? S.nItens - 1 : 0;
  if (S.pagina >= paginasTotal(S.nItens)) S.pagina = paginasTotal(S.nItens) - 1;
  if (S.zona == Z_MURAL) S.focoIdx = S.nItens > 0 ? (S.muralSel % MURAL_PAG) : 0;
  // Nenhuma seleção enfileirada atravessa troca de mês, perfil ou filtro.
  S.pgDip.ativo = S.edDip.ativo = S.pgReverte = 0;
  S.filaT10 = 0;
  S.pagVis = S.pagina;
  S.edVis = S.muralSel;
}

static void nomeParaUi(const DiarioEntrada *e, char *titulo, size_t tt,
                       char *poster, size_t tp) {
  if (titulo && tt) titulo[0] = 0;
  if (poster && tp) poster[0] = 0;
  if (!e) return;
  diario_nome(e->id, titulo, tt, NULL, poster, tp);
  if (poster && tp && !poster[0] && strncmp(e->id, "tt", 2) == 0) {
    snprintf(poster, tp, "https://images.metahub.space/poster/medium/%s/img", e->id);
  }
  if (titulo && tt && !titulo[0])   // o id nunca e texto de tela
    snprintf(titulo, tt, "%s", e->tipo == DIARIO_SERIE || e->temporada || e->episodio
                                 ? i18n("S\xc3\xa9rie") : i18n("Filme"));
}


static void formatarDuracaoCol(int minutos, char *dst, size_t tam) {
  if (minutos < 60) snprintf(dst, tam, i18n("%d min"), minutos);
  else {
    int h = minutos / 60, m = minutos % 60;
    if (m) snprintf(dst, tam, i18n("%d h %d"), h, m);
    else snprintf(dst, tam, i18n("%d h"), h);
  }
}

// --- Acoes e folhas --------------------------------------------------------
static int vinculoEnvio(int destino, int perfil, char *out) {
#ifndef __EMSCRIPTEN__
  if (destino == 0)
    return !trakt_recusada() && trakt_nota_vinculo(perfil, out);
  return simkl_nota_vinculo(perfil, out);
#else
  (void)destino; (void)perfil; (void)out;
  return 0;
#endif
}

static const char *provedorEnvio(int destino) {
  return i18n(destino == 0 ? "Trakt" : "Simkl");
}

static int folhaEnvioAtual(void) {
  return S.folhaDono == diario_dono_geracao() && S.folhaPerfil == perfis_ativo() &&
         nv_perfil_sessao_atual(S.folhaSessao);
}

static void montarAcoesFolha(const DiarioEntrada *e, ListaAcoes *out) {
  out->n = 0;
  if (!e) return;
  out->ids[out->n++] = ACT_DATA;
  if (e->dormiuSeg > 0 && (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS))) {
    out->ids[out->n++] = ACT_RETOMAR;
  }
  if (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL)) {
    out->ids[out->n++] = ACT_NAO_DORMI;
  }
  if (e->nota10 && !strncmp(e->id, "tt", 2) && folhaEnvioAtual()) {
    char vinculo[DIARIO_PROV_VINCULO_TAM];
    int perfil = S.folhaPerfil;
    if (vinculoEnvio(0, perfil, vinculo)) out->ids[out->n++] = ACT_ENVIAR_TRAKT;
    if (!(e->tipo == DIARIO_SERIE && e->episodio > 0) &&
        vinculoEnvio(1, perfil, vinculo)) out->ids[out->n++] = ACT_ENVIAR_SIMKL;
  }
  out->ids[out->n++] = ACT_APAGAR;
}

static void fecharFolha(void) {
  if (S.folha == FOLHA_NADA) return;
  S.folha = FOLHA_NADA;
  cancelarEnvio();
  S.folhaAbrindo = 0;
  ponteiro_ocultar();
}

static void consultarSync(DiarioNuvemStatus *st, char *coS, size_t coN,
                          char *trS, size_t trN, char *siS, size_t siN,
                          int *coErr, int *trErr, int *siErr,
                          int *semConn, int *semConta);

static void abrirFolha(int qual) {
  const DiarioEntrada *e = entradaFoco();
  if (qual != FOLHA_SYNC && qual != FOLHA_DIAS && !e) return;
  if (S.folhaVisivel != qual) {
    S.folhaAnim = 0.0f;
    memset(&S.fT, 0, sizeof S.fT);
  }
  S.folha = qual;
  S.folhaVisivel = qual;
  S.folhaAbrindo = 1;
  // Marco M: o foco da origem apaga no quadro do OK e o da folha acende.
  memset(S.focoA, 0, sizeof S.focoA);
  if (e) S.folhaEnt = *e;
  else memset(&S.folhaEnt, 0, sizeof S.folhaEnt);
  S.folhaDono = S.ultDono;
  S.folhaPerfil = S.ultPerfil;
  S.folhaSessao = nv_perfil_sessao_ler();

  S.notaLinha = 0;
  S.notaCol = e && e->nota10 <= 10 ? (int)e->nota10 : 0;
  S.acaoLinha = 0;
  cancelarEnvio();
  S.syncFoco = 0;
  if (qual == FOLHA_SYNC) {
    DiarioNuvemStatus st;
    char coS[128], trS[96], siS[96];
    int coErr, trErr, siErr, semConn, semConta;
    consultarSync(&st, coS, sizeof coS, trS, sizeof trS, siS, sizeof siS,
                  &coErr, &trErr, &siErr, &semConn, &semConta);
    // D-13 mantém o foco em Sincronizar agora durante o envio. Só a falta
    // de uma fonte conectada transfere o foco inicial para o Cofre.
    S.syncFoco = !semConta && semConn && st.disponivel;
  }

  if (qual == FOLHA_DIAS) {
    S.nDiasFolha = diario_perfil_dias_ativos(0, S.ano, S.mes, S.diasFolha, 31);
    S.diasSel = 0;
    S.diasScroll = 0;
    S.diasScrollAnim = S.diasScrollV = 0.0f;
  }
  ponteiro_ocultar();
}

static void selecionarFiltro(int f) {
  if (f < 0 || f >= DF_N || S.filtro == f) return;
  S.filtro = f;
  S.pagina = 0;
  S.muralSel = 0;
  if (S.zona == Z_MURAL) S.focoIdx = 0;
  recarregar(0);
}

static void trocarMes(int delta) {
  int mudou = 0;
  if (delta < 0) {
    int a0 = S.ano, m0 = S.mes;
    mesAnterior(&S.ano, &S.mes);
    mudou = (a0 != S.ano || m0 != S.mes);
  } else if (delta > 0 && !noMesAtual()) {
    mesSeguinte(&S.ano, &S.mes);
    if (S.ano > S.anoAtual || (S.ano == S.anoAtual && S.mes > S.mesAtual)) {
      S.ano = S.anoAtual;
      S.mes = S.mesAtual;
    }
    mudou = 1;
  }
  if (!mudou) return;
  S.filtro = DF_TUDO;
  S.pagina = 0;
  S.muralSel = 0;
  if (S.zona == Z_MURAL) S.focoIdx = 0;
  recarregar(0);
  ponteiro_ocultar();
}

// T10. A página de destino pode mudar várias vezes antes de M. A página
// visível continua respondendo pela chave e pelo foco até a transferência.
static void t10Iniciar(F07Dip *dip, float marco, float fim, float alfa) {
  f07_dip_iniciar(dip, marco, fim, ajustes_animacoes_reduzidas_usuario());
  dip->fim -= dip->m * (1.0f - alfa);
  dip->m *= alfa;
}

static void t10Voltar(void) {
  float cel = t10Alfa(0), ed = t10Alfa(1);
  S.pagina = S.pagVis;
  S.muralSel = S.pgOrigem;
  if (S.zona == Z_MURAL) S.focoIdx = S.muralSel % MURAL_PAG;
  S.filaT10 = 0;
  S.pgAlfa = cel;
  S.pgAlfaEd = ed;
  S.pgReverte = 1;
  S.pgDip.passou = 1;
  S.pgDip.fim = S.pgDip.ms;
  S.pgDip.ms = S.pgDip.m = 0.0f;
  S.pgDip.ativo = S.pgDip.fim > 0.0f;
}

static void trocarPagina(int delta, int paginacao) {
  int tot = paginasTotal(S.nItens), np;
  int nova = S.pagina + delta;
  if (nova < 0) nova = 0;
  if (nova >= tot) nova = tot - 1;
  if (nova == S.pagina) return;
  if (!paginacao) {
    // A seta que cruza a borda ainda é movimento de foco (M = KEYDOWN).
    S.pgOrigem = S.muralSel;
    S.pagVis = nova;
    S.pgDip.ativo = 0;
    S.filaT10 = 0;
  } else if (f07_dip_origem_ativa(&S.pgDip)) {
    if (nova == S.pagVis) { t10Voltar(); return; }
  } else {
    S.pgOrigem = S.muralSel;
    S.pgAlfa = t10Alfa(0);
    S.pgAlfaEd = t10Alfa(1);
    S.edDip.ativo = S.pgReverte = 0;
    S.filaT10 = 0;
    t10Iniciar(&S.pgDip, 120.0f, 320.0f, S.pgAlfa);
  }
  S.pagina = nova;
  np = itensNaPagina(S.nItens, S.pagina);
  S.muralSel = S.pagina * MURAL_PAG;
  if (S.zona == Z_MURAL) {
    int slot = S.pgOrigem % MURAL_PAG;
    S.focoIdx = slot < np ? slot : np - 1;
    S.muralSel += S.focoIdx;
  }
  ponteiro_ocultar();
}

static void pedirDetalhes(const DiarioEntrada *e) {
  if (!e || !e->id[0]) return;
  snprintf(S.titId, sizeof S.titId, "%s", e->id);
  S.titTipo = e->tipo ? e->tipo : DIARIO_FILME;
  S.pediuTitulo = 1;
  ponteiro_ocultar();
}

static void pedirRetomar(const DiarioEntrada *e) {
  if (!e || !e->id[0] || e->dormiuSeg <= 0) return;
  snprintf(S.retId, sizeof S.retId, "%s", e->id);
  S.retT = e->temporada;
  S.retE = e->episodio;
  S.retSeg = e->dormiuSeg;
  S.retDur = e->durSeg;
  S.pediuRetomar = 1;
  fecharFolha();
}

static void sincronizarFolhaEntrada(void) {
  const DiarioEntrada *e = entradaFoco();
  if (e && !strcmp(e->id, S.folhaEnt.id) &&
      e->temporada == S.folhaEnt.temporada &&
      e->episodio == S.folhaEnt.episodio) {
    S.folhaEnt = *e;
  }
}

static void avisarPendenteFolha(void) {
  // Edicao duravel no journal mas ainda nao aplicada: nem recusa nem fato
  // consumado — o replay aplica e o recarregar do ouvinte atualiza a tela.
  ilha_avisar("diario:pendente", ILHA_INFO, "aj_refresh-cw", i18n("Na fila"), 3000u, 0);
}

static void avisarRecusaFolha(int apagar) {
  ilha_avisar("diario:recusa", ILHA_ERRO, "aj_triangle-alert",
              i18n(apagar ? "Não foi possível apagar"
                          : "Não foi possível salvar. O valor anterior foi mantido."),
              6000u, 0);
}

static void definirNotaEntrada(int nota10) {
  if (nota10 < 0) nota10 = 0;
  if (nota10 > 10) nota10 = 10;
  { int rNota = diario_definir_nota(0, S.folhaEnt.id, S.folhaEnt.temporada,
                          S.folhaEnt.episodio, S.folhaEnt.quando, nota10);
  if (rNota == 2) { avisarPendenteFolha(); return; }
  if (rNota == 1) {
    char idNota[64];
    int ehEp = S.folhaEnt.tipo == DIARIO_SERIE && S.folhaEnt.episodio > 0;
    S.folhaEnt.nota10 = (unsigned char)nota10;
    if (!ehEp) diario_avaliar(0, S.folhaEnt.id, S.folhaEnt.tipo, nota10);
    if (ehEp) snprintf(idNota, sizeof idNota, "%s:%d:%d", S.folhaEnt.id, S.folhaEnt.temporada, S.folhaEnt.episodio);
    else snprintf(idNota, sizeof idNota, "%s", S.folhaEnt.id);
    if (reacao_nota_sincronizar) reacao_nota_sincronizar(idNota, nota10);
    // o envio aos provedores e despachado pelo proprio Diario na edicao
    // aceita — intencao e edicao no mesmo registro duravel (ver diario.h)
    recarregar(1);
    sincronizarFolhaEntrada();
  } else {
    avisarRecusaFolha(0);
  } }
}

static void alternarCoracaoEntrada(void) {
  unsigned tem = (S.folhaEnt.flags & DIARIO_F_CORACAO) != 0;
  { int rCor = diario_definir_flags(0, S.folhaEnt.id, S.folhaEnt.temporada,
                           S.folhaEnt.episodio, S.folhaEnt.quando,
                           tem ? 0u : DIARIO_F_CORACAO,
                           tem ? DIARIO_F_CORACAO : 0u);
  if (rCor == 2) { avisarPendenteFolha(); return; }
  if (rCor == 1) {
    recarregar(1);
    sincronizarFolhaEntrada();
  } else {
    avisarRecusaFolha(0);
  } }
}

static void alternarTagEntrada(int tagIdx) {
  unsigned novas = alternarTagComLimite(S.folhaEnt.tags, tagIdx, TAG_LIMITE);
  if (novas == (unsigned)S.folhaEnt.tags) return;
  { int rTag = diario_definir_tags(0, S.folhaEnt.id, S.folhaEnt.temporada,
                          S.folhaEnt.episodio, S.folhaEnt.quando, novas);
  if (rTag == 2) { avisarPendenteFolha(); return; }
  if (rTag == 1) {
    S.folhaEnt.tags = (unsigned short)novas;
    recarregar(1);
    sincronizarFolhaEntrada();
  } else {
    avisarRecusaFolha(0);
  } }
}

static int podeMudarDataMais(const DiarioEntrada *e) {
  return e && e->quando > 0 && e->quando + 86400LL <= agoraParede();
}

static void mudarDataEntrada(int deltaDias) {
  long long novo = S.folhaEnt.quando + (long long)deltaDias * 86400LL;
  int aNovo, mNovo, i;
  if (deltaDias > 0 && !podeMudarDataMais(&S.folhaEnt)) return;
  if (novo <= 0) return;
  { int rData = diario_definir_data(0, S.folhaEnt.id, S.folhaEnt.temporada,
                           S.folhaEnt.episodio, S.folhaEnt.quando, novo);
  if (rData == 2) { avisarPendenteFolha(); return; }
  if (!rData) {
    avisarRecusaFolha(0);
    return;
  } }
  S.folhaEnt.quando = novo;
  S.folhaEnt.flags &= (unsigned short)~DIARIO_F_DATA_APROX;
  dataDeEpoch(novo, &aNovo, &mNovo, NULL);
  if (aNovo > 0 && mNovo >= 1 && mNovo <= 12) { S.ano = aNovo; S.mes = mNovo; }
  recarregar(0);
  for (i = 0; i < S.nItens; i++) {
    if (mesmoRegistro(&S.itens[i], &S.folhaEnt)) {
      S.muralSel = i;
      S.pagina = i / MURAL_PAG;
      S.folhaEnt = S.itens[i];
      break;
    }
  }
}

static void limparSonoEntrada(void) {
  unsigned mask = DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL;
  { int rSono = diario_definir_flags(0, S.folhaEnt.id, S.folhaEnt.temporada,
                            S.folhaEnt.episodio, S.folhaEnt.quando, 0u, mask);
  if (rSono == 2) { avisarPendenteFolha(); return; }
  if (!rSono) {
    avisarRecusaFolha(0);
    return;
  } }
  recarregar(1);
  if (S.filtro == DF_SONO) { fecharFolha(); return; }
  sincronizarFolhaEntrada();
  ListaAcoes la;
  montarAcoesFolha(&S.folhaEnt, &la);
  S.acaoLinha = 0;
  (void)la;
}

static void apagarEntradaDiario(void) {
  int prevSel = S.muralSel;
  if (!diario_apagar(0, S.folhaEnt.id, S.folhaEnt.temporada,
                      S.folhaEnt.episodio, S.folhaEnt.quando)) {
    avisarRecusaFolha(1);
    return;
  }
  recarregar(0);
  fecharFolha();
  if (S.nItens <= 0) {
    S.muralSel = 0;
    S.pagina = 0;
    if (diario_n(0) <= 0) {
      // D-05: Diario totalmente vazio (sem CTA) -> foco no seletor de mes
      S.zona = Z_CAB;
      S.focoIdx = CAB_MES_ANT;
    } else {
      // D-06 (filtro vazio neste mes -> "Ver tudo") ou D-07 (mes vazio -> "Mes anterior")
      S.zona = Z_MURAL;
      S.focoIdx = 0;
    }
  } else {
    // Preserva a vizinha: a direita (mesmo indice) ou a esquerda (prevSel - 1 se era a ultima).
    int novoSel = prevSel < 0 ? 0 : (prevSel >= S.nItens ? S.nItens - 1 : prevSel);
    S.muralSel = S.edVis = novoSel;
    S.pagina = S.pagVis = novoSel / MURAL_PAG;
    S.zona = Z_MURAL;
    S.focoIdx = novoSel % MURAL_PAG;
  }
}

// --- Superficie Vidro / Solido e Botoes ------------------------------------
static void desenharSuperficie(GfxRect r, float raioPx, int modal, float a) {
  plrui_material(r, raioPx, modal, a);
}

// Superficie de repouso que cede ao acento, e a mesma linha nas duas tintas.
static void fundoFoco(GfxRect r, unsigned repouso, float f, float a) {
  if (f < 0.995f) corTok(r, 0.5f, repouso, a * (1.0f - f));
  if (f > 0.005f) plrui_pilula_foco(r, a * f);
}
static uint32_t tintaSobreFoco(void) { return ajustes_tinta_foco() < 128 ? NV_C_OSK_FOCUS_INK : NV_C_ACCENT_INK; }
static void escreverFoco(TxtEstilo e, const char *s, uint32_t repouso, float f, float x, float y, float w, float a) {
  if (f < 0.995f) escreverTokBruta(e, s, repouso, x, y, w, a * (1.0f - f));
  if (f > 0.005f) escreverTokBruta(e, s, tintaSobreFoco(), x, y, w, a * f);
}
static void desenharChip(GfxRect r, const char *rot, const char *ico,
                         float f, float ajuste, float af) {
  fundoFoco(r, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, f, af);
  float ink = anim_mistura(243.0f, f > 0.0f ? (float)ajustes_tinta_foco() : 243.0f, f) / 255.0f;
  float cx = r.x + DU_CHIP_PAD + ajuste;
  if (ico && ico[0]) {
    gfx_icone((GfxRect){ cx, r.y + (r.h - DU_CHIP_ICON) * .5f, DU_CHIP_ICON, DU_CHIP_ICON }, ico, ink, ink, ink, af);
    cx += DU_CHIP_ICON + DU_CHIP_GAP;
  }
  escreverFoco(papelBodyL(), rot, NV_C_GLASS_FG, f, cx, r.y + (r.h - NV_R_PANEL) * .5f, r.w - (cx - r.x) - 16.0f, af);
}

static float largChip(const char *rot, const char *ico) {
  float w = DU_CHIP_PAD + NV_R_PANEL_LG + (float)txt_largura_familia(papelBodyL(), rot, txt_fonte_interface());
  if (ico && ico[0]) w += DU_CHIP_ICON + DU_CHIP_GAP;
  return w < 110.0f ? 110.0f : w;
}

// --- Desenho: Principal (D-01, D-02, D-04, D-05, D-06, D-07) ----------------
static void ptrCab(int z, int idx) {
  (void)z;
  if (S.folha != FOLHA_NADA) return;
  if (idx == CAB_MES_ANT) { S.zona = Z_CAB; S.focoIdx = CAB_MES_ANT; trocarMes(-1); }
  else if (idx == CAB_MES_PROX) { S.zona = Z_CAB; S.focoIdx = CAB_MES_ANT; trocarMes(1); }
  else if (idx == CAB_COFRE) { S.zona = Z_CAB; S.focoIdx = CAB_COFRE; abrirFolha(FOLHA_SYNC); }
}

static void ptrRitmo(int a, int b) { (void)a; (void)b; S.zona = Z_RITMO; abrirFolha(FOLHA_DIAS); }
static void ptrFiltro(int z, int f) { (void)z; S.zona = Z_FILTROS; S.focoIdx = f; selecionarFiltro(f); }
static void ptrMural(int z, int slot) {
  int np = itensNaPagina(S.nItens, S.pagina);
  (void)z;
  if (!f07_dip_origem_ativa(&S.pgDip) && slot >= 0 && slot < np) {
    S.zona = Z_MURAL;
    S.focoIdx = slot;
    S.muralSel = S.pagina * MURAL_PAG + slot;
  }
}
static void ptrAcao(int z, int id) {
  const DiarioEntrada *e = entradaFoco();
  (void)z;
  if (!e || f07_dip_origem_ativa(&S.pgDip)) return;
  S.zona = Z_ACOES;
  S.focoIdx = id;
  if (id == 0) abrirFolha(FOLHA_NOTA);
  else if (id == 1) abrirFolha(FOLHA_ACOES);
  else if (id == 2) pedirDetalhes(e);
}
static void ptrPag(int z, int dir) { (void)z; trocarPagina(dir ? 1 : -1, 1); }
static void ptrVazio(int z, int b) {
  (void)z; (void)b;
  if (S.filtro != DF_TUDO) selecionarFiltro(DF_TUDO);
  else trocarMes(-1);
}
static void ptrFecharFolha(int a, int b) { (void)a; (void)b; fecharFolha(); }

static void consultarSync(DiarioNuvemStatus *st, char *coS, size_t coN,
                          char *trS, size_t trN, char *siS, size_t siN,
                          int *coErr, int *trErr, int *siErr,
                          int *semConn, int *semConta) {
  memset(st, 0, sizeof *st);
  diarionuvem_status(st);
  *coErr = *trErr = *siErr = 0;

#ifdef NV_DIARIOUI_TEST
  if (S.syncSimAtivo) {
    int tot = diario_n(0);
    st->disponivel = S.syncSimDisp;
    st->ligado = S.syncSimLigado;
    st->sincronizando = S.syncSimCofreSync;
    st->erro = S.syncSimCofreErr;
    st->pendentes = S.syncSimPend;
    if (!st->disponivel) snprintf(coS, coN, "%s", i18n("Indisponível · precisa de conta Nuvio"));
    else if (!st->ligado) {
      snprintf(coS, coN, "%s", i18n("Desligado · o Diário fica só nesta TV"));
    } else if (st->erro) {
      *coErr = 1;
      if (st->pendentes > 0) snprintf(coS, coN, i18n("Erro · %d pendentes"), st->pendentes);
      else snprintf(coS, coN, "%s", i18n("Erro"));
    } else if (st->sincronizando) {
      if (st->pendentes > 0) snprintf(coS, coN, i18n("Sincronizando… · %d pendentes"), st->pendentes);
      else snprintf(coS, coN, "%s", i18n("Sincronizando…"));
    } else {
      snprintf(coS, coN, i18n("Em dia · %d registros na sua conta"), tot);
    }
    snprintf(trS, trN, "%s", S.syncSimTraktMsg[0] ? S.syncSimTraktMsg : i18n("Desconectado"));
    *trErr = S.syncSimTraktErr;
    snprintf(siS, siN, "%s", S.syncSimSimklMsg[0] ? S.syncSimSimklMsg : i18n("Desconectado"));
    *siErr = S.syncSimSimklErr;
    int sc = (!st->disponivel && !S.syncSimTraktAtivo && !S.syncSimSimklAtivo);
    int sn = ((!st->disponivel || !st->ligado) && !S.syncSimTraktAtivo && !S.syncSimSimklAtivo);
    if (semConta) *semConta = sc;
    if (semConn) *semConn = sn;
    return;
  }
#endif

  if (!st->disponivel) {
    snprintf(coS, coN, "%s", i18n("Indisponível · precisa de conta Nuvio"));
  } else if (!st->ligado) {
    snprintf(coS, coN, "%s", i18n("Desligado · o Diário fica só nesta TV"));
  } else if (st->erro) {
    *coErr = 1;
    if (st->pendentes > 0) snprintf(coS, coN, i18n("Erro · %d pendentes"), st->pendentes);
    else snprintf(coS, coN, "%s", i18n("Erro"));
  } else if (st->sincronizando) {
    if (st->pendentes > 0) snprintf(coS, coN, i18n("Sincronizando… · %d pendentes"), st->pendentes);
    else snprintf(coS, coN, "%s", i18n("Sincronizando…"));
  } else {
    snprintf(coS, coN, i18n("Em dia · %d registros na sua conta"), diario_n(0));
  }

  if (trakt_ativo()) {
    if (trakt_recusada() || trakt_sessao_e_morta()) {
      *trErr = 1;
      snprintf(trS, trN, "%s", i18n("Erro · sua sessão do Trakt expirou"));
    } else {
      const char *status = i18n("Conectado");
#ifndef __EMSCRIPTEN__
      char vinculo[DIARIO_PROV_VINCULO_TAM];
      if (!trakt_nota_vinculo(perfis_ativo(), vinculo))
        status = i18n("Para enviar novas notas, reconecte em Ajustes");
#endif
      snprintf(trS, trN, "%s", status);
    }
  } else if (trakt_aguardando()) snprintf(trS, trN, "%s", i18n("Sincronizando…"));
  else snprintf(trS, trN, "%s", i18n("Desconectado"));

  if (simkl_ativo()) {
    const char *status = i18n("Conectado");
#ifndef __EMSCRIPTEN__
    char vinculo[DIARIO_PROV_VINCULO_TAM];
    if (!simkl_nota_vinculo(perfis_ativo(), vinculo))
      status = i18n("Para enviar novas notas, reconecte em Ajustes");
#endif
    snprintf(siS, siN, "%s", status);
  } else if (simkl_aguardando()) snprintf(siS, siN, "%s", i18n("Sincronizando…"));
  else snprintf(siS, siN, "%s", i18n("Desconectado"));

  if (semConta) *semConta = (!st->disponivel && !trakt_ativo() && !simkl_ativo());
  if (semConn) *semConn = ((!st->disponivel || !st->ligado) && !trakt_ativo() && !simkl_ativo());
}

// G08: ha uma fonte ligada, mas a TV esta sem rede. A folha vira uma pergunta
// curta. Sem fonte ligada a rede nao muda nada: D-11 (Entrar) continua valendo,
// e a conta com o Cofre desligado mantem a folha com o interruptor.
static int syncSemRede(int semConn) {
#ifdef NV_DIARIOUI_TEST
  if (S.syncSimAtivo) return S.syncSimOffline && !semConn;
#endif
  return !semConn && rede_saude_offline();
}
static int syncFolhaSemRede(void) {
  DiarioNuvemStatus st;
  char coS[128], trS[96], siS[96];
  int coErr, trErr, siErr, semConn, semConta;
  consultarSync(&st, coS, sizeof coS, trS, sizeof trS, siS, sizeof siS,
                &coErr, &trErr, &siErr, &semConn, &semConta);
  return syncSemRede(semConn);
}

static int syncDisponivel(void) {
  DiarioNuvemStatus st;
  char coS[128], trS[96], siS[96];
  int coErr, trErr, siErr, semConn, semConta;
  consultarSync(&st, coS, sizeof coS, trS, sizeof trS, siS, sizeof siS,
                &coErr, &trErr, &siErr, &semConn, &semConta);
  return !semConta && !semConn && !st.sincronizando;
}

static void desenharCabecalho(float a, int ptr, int titulo) {
  char per[64], coS[128], trS[128], siS[128];
  DiarioNuvemStatus st;
  int coErr, trErr, siErr, semConn, emMes, emCofre, noLim;
  float hr, hg, hb, ha;
  tokRgba(NV_C_GLASS_FG, &hr, &hg, &hb, &ha);

  if (titulo) escreverTok(papelDisplay(), i18n("Diário"), NV_C_GLASS_FG, DU_INSET_X, DU_HDR_Y, 180.0f, a);

  // Seletor de mes (diario:mes, y108, h48)
  idioma_mes_ano(ajustes_idioma(), i18n(MESES[S.mes - 1]), S.ano, per, sizeof per);
  emMes = (focoNaZona(Z_CAB) && (S.focoIdx == CAB_MES_ANT || S.focoIdx == CAB_MES_PROX));
  noLim = noMesAtual();
  {
    int pw = txt_largura_familia(papelBodyL(), per, txt_fonte_interface());
    float mw = 48.0f + (float)pw + 48.0f;
    GfxRect mr = { DU_MES_X, DU_MES_Y, mw, 48.0f };
    GfxTransforma t = duIni(mr, S.focoA, DU_FOCO_MES, emFocoId(DU_FOCO_MES), duMax(mw, 12.f));
    {
      float fv = focoValor(DU_FOCO_MES);
      if (fv > 0.02f) {
        corTok(mr, 0.5f, ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS, a * fv);
        if (ajustes_vidro()) gfx_anel(mr, 0.5f, 1.0f, 1, 1, 1, 0.13f * a * fv);
      }
    }
    gfx_icone((GfxRect){ mr.x + 12.0f, mr.y + 12.0f, 24.0f, 24.0f }, "pl_chevron-left",
              hr, hg, hb, (emMes ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_88)) * a);
    escreverTokBruta(papelBodyL(), per, emMes ? NV_C_GLASS_FG : NV_C_GLASS_FG_88,
                     mr.x + 48.0f, mr.y + 10.0f, (float)pw + 8.0f, a);
    gfx_icone((GfxRect){ mr.x + mw - 36.0f, mr.y + 12.0f, 24.0f, 24.0f }, "pl_chevron-right",
              hr, hg, hb,
              (noLim ? GFX_TOK_A(NV_C_GLASS_FG_45) : emMes ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_88)) * a);
    gfx_transforma_por(t);
    if (ptr) {
      ponteiro_alvo(mr.x, mr.y, mr.w * 0.5f, mr.h, NULL, ptrCab, Z_CAB, CAB_MES_ANT);
      if (!noLim) ponteiro_alvo(mr.x + mr.w * 0.5f, mr.y, mr.w * 0.5f, mr.h, NULL, ptrCab, Z_CAB, CAB_MES_PROX);
    }
  }

  // Pílula Cofre (diario:cofre) abaixo do relógio.
  consultarSync(&st, coS, sizeof coS, trS, sizeof trS, siS, sizeof siS,
                &coErr, &trErr, &siErr, &semConn, NULL);
  emCofre = (S.zona == Z_CAB && S.focoIdx == CAB_COFRE);
  {
    const char *stLbl = st.disponivel ? (!st.ligado ? i18n("Desligado") : (st.erro ? i18n("Erro") : i18n("Em dia")))
                                      : i18n("Desconectado");
    uint32_t stCor = st.disponivel ? (!st.ligado ? NV_C_GLASS_FG_45 : (st.erro ? NV_C_STATUS_RED : NV_C_STATUS_GREEN))
                                   : NV_C_GLASS_FG_45;
    const char *cofLbl = i18n("Cofre");
    int cw1 = txt_largura_familia(papelBodyL(), cofLbl, txt_fonte_interface());
    int cw2 = txt_largura_familia(papelCap(), stLbl, txt_fonte_interface());
    float pw = DU_CHIP_H + (float)cw1 + NV_R_COMPACT + (float)cw2 + NV_R_PANEL_LG;
    float px = DU_PAGE_X + DU_PAGE_W - 2 * NV_R_TILE - pw;
    GfxRect cr = { px, DU_COFRE_Y, pw, 56.0f };
    GfxTransforma t = duIni(cr, S.focoA, DU_FOCO_COFRE, emFocoId(DU_FOCO_COFRE), duMax(pw, 12.f));
    { float fv = focoValor(DU_FOCO_COFRE);
      if (fv < 0.98f) corTok(cr, 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG : NV_C_SOLID_SEG, a);
      if (fv > 0.02f) plrui_linha_foco(cr, 28.0f, a * fv); }
    (void)emCofre;
    gfx_icone((GfxRect){ cr.x + NV_R_CONTAINER, cr.y + NV_R_CARD, DU_CHIP_ICON, DU_CHIP_ICON },
              st.disponivel && st.ligado && !st.erro ? "aj_cloud-check" : "aj_cloud",
              hr, hg, hb, 0.85f * a);
    escreverTokBruta(papelBodyL(), cofLbl, NV_C_GLASS_FG, cr.x + DU_CHIP_H, cr.y + 14.f, (float)cw1 + 8.0f, a);
    escreverTokBruta(papelCap(), stLbl, stCor, cr.x + DU_CHIP_H + (float)cw1 + NV_R_COMPACT, cr.y + 19.0f, (float)cw2 + 8.0f, a);
    gfx_transforma_por(t);
    if (ptr) ponteiro_alvo(cr.x, cr.y, cr.w, cr.h, NULL, ptrCab, Z_CAB, CAB_COFRE);
  }
}

static void desenharRitmoTopo(float a, int ptr) {
  int nD = S.nDiasMes > 0 ? S.nDiasMes : 30;
  float x = DU_RITMO_X, y = DU_RITMO_Y;
  float w = 1760.0f;
  float h = 108.0f;
  int em = (S.zona == Z_RITMO);
  char tit[128];
  float ar, ag, ab;
  acento(&ar, &ag, &ab);

  (void)em;
  // Faixa larga nao cresce: acende e afunda no OK.
  GfxTransforma t = duIni((GfxRect){ x, y, w, h }, S.focoA, DU_FOCO_RITMO, emFocoId(DU_FOCO_RITMO), 1.f);
  if (focoValor(DU_FOCO_RITMO) > 0.02f)
    plrui_linha_foco((GfxRect){ x, y, w, h }, 20.0f, a * focoValor(DU_FOCO_RITMO));

  if (S.temDataAprox) {
    snprintf(tit, sizeof tit, i18n("Ritmo de %s · datas aproximadas ficam fora do ritmo"),
             i18n(MESES[S.mes - 1]));
  } else {
    snprintf(tit, sizeof tit, i18n("Ritmo de %s"), i18n(MESES[S.mes - 1]));
  }
  escreverTokBruta(papelCap(), tit, NV_C_GLASS_FG_66, x + 16.0f, y + NV_R_CARD, w - 32.0f, a);

  {
    float gx = x + 16.0f;
    float gw = w - 32.0f;
    float gap = DU_RITMO_GAP;
    float cw = fminf(DU_RITMO_CEL, (gw - gap * (nD - 1)) / nD);
    float ch = DU_RITMO_CEL;
    float cy = y + DU_RITMO_LINHA;
    for (int d = 0; d < nD; d++) {
      GfxRect sq = { gx + (float)d * (cw + gap), cy, cw, ch };
      unsigned v = (d < PERFIL_MAX_DIAS) ? S.ritmoDias[d] : 0;
      if (v == 0) {
        corTok(sq, NV_R_COMPACT / ch, ajustes_vidro() ? NV_C_GLASS_SEG : NV_C_SOLID_SEG, a);
      } else {
        float op = v >= 3 ? .80f : v == 2 ? .50f : .20f;
        gfx_cor(sq, NV_R_COMPACT / ch, ar, ag, ab, op * a);
      }
      if (d + 1 == S.diaHoje) {
        corTok((GfxRect){ sq.x + cw * 0.5f - 4.0f, cy + ch + 6.0f, 8.0f, 8.0f },
               0.5f, NV_C_GLASS_FG, a);
      }
    }
  }
  gfx_transforma_por(t);
  if (ptr) ponteiro_alvo(x, y, w, h, NULL, ptrRitmo, 0, 0);
}

static void desenharFiltros(float a, int ptr) {
  float x = DU_FILT_X, y = DU_FILT_Y;
  for (int f = 0; f < DF_N; f++) {
    char num[16];
    const char *rot = i18n(FILTRO_ROT[f]);
    int rw = txt_largura_familia(papelBodyL(), rot, txt_fonte_interface());
    snprintf(num, sizeof num, "%d", S.nFiltro[f]);
    int nw = txt_largura_familia(papelCap(), num, txt_fonte_interface());
    float pw = 2 * NV_R_CONTAINER + (float)rw + DU_CHIP_GAP + (float)nw;
    GfxRect pr = { x, y, pw, DU_CHIP_H };
    int ativo = (S.filtro == f);

    float fv = focoValor(DU_FOCO_FILTRO + f);
    GfxTransforma t = duIni(pr, S.focoA, DU_FOCO_FILTRO + f, emFocoId(DU_FOCO_FILTRO + f), duMax(pw, 10.f));
    if (ativo && fv < 0.98f) {
      corTok(pr, 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a * (1.0f - fv));
    }
    if (fv > 0.02f) plrui_pilula_foco(pr, a * fv);
    escreverFoco(papelBodyL(), rot, ativo ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, fv, pr.x + 22.0f, pr.y + 14.f, (float)rw + 8.0f, a);
    escreverFoco(papelCap(), num, NV_C_GLASS_FG_66, fv, pr.x + 22.0f + (float)rw + 10.0f, pr.y + 18.f, (float)nw + 8.0f, a);
    gfx_transforma_por(t);
    if (ptr) ponteiro_alvo(pr.x, pr.y, pr.w, pr.h, NULL, ptrFiltro, Z_FILTROS, f);
    x += pw + 10.0f;
  }
}

static void formatarMetaCartao(const DiarioEntrada *e, char *dst, size_t tam) {
  char dat[40] = "", nota[32] = "", extra[48] = "", tempo[24] = "";
  int ano, mes, dia;
  if (!e || !dst || !tam) return;
  dataDeEpoch(e->quando, &ano, &mes, &dia);
  if (e->flags & DIARIO_F_DATA_APROX) snprintf(dat, sizeof dat, "%s", i18n("data aprox."));
  else idioma_data_curta(ajustes_idioma(), dia, idioma_mes_curto(ajustes_idioma(), mes - 1), 0, dat, sizeof dat);
  if (e->nota10 > 0) snprintf(nota, sizeof nota, i18n("nota %d"), e->nota10);
  if (e->flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)) snprintf(extra, sizeof extra, "%s", i18n("sono"));
  else if (e->flags & DIARIO_F_CORACAO) snprintf(extra, sizeof extra, "%s", i18n("coração"));
  else if (e->flags & DIARIO_F_JUNTOS) snprintf(extra, sizeof extra, "%s", i18n("Juntos"));
  if (!nota[0] && !extra[0] && (e->durSeg > 0 || e->seg > 0)) {
    int mins = (e->seg > 0 ? e->seg : e->durSeg) / 60;
    if (mins > 0) formatarDuracaoCol(mins, tempo, sizeof tempo);
  }
  if (e->tipo == DIARIO_SERIE && (e->temporada > 0 || e->episodio > 0)) {
    snprintf(dst, tam, "S%d · E%d · %s · %s · %s · %s",
             e->temporada, e->episodio, dat, nota, extra, tempo);
  } else {
    snprintf(dst, tam, "%s · %s · %s · %s", dat, nota, extra, tempo);
  }
  plrui_limpar_sep(dst);
}

// A reserva pertence à origem real neste quadro. Não há outro alvo de
// ponteiro, nem desenho se a tela, o titular ou o foco tiverem mudado.
static int focoAcoesNaTrava(void) {
  return S.aberto && S.folhaVisivel == FOLHA_NADA && S.ultPerfil == perfis_ativo() &&
         S.ultDono == diario_dono_geracao() && focoNaZona(Z_ACOES) &&
         S.focoIdx == 1 && travaui_foco_origem();
}

void diarioui_desenhar_foco_trava(void) {
  if (!S.focoTravaPendente) return;
  S.focoTravaPendente = 0;
  if (S.focoTravaQuadro != gfx_quadro_n || !focoAcoesNaTrava()) return;

  GfxRect r = S.focoTravaRect;
  float blur = NV_TXT_LABEL_SIZE, dy = NV_SP_BUTTONS * .5f;
  gfx_rect((GfxRect){ r.x - blur, r.y + dy - blur, r.w + 2 * blur, r.h + 2 * blur },
           0, GFX_SOMBRA, 1.f, 0, 0, .5f, 0, 0, 0, .36f);
  corTok(r, .5f, NV_C_HOME21_C_F4F5F7FF, 1.f);
  TxtLinha rot = txt_linha_corta_bruta(TXT_VOD_22B, i18n("Ações"),
                                       GFX_TOK_BYTES(NV_C_GLASS_BG), 255,
                                       r.w - DU_CHIP_ICON - DU_CHIP_GAP - 2 * NV_R_COMPACT);
  float x = r.x + (r.w - DU_CHIP_ICON - DU_CHIP_GAP - rot.w) * .5f;
  gfx_icone((GfxRect){ x, r.y + (r.h - DU_CHIP_ICON) * .5f, DU_CHIP_ICON, DU_CHIP_ICON },
            "aj_ellipsis", GFX_TOK_RGB(NV_C_GLASS_BG), 1.f);
  txt_desenhar_alpha(rot, x + DU_CHIP_ICON + DU_CHIP_GAP, r.y + (r.h - rot.h) * .5f, 1.f);
}

static void editorialArteUma(GfxRect ar, const char *post, float a) {
  GLuint tex = post[0] ? tex_obter_larg(post, ar.w) : 0;
  float k = arte_chega(post, tex != 0, SDL_GetTicks());
  if (a <= 0.002f) return;
  if (k < 1.0f) desenharSuperficie(ar, 20.0f, 0, a);
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(post);
    gfx_rect(ar, tex, GFX_VITRINE, 0.0f, 0.35f, 0.0f, 20.0f / ar.h, 0.0f, 0.0f, 0.0f, a * k);
    gfx_tex_aspect_atual = 0;
  }
}
// So o texto apaga na troca de registro. A arte antiga fica ate a nova estar pronta, e
// a nova sobe por cima dela: o quadro grande nunca passa por vazio.
#define DU_ED_ARTE_MS   180.0f
#define DU_ED_ESPERA_MS 500.0f
static void desenharEditorialArte(GfxRect ar, const char *visivel, float a) {
  static char antes[512], agora[512];
  static float ms, espera;
  static unsigned quadro;
  const DiarioEntrada *alvo = S.muralSel >= 0 && S.muralSel < S.nItens ? &S.itens[S.muralSel] : NULL;
  char tit[160], quer[512] = "";
  float dt = anim_dt_quadro * 1000.0f;
  if (alvo) nomeParaUi(alvo, tit, sizeof tit, quer, sizeof quer);
  else snprintf(quer, sizeof quer, "%s", visivel);
  if (dt <= 0.0f || anim_quadro_id - quadro > 12u) {
    snprintf(agora, sizeof agora, "%s", quer);
    ms = DU_ED_ARTE_MS;
  } else if (strcmp(quer, agora)) {
    espera += dt;
    if ((quer[0] && tex_obter_larg(quer, ar.w)) || espera >= DU_ED_ESPERA_MS) {
      memcpy(antes, agora, sizeof antes);
      snprintf(agora, sizeof agora, "%s", quer);
      ms = espera = 0.0f;
    }
  } else espera = 0.0f;
  quadro = anim_quadro_id;
  ms += dt;
  float k = anim_clamp(ms / DU_ED_ARTE_MS, 0.0f, 1.0f);
  k = 1.0f - (1.0f - k) * (1.0f - k);
  if (k < 1.0f) editorialArteUma(ar, antes, a);
  editorialArteUma(ar, agora, a * k);
}

// D-01 Pose B: Editorial com linha de tags reservada -> botoes em y = 836 sempre!
static void desenharEditorial(float a, int ptr, int paginaAtiva) {
  const DiarioEntrada *e = entradaVisual();
  float aEd = a * t10Alfa(1);                 // so a regiao que troca recebe alfa (botoes parados)
  char tit[160] = "", post[512] = "", meta[160] = "";
  float x = DU_EDIT_X, y = DU_EDIT_Y, w = DU_EDIT_W;
  if (!e) return;

  nomeParaUi(e, tit, sizeof tit, post, sizeof post);
  desenharEditorialArte((GfxRect){ x, y, w, w * 9.0f / 16.0f }, post, S.edDip.ativo ? a : aEd);

  escreverTokBruta(papelTitle(), tit, NV_C_GLASS_FG, x, y + 330.f, w, aEd);
  formatarMetaCartao(e, meta, sizeof meta);
  escreverTokBruta(papelCap(), meta, NV_C_GLASS_FG_66, x, y + 368.f, w, aEd);

  // A linha de tags permanece reservada mesmo vazia (pose B).
  {
    float tx = x, ty = y + 404.f;
    int mostradas = 0;
    for (int t = 0; t < DIARIO_TAG_N && mostradas < 3; t++) {
      if (!(e->tags & (1u << t))) continue;
      const char *tRot = i18n(TAG_ROT[t]);
      float tw = 24.0f + (float)txt_largura_familia(papelMin(), tRot, txt_fonte_interface());
      GfxRect tr = { tx, ty, tw, NV_R_PANEL_LG };
      corTok(tr, NV_R_BADGE / tr.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, aEd);
      escreverTokBruta(papelMin(), tRot, NV_C_GLASS_FG_88, tr.x + 12.0f, tr.y + 8.0f, tw - 12.0f, aEd);
      tx += tw + 8.0f;
      mostradas++;
    }
  }

  // 3 Botoes sempre em y = DU_ACT_Y (836)
  {
    const char *rot[3] = { i18n("Nota"), i18n("Ações"), i18n("Detalhes") };
    const char *ico[3] = { "aj_star", "aj_ellipsis", "aj_info" };
    const float minW[3] = { DU_NOTA_MIN, DU_ACOES_MIN, 0.f };
    // O centro da linha de T-04 fica 8 px abaixo da pose B. Desloque os
    // três controles juntos, sem degrau ao abrir, reverter ou fechar.
    float progresso = paginaAtiva ? travaui_progresso_espera() : 0.f;
    float dy = DU_T04_Y - DU_ACT_Y + (DU_T04_H - DU_CHIP_H) * .5f;
    float by = DU_ACT_Y + dy * fminf(1.f, progresso / DU_T04_RAMPA);
    float bx = x;
    for (int i = 0; i < 3; i++) {
      float natural = largChip(rot[i], ico[i]);
      float bw = fminf((w - 2 * NV_R_COMPACT) / 3, fmaxf(minW[i], natural));
      GfxRect br = { bx, by, bw, DU_CHIP_H };
      int em = focoNaZona(Z_ACOES) && S.focoIdx == i;
      if (paginaAtiva && em && i == 1 && focoAcoesNaTrava()) {
        S.focoTravaPendente = 1;
        S.focoTravaQuadro = gfx_quadro_n;
        S.focoTravaRect = (GfxRect){ br.x, br.y + (br.h - DU_T04_H) * .5f, DU_T04_W, DU_T04_H };
      } else {
        GfxTransforma t = duIni(br, &S.acaoLinha, i, em, duMax(bw, NV_R_COMPACT));
        desenharChip(br, rot[i], ico[i], foco_vivo(&S.acaoLinha, i, em), fmaxf(0.f, bw - natural) * .5f, em ? a : aEd);
        gfx_transforma_por(t);
        if (ptr) ponteiro_alvo(br.x, br.y, br.w, br.h, NULL, ptrAcao, Z_ACOES, i);
      }
      bx += bw + NV_R_COMPACT;
    }
  }
}

static void desenharMural(float a, int ptr, int fadeT01) {
  int pagD = S.pagVis < paginasTotal(S.nItens) ? S.pagVis : S.pagina;   // pagina DESENHADA (T10)
  int np = itensNaPagina(S.nItens, pagD);
  int ini = pagD * MURAL_PAG;
  int totPag = paginasTotal(S.nItens);
  float aCel = t10Alfa(0);

  for (int slot = 0; slot < np; slot++) {
    const DiarioEntrada *e = &S.itens[ini + slot];
    int col = slot % MURAL_COLS, lin = slot / MURAL_COLS;
    float passo = DU_MUR_W / MURAL_COLS;
    GfxRect cell = { DU_MUR_X + col * passo, DU_MUR_Y + lin * (DU_SLOT_H + DU_SLOT_GY),
                     passo, DU_SLOT_H };
    float cx = cell.x + DU_SLOT_PAD, cy = cell.y + DU_SLOT_PAD;
    GfxRect artR = { cx, cy, DU_SLOT_W, DU_SLOT_ART_H };
    int selecionado = f07_dip_origem_ativa(&S.pgDip) ? S.pgOrigem % MURAL_PAG : S.focoIdx;
    int em = focoNaZona(Z_MURAL) && selecionado == slot;
    char tit[160] = "", post[512] = "", meta[128] = "";
    // A célula focada fica opaca dos dois lados de M, inclusive no quadro
    // em que a chave e a capa mudam com o restante da grade em alfa zero.
    float a0 = a;
    a = em ? a0 : a0 * aCel;
    // No fade reduzido o foco troca no KEYDOWN, antes de o conteúdo entrar.
    float fc = fadeT01 ? (float)em : foco_vivo(S.itens, slot, em);
    GfxTransforma t = duIni(cell, S.itens, slot, em, duMax(cell.w, DU_SLOT_PAD));
    if (fc > 0.005f) f07_hd_foco(cell, NV_R_CONTAINER, fc * (fadeT01 ? (float)S.aberto : em ? a0 : a));
    nomeParaUi(e, tit, sizeof tit, post, sizeof post);
    GLuint tex = post[0] ? tex_obter_larg(post, DU_SLOT_W) : 0;
    float k = arte_chega(post, tex != 0, SDL_GetTicks());
    if (k < 1.0f) desenharSuperficie(artR, 14.0f, 0, a);
    if (tex) {
      gfx_tex_aspect_atual = tex_aspecto(post);
      gfx_rect(artR, tex, GFX_VITRINE, 0.0f, 0.35f, 0.0f, 14.0f / artR.h, 0.0f, 0.0f, 0.0f, a * k);
      gfx_tex_aspect_atual = 0;
    }

    escreverTokBruta(papelBodyL(), tit, NV_C_GLASS_FG,
                     cx + 2.f, cy + DU_SLOT_ART_H + DU_SLOT_PAD, DU_SLOT_W - 4.f,
                     a * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_88), 1.0f, fc));
    formatarMetaCartao(e, meta, sizeof meta);
    escreverTokBruta(papelCap(), meta, NV_C_GLASS_FG_66,
                     cx + 2.f, cy + DU_SLOT_ART_H + DU_SLOT_PAD + NV_R_PANEL, DU_SLOT_W - 4.f, a);
    gfx_transforma_por(t);
    if (ptr) ponteiro_alvo(cell.x, cell.y, cell.w, cell.h, NULL, ptrMural, Z_MURAL, slot);
    a = a0;
  }

  // Paginacao < 1 de 6 >
  if (S.nItens > MURAL_PAG) {
    char pStr[48];
    snprintf(pStr, sizeof pStr, i18n("%d de %d"), pagD + 1, totPag);   // contador muda em M
    float px = DU_PAG_X;
    float hr, hg, hb, ha;
    tokRgba(NV_C_GLASS_FG, &hr, &hg, &hb, &ha);
    gfx_icone((GfxRect){ px, DU_PAG_Y, 20.0f, 20.0f }, "pl_chevron-left",
              hr, hg, hb, (pagD > 0 ? 0.85f : GFX_TOK_A(NV_C_GLASS_FG_45)) * a);
    float pw = escreverTokBruta(papelCap(), pStr, NV_C_GLASS_FG_66, px + 28.0f, DU_PAG_Y, 100.0f, a);
    gfx_icone((GfxRect){ px + 36.0f + pw, DU_PAG_Y, 20.0f, 20.0f }, "pl_chevron-right",
              hr, hg, hb, (pagD + 1 < totPag ? 0.85f : GFX_TOK_A(NV_C_GLASS_FG_45)) * a);
    if (ptr) {
      ponteiro_alvo(px - 8.0f, DU_PAG_Y - 8.0f, 52.0f, 36.0f, NULL, ptrPag, Z_PAG, 0);
      ponteiro_alvo(px + pw + 24.0f, DU_PAG_Y - 8.0f, 52.0f, 36.0f, NULL, ptrPag, Z_PAG, 1);
    }
  }
}

static void desenharVazio(float a, int ptr) {
  int totalDiario = diario_n(0);
  const char *ico = "aj_book-open";
  const char *tit = i18n("Seu Diário ainda está vazio");
  const char *sub = i18n("Filmes e episódios assistidos aparecem aqui automaticamente.");
  const char *btn = NULL;

  if (totalDiario <= 0) {
    // D-05: Diario totalmente vazio -> sem botao
    ico = "aj_book-open";
    tit = i18n("Seu Diário ainda está vazio");
    sub = i18n("Filmes e episódios assistidos aparecem aqui automaticamente.");
    btn = NULL;
  } else if (S.filtro != DF_TUDO && S.nFiltro[DF_TUDO] > 0) {
    // D-06: filtro vazio neste mes
    ico = "aj_funnel";
    tit = i18n("Nenhuma entrada neste filtro");
    sub = i18n("Experimente outro filtro ou veja todos os registros do mês.");
    btn = "Ver tudo";
  } else {
    // D-07: mes vazio (com historico no Diario)
    ico = "aj_calendar";
    tit = i18n("Nenhuma entrada neste mês");
    sub = i18n("Navegue para meses anteriores ou sincronize seu histórico.");
    btn = "Mês anterior";
  }

  float cx = NV_TELA_W * 0.5f;
  float cy = 536.0f;
  float hr, hg, hb, ha;
  tokRgba(NV_C_GLASS_FG_45, &hr, &hg, &hb, &ha);
  gfx_icone((GfxRect){ cx - 22.0f, cy - 66.0f, 44.0f, 44.0f }, ico, hr, hg, hb, ha * a);

  {
    int tw = txt_largura_familia(papelTitle(), tit, txt_fonte_interface());
    int sw = txt_largura_familia(papelBody(), sub, txt_fonte_interface());
    escreverTokBruta(papelTitle(), tit, NV_C_GLASS_FG, cx - (float)tw * 0.5f, cy, (float)tw + 16.0f, a);
    escreverTokBruta(papelBody(), sub, NV_C_GLASS_FG_45, cx - (float)sw * 0.5f, cy + 44.0f, (float)sw + 16.0f, a);
  }

  if (btn) {
    float bw = modal21_botao_largura(btn, NULL);
    GfxRect br = { cx - bw * 0.5f, cy + 96.0f, bw, MODAL21_BOTAO_H };
    int em = focoNaZona(Z_MURAL);
    modal21_botao(br, btn, NULL, em, MODAL21_BTN_NORMAL, a);
    if (ptr) ponteiro_alvo(br.x, br.y, br.w, br.h, NULL, ptrVazio, 0, 0);
  }
}

// --- Desenho das 4 Folhas (T1: 320/180/120 ms) -------------------------------
static void desenharFolhaDias(GfxRect sh, float a, int ptr) {
  float x = sh.x + 36.0f, y = sh.y + 36.0f, w = sh.w - 72.0f;
  char sub[64];
  escreverTok(papelTitle(), i18n("Dias ativos"), NV_C_GLASS_FG, x, y, w, a);
  if (S.nDiasFolha == 1) snprintf(sub, sizeof sub, i18n("1 dia em %s"), i18n(MESES[S.mes - 1]));
  else snprintf(sub, sizeof sub, i18n("%d dias em %s"), S.nDiasFolha, i18n(MESES[S.mes - 1]));
  escreverTokBruta(papelCap(), sub, NV_C_GLASS_FG_45, x, y + 38.0f, w, a);

  if (S.nDiasFolha <= 0) {
    // D-16: folha vazia sem alvo de foco; Back fecha
    float fr, fg, fb, fa;
    tokRgba(NV_C_GLASS_FG_45, &fr, &fg, &fb, &fa);
    gfx_icone((GfxRect){ x, y + 96.0f, 32.0f, 32.0f }, "aj_calendar", fr, fg, fb, fa * a);
    escreverTok(papelBody(), i18n("Nenhum dia com filme ou episódio registrado neste mês."),
                NV_C_GLASS_FG_66, x, y + 146.0f, w, a);
    return;
  }

  float ry = y + 86.0f;
  int vis = S.nDiasFolha < 6 ? S.nDiasFolha : 6;
  // Rolagem animada (mola de 2a ordem): linhas a partir da inteira de baixo, deslocadas
  // pela fracao; o recorte da lista esconde o que sai do viewport (6 linhas).
  float sa = S.diasScrollAnim < 0.0f ? 0.0f : S.diasScrollAnim;
  int base = (int)floorf(sa);
  float off = (sa - (float)base) * 86.0f;
  GfxRecorteAnt recLista = gfx_recorte_dentro(sh.x, ry - 4.0f, sh.w, (float)vis * 86.0f);
  for (int i = 0; i <= vis; i++) {
    int idx = base + i;
    if (idx < 0 || idx >= S.nDiasFolha) break;
    const PerfilDiaAtivo *dv = &S.diasFolha[idx];
    GfxRect lr = { x, ry + (float)i * 86.0f - off, w, 78.0f };
    float f = foco_vivo(S.diasFolha, idx, idx == S.diasSel);
    int wday = 0;
    char dCurta[32] = "", cabDia[64], durS[32];

    GfxTransforma t = duIni(lr, S.diasFolha, idx, idx == S.diasSel, 1.f);
    if (f > 0.005f) plrui_linha_foco(lr, 16.0f, a * f);
    diaSemanaEpoch(S.ano, S.mes, dv->dia, &wday);
    idioma_data_curta(ajustes_idioma(), dv->dia, idioma_mes_curto(ajustes_idioma(), dv->mes - 1),
                      0, dCurta, sizeof dCurta);
    snprintf(cabDia, sizeof cabDia, "%s · %s", dCurta, i18n(DIAS_SEM[wday]));
    formatarDuracaoCol(dv->totalMinutos, durS, sizeof durS);

    escreverTokBruta(papelBodyL(), cabDia, NV_C_GLASS_FG, lr.x + 18.0f, lr.y + 12.0f, lr.w - 150.0f,
                     a * anim_mistura(GFX_TOK_A(NV_C_GLASS_FG_88), 1.0f, f));
    escreverTokBruta(papelCap(), dv->resumo, NV_C_GLASS_FG_45,
                     lr.x + 18.0f, lr.y + 44.0f, lr.w - 150.0f, a);
    escreverDirTok(papelCap(), durS, NV_C_GLASS_FG_66,
                   lr.x + lr.w - 18.0f, lr.y + 26.0f, 120.0f, a);
    gfx_transforma_por(t);
  }
  gfx_recorte_voltar(recLista);
  (void)ptr;
}

static void clickNota(int val, int b) { (void)b; S.notaLinha = 0; S.notaCol = val; definirNotaEntrada(val); }
static void clickCoracao(int u, int b) { (void)u; (void)b; S.notaLinha = 1; alternarCoracaoEntrada(); }
static void clickTag(int t, int b) { (void)b; alternarTagEntrada(t); }

static void desenharFolhaNota(GfxRect sh, float a, int ptr) {
  float x = sh.x + 40.0f, y = sh.y + 40.0f, w = sh.w - 80.0f;
  char tit[160] = "", post[512] = "", sub[128] = "", epS[192] = "", durS[24] = "";
  char tagTit[48];
  int ano, mes, dia;
  float ar, ag, ab;
  acento(&ar, &ag, &ab);

  nomeParaUi(&S.folhaEnt, tit, sizeof tit, post, sizeof post);
  if (S.folhaEnt.tipo == DIARIO_SERIE && (S.folhaEnt.temporada || S.folhaEnt.episodio)) {
    snprintf(epS, sizeof epS, "%s · S%d · E%d", tit, S.folhaEnt.temporada, S.folhaEnt.episodio);
  } else snprintf(epS, sizeof epS, "%s", tit);
  dataDeEpoch(S.folhaEnt.quando, &ano, &mes, &dia);
  idioma_data_curta(ajustes_idioma(), dia, idioma_mes_curto(ajustes_idioma(), mes - 1), 0, sub, sizeof sub);
  if (S.folhaEnt.durSeg > 0 || S.folhaEnt.seg > 0) {
    formatarDuracaoCol((S.folhaEnt.seg > 0 ? S.folhaEnt.seg : S.folhaEnt.durSeg) / 60, durS, sizeof durS);
  }
  {
    char linSub[160];
    snprintf(linSub, sizeof linSub, "%s · %s", sub, durS);
    plrui_limpar_sep(linSub);
    escreverTokBruta(papelTitle(), epS, NV_C_GLASS_FG, x, y, w, a);
    escreverTokBruta(papelCap(), linSub, NV_C_GLASS_FG_45, x, y + 40.0f, w, a);
  }

  // Linha 0: Nota 0..10 (nota:<n>)
  y += 88.0f;
  escreverTok(papelBody(), i18n("Nota"), NV_C_GLASS_FG_66, x, y, 200.0f, a);
  y += 38.0f;
  for (int n = 0; n <= 10; n++) {
    float bx = x + (float)n * 82.0f;
    GfxRect cr = { bx, y, 72.0f, 72.0f };
    int em = (S.notaLinha == 0 && S.notaCol == n);
    int sel = (S.folhaEnt.nota10 == n && n > 0) || (n == 0 && S.folhaEnt.nota10 == 0 && em);
    char num[16];
    float f = foco_vivo(&S.notaCol, n, em);
    GfxTransforma t = duIni(cr, &S.notaCol, n, em, NV_MOTION_FOCUS_CIRCLE);
    corTok(cr, 0.5f, sel ? (ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON)
                         : ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1.0f - f));
    if (f > 0.005f) gfx_cor(cr, 0.5f, ar, ag, ab, a * f);
    snprintf(num, sizeof num, "%d", n);
    int nw = txt_largura_familia(papelBodyL(), num, txt_fonte_interface());
    escreverFoco(papelBodyL(), num, NV_C_GLASS_FG, f, cr.x + (cr.w - (float)nw) * 0.5f, cr.y + 22.0f, 40.0f, a);
    gfx_transforma_por(t);
    if (ptr) ponteiro_alvo(cr.x, cr.y, cr.w, cr.h, NULL, clickNota, n, 0);
  }

  // Linha 1: Coracao (nota:coracao)
  y += 98.0f;
  {
    int em = (S.notaLinha == 1);
    int on = (S.folhaEnt.flags & DIARIO_F_CORACAO) != 0;
    float fr, fg, fb, fa;
    tokRgba(NV_C_GLASS_FG_88, &fr, &fg, &fb, &fa);
    float f = foco_vivo(&S.notaCol, 100, em);
    GfxTransforma t = duIni((GfxRect){ x - 12.0f, y - 6.0f, 240.0f, 52.0f }, &S.notaCol, 100, em, NV_FOCUS_SCALE);
    if (f > 0.005f) plrui_linha_foco((GfxRect){ x - 12.0f, y - 6.0f, 240.0f, 52.0f }, 26.0f, a * f);
    gfx_icone((GfxRect){ x, y + 10.0f, 20.0f, 20.0f }, "aj_heart", fr, fg, fb, fa * a);
    float cw = escreverTok(papelBody(), i18n("Coração"), NV_C_GLASS_FG, x + 32.0f, y + 6.0f, 160.0f, a);
    GfxRect swR = { x + 48.0f + cw, y + 6.0f, 52.0f, 28.0f };
    float lig = foco_vivo(&S.notaCol, 101, on);   // o botao corre ate o outro lado
    corTok(swR, 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a * (1.0f - lig));
    gfx_cor(swR, 0.5f, ar, ag, ab, a * lig);
    corTok((GfxRect){ swR.x + 3.0f + 24.0f * lig, swR.y + 3.0f, 22.0f, 22.0f },
           0.5f, NV_C_ACCENT_INK, a);
    gfx_transforma_por(t);
    if (ptr) ponteiro_alvo(x, y, 240.0f, 44.0f, NULL, clickCoracao, 0, 0);
  }

  // Linhas 2..4: Tags 4x3 (nota:tag:<n>)
  y += 68.0f;
  snprintf(tagTit, sizeof tagTit, i18n("Tags %d de %d"), contarTags(S.folhaEnt.tags), TAG_LIMITE);
  escreverTokBruta(papelBody(), tagTit, NV_C_GLASS_FG_66, x, y, 300.0f, a);
  y += 40.0f;
  {
    float gw = (w - 36.0f) / (float)TAG_COLS;
    for (int t = 0; t < DIARIO_TAG_N; t++) {
      int r0 = t / TAG_COLS, c0 = t % TAG_COLS;
      GfxRect tr = { x + (float)c0 * (gw + 12.0f), y + (float)r0 * 64.0f, gw, 52.0f };
      int em = (S.notaLinha == 2 + r0 && S.notaCol == c0);
      int on = (S.folhaEnt.tags & (1u << t)) != 0;
      char rotBuf[64];
      if (on) snprintf(rotBuf, sizeof rotBuf, "✓ %s", i18n(TAG_ROT[t]));
      else snprintf(rotBuf, sizeof rotBuf, "%s", i18n(TAG_ROT[t]));

      float f = foco_vivo(&S.notaCol, 200 + t, em);
      GfxTransforma tr0 = duIni(tr, &S.notaCol, 200 + t, em, duMax(tr.w, 6.f));
      fundoFoco(tr, on ? (ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON)
                       : ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, f, a);
      int rw = txt_largura_familia(papelBody(), rotBuf, txt_fonte_interface());
      escreverFoco(papelBody(), rotBuf, NV_C_GLASS_FG, f,
                       tr.x + (tr.w - (float)rw) * 0.5f, tr.y + 13.0f, tr.w - 16.0f, a);
      gfx_transforma_por(tr0);
      if (ptr) ponteiro_alvo(tr.x, tr.y, tr.w, tr.h, NULL, clickTag, t, 0);
    }
  }
}

static void *lerContaEnvio(void *ctx) {
  EnvioContaJob *job = ctx;
  char conta[sizeof envioNota.conta] = "";
  int ok = job->destino == 0
    ? trakt_nota_conta(job->perfil, job->vinculo, conta, sizeof conta)
    : simkl_nota_conta(job->perfil, job->vinculo, conta, sizeof conta);
  pthread_mutex_lock(&envioTrava);
  if (envioNota.seq == job->seq) {
    if (ok) {
      snprintf(envioNota.conta, sizeof envioNota.conta, "%s", conta);
      envioNota.estado = 2;
    } else {
      envioNota.conta[0] = 0;
      envioNota.estado = 0;
    }
  }
  pthread_mutex_unlock(&envioTrava);
  memset(conta, 0, sizeof conta);
  memset(job, 0, sizeof *job);
  free(job);
  return NULL;
}

static void abrirEnvio(int destino) {
  pthread_t fio;
  char vinculo[DIARIO_PROV_VINCULO_TAM];
  if (!folhaEnvioAtual() || !vinculoEnvio(destino, S.folhaPerfil, vinculo)) return;
  EnvioContaJob *job = calloc(1, sizeof *job);
  if (!job) return;
  pthread_mutex_lock(&envioTrava);
  if (++envioNota.seq == 0) envioNota.seq = 1;
  unsigned seq = envioNota.seq;
  envioNota.estado = 1;
  envioNota.perfil = S.folhaPerfil;
  envioNota.destino = destino;
  envioNota.dono = S.folhaDono;
  envioNota.sessao = S.folhaSessao;
  envioNota.nota = S.folhaEnt;
  snprintf(envioNota.vinculo, sizeof envioNota.vinculo, "%s", vinculo);
  envioNota.conta[0] = 0;
  job->seq = seq;
  job->destino = destino;
  job->perfil = S.folhaPerfil;
  snprintf(job->vinculo, sizeof job->vinculo, "%s", vinculo);
  pthread_mutex_unlock(&envioTrava);
  S.envioAberto = 1;
  S.envioFoco = S.envioVisto = 0;
  if (pthread_create(&fio, NULL, lerContaEnvio, job) == 0) {
    pthread_detach(fio);
  } else {
    memset(job, 0, sizeof *job);
    free(job);
    pthread_mutex_lock(&envioTrava);
    if (envioNota.seq == seq) envioNota.estado = 0;
    pthread_mutex_unlock(&envioTrava);
  }
  ponteiro_ocultar();
}

static int envioContaValida(int destino, int perfil, unsigned dono,
                            NvPerfilSessao sessao, const char *vinculo) {
  char atual[DIARIO_PROV_VINCULO_TAM];
  return perfil == perfis_ativo() && nv_perfil_sessao_atual(sessao) &&
         dono == diario_dono_geracao() &&
         vinculoEnvio(destino, perfil, atual) &&
         !strcmp(atual, vinculo);
}

static void clickEnvio(int enviar, int b) {
  (void)b;
  if (!S.envioAberto) return;
  if (enviar) {
    int estado, destino, perfil;
    unsigned dono;
    NvPerfilSessao sessao;
    DiarioEntrada nota;
    char vinculo[DIARIO_PROV_VINCULO_TAM];
    pthread_mutex_lock(&envioTrava);
    estado = envioNota.estado;
    destino = envioNota.destino;
    perfil = envioNota.perfil;
    dono = envioNota.dono;
    sessao = envioNota.sessao;
    nota = envioNota.nota;
    snprintf(vinculo, sizeof vinculo, "%s", envioNota.vinculo);
    pthread_mutex_unlock(&envioTrava);
    if (!S.envioVisto || estado != 2 ||
        !envioContaValida(destino, perfil, dono, sessao, vinculo)) return;
    int r = diario_provedor_confirmar(destino, perfil, dono, &nota, vinculo);
    if (r == 1) {
      char msg[96];
      snprintf(msg, sizeof msg, "%s · %s", provedorEnvio(destino), i18n("Na fila"));
      ilha_avisar("diario:envio", ILHA_INFO, "aj_refresh-cw", msg, 3000u, 0);
    } else if (r == 2) {
      char msg[96];
      snprintf(msg, sizeof msg, "%s · %s", provedorEnvio(destino), i18n("Confirmado"));
      ilha_avisar("diario:envio", ILHA_OK, "aj_check", msg, 3000u, 0);
    } else {
      ilha_avisar("diario:envio", ILHA_ERRO, "aj_triangle-alert",
                  i18n("Não foi possível confirmar agora."), 6000u, 0);
    }
  }
  cancelarEnvio();
  ponteiro_ocultar();
}

static void desenharConfirmarEnvio(float x, float y, float w, float a, int ptr) {
  char texto[160], valor[96], contaBuf[sizeof envioNota.conta];
  char vinculo[DIARIO_PROV_VINCULO_TAM];
  int estado, destino, perfil, nota10;
  unsigned dono;
  NvPerfilSessao sessao;
  pthread_mutex_lock(&envioTrava);
  estado = envioNota.estado;
  destino = envioNota.destino;
  perfil = envioNota.perfil;
  dono = envioNota.dono;
  sessao = envioNota.sessao;
  nota10 = envioNota.nota.nota10;
  snprintf(vinculo, sizeof vinculo, "%s", envioNota.vinculo);
  snprintf(contaBuf, sizeof contaBuf, "%s", envioNota.conta);
  pthread_mutex_unlock(&envioTrava);

  int pronto = estado == 2 && envioContaValida(destino, perfil, dono, sessao, vinculo);
  if (pronto && txt_largura_familia(papelBodyL(), contaBuf, txt_fonte_interface()) > w)
    pronto = 0;  // Uma conta cortada nao serve para pedir consentimento.
  const char *conta = pronto ? contaBuf : estado == 1 ? i18n("Carregando…")
                                        : i18n("Não foi possível confirmar agora.");
  if (!pronto) S.envioFoco = 0;
  snprintf(texto, sizeof texto, "%s · %s", i18n("Conta"), provedorEnvio(destino));
  snprintf(valor, sizeof valor, "%s %d / 10", i18n("Nota"), nota10);
  escreverTokBruta(papelCap(), texto, NV_C_GLASS_FG_45, x, y, w, a);
  escreverTokBruta(papelBodyL(), conta, NV_C_GLASS_FG, x, y + 30.0f, w, a);
  escreverTokBruta(papelBody(), valor, NV_C_GLASS_FG, x, y + 74.0f, w, a);

  const char *cancelar = "Cancelar", *enviar = "Enviar";
  float wc = modal21_botao_largura(cancelar, NULL), we = modal21_botao_largura(enviar, NULL);
  GfxRect bc = { x, y + 144.0f, wc, MODAL21_BOTAO_H };
  GfxRect be = { x + wc + MODAL21_BOTAO_GAP, bc.y, we, bc.h };
  modal21_botao(bc, cancelar, NULL, S.envioFoco == 0 || !pronto, MODAL21_BTN_NORMAL, a);
  modal21_botao(be, enviar, NULL, S.envioFoco == 1 && pronto,
                pronto ? MODAL21_BTN_NORMAL : MODAL21_BTN_DESABILITADO, a);
  S.envioVisto = pronto && ptr;
  if (ptr) {
    ponteiro_alvo(bc.x, bc.y, bc.w, bc.h, NULL, clickEnvio, 0, 0);
    if (pronto) ponteiro_alvo(be.x, be.y, be.w, be.h, NULL, clickEnvio, 1, 0);
  }
}

static void clickAcaoItem(int act, int b) {
  (void)b;
  if (act == ACT_DATA) mudarDataEntrada(-1);
  else if (act == ACT_RETOMAR) pedirRetomar(&S.folhaEnt);
  else if (act == ACT_NAO_DORMI) limparSonoEntrada();
  else if (act == ACT_APAGAR) apagarEntradaDiario();
  else if (act == ACT_ENVIAR_TRAKT || act == ACT_ENVIAR_SIMKL)
    abrirEnvio(act == ACT_ENVIAR_SIMKL);
}

static void desenharFolhaAcoes(GfxRect sh, float a, int ptr) {
  ListaAcoes la;
  float x = sh.x + 36.0f, y = sh.y + 36.0f, w = sh.w - 72.0f;
  char tit[160] = "", post[512] = "", epS[192], sub[96], dorm[48] = "";
  int ano, mes, dia, wday = 0;
  montarAcoesFolha(&S.folhaEnt, &la);

  nomeParaUi(&S.folhaEnt, tit, sizeof tit, post, sizeof post);
  if (S.folhaEnt.tipo == DIARIO_SERIE && (S.folhaEnt.temporada || S.folhaEnt.episodio)) {
    snprintf(epS, sizeof epS, "%s · S%d · E%d", tit, S.folhaEnt.temporada, S.folhaEnt.episodio);
  } else snprintf(epS, sizeof epS, "%s", tit);
  dataDeEpoch(S.folhaEnt.quando, &ano, &mes, &dia);
  diaSemanaEpoch(ano, mes, dia, &wday);
  idioma_data_curta(ajustes_idioma(), dia, idioma_mes_curto(ajustes_idioma(), mes - 1), 0, sub, sizeof sub);
  if (S.folhaEnt.dormiuSeg > 0 && (S.folhaEnt.flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS))) {
    char rotD[24];
    dormiu_rotulo(S.folhaEnt.dormiuSeg, rotD, sizeof rotD);
    snprintf(dorm, sizeof dorm, i18n("dormiu em %s"), rotD);
  }
  {
    char sFull[160];
    snprintf(sFull, sizeof sFull, "%s · %s", sub, dorm);
    plrui_limpar_sep(sFull);
    escreverTokBruta(papelTitle(), epS, NV_C_GLASS_FG, x, y, w, a);
    escreverTokBruta(papelCap(), sFull, NV_C_GLASS_FG_45, x, y + 38.0f, w, a);
  }

  y += 88.0f;
  if (S.envioAberto) {
    desenharConfirmarEnvio(x, y, w, a, ptr);
    return;
  }
  for (int i = 0; i < la.n; i++) {
    int id = la.ids[i];
    GfxRect lr = { x, y + (float)i * 84.0f, w, 74.0f };
    int em = (i == S.acaoLinha);
    const char *ico = "aj_calendar";
    const char *rot = "";
    const char *desc = "";
    uint32_t tc = NV_C_GLASS_FG;
    char dStr[112] = "";

    GfxTransforma t = duIni(lr, &S.acaoLinha, 100 + i, em, 1.f);
    { float f = foco_vivo(&S.acaoLinha, 100 + i, em);
      if (f > 0.005f) plrui_linha_foco(lr, 18.0f, a * f); }

    if (id == ACT_DATA) {
      ico = "aj_calendar";
      rot = i18n("Data");
      desc = i18n(DIAS_SEM[wday]);
      snprintf(dStr, sizeof dStr, "%s", sub);
    } else if (id == ACT_RETOMAR) {
      char rotD[24];
      dormiu_rotulo(S.folhaEnt.dormiuSeg, rotD, sizeof rotD);
      ico = "aj_play";
      rot = i18n("Retomar de onde dormiu");
      snprintf(dStr, sizeof dStr, i18n("de %s"), rotD);
      desc = dStr;
    } else if (id == ACT_NAO_DORMI) {
      ico = "aj_moon";
      rot = i18n("Não dormi");
      desc = i18n("remove a marca de sono");
    } else if (id == ACT_ENVIAR_TRAKT || id == ACT_ENVIAR_SIMKL) {
      ico = "aj_send";
      rot = i18n("Enviar");
      desc = provedorEnvio(id == ACT_ENVIAR_SIMKL);
    } else {
      ico = "aj_trash-2";
      rot = i18n("Apagar do Diário");
      tc = NV_C_STATUS_RED;
    }

    float ir, ig, ib, ia;
    tokRgba(id == ACT_APAGAR ? NV_C_STATUS_RED : NV_C_GLASS_FG_88, &ir, &ig, &ib, &ia);
    gfx_icone((GfxRect){ lr.x + 18.0f, lr.y + 25.0f, 22.0f, 22.0f }, ico, ir, ig, ib, ia * a);
    if (desc[0]) {
      escreverTokBruta(papelBodyL(), rot, tc, lr.x + 56.0f, lr.y + 12.0f, w - 210.0f, a);
      escreverTokBruta(papelCap(), desc, NV_C_GLASS_FG_45, lr.x + 56.0f, lr.y + 42.0f, w - 210.0f, a);
    } else {
      escreverTokBruta(papelBodyL(), rot, tc, lr.x + 56.0f, lr.y + 23.0f, w - 80.0f, a);
    }
    if (id == ACT_DATA) {
      float cr, cg, cb, ca;
      tokRgba(NV_C_GLASS_FG_88, &cr, &cg, &cb, &ca);
      int dw = txt_largura_familia(papelBodyL(), dStr, txt_fonte_interface());
      float rx = lr.x + lr.w - 18.0f;
      float iy = lr.y + 27.0f;
      gfx_icone((GfxRect){ rx - 18.0f, iy, 18.0f, 18.0f }, "pl_chevron-right", cr, cg, cb, ca * a);
      float xTxt = rx - 26.0f - (float)dw;
      escreverTokBruta(papelBodyL(), dStr, NV_C_GLASS_FG_88, xTxt, lr.y + 23.0f, (float)dw + 8.0f, a);
      gfx_icone((GfxRect){ xTxt - 26.0f, iy, 18.0f, 18.0f }, "pl_chevron-left", cr, cg, cb, ca * a);
    }
    gfx_transforma_por(t);
    if (ptr) ponteiro_alvo(lr.x, lr.y, lr.w, lr.h, NULL, clickAcaoItem, id, 0);
  }
}

static void clickSyncBtn(int entrar, int b) {
  (void)b;
  if (S.folha != FOLHA_SYNC || !folhaEnvioAtual()) return;
  if (entrar) {
    S.pediuLogin = 1;
    fecharFolha();
  } else if (syncDisponivel()) {
    // O envio pode ter começado depois que o ponteiro recebeu o alvo.
    diarionuvem_sincronizar_agora();
    S.pediuSync = 1;
    fecharFolha();
  }
}

static void alternarCofre(const DiarioNuvemStatus *st) {
  if (S.folha != FOLHA_SYNC || !folhaEnvioAtual() || !st->disponivel || st->sincronizando) return;
  if (st->ligado) {
    // G07 precisa da Ilha visível. Só a confirmação nela pode apagar a cópia.
    fecharFolha();
    diarionuvem_pedir_desligar();
  } else {
    diarionuvem_definir(1);
  }
}

static void clickCofreSwitch(int a, int b) {
  (void)a; (void)b;
  if (S.folha != FOLHA_SYNC) return;
  DiarioNuvemStatus st;
  memset(&st, 0, sizeof st);
  diarionuvem_status(&st);
  alternarCofre(&st);
}

static void desenharFonteSync(GfxRect linha, const char *icone, const char *nome,
                              const char *estado, int temChave, float a) {
  float fr, fg, fb, fa;
  float x = linha.x + NV_SP_BLOCKS;
  float tx = x + 26.0f + NV_SP_ITEMS;
  float largura = linha.x + linha.w - NV_SP_BLOCKS - tx;
  if (temChave) largura -= 52.0f + NV_SP_ITEMS;
  tokRgba(NV_C_GLASS_FG_88, &fr, &fg, &fb, &fa);
  gfx_icone((GfxRect){ x, linha.y + 23.0f, 26.0f, 26.0f }, icone, fr, fg, fb, fa * a);
  escreverTokBruta(papelBodyL(), nome, NV_C_GLASS_FG_88, tx, linha.y + 12.0f, largura, a);
  escreverTokBruta(papelCap(), estado, NV_C_GLASS_FG_66,
                   tx, linha.y + 41.0f, largura, a);
}

// Frase + "Ultima sincronizacao": o corpo do G08. Devolve a altura; com a = 0
// so mede (as linhas vem do cache de texto).
static float corpoSemRede(float x, float y, float w, float a) {
  const char *frase = i18n("A sincroniza\xc3\xa7\xc3\xa3o fica indispon\xc3\xadvel enquanto a TV est\xc3\xa1 offline. Seu Di\xc3\xa1rio continua salvando aqui.");
  float h = txt_bloco_corta_bruto(papelBodyL(), frase, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y, w, 29.0f,
                                  a * GFX_TOK_A(NV_C_GLASS_FG_66), 3);
  DiarioNuvemStatus st;
  memset(&st, 0, sizeof st);
  diarionuvem_status(&st);
#ifdef NV_DIARIOUI_TEST
  if (S.syncSimAtivo) st.ultimaSync = S.syncSimUltima;
#endif
  if (st.ultimaSync > 0) {
    char hora[16], frs[160];
    time_t t = (time_t)st.ultimaSync, ag = time(NULL);
    struct tm a1, b1;
    hora_tela_t(hora, sizeof hora, t);
    int temT = localtime_r(&t, &a1) != NULL, temA = localtime_r(&ag, &b1) != NULL;
    if (temT && temA && a1.tm_year == b1.tm_year && a1.tm_yday == b1.tm_yday)
      snprintf(frs, sizeof frs, i18n("\xc3\x9altima sincroniza\xc3\xa7\xc3\xa3o hoje \xc3\xa0s %s"), hora);
    else {
      char dia[32];
      idioma_data_curta(ajustes_idioma(), temT ? a1.tm_mday : 1,
                        idioma_mes_curto(ajustes_idioma(), temT ? a1.tm_mon : 0), 0, dia, sizeof dia);
      snprintf(frs, sizeof frs, i18n("\xc3\x9altima sincroniza\xc3\xa7\xc3\xa3o em %s"), dia);
    }
    escreverTokBruta(papelCap(), frs, NV_C_GLASS_FG_88, x, y + h + 24.0f, w, a);
    h += 24.0f + 22.0f;
  }
  return h;
}
#define SYNC_G08_CORPO_DY 64.0f   // topo do cabecalho ao topo da frase
static float alturaSemRede(void) {
  float w = MODAL21_PERGUNTA_W - 2.0f * MODAL21_FOLHA_MARGEM;
  return 2.0f * MODAL21_FOLHA_MARGEM + SYNC_G08_CORPO_DY + corpoSemRede(0, 0, w, 0.0f) + 40.0f + MODAL21_BOTAO_H;
}
static void desenharFolhaSemRede(GfxRect sh, float a, int ptr) {
  float x = sh.x + MODAL21_FOLHA_MARGEM, y = sh.y + MODAL21_FOLHA_MARGEM;
  float w = sh.w - 2.0f * MODAL21_FOLHA_MARGEM;
  modal21_cabecalho_relogio(sh, MODAL21_FOLHA_MARGEM, y, i18n("Sincroniza\xc3\xa7\xc3\xa3o do Di\xc3\xa1rio"), a);
  corpoSemRede(x, y + SYNC_G08_CORPO_DY, w, a);
  const char *fechar = "Fechar", *agora = "Sincronizar agora";   // traduzidos ao desenhar
  float nat[2] = { modal21_botao_largura(fechar, NULL), modal21_botao_largura(agora, NULL) }, larg[2];
  modal21_botoes_dividir(w, 2, nat, larg);
  float by = sh.y + sh.h - MODAL21_FOLHA_MARGEM - MODAL21_BOTAO_H;
  GfxRect b0 = { x, by, larg[0], MODAL21_BOTAO_H };
  GfxRect b1 = { x + larg[0] + MODAL21_BOTAO_GAP, by, larg[1], MODAL21_BOTAO_H };
  modal21_botao(b0, fechar, NULL, 1, MODAL21_BTN_NORMAL, a);
  modal21_botao(b1, agora, NULL, 0, MODAL21_BTN_DESABILITADO, a);
  if (ptr) ponteiro_alvo(b0.x, b0.y, b0.w, b0.h, NULL, ptrFecharFolha, 0, 0);
}

static void desenharFolhaSync(GfxRect sh, float a, int ptr) {
  float x = sh.x + MODAL21_FOLHA_MARGEM, y = sh.y + MODAL21_FOLHA_MARGEM;
  float w = sh.w - 2.0f * MODAL21_FOLHA_MARGEM;
  DiarioNuvemStatus st;
  char coS[128], trS[128], siS[128];
  int coErr, trErr, siErr, semConn, semConta;
  consultarSync(&st, coS, sizeof coS, trS, sizeof trS, siS, sizeof siS,
                &coErr, &trErr, &siErr, &semConn, &semConta);

  escreverTok(papelTitle(), i18n("Sincronização do Diário"), NV_C_GLASS_FG, x, y, w, a);
  GfxRect linha = { x, y + 34.0f + NV_SP_BLOCKS, w, 72.0f };

  // Cofre + Switch
  const char *ico = st.disponivel ? "aj_shield-check" : "aj_shield-off";
  int emCofre = !semConta && st.disponivel && (semConn || S.syncFoco == 1);
  float fCofre = foco_vivo(&S.syncFoco, 0, emCofre);   // acende no lugar, sem degrau
  GfxTransforma t = duIni(linha, &S.syncFoco, 0, emCofre, 1.f);
  if (fCofre > 0.005f) plrui_linha_foco(linha, 16.0f, a * fCofre);
  desenharFonteSync(linha, ico, i18n("Cofre"), coS, st.disponivel, a);
  if (st.disponivel) {
    float ar, ag, ab;
    acento(&ar, &ag, &ab);
    GfxRect swR = { x + w - NV_SP_BLOCKS - 52.0f, linha.y + 20.0f, 52.0f, 32.0f };
    float lig = foco_vivo(&S.syncFoco, 1, st.ligado != 0);   // o botao corre ate o outro lado
    corTok(swR, 0.5f, ajustes_vidro() ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a * (1.0f - lig));
    gfx_cor(swR, 0.5f, ar, ag, ab, a * lig);
    corTok((GfxRect){ swR.x + 4.0f + 20.0f * lig, swR.y + 4.0f, 24.0f, 24.0f },
           0.5f, NV_C_ACCENT_INK, a);
    if (ptr && !semConta) ponteiro_alvo(linha.x, linha.y, linha.w, linha.h, NULL, clickCofreSwitch, 0, 0);
  }

  gfx_transforma_por(t);

  linha.y += linha.h + NV_SP_ICON_LABEL;
  desenharFonteSync(linha, "aj_refresh-cw", "Trakt", trS, 0, a);
  linha.y += linha.h + NV_SP_ICON_LABEL;
  desenharFonteSync(linha, "aj_refresh-cw", "Simkl", siS, 0, a);

  // Botoes na base (D-11 sem login vs Cofre desligado sem fontes vs conectado)
  float by = sh.y + sh.h - MODAL21_FOLHA_MARGEM - MODAL21_BOTAO_H;
  if (semConta) {
    float bw0 = modal21_botao_largura("Entrar", "aj_log-in");
    float bw1 = modal21_botao_largura("Sincronizar agora", "aj_refresh-cw");
    GfxRect b0 = { x, by, bw0, MODAL21_BOTAO_H };
    GfxRect b1 = { x + bw0 + MODAL21_BOTAO_GAP, by, bw1, MODAL21_BOTAO_H };
    modal21_botao(b0, "Entrar", "aj_log-in", 1, MODAL21_BTN_NORMAL, a);
    modal21_botao(b1, "Sincronizar agora", "aj_refresh-cw", 0, MODAL21_BTN_DESABILITADO, a);
    if (ptr) ponteiro_alvo(b0.x, b0.y, b0.w, b0.h, NULL, clickSyncBtn, 1, 0);
  } else if (semConn) {
    float bw = modal21_botao_largura("Sincronizar agora", "aj_refresh-cw");
    GfxRect b0 = { x, by, bw, MODAL21_BOTAO_H };
    modal21_botao(b0, "Sincronizar agora", "aj_refresh-cw", 0, MODAL21_BTN_DESABILITADO, a);
  } else {
    float bw = modal21_botao_largura("Sincronizar agora", "aj_refresh-cw");
    GfxRect b0 = { x, by, bw, MODAL21_BOTAO_H };
    modal21_botao(b0, "Sincronizar agora", "aj_refresh-cw", S.syncFoco == 0, MODAL21_BTN_NORMAL, a);
    if (ptr && !st.sincronizando) ponteiro_alvo(b0.x, b0.y, b0.w, b0.h, NULL, clickSyncBtn, 0, 0);
  }
}

static void desenharFolhaOverlay(float a) {
  int fVis = S.folha != FOLHA_NADA ? S.folha : S.folhaVisivel;
  float ka = S.folhaAnim * a;
  float sc;
  float fw = 720.0f, fh = 520.0f, fx, fy;
  int semRede = 0;
  int red = ajustes_animacoes_reduzidas_usuario();

  if (fVis == FOLHA_NADA || ka <= 0.002f) return;
  sc = red ? 1.0f : f07_folha_escala(duFolhaForma);   // 0,96 -> 1, na mola das folhas

  if (fVis == FOLHA_NOTA) { fw = 1040.0f; fh = 640.0f; }
  else if (fVis == FOLHA_DIAS) {
    fw = 720.0f;
    fh = S.nDiasFolha > 0 ? 690.0f : 280.0f;
  } else if (fVis == FOLHA_ACOES) {
    ListaAcoes la;
    montarAcoesFolha(&S.folhaEnt, &la);
    fw = 720.0f;
    fh = S.envioAberto ? 360.0f : 180.0f + (float)la.n * 84.0f;
  } else if (fVis == FOLHA_SYNC) {
    semRede = syncFolhaSemRede();
    fw = semRede ? MODAL21_PERGUNTA_W : MODAL21_FOLHA_LISTA_W;
    fh = semRede ? alturaSemRede() : 466.0f; // G08; D-10, D-11 e D-13 a D-15
  }

  int modoVidro = ajustes_vidro();
  int usarBlur = modoVidro && !gfx_efeitos_leves() && !gfx_efeitos_minimos();
  GLuint blur = usarBlur ? gfx_modal_blur_obter() : 0;
  unsigned veuTok = modoVidro ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO;

  ponteiro_camada();
  corTok((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, veuTok, ka);
  if (modoVidro) gfx_vidro_cobrir();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptrFecharFolha, 0, 0);

  // A folha inteira cresce junta, texto incluido: o retangulo e sempre o de repouso.
  float pivoY = 320.0f;
  fx = (NV_TELA_W - fw) * 0.5f;
  fy = (NV_TELA_H - fh) * 0.5f;
  if (fVis == FOLHA_NOTA) fy = 120.0f;
  else if (fVis == FOLHA_DIAS) fy = 140.0f;
  else if (fVis == FOLHA_ACOES) fy = 200.0f;
  else if (fVis == FOLHA_SYNC && !semRede) fy = 190.0f;
  else pivoY = NV_TELA_H * 0.5f;
  GfxTransforma tFolha = gfx_transforma_ler();
  if (sc != 1.0f) gfx_transformar_sobre(NV_TELA_W * 0.5f, pivoY, sc, 0.0f, 0.0f);

  GfxRect sh = { fx, fy, fw, fh };
  float raio = 36.0f / (sh.h > 1.0f ? sh.h : 1.0f);
  if (raio > 0.5f) raio = 0.5f;
  if (usarBlur) {
    int camAnt = gfx_vidro_camada;
    GLuint ant = gfx_vidro_fonte_fixa(blur);
    gfx_vidro_camada = 1;
    plrui_material(sh, 36.0f, 1, ka);
    gfx_vidro_fonte_fixa(ant);
    gfx_vidro_camada = camAnt;
  } else if (modoVidro) {
    gfx_sombra_sob((GfxRect){ sh.x - 16.0f, sh.y - 4.0f, sh.w + 32.0f, sh.h + 30.0f },
                   1.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.38f * ka, sh, 36.0f, ka);
    corTok(sh, raio, NV_C_GLASS_MODAL, ka);   // sem contorno residual (foco/regra unica)
  } else {
    plrui_material(sh, 36.0f, 1, ka);
  }
  ponteiro_alvo(sh.x, sh.y, sh.w, sh.h, NULL, NULL, 0, 0);

  int ptr = S.aberto && S.folha != FOLHA_NADA && ka > 0.5f;
  // A superficie chega primeiro; o texto entra quando ela ja cobre a pagina.
  float kc = red ? ka : anim_clamp((S.folhaAnim - 0.6f) / 0.4f, 0.0f, 1.0f) * a;
  if (fVis == FOLHA_DIAS) desenharFolhaDias(sh, kc, ptr);
  else if (fVis == FOLHA_NOTA) desenharFolhaNota(sh, kc, ptr);
  else if (fVis == FOLHA_ACOES) desenharFolhaAcoes(sh, kc, ptr);
  else if (fVis == FOLHA_SYNC && semRede) desenharFolhaSemRede(sh, kc, ptr);
  else if (fVis == FOLHA_SYNC) desenharFolhaSync(sh, kc, ptr);
  gfx_transforma_por(tFolha);
}

// --- Eventos e teclado -----------------------------------------------------
static void eventoFolha(SDL_Keycode k, int ok, int voltar) {
  if (S.folha == FOLHA_ACOES && S.envioAberto) {
    if (voltar) clickEnvio(0, 0);
    else if (k == SDLK_LEFT) S.envioFoco = 0;
    else if (k == SDLK_RIGHT && S.envioVisto) S.envioFoco = 1;
    else if (ok) clickEnvio(S.envioFoco, 0);
    return;
  }
  if (voltar) { fecharFolha(); return; }

  if (S.folha == FOLHA_DIAS) {
    if (S.nDiasFolha <= 0) return; // D-16: sem alvo; Back fecha
    if (k == SDLK_UP && S.diasSel > 0) {
      S.diasSel--;
      if (S.diasSel < S.diasScroll) S.diasScroll = S.diasSel;
    } else if (k == SDLK_DOWN && S.diasSel + 1 < S.nDiasFolha) {
      S.diasSel++;
      if (S.diasSel >= S.diasScroll + 6) S.diasScroll = S.diasSel - 5;
    }
    return;
  }

  if (S.folha == FOLHA_NOTA) {
    if (S.notaLinha == 0) {
      if (k == SDLK_LEFT && S.notaCol > 0) S.notaCol--;
      else if (k == SDLK_RIGHT && S.notaCol < 10) S.notaCol++;
      else if (k == SDLK_DOWN) { S.notaLinha = 1; S.notaCol = 0; }
      else if (ok) definirNotaEntrada(S.notaCol);
    } else if (S.notaLinha == 1) {
      if (k == SDLK_UP) { S.notaLinha = 0; S.notaCol = S.folhaEnt.nota10; }
      else if (k == SDLK_DOWN) { S.notaLinha = 2; S.notaCol = 0; }
      else if (ok) alternarCoracaoEntrada();
    } else {
      int r = S.notaLinha - 2, c = S.notaCol;
      if (k == SDLK_LEFT && c > 0) S.notaCol--;
      else if (k == SDLK_RIGHT && c + 1 < TAG_COLS) S.notaCol++;
      else if (k == SDLK_UP) {
        if (r > 0) S.notaLinha--;
        else { S.notaLinha = 1; S.notaCol = 0; }
      } else if (k == SDLK_DOWN && r + 1 < (DIARIO_TAG_N / TAG_COLS)) {
        S.notaLinha++;
      } else if (ok) {
        alternarTagEntrada(r * TAG_COLS + c);
      }
    }
    return;
  }

  if (S.folha == FOLHA_ACOES) {
    ListaAcoes la;
    montarAcoesFolha(&S.folhaEnt, &la);
    if (la.n <= 0) return;
    if (S.acaoLinha < 0) S.acaoLinha = 0;
    if (S.acaoLinha >= la.n) S.acaoLinha = la.n - 1;
    int id = la.ids[S.acaoLinha];
    if (k == SDLK_UP && S.acaoLinha > 0) S.acaoLinha--;
    else if (k == SDLK_DOWN && S.acaoLinha + 1 < la.n) S.acaoLinha++;
    else if (id == ACT_DATA && k == SDLK_LEFT) mudarDataEntrada(-1);
    else if (id == ACT_DATA && k == SDLK_RIGHT) mudarDataEntrada(1);
    else if (ok) clickAcaoItem(id, 0);
    return;
  }

  if (S.folha == FOLHA_SYNC) {
    DiarioNuvemStatus st;
    char coS[128], trS[128], siS[128];
    int coErr, trErr, siErr, semConn, semConta;
    consultarSync(&st, coS, sizeof coS, trS, sizeof trS, siS, sizeof siS,
                  &coErr, &trErr, &siErr, &semConn, &semConta);
    if (syncSemRede(semConn)) {   // G08: so Fechar responde
      if (ok) fecharFolha();
    } else if (semConta) {
      S.syncFoco = 0;
      if (ok) { S.pediuLogin = 1; fecharFolha(); }
    } else if (semConn) {
      S.syncFoco = st.disponivel ? 1 : 0;
      if (ok) alternarCofre(&st);
    } else {
      if (k == SDLK_UP && st.disponivel) S.syncFoco = 1;
      else if (k == SDLK_DOWN) S.syncFoco = 0;
      else if (ok) {
        if (S.syncFoco == 1 && st.disponivel) {
          alternarCofre(&st);
        } else if (!st.sincronizando) {
          diarionuvem_sincronizar_agora();
          S.pediuSync = 1;
          fecharFolha();
        }
      }
    }
  }
}

// Tudo o que uma seta pode mudar, na pagina ou na folha.
#define DU_ESTADO_SETA { S.zona, S.focoIdx, S.pagina, S.muralSel, S.mes, S.ano, S.folha, S.notaLinha, S.notaCol, \
                         S.diasSel, S.acaoLinha, S.envioFoco, S.syncFoco, S.filaT10, S.querSair, S.pediuRelogio, \
                         S.pgDip.ativo, (int)S.folhaEnt.quando }

static void eventoPrincipal(SDL_Keycode k, int ok, int voltar) {
  int np = itensNaPagina(S.nItens, S.pagina);
  int vazioTotal = (diario_n(0) <= 0);
  int temBotaoVazio = (!vazioTotal && S.nItens <= 0);

  if (k == SDLK_PAGEUP) { trocarPagina(-1, 1); return; }
  if (k == SDLK_PAGEDOWN) { trocarPagina(1, 1); return; }
  if (f07_dip_origem_ativa(&S.pgDip)) {
    if (voltar) { t10Voltar(); return; }
    if (ok || k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)
      S.filaT10 = ok ? SDLK_RETURN : k;
    return;
  }
  if (voltar && S.pgDip.ativo && S.pgDip.passou && !S.pgReverte) {
    int anterior = S.pgOrigem;
    trocarPagina(anterior / MURAL_PAG - S.pagina, 1);
    if (S.zona == Z_MURAL) {
      S.muralSel = anterior;
      S.focoIdx = anterior % MURAL_PAG;
    }
    return;
  }
  if (voltar) { S.filaT10 = 0; S.querSair = 1; return; }
  // Um comando novo, inclusive a ida para os filtros, substitui o
  // anterior. Um OK sobre uma capa não pode executar em outra zona.
  if (ok || k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)
    S.filaT10 = 0;
  if (S.zona == Z_MURAL && (S.muralSel != S.edVis || f07_dip_origem_ativa(&S.edDip)) &&
      (ok || (k == SDLK_LEFT && S.focoIdx % MURAL_COLS == 0))) {
    S.filaT10 = SDLK_RETURN;   // R10.8: Nota do item novo, no quadro após M
    return;
  }

  if (S.zona == Z_CAB) {
    if (k == SDLK_UP) {
      if (ajustes_menu_topo()) S.querSair = 1;
      else S.pediuRelogio = 1;
      return;
    }
    if (S.focoIdx == CAB_COFRE) {
      if (k == SDLK_LEFT) S.focoIdx = CAB_MES_ANT;
      else if (k == SDLK_DOWN) S.zona = Z_RITMO;
      else if (ok) abrirFolha(FOLHA_SYNC);
    } else {
      if (k == SDLK_LEFT) trocarMes(-1);
      else if (k == SDLK_RIGHT) {
        if (!noMesAtual()) trocarMes(1);
        else S.focoIdx = CAB_COFRE;
      } else if (k == SDLK_DOWN) {
        if (vazioTotal) S.zona = Z_FILTROS; // D-05 pula direto ou filtros
        else S.zona = Z_RITMO;
      } else if (ok) {
        // xuUkC: OK em diario:mes é NO-OP
      }
    }
    return;
  }

  if (S.zona == Z_RITMO) {
    if (k == SDLK_UP) { S.zona = Z_CAB; S.focoIdx = CAB_MES_ANT; }
    else if (k == SDLK_DOWN) { S.zona = Z_FILTROS; S.focoIdx = S.filtro; }
    else if (ok) abrirFolha(FOLHA_DIAS);
    return;
  }

  if (S.zona == Z_FILTROS) {
    if (k == SDLK_LEFT && S.focoIdx > 0) S.focoIdx--;
    else if (k == SDLK_RIGHT && S.focoIdx + 1 < DF_N) S.focoIdx++;
    else if (k == SDLK_UP) {
      if (vazioTotal) { S.zona = Z_CAB; S.focoIdx = CAB_MES_ANT; }
      else S.zona = Z_RITMO;
    } else if (k == SDLK_DOWN) {
      if (S.nItens > 0) {
        S.zona = Z_MURAL;
        S.focoIdx = 0;
        S.muralSel = S.pagina * MURAL_PAG;
      } else if (temBotaoVazio) {
        S.zona = Z_MURAL;
        S.focoIdx = 0;
      } else if (vazioTotal) {
        S.zona = Z_CAB;
        S.focoIdx = CAB_MES_ANT;
      }
    } else if (ok) {
      selecionarFiltro(S.focoIdx);
    }
    return;
  }

  if (S.zona == Z_ACOES) {
    if (k == SDLK_LEFT && S.focoIdx > 0) S.focoIdx--;
    else if (k == SDLK_RIGHT) {
      if (S.focoIdx < 2) S.focoIdx++;
      else if (np > 0) {
        // A chave do editorial não mudou ao visitar as ações. A placa
        // volta à mesma capa em vez de pular para a primeira da página.
        S.zona = Z_MURAL;
        S.focoIdx = S.muralSel % MURAL_PAG;
      }
    } else if (k == SDLK_UP) {
      S.zona = Z_FILTROS;
      S.focoIdx = S.filtro;
    } else if (ok) {
      ptrAcao(Z_ACOES, S.focoIdx);
    }
    return;
  }

  if (S.zona == Z_MURAL) {
    if (S.nItens <= 0) {
      if (k == SDLK_UP) { S.zona = Z_FILTROS; S.focoIdx = S.filtro; }
      else if (ok && temBotaoVazio) ptrVazio(0, 0);
      return;
    }
    int col = S.focoIdx % MURAL_COLS;
    int lin = S.focoIdx / MURAL_COLS;
    if (k == SDLK_LEFT) {
      if (col > 0) S.focoIdx--;
      else { S.zona = Z_ACOES; S.focoIdx = 2; }
    } else if (k == SDLK_RIGHT) {
      if (S.focoIdx + 1 < np) S.focoIdx++;
      else if (S.pagina + 1 < paginasTotal(S.nItens)) trocarPagina(1, 0);
    } else if (k == SDLK_UP) {
      if (lin > 0 && S.focoIdx - MURAL_COLS >= 0) S.focoIdx -= MURAL_COLS;
      else { S.zona = Z_FILTROS; S.focoIdx = S.filtro; }
    } else if (k == SDLK_DOWN) {
      if (lin == 0 && S.focoIdx + MURAL_COLS < np) S.focoIdx += MURAL_COLS;
      else if (S.pagina + 1 < paginasTotal(S.nItens)) trocarPagina(1, 0);
    } else if (ok) {
      S.zona = Z_ACOES;
      S.focoIdx = 0;
    }
    if (S.zona == Z_MURAL && !f07_dip_origem_ativa(&S.pgDip))
      S.muralSel = S.pagina * MURAL_PAG + S.focoIdx;
    return;
  }
}

// --- Ciclo de vida e API publica --------------------------------------------
void diarioui_abrir_mes(int ano, int mes) {
  int aH, mH;
  S.retidaT01 = 0;
  dataDeEpoch(agoraParede(), &aH, &mH, NULL);
  S.anoAtual = aH; S.mesAtual = mH;
  S.ano = (ano >= 2000 && ano <= aH) ? ano : aH;
  S.mes = (mes >= 1 && mes <= 12) ? mes : mH;
  if (S.ano == S.anoAtual && S.mes > S.mesAtual) S.mes = S.mesAtual;
  S.aberto = 1;
  S.querSair = S.pediuRelogio = S.pediuTitulo = S.pediuRetomar = S.pediuSync = S.pediuLogin = 0;
  S.filtro = DF_TUDO;
  S.pagina = 0;
  S.muralSel = 0;
  S.folha = FOLHA_NADA;
  S.folhaVisivel = FOLHA_NADA;
  S.folhaAnim = 0.0f;
  memset(&S.fT, 0, sizeof S.fT);
  memset(S.focoA, 0, sizeof S.focoA);
  S.cobertoAntes = 0;
  memset(&S.edDip, 0, sizeof S.edDip);
  memset(&S.pgDip, 0, sizeof S.pgDip);
  S.edVis = S.pagVis = 0;
  recarregar(0);
  S.pagVis = S.pagina;                    // abrir nao e T10: sem dip na primeira imagem
  S.edVis = S.muralSel;
  if (diario_n(0) <= 0) {
    S.zona = Z_CAB;
    S.focoIdx = CAB_MES_ANT;
  } else if (S.nItens > 0) {
    S.zona = Z_MURAL;
    S.focoIdx = 0;
  } else {
    S.zona = Z_MURAL;
    S.focoIdx = 0;
  }
  ajustes_acento(&S.ambR, &S.ambG, &S.ambB);
  ponteiro_ocultar();
}

void diarioui_abrir(void) {
  int aH, mH;
  dataDeEpoch(agoraParede(), &aH, &mH, NULL);
  diarioui_abrir_mes(aH, mH);
}

void diarioui_t01_reter(int reter) {
  S.retidaT01 = reter && S.aberto;
  if (!S.aberto) {
    free(S.itens);
    S.itens = NULL;
    S.nItens = S.capItens = 0;
  }
}

void diarioui_fechar(void) {
  cancelarEnvio();
  S.aberto = 0;
  S.focoTravaPendente = 0;
  S.folha = FOLHA_NADA;
  S.folhaVisivel = FOLHA_NADA;
  S.folhaAnim = 0.0f;
  memset(&S.fT, 0, sizeof S.fT);
  if (!S.retidaT01) diarioui_t01_reter(0);
}

int diarioui_aberto(void) { return S.aberto; }
int diarioui_cobre_ilha(void) {
  return (S.aberto || S.entrada > 0.002f) && S.folha == FOLHA_SYNC;
}
int diarioui_quer_sair(void) { int r = S.querSair; S.querSair = 0; return r; }
int diarioui_pediu_relogio(void) { int r = S.pediuRelogio; S.pediuRelogio = 0; return r; }
int diarioui_pediu_sync(void) { int r = S.pediuSync; S.pediuSync = 0; return r; }
int diarioui_pediu_login(void) { int r = S.pediuLogin; S.pediuLogin = 0; return r; }

int diarioui_pediu_titulo(char *id, size_t tam, char *tipo) {
  if (!S.pediuTitulo) return 0;
  if (id && tam) snprintf(id, tam, "%s", S.titId);
  if (tipo) *tipo = S.titTipo;
  S.pediuTitulo = 0;
  return 1;
}

int diarioui_pediu_retomar(char *id, size_t tam, int *t, int *e, int *seg, int *dur) {
  if (!S.pediuRetomar) return 0;
  if (id && tam) snprintf(id, tam, "%s", S.retId);
  if (t) *t = S.retT;
  if (e) *e = S.retE;
  if (seg) *seg = S.retSeg;
  if (dur) *dur = S.retDur;
  S.pediuRetomar = 0;
  return 1;
}

static const char *duChave(const char *a, const char *b, const char *c) {
  snprintf(S.focoChave, sizeof S.focoChave, "%s:%s%s", a, b, c);
  return S.focoChave;
}

const char *diarioui_foco_chave(void) {
  if (S.folha == FOLHA_DIAS) {
    if (S.nDiasFolha <= 0) return ""; // D-16 sem alvo
    const PerfilDiaAtivo *dv = &S.diasFolha[S.diasSel];
    char ds[24];
    snprintf(ds, sizeof ds, "%04d-%02d-%02d", S.ano, S.mes, dv->dia);
    snprintf(S.focoChave, sizeof S.focoChave, "%s%s:%s", "di", "as", ds);
    return S.focoChave;
  }
  if (S.folha == FOLHA_NOTA) {
    if (S.notaLinha == 0) snprintf(S.focoChave, sizeof S.focoChave, "nota:%d", S.notaCol);
    else if (S.notaLinha == 1) snprintf(S.focoChave, sizeof S.focoChave, "nota:coracao");
    else {
      int t = (S.notaLinha - 2) * TAG_COLS + S.notaCol;
      snprintf(S.focoChave, sizeof S.focoChave, "nota:tag:%d", t);
    }
    return S.focoChave;
  }
  if (S.folha == FOLHA_ACOES) {
    if (S.envioAberto) return S.envioFoco ? "envio:confirmar" : "envio:cancelar";
    ListaAcoes la;
    montarAcoesFolha(&S.folhaEnt, &la);
    int id = (S.acaoLinha >= 0 && S.acaoLinha < la.n) ? la.ids[S.acaoLinha] : ACT_DATA;
    if (id == ACT_DATA) return "acao:data";
    if (id == ACT_RETOMAR) return "acao:retomar";
    if (id == ACT_NAO_DORMI) return duChave("acao", "na", "o-dormiu");
    if (id == ACT_ENVIAR_TRAKT) return "acao:enviar-trakt";
    if (id == ACT_ENVIAR_SIMKL) return "acao:enviar-simkl";
    return "acao:apagar";
  }
  if (S.folha == FOLHA_SYNC) {
    DiarioNuvemStatus st;
    char a1[64], a2[64], a3[64];
    int c1, c2, c3, semConn, semConta;
    consultarSync(&st, a1, sizeof a1, a2, sizeof a2, a3, sizeof a3, &c1, &c2, &c3, &semConn, &semConta);
    if (semConta) return "sync:entrar";
    if (syncSemRede(semConn)) return duChave("sync", "fec", "har");
    if (semConn) return st.disponivel ? "sync:cofre" : duChave("sync", "ag", "ora");
    return S.syncFoco == 1 ? "sync:cofre" : duChave("sync", "ag", "ora");
  }
  switch (S.zona) {
    case Z_CAB:
      return S.focoIdx == CAB_COFRE ? "diario:cofre" : "diario:mes";
    case Z_RITMO:
      return "diario:ritmo";
    case Z_FILTROS:
      {
        static const char *const FILTRO_CHAVE[DF_N] = {
          "tudo", "filmes", "series", "nota", "sono", "juntos"
        };
        int fi = (S.focoIdx >= 0 && S.focoIdx < DF_N) ? S.focoIdx : 0;
        snprintf(S.focoChave, sizeof S.focoChave, "diario:filtro:%s", FILTRO_CHAVE[fi]);
      }
      return S.focoChave;
    case Z_ACOES:
      return S.focoIdx == 0 ? "diario:acao:nota"
           : S.focoIdx == 1 ? "diario:acao:acoes" : "diario:acao:detalhes";
    case Z_MURAL:
      if (S.nItens <= 0) {
        return S.filtro != DF_TUDO ? "diario:vazio:tudo" : "diario:vazio:mes-anterior";
      }
      {
        const DiarioEntrada *e = entradaFoco();
        if (e && e->id[0]) {
          if (e->tipo == DIARIO_SERIE && (e->temporada || e->episodio)) {
            snprintf(S.focoChave, sizeof S.focoChave, "diario:%s:%d:%d", e->id, e->temporada, e->episodio);
          } else {
            snprintf(S.focoChave, sizeof S.focoChave, "diario:%s", e->id);
          }
          return S.focoChave;
        }
      }
      return "diario:0";
  }
  return "diario:mes";
}

void diarioui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok, voltar;
  if (!S.aberto || !e) return;
  if (e->type == SDL_MOUSEMOTION || e->type == SDL_MOUSEBUTTONDOWN ||
      e->type == SDL_MOUSEBUTTONUP) {
    if (e->type != SDL_MOUSEMOTION) S.filaT10 = 0;
    ponteiro_evento(e, diarioui_evento);
    return;
  }
  if (e->type == SDL_MOUSEWHEEL) {
    if (S.folha == FOLHA_NADA && e->wheel.y != 0) trocarPagina(e->wheel.y < 0 ? 1 : -1, 1);
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  voltar = k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
           e->key.keysym.scancode == NV_SCANCODE_BACK;
  if (voltar && e->key.repeat) return;
  ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat;

  // A seta que nao muda nada encontra a ponta: o item em foco cede e volta.
  const int antes[] = DU_ESTADO_SETA;
  if (S.folha != FOLHA_NADA) eventoFolha(k, ok, voltar);
  else eventoPrincipal(k, ok, voltar);
  const int depois[] = DU_ESTADO_SETA;
  int dx = (k == SDLK_RIGHT) - (k == SDLK_LEFT), dy = (k == SDLK_DOWN) - (k == SDLK_UP);
  if ((dx || dy) && !memcmp(antes, depois, sizeof antes))
    anim_borda_bater(dx ? &duBordaX : &duBordaY, (float)(dx ? dx : dy));
}

void diarioui_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas_usuario();
  (void)agora;
  dt = f07_dt(dt);                                   // clamp unico (main.c: 100 ms)
  if (!S.aberto) {
    S.entrada = 0.0f;
    return;
  }
  if (S.ultGeracao != diario_geracao(0) || S.ultDono != diario_dono_geracao() ||
      S.ultPerfil != perfis_ativo()) {
    recarregar(1);
  }
  // Veu de entrada: mola k=9 (2.0.8); reduzido = fade linear de 120 ms, nunca spd=100.
  S.entrada = red ? fminf(1.0f, S.entrada + dt / (NV_MOTION_FADE_REDUCED_MS / 1000.0f))
                  : anim_mola(S.entrada, 1.0f, dt, NV_MOTION_VEIL_K);

  // T1: abre 320 ms expo, fecha 180 ms (.4,0,1,1), reduzido 120 ms. A reversao
  // resolve a fase sobre o VALOR VISUAL (f07_folha_ir), sem salto.
  if (S.folha != FOLHA_NADA) {
    if (S.fT.v < 1.0f) f07_folha_ir(&S.fT, 1, red);
  } else if (S.folhaVisivel != FOLHA_NADA && S.fT.v > 0.0f) {
    f07_folha_ir(&S.fT, 0, red);
  }
  S.folhaAnim = f07_folha_passo(&S.fT, dt);
  if (S.folhaAnim <= 0.0f) duFolhaForma = duFolhaVel = 0.0f;
  else if (S.folha != FOLHA_NADA) duFolhaForma = mov_mola_assenta(&duFolhaVel, duFolhaForma, 1.0f, dt, MOV_FOLHA);
  else duFolhaForma = mov_mola_assenta(&duFolhaVel, duFolhaForma, 0.0f, dt, MOV_SAIR);
  anim_borda_passo(&duBordaX, dt, red);
  anim_borda_passo(&duBordaY, dt, red);
  if (S.folha == FOLHA_NADA && S.folhaVisivel != FOLHA_NADA && S.fT.dir == 0 && S.folhaAnim <= 0.001f) {
    S.folhaAnim = 0.0f;
    S.fT.v = 0.0f;
    S.folhaVisivel = FOLHA_NADA;
  }

  // Foco por alvo: anim_mola k=25 (acende e apaga na mesma velocidade). Marco M:
  // a folha apaga o foco da origem no quadro do OK e o Back o acende no quadro dele.
  {
    // D-12: a Ilha assume o foco sem perder a posicao de retorno no Diario.
    int coberto = paginaCoberta();
    int alvoId = coberto ? -1 : focoIdDe(S.zona, S.focoIdx);
    int voltou = S.cobertoAntes && !coberto;
    for (int i = 0; i < DU_FOCO_N; i++) {
      float alvo = i == alvoId ? 1.0f : 0.0f;
      if (voltou && alvo > 0.5f) S.focoA[i] = 1.0f;
      else S.focoA[i] = red ? alvo : anim_mola(S.focoA[i], alvo, dt, alvo > 0.5f ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    }
    S.cobertoAntes = coberto;
  }

  // Rolagem da folha Dias ativos: mola de 2a ordem (NV_MOLA2_SCROLL), nao degraus.
  S.diasScrollAnim = anim_mola2_reduzida(&S.diasScrollV, S.diasScrollAnim, (float)S.diasScroll,
                                         dt, NV_MOLA2_SCROLL, red);

  // T10: o foco no mural muda no KEYDOWN. PgUp/PgDn transferem chave,
  // contador e capa juntos em M. Só a última direção/OK reaparece em M+1.
  if (S.nItens > 0) {
    if (S.filaT10 && S.muralSel == S.edVis &&
        !f07_dip_origem_ativa(&S.pgDip) && !f07_dip_origem_ativa(&S.edDip)) {
      SDL_Keycode k = S.filaT10;
      S.filaT10 = 0;
      if (!paginaCoberta()) eventoPrincipal(k, k == SDLK_RETURN, 0);
    }
    if (S.muralSel != S.edVis && !f07_dip_origem_ativa(&S.pgDip) && !f07_dip_origem_ativa(&S.edDip)) {
      S.edAlfa = t10Alfa(1);
      t10Iniciar(&S.edDip, 60.0f, 160.0f, S.edAlfa);
    }
    if (f07_dip_passo(&S.pgDip, dt)) { S.pagVis = S.pagina; S.edVis = S.muralSel; }
    if (f07_dip_passo(&S.edDip, dt)) S.edVis = S.muralSel;
  }
}

// Conteudo da pagina (sem fundo nem moldura): o que cresce dentro do morph T-01.
static void desenharConteudoPagina(float a, int ptrMain, int titulo) {
  S.focoTravaPendente = 0;
  desenharCabecalho(a, ptrMain, titulo);
  desenharRitmoTopo(a, ptrMain);
  desenharFiltros(a, ptrMain);

  if (S.nItens > 0) {
    desenharEditorial(a, ptrMain, titulo);
    desenharMural(a, ptrMain, !titulo && ajustes_animacoes_reduzidas_usuario());
  } else {
    desenharVazio(a, ptrMain);
  }
}

// T-01: chamado pelo perfil durante o morph; a moldura e o fundo sao dele.
void diarioui_desenhar_conteudo(float alfa) {
  if (!S.aberto && !S.retidaT01) return;
  if (S.ultPerfil != perfis_ativo() || S.ultDono != diario_dono_geracao()) return;
  desenharConteudoPagina(alfa, 0, 0);
}

// A pagina nasceu do morph: o fade proprio de entrada ja foi feito por ele.
void diarioui_entrada_pronta(void) { S.entrada = 1.0f; }

void diarioui_desenhar(Uint32 agora) {
  float a = S.entrada > 0.0f ? S.entrada : 1.0f;
  int ptrMain = S.aberto && !paginaCoberta() && a > 0.5f;
  (void)agora;

  f07_social_fundo_hub(a);
  f07_hd_painel((GfxRect){ DU_PAGE_X, DU_PAGE_Y, DU_PAGE_W, DU_PAGE_H }, DU_PAGE_R, 1.f, a);
  desenharConteudoPagina(a, ptrMain, 1);

  if (S.folha != FOLHA_NADA || S.folhaVisivel != FOLHA_NADA) {
    desenharFolhaOverlay(a);
  }
}

int diarioui_teste_sync_foco(void) { return S.syncFoco; }
int diarioui_teste_sync_disponivel(void) { return syncDisponivel(); }

#ifdef NV_DIARIOUI_TEST
void diarioui_teste_abrir_dias(void)  { abrirFolha(FOLHA_DIAS); }
void diarioui_teste_abrir_nota(void)  { abrirFolha(FOLHA_NOTA); }
void diarioui_teste_abrir_acoes(void) { abrirFolha(FOLHA_ACOES); }
void diarioui_teste_abrir_sync(void)  { abrirFolha(FOLHA_SYNC); }

static int simMsgAtivo(const char *m, int err, int sync) {
  if (err || sync) return 1;
  if (!m || !m[0]) return 0;
  return strcmp(m, "Offline") != 0 && strcmp(m, "Desconectado") != 0;
}

void diarioui_teste_sync_sim_ex(int temOv, int disp, int lig,
                                const char *trMsg, int trAtivo, int trErr, int trSync,
                                const char *siMsg, int siAtivo, int siErr, int siSync,
                                int coErr, int coSync, int pend) {
  S.syncSimAtivo = temOv ? 1 : 0;
  S.syncSimDisp = disp ? 1 : 0;
  S.syncSimLigado = lig ? 1 : 0;
  S.syncSimTraktAtivo = trAtivo ? 1 : 0;
  S.syncSimTraktErr = trErr; S.syncSimTraktSync = trSync;
  S.syncSimSimklAtivo = siAtivo ? 1 : 0;
  S.syncSimSimklErr = siErr; S.syncSimSimklSync = siSync;
  S.syncSimCofreErr = coErr; S.syncSimCofreSync = coSync;
  S.syncSimPend = pend;
  snprintf(S.syncSimTraktMsg, sizeof S.syncSimTraktMsg, "%s", trMsg ? trMsg : "");
  snprintf(S.syncSimSimklMsg, sizeof S.syncSimSimklMsg, "%s", siMsg ? siMsg : "");
}

void diarioui_teste_sync_sim(int temOv, int ativo, const char *trMsg,
                             int trErr, int trSync, const char *siMsg,
                             int siErr, int siSync, int coErr, int coSync, int pend) {
  int trAt = simMsgAtivo(trMsg, trErr, trSync);
  int siAt = simMsgAtivo(siMsg, siErr, siSync);
  diarioui_teste_sync_sim_ex(temOv, ativo, ativo, trMsg, trAt, trErr, trSync,
                             siMsg, siAt, siErr, siSync, coErr, coSync, pend);
}

float diarioui_teste_folha_anim(void) { return S.folhaAnim; }

int diarioui_teste_pagina_visivel(float *grade, float *editorial) {
  if (grade) *grade = t10Alfa(0);
  if (editorial) *editorial = t10Alfa(1);
  return S.pagVis;
}

int diarioui_teste_n(void) { return S.nItens; }
int diarioui_teste_item(int i, DiarioEntrada *s) {
  if (!S.itens || i < 0 || i >= S.nItens) return 0;
  if (s) *s = S.itens[i];
  return 1;
}
void diarioui_teste_sync_offline(int offline, long long ultima) {
  S.syncSimOffline = offline; S.syncSimUltima = ultima;
}
void diarioui_teste_mes(int *ano, int *mes) {
  if (ano) *ano = S.ano;
  if (mes) *mes = S.mes;
}
int diarioui_teste_filtro(void) { return S.filtro; }
int diarioui_teste_pagina(void) { return S.pagina; }
int diarioui_teste_paginas_total(void) { return paginasTotal(S.nItens); }
int diarioui_teste_folha(void) { return S.folha; }
int diarioui_teste_zona(int *foco) { if (foco) *foco = S.focoIdx; return S.zona; }
int diarioui_teste_mural_sel(void) { return S.muralSel; }
int diarioui_teste_filtro_contagem(int f) { return (f >= 0 && f < DF_N) ? S.nFiltro[f] : 0; }
unsigned diarioui_teste_alternar_tag(unsigned tags, int idx, int lim) {
  return alternarTagComLimite(tags, idx, lim);
}
int diarioui_teste_acoes_folha(int *ids, int max) {
  ListaAcoes la;
  int i;
  montarAcoesFolha(&S.folhaEnt, &la);
  for (i = 0; i < la.n && i < max; i++) ids[i] = la.ids[i];
  return la.n;
}
#endif
