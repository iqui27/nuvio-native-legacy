// JORNADAS & CONQUISTAS (2.1): tela unificada (Jornadas, Conquistas + Mapa de
// 11 decadas + Retomar, Detalhe da Jornada com fileira 2:3 centralizada no
// proximo filme e Aviso pos-creditos com selo 3D).
// Nao confundir com badges.c (selos tecnicos 4K/HDR).
//
// FOCO GEOMETRICO: desenho, teclado/D-pad e ponteiro usam a mesma lista
// montar(it) com limite MAX_ITENS.

#include "conquistas.h"
#include "conquistasdados.h"
#include "conquistasarte.h"
#include "conquista.h"
#include "artemetahub.h"
#include "catalogo.h"
#include "tex_cache.h"
#include "ajustes.h"
#include "anim.h"
#include "movimento.h"
#include "revela.h"
#include "botoes.h"
#include "idioma.h"
#include "ponteiro.h"
#include "text.h"
#include "trilhas.h"
#include "trilhasdados.h"
#define NV_TXT_TELA
#include "tela21.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// Opcionais em binarios que linkam conquistas.c sem caca.c ou catalogo.c.
__attribute__((weak)) int caca_n(void) { return 0; }
__attribute__((weak)) int caca_info(int i, CacaInfo *saida) { (void)i; (void)saida; return 0; }
__attribute__((weak)) int caca_n_filmes(int i) { (void)i; return 0; }
__attribute__((weak)) int caca_filme(int i, int j, CacaFilme *saida) {
  (void)i; (void)j; (void)saida; return 0;
}
__attribute__((weak)) int caca_proximo_filme(int i, CacaFilme *saida) {
  (void)i; (void)saida; return -1;
}
__attribute__((weak)) int caca_criar(int tipo, long alvo, const char *lista,
                                     const char *nome, const char *foto) {
  (void)tipo; (void)alvo; (void)lista; (void)nome; (void)foto; return -1;
}
__attribute__((weak)) void caca_parar(int i) { (void)i; }
__attribute__((weak)) void caca_alternar_escopo(int i, int bit) { (void)i; (void)bit; }
__attribute__((weak)) int caca_alternar(int i, int marca) { (void)i; (void)marca; return 0; }
__attribute__((weak)) void caca_chave(int tipo, long alvo, const char *lista,
                                      char *dst, size_t tam) {
  (void)tipo; (void)alvo; (void)lista;
  if (dst && tam) dst[0] = 0;
}
__attribute__((weak)) int caca_por_chave(const char *chave) { (void)chave; return -1; }
__attribute__((weak)) int caca_n_trilhas(void) { return 0; }
__attribute__((weak)) int caca_trilha(int i, CacaTrilha *saida) {
  (void)i; (void)saida; return 0;
}
__attribute__((weak)) unsigned caca_revisao(void) { return 0u; }
__attribute__((weak)) int caca_aviso_recente(const char *chave, unsigned janelaMs) {
  (void)chave; (void)janelaMs; return 0;
}
__attribute__((weak)) int cat_indice_por_imdb(const char *imdb) { (void)imdb; return -1; }
__attribute__((weak)) const CatItem *cat_item(int idx) { (void)idx; return NULL; }

#define Q_W              1920.0f
#define Q_H              1080.0f
#define MG               0.0f
#define ABRIR_MS         320.0f
#define FECHAR_MS        180.0f
#define PILULA_H          54.0f
#define PILULA_PAD        20.0f
#define ICONE             24.0f
#define MAX_ITENS         48
#define MAX_FOCOS        900
#define BACK_DEBOUNCE_MS 250
#define AVISO_S           6.0f
#define AVISO_FADE_MS    220.0f
#define LINHAS_VISIVEIS  linhasVis
#define MODAL_LINHAS      7
#define MODAL_H         712.0f
#define RAIL_CARD_W      148.0f
#define RAIL_CARD_H      222.0f
#define RAIL_CARD_GAP     24.0f
#define RAIL_STEP        (RAIL_CARD_W + RAIL_CARD_GAP)

enum {
  V_HUB  = CONQUISTAS_VISTA_HUB,
  V_FAM  = CONQUISTAS_VISTA_FAMILIAS,
  V_DET  = CONQUISTAS_VISTA_DETALHE,
  V_JDET = CONQUISTAS_VISTA_JORNADA_DETALHE
};
enum { A_SECRETAS = A_PREMIOS, A_COMUNIDADE = A_EXPLORACAO, A_N = 5 };
enum { HUB_JORNADAS = 0, HUB_CONQUISTAS = 1 };
enum {
  B_VOLTAR = 1,
  B_FAMS,
  B_ORDEM,
  B_RETOMAR,
  B_FECHAR,
  B_DET_TRILHA,
  T_HUB_JOR = 7,
  T_HUB_CONQ = 8,
  T_ABA0 = 10,          // 10..14 (filtros da aba Conquistas)
  B_JOR_ANT = 16,
  B_JOR_PROX = 17,
  B_JOR_CACAR = 18,
  B_JOR_NOVA = 19,
  B_JOR_VER = 20,
  B_JOR_HOME = 21,
  B_JOR_DET = 22,
  B_JOR_LATERAL = 23,
  B_JOR_COMECAR = 24,
  B_SUG0 = 25,          // 25..27 (ate 3 sugestoes do Diario)
  F_CARD0 = 30,         // 30..35 (6 familias)
  B_DEC0 = 40,          // 40..50 (11 decadas 1920..2020)
  B_DET_VER = 55,
  B_SW_HOME = 56,
  B_SW_COL = 57,
  B_SW_DOC = 58,
  B_SW_CURTA = 59,
  B_SW_AMIGOS = 60,
  B_SW_PARAR = 61,
  B_FIL_ORDEM = 62,
  B_FIL_FALTA = 63,
  B_MOD_FECHAR = 65,
  B_MOD_ITEM0 = 70,     // 70..76 (MODAL_LINHAS linhas)
  C_CARD0 = 100,        // 100..(100+CQ_MAX-1)
  B_FILME0 = 400        // 400.. (cartazes no Detalhe da Jornada)
};

typedef struct { int id; GfxRect r; } Item;
typedef struct { int r, g, b; } Tinta;

static int   aberto, view, hubSub = HUB_CONQUISTAS, aba, ordem, famF = -1, topo, foco, detIdx, famAnt;
static float detP, detV, entrada, tempo, scrollY, scrollV, tabSel, tabFoco;
static float focos[MAX_FOCOS];
static int   vistaAnim = -1;
static float qf(int id) { return (id >= 0 && id < MAX_FOCOS) ? focos[id] : 0.0f; }
static Uint32 backUltimo;
static int    backPressionado, backVisto;
static CqEstado st;
static int    vis[CQ_MAX], nvis;
static float  ox, oy, largura, gradeW;
static int    colunas = 3, linhasVis = 3;

// Estado especifico de Jornadas, Mapa interativo, Modal e Detalhe.
static int        jorIdx, mapaDecada = -1;
static int        modalNova, modalOff, modalAntFoco;
static int        jdetSoFalta;
static float      jdetScrollX, jdetScrollV, jdetScrollAlvo;
static int        jdetMap[CACA_FILMES_MAX], jdetNMap, jdetProxMapIdx = -1;
static CqSugestao sugs[3];
static int        nSug;
static unsigned   jorRevUlt;
static int        pediuTitulo, pediuBusca;
static char       pediuImdb[32];
static CacaFilme  pediuFilme;

// Aviso pos-creditos.
static int      avAberto, avFam, avNivel, avVistos, avTotal, avBackPress;
static float    avTempo, avAlfa;
static Uint32   avBackUltimo;
static char     avChave[96], avTitulo[96], avSub[128];
static unsigned avArmadoMs;

static const Tinta COR_FAM[CQ_FAM_N] = {
  {47,158,152}, {197,138,58}, {79,134,214}, {194,165,58}, {138,111,214}, {212,82,74}
};
static const char *ICO_FAM[CQ_FAM_N] = {
  "aj_list-ordered", "aj_clapperboard", "aj_compass",
  "aj_star", "aj_users", "aj_moon"
};

typedef struct { const char *nome, *desc; int breve; } FamLinha;
typedef struct { const char *nome, *lema; FamLinha l[3]; } FamInfo;
static const FamInfo FAM[CQ_FAM_N] = {
  { "Trilhas e listas", "termine uma jornada", {
      { "Primeiro passo", "Veja o primeiro filme de uma trilha", 0 },
      { "Trilha completa", "Veja todos os filmes de uma trilha", 0 },
      { "Lista concluída", "Termine uma lista com 10 filmes ou mais", 0 } } },
  { "Diretores", "conheça uma obra inteira", {
      { "De ponta a ponta", "Veja todos os longas de um diretor", 0 },
      { "Retrospectiva", "Veja 5 filmes de um diretor, em ordem", 0 },
      { "Mesmo olhar", "Veja 3 filmes seguidos do mesmo diretor", 0 } } },
  { "Explorador", "saia da sua rota", {
      { "Décadas", "Veja filmes de 8 décadas diferentes", 0 },
      { "Volta ao mundo", "Veja filmes de 10 países", 0 },
      { "Do silêncio", "Veja 3 filmes anteriores a 1930", 0 } } },
  { "Prêmios · Caça", "os vencedores, em ordem", {
      { "Melhor Filme, em ordem", "Os vencedores do Oscar de Melhor Filme", 0 },
      { "Top 250", "Veja 25, 50, 100 ou 250 do top do TMDB", 0 },
      { "Melhor Filme Internacional", "Os vencedores do Oscar Internacional", 0 } } },
  { "Comunidade", "acompanhe com amigos", {
      { "Amigos na trilha", "Veja jornadas que seus amigos acompanham", 0 },
      { "Perfil público", "Compartilhe suas conquistas no perfil", 0 },
      { "Lista adotada", "Pessoas acompanham a mesma jornada", 1 } } },
  { "Temporadas", "opcional, sem pressa", {
      { "Outubro do terror", "Oito filmes de terror, no seu tempo", 1 },
      { "Março das diretoras", "Trilha de março, aberta o ano todo", 1 },
      { "Palma em maio", "Trilha de maio, com o Festival de Cannes", 1 } } },
};

static const char *const PASSOS_REGUA[CQ_NIVEIS] = {
  "1º passo", "Metade", "Quase lá", "Completa", "Em ordem"
};

static const Tinta PRI = { 243, 242, 239 };
static const Tinta SEC = { 186, 192, 204 };
static const Tinta MUDO = { 150, 156, 168 };
static const Tinta VERDE = { 47, 158, 152 };
static const Tinta OURO = { 214, 174, 72 };

static unsigned agoraMonoMs(void) {
#if !defined(__STRICT_ANSI__) && defined(CLOCK_MONOTONIC)
  struct timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
    unsigned ms = (unsigned)((unsigned long long)ts.tv_sec * 1000ULL +
                             (unsigned long long)(ts.tv_nsec / 1000000L));
    return ms ? ms : 1u;
  }
#endif
  {
    unsigned ms = (unsigned)((unsigned long long)time(NULL) * 1000ULL);
    return ms ? ms : 1u;
  }
}

int conquistas_aberto(void) { return aberto; }
int conquistas_vista(void) { return view; }
int conquistas_foco(void) { return foco; }
int conquistas_aba(void) { return aba; }
int conquistas_topo(void) { return topo; }
int conquistas_filtradas(void) { return nvis; }
int conquistas_abrir_trilha(const char *chave) { return trilhas_abrir(chave); }

int conquistas_pediu_titulo(char *imdb, size_t tam, CacaFilme *filmeOut) {
  if (!pediuTitulo) return 0;
  pediuTitulo = 0;
  if (imdb && tam > 0) snprintf(imdb, tam, "%s", pediuImdb);
  if (filmeOut) *filmeOut = pediuFilme;
  return 1;
}

int conquistas_pediu_busca(void) {
  if (!pediuBusca) return 0;
  pediuBusca = 0;
  return 1;
}

void conquistas_teste_esquecer(void) {
  aberto = 0; entrada = 0.0f; view = V_HUB; hubSub = HUB_CONQUISTAS;
  aba = A_TODAS; ordem = 0; famF = -1; topo = 0;
  foco = B_VOLTAR; detIdx = 0; detP = detV = 0.0f; scrollY = scrollV = 0.0f;
  tabSel = tabFoco = 0.0f; vistaAnim = -1; tempo = 0.0f;
  jorIdx = 0; mapaDecada = -1; modalNova = 0; modalOff = 0;
  jdetSoFalta = 0; jdetScrollX = jdetScrollV = jdetScrollAlvo = 0.0f;
  jdetNMap = 0; jdetProxMapIdx = -1;
  nSug = 0; jorRevUlt = 0;
  pediuTitulo = 0; pediuBusca = 0; pediuImdb[0] = 0;
  memset(&pediuFilme, 0, sizeof pediuFilme);
  memset(&st, 0, sizeof st);
  nvis = 0; memset(focos, 0, sizeof focos);
  avAberto = 0; avTempo = 0.0f; avAlfa = 0.0f; avArmadoMs = 0; avChave[0] = 0;
  avBackPress = 0; avBackUltimo = 0;
  backPressionado = backVisto = 0; backUltimo = 0;
}

// --------------------------------------------------------------- dados / filtros
static int ganha(const CqEntrada *e) { return e->nivel >= 1; }
static int andando(const CqEntrada *e) { return e->total > 0 && e->vistos < e->total; }

static int pertence(const CqEntrada *e, int a) {
  switch (a) {
    case A_GANHAS:     return ganha(e);
    case A_ANDAMENTO:  return andando(e);
    case A_PREMIOS:    return e->familia == CQ_FAM_PREMIO;
    case A_EXPLORACAO: return e->familia == CQ_FAM_EXPLORADOR || e->familia == CQ_FAM_TRILHA;
    default:           return 1;
  }
}

static int chave_ordem(const CqEntrada *e) {
  int f = andando(e) ? e->total - e->vistos : 9999;
  return ordem ? -e->nivel * 10000 - (e->vistos * 100 / (e->total ? e->total : 1)) : f;
}

static void filtrar(void) {
  int i, j;
  nvis = 0;
  for (i = 0; i < st.n; i++) {
    const CqEntrada *e = &st.e[i];
    if (famF >= 0 && e->familia != famF) continue;
    if (!pertence(e, aba)) continue;
    vis[nvis++] = i;
  }
  for (i = 1; i < nvis; i++) {
    int k = vis[i], ck = chave_ordem(&st.e[k]);
    for (j = i; j > 0 && chave_ordem(&st.e[vis[j - 1]]) > ck; j--) vis[j] = vis[j - 1];
    vis[j] = k;
  }
}

static int contar(int a) {
  int i, n = 0;
  for (i = 0; i < st.n; i++) {
    const CqEntrada *e = &st.e[i];
    if (famF >= 0 && e->familia != famF) continue;
    if (pertence(e, a)) n++;
  }
  if (a == A_EXPLORACAO && n == 0 && famF < 0) n = cqd_comunidade();
  return n;
}

static int cand_retomar(void) {
  int i, m = -1, mf = 9999;
  for (i = 0; i < st.n; i++) {
    const CqEntrada *e = &st.e[i];
    if (!andando(e) || !e->vistos) continue;
    if (!cqd_trilha_buscar(e->chave) && caca_por_chave(e->chave) < 0) continue;
    if (e->total - e->vistos < mf) { mf = e->total - e->vistos; m = i; }
  }
  if (m >= 0) return m;
  for (i = 0; i < st.n; i++) {
    if (cqd_trilha_buscar(st.e[i].chave) || caca_por_chave(st.e[i].chave) >= 0) return i;
  }
  return -1;
}

static int retomar_ligado(void) {
  int c = cand_retomar();
  return c >= 0 && (cqd_trilha_buscar(st.e[c].chave) != NULL || caca_por_chave(st.e[c].chave) >= 0);
}

static int alvo_nivel(const CqEntrada *e, int n) {
  if (n == 1) return e->total > 0 ? 1 : 1;
  if (n == 2) return e->total > 0 ? (e->total + 1) / 2 : 1;
  if (n == 3) return e->total > 0 ? (e->total * 3 + 3) / 4 : 1;
  return e->total > 0 ? e->total : 1;
}

static const char *tipo_jornada_txt(int tipo) {
  switch (tipo) {
    case CACA_DIRECAO:     return i18n("Direção");
    case CACA_ATUACAO:     return i18n("Atuação");
    case CACA_SAGA:        return i18n("Saga");
    case CACA_TOP_TMDB:    return i18n("Coleção");
    case CACA_LISTA_TRAKT: return i18n("Lista");
    case CACA_TRILHA:      return i18n("Trilha");
    default:               return i18n("Jornada");
  }
}

static int nivel_caca(const CacaInfo *ci) {
  int dg = ci->ganhos | ci->degraus;
  if (dg & CONQ_ORDEM) return 5;
  if (dg & CONQ_COMPLETA) return 4;
  if (dg & CONQ_QUASE) return 3;
  if (dg & CONQ_METADE) return 2;
  if (dg & CONQ_PRIMEIRO) return 1;
  return cqregra_nivel(ci->vistos, ci->total, 0);
}

static int fam_caca(int tipo, const char *chave) {
  if (tipo == CACA_DIRECAO || tipo == CACA_ATUACAO) return CQ_FAM_DIRETOR;
  if (tipo == CACA_TRILHA && chave &&
      (strstr(chave, "oscar") || strstr(chave, "premio") || strstr(chave, "award")))
    return CQ_FAM_PREMIO;
  return CQ_FAM_TRILHA;
}

static void reconstruir_rail_jdet(int snap) {
  int n = caca_n_filmes(jorIdx);
  int j, rawProx = -1;
  jdetNMap = 0;
  jdetProxMapIdx = -1;
  if (jorIdx < 0 || jorIdx >= caca_n() || n <= 0) {
    jdetScrollX = jdetScrollV = jdetScrollAlvo = 0.0f;
    return;
  }
  rawProx = caca_proximo_filme(jorIdx, NULL);
  for (j = 0; j < n && jdetNMap < CACA_FILMES_MAX; j++) {
    CacaFilme f;
    if (!caca_filme(jorIdx, j, &f)) continue;
    if (jdetSoFalta && f.visto) continue;
    if (j == rawProx) jdetProxMapIdx = jdetNMap;
    jdetMap[jdetNMap++] = j;
  }
  if (jdetNMap <= 0) {
    jdetScrollX = jdetScrollV = jdetScrollAlvo = 0.0f;
    return;
  }
  int alvo = jdetProxMapIdx >= 0 ? jdetProxMapIdx : (jdetSoFalta ? 0 : jdetNMap - 1);
  float railW = largura > 200.0f ? largura : (Q_W - 2.0f * MG);
  float maxSc = (float)jdetNMap * RAIL_STEP - RAIL_CARD_GAP - railW;
  if (maxSc < 0.0f) maxSc = 0.0f;
  // Mantem os vistos imediatamente anteriores a esquerda e os proximos a direita.
  float pos = (float)alvo * RAIL_STEP - (railW * 0.36f - RAIL_CARD_W * 0.5f);
  if (pos < 0.0f) pos = 0.0f;
  if (pos > maxSc) pos = maxSc;
  jdetScrollAlvo = pos;
  if (snap || ajustes_animacoes_reduzidas()) {
    jdetScrollX = pos;
    jdetScrollV = 0.0f;
  }
}

static void garantir_rail_card_visivel(int m) {
  float railW = largura > 200.0f ? largura : (Q_W - 2.0f * MG);
  float maxSc = (float)jdetNMap * RAIL_STEP - RAIL_CARD_GAP - railW;
  if (maxSc < 0.0f) maxSc = 0.0f;
  float left = (float)m * RAIL_STEP;
  float right = left + RAIL_CARD_W;
  if (left < jdetScrollAlvo + 24.0f) {
    jdetScrollAlvo = left - 24.0f;
    if (jdetScrollAlvo < 0.0f) jdetScrollAlvo = 0.0f;
  } else if (right > jdetScrollAlvo + railW - 24.0f) {
    jdetScrollAlvo = right - railW + 24.0f;
    if (jdetScrollAlvo > maxSc) jdetScrollAlvo = maxSc;
  }
}

// ------------------------------------------------------------------ layout
#define COL_W    470.0f
#define TABS_Y   ANC(236.0f)
#define GRADE_Y  (TABS_Y + PILULA_H + 22.0f)
#define PASSO_Y  232.0f
#define CARD_W   ((gradeW - (colunas - 1) * 20.0f) / colunas)
#define CARD_H   210.0f
#define COL_X    (MG + gradeW + 40.0f)
#define RODAPE_Y ANC(1018.0f)
#define RODAPE_H  56.0f

static void origem(void) {
  t21_inicio(&ox, &largura);
  colunas = 3; linhasVis = 3;
  gradeW = largura - COL_W - 40.0f;
  oy = 0.0f;
}

static GfxRect em(float x, float y, float w, float h) {
  return (GfxRect){ ox + x, oy + y, w, h };
}

static void poe(Item *it, int *n, int id, GfxRect r) {
  if (*n < MAX_ITENS) it[(*n)++] = (Item){ id, r };
}

static float larg_pilula(const char *s, const char *ic) {
  float w = txt_largura(TXT_V2_SEG, s) + PILULA_PAD * 2.0f;
  return ic ? w + ICONE + 10.0f : w;
}

static const char *const tabs[A_N] = {
  "Todas", "Ganhas", "Em andamento", "Prêmios", "Exploração"
};

static GfxRect r_voltar(void) {
  return em(MG, ANC(32.0f), larg_pilula(i18n("Voltar"), NULL), PILULA_H);
}

static GfxRect r_hub_seg(int s) {
  const char *lblJ = i18n("Jornadas");
  const char *lblC = i18n("Conquistas");
  float wJ = larg_pilula(lblJ, NULL);
  float wC = larg_pilula(lblC, NULL);
  float tot = wJ + wC + 8.0f;
  float x0 = MG + largura - tot;
  if (s == HUB_JORNADAS) return em(x0, ANC(132.0f), wJ, PILULA_H);
  return em(x0 + wJ + 8.0f, ANC(132.0f), wC, PILULA_H);
}

static GfxRect r_fams(void) {
  const char *l = i18n(famF >= 0 ? "Ver famílias" : "Todas as famílias");
  float w = larg_pilula(l, "aj_folders");
  return em(MG + largura - w, ANC(32.0f), w, PILULA_H);
}

static GfxRect r_aba(int a) {
  float x = MG;
  for (int i = 0; i < A_N; i++) {
    char b[16];
    snprintf(b, sizeof b, "%d", contar(i));
    float w = txt_largura(TXT_V2_SEG, i18n(tabs[i])) + 32.0f;
    if (i) w += 8.0f + txt_largura(TXT_ILHA_NUM, b);
    if (i == a) return em(x, TABS_Y, w, PILULA_H);
    x += w + 8.0f;
  }
  return em(MG, TABS_Y, 80.0f, PILULA_H);
}

static GfxRect r_ordem(void) {
  const char *l = i18n(ordem ? "Mais perto" : "Por nível");
  float w = larg_pilula(l, "aj_funnel");
  return em(MG + gradeW - w, TABS_Y, w, PILULA_H);
}

static GfxRect r_card(int i) {
  int lin = i / colunas - topo;
  return em(MG + (float)(i % colunas) * (CARD_W + 20.0f),
            GRADE_Y + (float)lin * PASSO_Y, CARD_W, CARD_H);
}

static int card_visivel(int i) {
  int lin = i / colunas - topo;
  return lin >= 0 && lin < LINHAS_VISIVEIS;
}

static GfxRect r_famcard(int i) {
  float w = (largura - 48.0f) / 3.0f, h = 290.0f;
  return em(MG + (float)(i % 3) * (w + 24.0f), ANC(248.0f) + (float)(i / 3) * (h + 24.0f), w, h);
}

static GfxRect r_retomar_card(void) {
  return em(COL_X, GRADE_Y, COL_W, 248.0f);
}

static GfxRect r_retomar_btn(void) {
  return em(COL_X + 20.0f, GRADE_Y + 178.0f, COL_W - 40.0f, 50.0f);
}

static GfxRect r_mapa_card(void) {
  return em(COL_X, GRADE_Y + 266.0f, COL_W, 412.0f);
}

static GfxRect r_decada_btn(int d) {
  int row = d < 6 ? 0 : 1;
  int col = d < 6 ? d : (d - 6);
  float bw = 66.0f, gap = 6.0f, bh = 46.0f;
  return em(COL_X + 22.0f + (float)col * (bw + gap),
            GRADE_Y + 324.0f + (float)row * (bh + 8.0f), bw, bh);
}

static GfxRect r_fechar(void) {
  float w = fminf(920.0f, largura - 120.0f), h = 680.0f;
  float x0 = MG + (largura - w) * 0.5f, y0 = (NV_TELA_H - h) * 0.5f;
  float bw = larg_pilula(i18n("Fechar"), NULL);
  return em(x0 + w - 40.0f - bw, y0 + 36.0f, bw, PILULA_H);
}

static GfxRect r_trilha(void) {
  float w = fminf(920.0f, largura - 120.0f), h = 680.0f;
  float x0 = MG + (largura - w) * 0.5f, y0 = (NV_TELA_H - h) * 0.5f;
  float rx = x0 + 340.0f, rw = w - 380.0f;
  return em(rx, y0 + h - 94.0f, fminf(340.0f, rw), PILULA_H);
}

// Coordenadas da aba Jornadas.
#define JOR_BAR_Y   ANC(228.0f)
#define JOR_HERO_Y  ANC(298.0f)
#define JOR_HERO_H  416.0f
#define JOR_MAIN_W  1130.0f
#define JOR_SUG_Y   ANC(784.0f)
#define JOR_SUG_H   204.0f

static GfxRect r_jor_ant(void) {
  return em(MG + 230.0f, JOR_BAR_Y, 52.0f, 52.0f);
}

static GfxRect r_jor_prox(void) {
  return em(MG + 370.0f, JOR_BAR_Y, 52.0f, 52.0f);
}

static GfxRect r_jor_nova(void) {
  float w = larg_pilula(i18n("+ Nova trilha / Coleção"), NULL);
  return em(MG + largura - w, JOR_BAR_Y, w, 52.0f);
}

static GfxRect r_jor_cacar(void) {
  GfxRect nv = r_jor_nova();
  float w = larg_pilula(i18n("+ Caçar pessoa"), NULL);
  return em((nv.x - ox) - w - 12.0f, JOR_BAR_Y, w, 52.0f);
}

static GfxRect r_jor_main(void) {
  return em(MG, JOR_HERO_Y, caca_n() > 0 ? JOR_MAIN_W : largura, JOR_HERO_H);
}

static GfxRect r_jor_ver(void) {
  float w = larg_pilula(i18n("Próximo a ver"), "aj_play");
  return em(MG + 216.0f, JOR_HERO_Y + JOR_HERO_H - 78.0f, w, 54.0f);
}

static GfxRect r_jor_home(int active) {
  GfxRect v = r_jor_ver();
  float w = larg_pilula(i18n(active ? "Na Home" : "Fixar na Home"), "aj_pin");
  return em((v.x - ox) + v.w + 14.0f, JOR_HERO_Y + JOR_HERO_H - 78.0f, w, 54.0f);
}

static GfxRect r_jor_det(int active) {
  GfxRect h = r_jor_home(active);
  float w = larg_pilula(i18n("Detalhes"), "aj_list-ordered");
  return em((h.x - ox) + h.w + 14.0f, JOR_HERO_Y + JOR_HERO_H - 78.0f, w, 54.0f);
}

static GfxRect r_jor_lateral(void) {
  return em(MG + JOR_MAIN_W + 24.0f, JOR_HERO_Y, largura - JOR_MAIN_W - 24.0f, JOR_HERO_H);
}

static GfxRect r_jor_comecar(void) {
  float w = larg_pilula(i18n(nSug > 0 ? "Começar jornada" : "Caçar pessoa"), "aj_play");
  return em(MG + 232.0f, JOR_HERO_Y + JOR_HERO_H - 94.0f, w, 54.0f);
}

static GfxRect r_sug(int i) {
  float gap = 24.0f, w = (largura - 2.0f * gap) / 3.0f;
  return em(MG + (float)i * (w + gap), JOR_SUG_Y, w, JOR_SUG_H);
}

static GfxRect r_mod_fechar(void) {
  float x0 = (largura - 960.0f) * 0.5f, y0 = (NV_TELA_H - MODAL_H) * 0.5f;
  float bw = larg_pilula(i18n("Fechar"), NULL);
  return em(x0 + 960.0f - 32.0f - bw, y0 + 28.0f, bw, 50.0f);
}

static GfxRect r_mod_item(int slot) {
  float x0 = (largura - 960.0f) * 0.5f, y0 = (NV_TELA_H - MODAL_H) * 0.5f;
  return em(x0 + 32.0f, y0 + 104.0f + (float)slot * 84.0f, 896.0f, 72.0f);
}

// Coordenadas do Detalhe da Jornada.
#define JDET_HERO_Y   ANC(118.0f)
#define JDET_HERO_H   350.0f
#define JDET_SW_Y     ANC(486.0f)
#define JDET_FIL_Y    ANC(564.0f)
#define JDET_RAIL_Y   ANC(632.0f)

static GfxRect r_jdet_ver(void) {
  CacaFilme pf;
  char lbl[160];
  if (caca_proximo_filme(jorIdx, &pf) >= 0) {
    int ano = pf.data > 1000 ? (int)(pf.data / 10000L) : 0;
    if (ano > 0) snprintf(lbl, sizeof lbl, i18n("Próximo a ver: %s (%d)"), pf.titulo, ano);
    else snprintf(lbl, sizeof lbl, i18n("Próximo a ver: %s"), pf.titulo);
  } else {
    snprintf(lbl, sizeof lbl, "%s", i18n("Jornada concluída"));
  }
  float w = fminf(780.0f, larg_pilula(lbl, "aj_play"));
  return em(MG + 216.0f, JDET_HERO_Y + JDET_HERO_H - 76.0f, w, 54.0f);
}

static void layout_jdet_switches(int *idsOut, GfxRect *rOut, int *nOut) {
  CacaInfo ci;
  int hasInfo = caca_info(jorIdx, &ci);
  int pessoa = hasInfo && (ci.tipo == CACA_DIRECAO || ci.tipo == CACA_ATUACAO);
  float x = MG;
  int n = 0;

  struct { int id; const char *txt, *ic; int show; } defs[] = {
    { B_SW_HOME,   (hasInfo && (ci.flags & CACA_F_FILEIRA)) ? "Na Home" : "Fixar na Home", "aj_pin", 1 },
    { B_SW_COL,    (hasInfo && (ci.flags & CACA_F_COLECAO)) ? "Coleção na Home" : "Criar coleção", "aj_folders", 1 },
    { B_SW_DOC,    "+ Documentários", "aj_film", pessoa },
    { B_SW_CURTA,  "+ Curtas", "aj_clapperboard", pessoa },
    { B_SW_AMIGOS, (hasInfo && (ci.flags & CACA_F_PRIVADA)) ? "Privado" : "Amigos veem", "aj_users", 1 },
    { B_SW_PARAR,  "Parar", "aj_x", 1 },
  };
  for (size_t i = 0; i < sizeof defs / sizeof defs[0]; i++) {
    if (!defs[i].show) continue;
    float w = larg_pilula(i18n(defs[i].txt), defs[i].ic);
    idsOut[n] = defs[i].id;
    rOut[n] = em(x, JDET_SW_Y, w, 50.0f);
    x += w + 12.0f;
    n++;
  }
  *nOut = n;
}

static GfxRect r_fil_ordem(void) {
  float wO = larg_pilula(i18n("Ordem de lançamento"), NULL);
  float wF = larg_pilula(i18n("Só o que falta"), NULL);
  return em(MG + largura - wO - wF - 10.0f, JDET_FIL_Y, wO, 48.0f);
}

static GfxRect r_fil_falta(void) {
  float wF = larg_pilula(i18n("Só o que falta"), NULL);
  return em(MG + largura - wF, JDET_FIL_Y, wF, 48.0f);
}

static GfxRect r_filme_card(int m) {
  float x = MG + (float)m * RAIL_STEP - jdetScrollX;
  return em(x, JDET_RAIL_Y, RAIL_CARD_W, 304.0f);
}

static int montar(Item *it) {
  int n = 0, i;
  if (view == V_DET) {
    poe(it, &n, B_FECHAR, r_fechar());
    if (detIdx >= 0 && detIdx < st.n &&
        (cqd_trilha_buscar(st.e[detIdx].chave) || caca_por_chave(st.e[detIdx].chave) >= 0))
      poe(it, &n, B_DET_TRILHA, r_trilha());
    return n;
  }
  if (view == V_JDET) {
    int swIds[8]; GfxRect swRs[8]; int nSw = 0;
    poe(it, &n, B_VOLTAR, r_voltar());
    poe(it, &n, B_DET_VER, r_jdet_ver());
    layout_jdet_switches(swIds, swRs, &nSw);
    for (i = 0; i < nSw; i++) poe(it, &n, swIds[i], swRs[i]);
    poe(it, &n, B_FIL_ORDEM, r_fil_ordem());
    poe(it, &n, B_FIL_FALTA, r_fil_falta());
    float clipL = ox + MG, clipR = ox + MG + largura;
    for (i = 0; i < jdetNMap && n < MAX_ITENS; i++) {
      GfxRect r = r_filme_card(i);
      float x0 = r.x < clipL ? clipL : r.x;
      float x1 = (r.x + r.w) > clipR ? clipR : (r.x + r.w);
      if (x1 <= x0) continue;
      r.x = x0;
      r.w = x1 - x0;
      if (r.w >= 44.0f) poe(it, &n, B_FILME0 + i, r);
    }
    return n;
  }
  if (view == V_HUB && hubSub == HUB_JORNADAS && modalNova) {
    int nt = caca_n_trilhas();
    int visM = nt - modalOff;
    if (visM > MODAL_LINHAS) visM = MODAL_LINHAS;
    poe(it, &n, B_MOD_FECHAR, r_mod_fechar());
    for (i = 0; i < visM; i++) poe(it, &n, B_MOD_ITEM0 + i, r_mod_item(i));
    return n;
  }

  poe(it, &n, B_VOLTAR, r_voltar());
  if (view == V_HUB) {
    poe(it, &n, T_HUB_JOR, r_hub_seg(HUB_JORNADAS));
    poe(it, &n, T_HUB_CONQ, r_hub_seg(HUB_CONQUISTAS));
    if (hubSub == HUB_JORNADAS) {
      int cn = caca_n();
      if (cn > 1) {
        poe(it, &n, B_JOR_ANT, r_jor_ant());
        poe(it, &n, B_JOR_PROX, r_jor_prox());
      }
      poe(it, &n, B_JOR_CACAR, r_jor_cacar());
      poe(it, &n, B_JOR_NOVA, r_jor_nova());
      if (cn > 0) {
        CacaInfo cur;
        int fix = caca_info(jorIdx, &cur) && (cur.flags & CACA_F_FILEIRA);
        poe(it, &n, B_JOR_VER, r_jor_ver());
        poe(it, &n, B_JOR_HOME, r_jor_home(fix));
        poe(it, &n, B_JOR_DET, r_jor_det(fix));
        poe(it, &n, B_JOR_LATERAL, r_jor_lateral());
      } else {
        poe(it, &n, B_JOR_COMECAR, r_jor_comecar());
      }
      for (i = 0; i < nSug && i < 3; i++) poe(it, &n, B_SUG0 + i, r_sug(i));
      return n;
    }

    if (!ajustes_conquistas()) return n;
    poe(it, &n, B_FAMS, r_fams());
    for (i = 0; i < A_N; i++) poe(it, &n, T_ABA0 + i, r_aba(i));
    poe(it, &n, B_ORDEM, r_ordem());
    for (i = 0; i < nvis; i++) if (card_visivel(i)) poe(it, &n, C_CARD0 + i, r_card(i));
    if (cand_retomar() >= 0) poe(it, &n, B_RETOMAR, r_retomar_btn());
    for (i = 0; i < CQD_DECADAS; i++) poe(it, &n, B_DEC0 + i, r_decada_btn(i));
  } else if (view == V_FAM) {
    for (i = 0; i < CQ_FAM_N; i++) poe(it, &n, F_CARD0 + i, r_famcard(i));
  }
  return n;
}

int conquistas_teste_itens(int *ids, GfxRect *rs, int max) {
  TXT_INI();
  origem();
  Item it[MAX_ITENS];
  int n = montar(it), i;
  for (i = 0; i < n && i < max; i++) {
    float k = gfx_escala();
    ids[i] = it[i].id;
    rs[i] = (GfxRect){ it[i].r.x * k, it[i].r.y * k, it[i].r.w * k, it[i].r.h * k };
  }
  TXT_FIM();
  return i;
}

// --------------------------------------------------------------- foco / eventos
static void garantir_visivel(void) {
  if (foco >= C_CARD0 && foco < C_CARD0 + CQ_MAX) {
    int lin = (foco - C_CARD0) / colunas;
    if (lin < topo) topo = lin;
    if (lin > topo + LINHAS_VISIVEIS - 1) topo = lin - (LINHAS_VISIVEIS - 1);
  }
}

static void mover_geo(int dx, int dy) {
  Item it[MAX_ITENS];
  int n = montar(it), i, cur = -1, melhor = -1;
  float cx, cy, bs = 1e9f;
  if (n <= 0) return;
  for (i = 0; i < n; i++) if (it[i].id == foco) cur = i;
  if (cur < 0) { foco = it[0].id; return; }
  cx = it[cur].r.x + it[cur].r.w * 0.5f;
  cy = it[cur].r.y + it[cur].r.h * 0.5f;
  for (i = 0; i < n; i++) {
    float ax, ay, along, cross, s;
    if (i == cur) continue;
    ax = it[i].r.x + it[i].r.w * 0.5f - cx;
    ay = it[i].r.y + it[i].r.h * 0.5f - cy;
    along = ax * (float)dx + ay * (float)dy;
    cross = dx ? fabsf(ay) : fabsf(ax);
    if (along < 1.0f) continue;
    s = along + 3.0f * cross;
    if (s < bs) { bs = s; melhor = i; }
  }
  if (melhor >= 0) foco = it[melhor].id;
}

static void mover(int dx, int dy) {
  if (view == V_DET) { mover_geo(dx, dy); return; }

  if (view == V_HUB && hubSub == HUB_JORNADAS && modalNova) {
    int nt = caca_n_trilhas();
    if (dy != 0 && foco >= B_MOD_ITEM0 && foco < B_MOD_ITEM0 + MODAL_LINHAS) {
      int rel = foco - B_MOD_ITEM0;
      int absIdx = modalOff + rel + dy;
      if (absIdx < 0) { foco = B_MOD_FECHAR; return; }
      if (absIdx >= nt) return;
      if (absIdx < modalOff) modalOff = absIdx;
      else if (absIdx >= modalOff + MODAL_LINHAS) modalOff = absIdx - MODAL_LINHAS + 1;
      foco = B_MOD_ITEM0 + (absIdx - modalOff);
      return;
    }
    mover_geo(dx, dy);
    return;
  }

  if (view == V_JDET && foco >= B_FILME0 && dx != 0) {
    int cur = foco - B_FILME0;
    int nxt = cur + dx;
    if (nxt >= 0 && nxt < jdetNMap) {
      foco = B_FILME0 + nxt;
      garantir_rail_card_visivel(nxt);
      if (ajustes_animacoes_reduzidas()) jdetScrollX = jdetScrollAlvo;
    }
    return;
  }

  if (view == V_HUB && hubSub == HUB_CONQUISTAS && foco >= C_CARD0 && foco < C_CARD0 + CQ_MAX) {
    int i = foco - C_CARD0, col = i % colunas, lin = i / colunas, ni;
    filtrar();
    if (dx && col + dx >= 0 && col + dx < colunas && i + dx < nvis) {
      ni = i + dx;
      if (ni < nvis) foco = C_CARD0 + ni;
      return;
    }
    if (dy > 0 && lin >= topo + LINHAS_VISIVEIS - 1) {
      ni = i + colunas;
      if (ni >= nvis) { if (lin < (nvis - 1) / colunas) ni = nvis - 1; else return; }
      foco = C_CARD0 + ni;
      garantir_visivel();
      return;
    }
    if (dy < 0 && lin > 0) { foco = C_CARD0 + i - colunas; garantir_visivel(); return; }
  }
  mover_geo(dx, dy);
  garantir_visivel();
}

static void abrir_detalhe(int idx) { detIdx = idx; view = V_DET; foco = B_FECHAR; }

static void abrir_detalhe_jornada(int idx) {
  int cn = caca_n();
  if (idx < 0 || idx >= cn) return;
  jorIdx = idx;
  jdetSoFalta = 0;
  view = V_JDET;
  reconstruir_rail_jdet(1);
  foco = B_DET_VER;
}

static void iniciar_sugestao(int k) {
  if (k < 0 || k >= nSug) return;
  const CqSugestao *s = &sugs[k];
  int novo = caca_criar(s->tipo, s->alvo, s->lista, s->nome, "");
  if (novo >= 0) {
    jorIdx = novo;
    hubSub = HUB_JORNADAS;
    cqd_atualizar_local();
    cqd_carregar(&st);
    nSug = cqd_sugestoes_diario(sugs, 3);
    jorRevUlt = caca_revisao();
    foco = B_JOR_DET;
  }
}

static void iniciar_trilha_modal(int absIdx) {
  CacaTrilha ct;
  if (!caca_trilha(absIdx, &ct)) return;
  int novo = caca_criar(ct.tipo, ct.alvo, ct.lista, ct.nome, ct.foto);
  modalNova = 0;
  if (novo >= 0) {
    jorIdx = novo;
    hubSub = HUB_JORNADAS;
    cqd_atualizar_local();
    cqd_carregar(&st);
    nSug = cqd_sugestoes_diario(sugs, 3);
    jorRevUlt = caca_revisao();
    foco = B_JOR_VER;
  } else {
    foco = modalAntFoco ? modalAntFoco : B_JOR_NOVA;
  }
}

static void voltar(void) {
  if (view == V_DET) {
    int i;
    view = V_HUB;
    hubSub = HUB_CONQUISTAS;
    filtrar();
    foco = T_ABA0 + aba;
    for (i = 0; i < nvis; i++) if (vis[i] == detIdx) { foco = C_CARD0 + i; garantir_visivel(); }
  } else if (view == V_JDET) {
    view = V_HUB;
    hubSub = HUB_JORNADAS;
    nSug = cqd_sugestoes_diario(sugs, 3);
    foco = caca_n() > 0 ? B_JOR_DET : (nSug > 0 ? B_JOR_COMECAR : B_JOR_CACAR);
  } else if (view == V_HUB && hubSub == HUB_JORNADAS && modalNova) {
    modalNova = 0;
    foco = modalAntFoco ? modalAntFoco : B_JOR_NOVA;
  } else if (view == V_FAM) {
    view = V_HUB; hubSub = HUB_CONQUISTAS; foco = B_FAMS;
  } else if (famF >= 0) {
    famAnt = famF; famF = -1; aba = A_TODAS; topo = 0;
    view = V_FAM; foco = F_CARD0 + famAnt;
  } else {
    aberto = 0;
  }
}

static void ok(void) {
  if (foco == B_DET_TRILHA && view == V_DET) {
    const char *ch = (detIdx >= 0 && detIdx < st.n) ? st.e[detIdx].chave : "";
    int cidx = caca_por_chave(ch);
    if (cidx >= 0) { abrir_detalhe_jornada(cidx); return; }
    conquistas_abrir_trilha(ch);
    return;
  }
  if (view == V_DET) { voltar(); return; }
  if (foco == B_VOLTAR) { voltar(); return; }

  if (view == V_JDET) {
    if (foco == B_DET_VER) {
      CacaFilme pf;
      if (caca_proximo_filme(jorIdx, &pf) >= 0) {
        pediuFilme = pf;
        snprintf(pediuImdb, sizeof pediuImdb, "%s", pf.imdb);
        pediuTitulo = 1;
      }
      return;
    }
    if (foco == B_SW_HOME) { caca_alternar(jorIdx, CACA_F_FILEIRA); return; }
    if (foco == B_SW_COL)  { caca_alternar(jorIdx, CACA_F_COLECAO); return; }
    if (foco == B_SW_DOC)  {
      caca_alternar_escopo(jorIdx, CACA_ESC_DOC);
      reconstruir_rail_jdet(1);
      return;
    }
    if (foco == B_SW_CURTA) {
      caca_alternar_escopo(jorIdx, CACA_ESC_CURTA);
      reconstruir_rail_jdet(1);
      return;
    }
    if (foco == B_SW_AMIGOS) { caca_alternar(jorIdx, CACA_F_PRIVADA); return; }
    if (foco == B_SW_PARAR) {
      caca_parar(jorIdx);
      cqd_atualizar_local();
      cqd_carregar(&st);
      nSug = cqd_sugestoes_diario(sugs, 3);
      if (jorIdx >= caca_n()) jorIdx = caca_n() > 0 ? caca_n() - 1 : 0;
      view = V_HUB; hubSub = HUB_JORNADAS;
      foco = caca_n() > 0 ? B_JOR_VER : (nSug > 0 ? B_JOR_COMECAR : B_JOR_CACAR);
      return;
    }
    if (foco == B_FIL_ORDEM) { jdetSoFalta = 0; reconstruir_rail_jdet(1); return; }
    if (foco == B_FIL_FALTA) { jdetSoFalta = 1; reconstruir_rail_jdet(1); return; }
    if (foco >= B_FILME0) {
      int m = foco - B_FILME0;
      if (m >= 0 && m < jdetNMap) {
        CacaFilme f;
        if (caca_filme(jorIdx, jdetMap[m], &f)) {
          pediuFilme = f;
          snprintf(pediuImdb, sizeof pediuImdb, "%s", f.imdb);
          pediuTitulo = 1;
        }
      }
      return;
    }
    return;
  }

  if (view == V_HUB && hubSub == HUB_JORNADAS && modalNova) {
    if (foco == B_MOD_FECHAR) { modalNova = 0; foco = modalAntFoco ? modalAntFoco : B_JOR_NOVA; return; }
    if (foco >= B_MOD_ITEM0 && foco < B_MOD_ITEM0 + MODAL_LINHAS) {
      iniciar_trilha_modal(modalOff + (foco - B_MOD_ITEM0));
      return;
    }
    return;
  }

  if (foco == T_HUB_JOR) {
    hubSub = HUB_JORNADAS; famF = -1;
    nSug = cqd_sugestoes_diario(sugs, 3);
    if (jorIdx >= caca_n()) jorIdx = caca_n() > 0 ? caca_n() - 1 : 0;
    return;
  }
  if (foco == T_HUB_CONQ) {
    hubSub = HUB_CONQUISTAS;
    cqd_atualizar_local(); cqd_carregar(&st); filtrar();
    return;
  }

  if (view == V_HUB && hubSub == HUB_JORNADAS) {
    int cn = caca_n();
    if (foco == B_JOR_ANT && cn > 1) { jorIdx = (jorIdx + cn - 1) % cn; return; }
    if (foco == B_JOR_PROX && cn > 1) { jorIdx = (jorIdx + 1) % cn; return; }
    if (foco == B_JOR_CACAR) { pediuBusca = 1; conquistas_ocultar(); return; }
    if (foco == B_JOR_NOVA) {
      int nt = caca_n_trilhas();
      modalAntFoco = B_JOR_NOVA; modalNova = 1; modalOff = 0;
      foco = nt > 0 ? B_MOD_ITEM0 : B_MOD_FECHAR;
      return;
    }
    if (foco == B_JOR_VER && cn > 0) {
      CacaFilme pf;
      if (caca_proximo_filme(jorIdx, &pf) >= 0) {
        pediuFilme = pf;
        snprintf(pediuImdb, sizeof pediuImdb, "%s", pf.imdb);
        pediuTitulo = 1;
      } else {
        abrir_detalhe_jornada(jorIdx);
      }
      return;
    }
    if (foco == B_JOR_HOME && cn > 0) { caca_alternar(jorIdx, CACA_F_FILEIRA); return; }
    if (foco == B_JOR_DET && cn > 0) { abrir_detalhe_jornada(jorIdx); return; }
    if (foco == B_JOR_LATERAL) {
      if (cn > 1) { jorIdx = (jorIdx + 1) % cn; abrir_detalhe_jornada(jorIdx); }
      else { pediuBusca = 1; conquistas_ocultar(); }
      return;
    }
    if (foco == B_JOR_COMECAR) {
      if (nSug > 0) iniciar_sugestao(0);
      else { pediuBusca = 1; conquistas_ocultar(); }
      return;
    }
    if (foco >= B_SUG0 && foco < B_SUG0 + nSug) {
      iniciar_sugestao(foco - B_SUG0);
      return;
    }
    return;
  }

  if (foco == B_FAMS) { view = V_FAM; foco = F_CARD0; return; }
  if (foco == B_ORDEM) { ordem = !ordem; topo = 0; return; }
  if (foco == B_RETOMAR) {
    int c = cand_retomar();
    if (c >= 0 && retomar_ligado()) {
      int ci = caca_por_chave(st.e[c].chave);
      if (ci >= 0) abrir_detalhe_jornada(ci);
      else conquistas_abrir_trilha(st.e[c].chave);
    }
    return;
  }
  if (foco >= T_ABA0 && foco < T_ABA0 + A_N) { aba = foco - T_ABA0; topo = 0; filtrar(); return; }
  if (foco >= B_DEC0 && foco < B_DEC0 + CQD_DECADAS) { mapaDecada = foco - B_DEC0; return; }
  if (foco >= F_CARD0 && foco < F_CARD0 + CQ_FAM_N) {
    famF = foco - F_CARD0; aba = A_TODAS; topo = 0; view = V_HUB; hubSub = HUB_CONQUISTAS;
    filtrar();
    foco = nvis ? C_CARD0 : T_ABA0;
    return;
  }
  if (foco >= C_CARD0 && foco < C_CARD0 + CQ_MAX) {
    filtrar();
    if (foco - C_CARD0 < nvis) abrir_detalhe(vis[foco - C_CARD0]);
  }
}

void conquistas_abrir(void) {
  cqd_sincronizar_servidor();
  cqd_atualizar_local();
  cqd_carregar(&st);
  aberto = 1; view = V_HUB; hubSub = HUB_CONQUISTAS;
  aba = A_TODAS; ordem = 0; famF = -1; topo = 0; detIdx = 0;
  modalNova = 0; modalOff = 0; mapaDecada = -1;
  backPressionado = backVisto = 0;
  nSug = cqd_sugestoes_diario(sugs, 3);
  jorRevUlt = caca_revisao();
  filtrar();
  foco = ajustes_conquistas() ? (nvis ? C_CARD0 : T_ABA0) : B_VOLTAR;
  if (ajustes_animacoes_reduzidas()) entrada = 1.0f;
}

void conquistas_abrir_jornadas(int focoCaca) {
  cqd_sincronizar_servidor();
  cqd_atualizar_local();
  cqd_carregar(&st);
  aberto = 1; famF = -1; topo = 0; detIdx = 0; modalNova = 0; modalOff = 0;
  backPressionado = backVisto = 0;
  nSug = cqd_sugestoes_diario(sugs, 3);
  jorRevUlt = caca_revisao();
  filtrar();
  if (focoCaca >= 0 && focoCaca < caca_n()) {
    abrir_detalhe_jornada(focoCaca);
  } else {
    view = V_HUB;
    hubSub = HUB_JORNADAS;
    if (jorIdx >= caca_n()) jorIdx = 0;
    if (caca_n() > 0) foco = B_JOR_VER;
    else foco = nSug > 0 ? B_JOR_COMECAR : B_JOR_CACAR;
  }
  if (ajustes_animacoes_reduzidas()) entrada = 1.0f;
}

void conquistas_ocultar(void) { aberto = 0; entrada = 0; modalNova = 0; }

void conquistas_abrir_emblema(const char *chave) {
  conquistas_abrir();
  const CqEntrada *e = cqregra_buscar(&st, chave);
  if (!e) {
    const CqTrilha *tr = cqd_trilha_buscar(chave);
    if (!tr) return;
    cqregra_registrar(&st, chave, CQ_FAM_PREMIO, tr->nome, 0, 0, tr->n, 0);
    e = cqregra_buscar(&st, chave);
  }
  if (e) abrir_detalhe((int)(e - st.e));
}

static int eh_voltar(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
         e->key.keysym.scancode == NV_SCANCODE_BACK;
}

static void conquistas_evento_(const SDL_Event *e) {
  Uint32 agora = SDL_GetTicks();
  if (!aberto) { backPressionado = backVisto = 0; return; }
  if (e->type == SDL_KEYUP && eh_voltar(e)) {
    if (backPressionado) backPressionado = 0;
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  if (eh_voltar(e)) {
    if (e->key.repeat) return;
    if (!backVisto) backVisto = 1;
    else if (agora - backUltimo < BACK_DEBOUNCE_MS) return;
    backPressionado = 1; backUltimo = agora; voltar();
    return;
  }
  SDL_Keycode k = e->key.keysym.sym;
  if (k == SDLK_LEFT)       mover(-1, 0);
  else if (k == SDLK_RIGHT) mover( 1, 0);
  else if (k == SDLK_UP)    mover( 0,-1);
  else if (k == SDLK_DOWN)  mover( 0, 1);
  else if (k == SDLK_TAB) {
    if (view == V_HUB && !modalNova) {
      hubSub = (hubSub == HUB_JORNADAS) ? HUB_CONQUISTAS : HUB_JORNADAS;
      if (hubSub == HUB_JORNADAS) {
        nSug = cqd_sugestoes_diario(sugs, 3);
        foco = caca_n() > 0 ? B_JOR_VER : (nSug > 0 ? B_JOR_COMECAR : B_JOR_CACAR);
      } else {
        filtrar();
        foco = nvis ? C_CARD0 : T_ABA0;
      }
    }
  } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT) ok();
}

// ------------------------------------------------------------------ desenho helpers
static void cor_hex(Tinta t, float *r, float *g, float *b) {
  *r = (float)t.r / 255.0f; *g = (float)t.g / 255.0f; *b = (float)t.b / 255.0f;
}

static void texto(TxtEstilo est, const char *s, float x, float y, float maxW, Tinta t, float a) {
  TxtLinha l = txt_linha_corta(est, s, t.r, t.g, t.b, 255, maxW);
  txt_desenhar_alpha(l, x, y, a);
}

static void texto_dir(TxtEstilo est, const char *s, float xDir, float y, float maxW, Tinta t, float a) {
  TxtLinha l = txt_linha_corta(est, s, t.r, t.g, t.b, 255, maxW);
  txt_desenhar_alpha(l, xDir - (float)l.w, y, a);
}

static float bloco(TxtEstilo est, const char *s, Tinta t, float x, float y, float w, float lead, float a, int maxL) {
  return txt_bloco_corta(est, s, t.r, t.g, t.b, x, y, w, lead, a, maxL);
}

static void pt_foco(int id, int nada) { (void)nada; foco = id; }
static void pt_ativar(int id, int nada) { (void)nada; foco = id; ok(); }

static void alvo(GfxRect r, int id) {
  if (aberto && (view != V_DET || id == B_FECHAR || id == B_DET_TRILHA))
    ponteiro_alvo(r.x, r.y, r.w, r.h, pt_foco, pt_ativar, id, 0);
}

static void superficie(GfxRect r, float raioPx, float f, float a, Tinta *pri, Tinta *sec) {
  plrui_material_plano(r, raioPx, a);
  plrui_linha_foco(r, raioPx, f * a);
  if (pri) *pri = PRI;
  if (sec) *sec = SEC;
}

static void pilula(GfxRect r, const char *s, const char *ic, float foc, int sel, int apagada, float a) {
  Tinta pri = PRI;
  if (sel) {
    gfx_vidro_pilula_cheia(r, T21_R_PILL, foc, apagada ? a * 0.45f : a);
    plrui_linha_foco(r, T21_R_PILL, foc * a);
  } else {
    superficie(r, T21_R_PILL, foc, apagada ? a * 0.45f : a, &pri, NULL);
  }
  Tinta tc = apagada ? MUDO : pri;
  float x = r.x + PILULA_PAD;
  if (ic) {
    gfx_icone((GfxRect){ x, r.y + (r.h - ICONE) * 0.5f, ICONE, ICONE }, ic,
              1.0f, 1.0f, 1.0f, (apagada ? 0.55f : 0.90f) * a);
    x += ICONE + 10.0f;
  }
  float maxW = r.x + r.w - x - 12.0f;
  texto(TXT_V2_SEG, s, x, r.y + (r.h - 28.0f) * 0.5f, maxW > 20.0f ? maxW : 20.0f, tc, a);
}

static char dirArteCq[256];
void conquistas_arte_dir(const char *d) { snprintf(dirArteCq, sizeof dirArteCq, "%s", d && d[0] ? d : "."); }

static int objeto3d(GfxRect q, const CqEntrada *e, float a) {
  char f[48], p[320];
  GLuint t;
  if (!dirArteCq[0]) snprintf(dirArteCq, sizeof dirArteCq, "deploy/app/art");
  if (!cqarte_arquivo(e->chave, e->familia, e->nivel, f, sizeof f)) return 0;
  snprintf(p, sizeof p, "%s/conquistas/%s", dirArteCq, f);
  t = tex_obter_larg(p, q.w);
  if (!t) return 0;
  gfx_rect(q, t, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, a);
  return 1;
}

static void cadeado(GfxRect q, float a) {
  gfx_icone((GfxRect){ q.x + q.w * .27f, q.y + q.h * .27f, q.w * .46f, q.h * .46f },
            "aj_lock", .72f, .74f, .80f, a);
}

static void emblema(float x, float y, float lado, int fam, int estado, float a) {
  float r, g, b;
  int f = (fam >= 0 && fam < CQ_FAM_N) ? fam : 0;
  GfxRect q = { x, y, lado, lado };
  cor_hex(COR_FAM[f], &r, &g, &b);
  if (estado == 2) {
    gfx_cor(q, 0.32f, 0.106f, 0.11f, 0.129f, a);
    cadeado(q, a);
    return;
  }
  if (estado == 1) { r = 0.30f; g = 0.32f; b = 0.36f; }
  gfx_cor(q, 0.32f, r, g, b, a);
  gfx_icone((GfxRect){ x + lado * 0.27f, y + lado * 0.27f, lado * 0.46f, lado * 0.46f }, ICO_FAM[f],
            1, 1, 1, (estado ? 0.65f : 1.0f) * a);
}

static void emblema_e(float x, float y, float lado, const CqEntrada *e, float a) {
  if (!objeto3d((GfxRect){ x, y, lado, lado }, e, a))
    emblema(x, y, lado, e->familia, e->nivel >= 1 ? 0 : 1, a);
}

static void desenha_regua_5(float x, float y, float w, int nivel, Tinta acento, float a) {
  float r, g, b, step = w / 4.0f;
  int i;
  cor_hex(acento, &r, &g, &b);
  gfx_cor((GfxRect){ x + 12.0f, y + 11.0f, w - 24.0f, 3.0f }, 0.5f, 1, 1, 1, 0.14f * a);
  if (nivel >= 2) {
    float fw = (float)(nivel > CQ_NIVEIS ? CQ_NIVEIS - 1 : nivel - 1) * step;
    if (fw > w - 24.0f) fw = w - 24.0f;
    gfx_cor((GfxRect){ x + 12.0f, y + 11.0f, fw, 3.0f }, 0.5f, r, g, b, 0.85f * a);
  }
  for (i = 0; i < CQ_NIVEIS; i++) {
    int feito = i < nivel;
    float cx = x + 12.0f + (float)i * step;
    GfxRect dot = { cx - 10.0f, y + 2.0f, 20.0f, 20.0f };
    if (feito) gfx_cor(dot, 1.0f, r, g, b, a);
    else       gfx_cor(dot, 1.0f, 0.20f, 0.22f, 0.27f, a);
    if (i == 0)
      texto(TXT_V2_18, i18n(PASSOS_REGUA[i]), x, y + 28.0f, step * 0.9f, feito ? PRI : MUDO, a);
    else if (i == CQ_NIVEIS - 1)
      texto_dir(TXT_V2_18, i18n(PASSOS_REGUA[i]), x + w, y + 28.0f, step * 0.95f, feito ? PRI : MUDO, a);
    else {
      TxtLinha l = txt_linha_corta(TXT_V2_18, i18n(PASSOS_REGUA[i]),
                                   feito ? PRI.r : MUDO.r, feito ? PRI.g : MUDO.g,
                                   feito ? PRI.b : MUDO.b, 255, step * 0.9f);
      txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y + 28.0f, a);
    }
  }
}

static void desenha_backdrop_vidro(GfxRect r, const CacaFilme *prox, float a) {
  CatItem tmp;
  GLuint bt = 0;
  int cidx;
  if (!prox || !prox->imdb[0]) return;
  cidx = cat_indice_por_imdb(prox->imdb);
  if (cidx >= 0 && cat_item(cidx)) tmp = *cat_item(cidx);
  else {
    memset(&tmp, 0, sizeof tmp);
    snprintf(tmp.imdb, sizeof tmp.imdb, "%s", prox->imdb);
  }
  arte_metahub_preencher(&tmp);
  if (tmp.backdrop[0]) bt = tex_obter_larg(tmp.backdrop, r.w);
  if (!bt && prox->poster[0]) bt = tex_obter_larg(prox->poster, r.w * 0.5f);
  if (!bt) return;
  GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  gfx_rect(r, bt, GFX_CARD, 0, T21_R_CARD, 0, 0.0f, 1, 1, 1, 0.16f * a);
  gfx_cor(r, T21_R_CARD, 0.07f, 0.08f, 0.11f, 0.55f * a);
  gfx_recorte_voltar(ant);
}

static const char *const CATEGORIA[][3] = {
  {"director","Diretor",NULL}, {"actor","Atuação",NULL}, {"decade","Década",NULL}, {"genre","Gênero",NULL},
  {"noir","Gênero","Film noir"}, {"fantasy","Gênero","Fantasia"}, {"horror","Gênero","Terror"},
  {"saga","Saga",NULL}, {"studio","Estúdio",NULL}, {"top250","Mais votados",NULL}, {"country","País",NULL},
  {"language","Idioma",NULL}, {"community","Comunidade",NULL}, {"list","Lista",NULL}, {"award","Prêmio",NULL},
  {"palm","Palma de Ouro",NULL}, {"season","Temporada",NULL}, {"movement","Movimento",NULL},
};

static void categoria(const CqEntrada *e, char *b, size_t n, float w) {
  const char *o = cqarte_objeto(e->chave, e->familia), *g = FAM[e->familia].nome, *sub = NULL;
  for (size_t i = 0; i < sizeof CATEGORIA / sizeof CATEGORIA[0]; i++)
    if (!strcmp(CATEGORIA[i][0], o)) { g = CATEGORIA[i][1]; sub = CATEGORIA[i][2]; }
  if (sub) snprintf(b, n, "%s · %s", i18n(g), i18n(sub));
  else snprintf(b, n, "%s", i18n(g));
  if (sub && plrui_kicker(b, -1, 0, 0, 0, 0, 0) > w) snprintf(b, n, "%s", i18n(sub));
}

static void kicker_card(const CqEntrada *e, float x, float y, float w, float a) {
  char b[96];
  categoria(e, b, sizeof b, w);
  plrui_kicker(b, x, y, MUDO.r, MUDO.g, MUDO.b, a);
}

static const char *nome_nivel_arte(int nivel) {
  return i18n(nivel <= 0 ? "A conquistar" : nivel == 1 ? "Bronze" : nivel <= 3 ? "Prata" : "Ouro");
}

static const char *nome_faixa(int f) {
  static const char *n[4] = { "Comum", "Incomum", "Rara", "Raríssima" };
  return i18n(n[f < 0 ? 0 : f > 3 ? 3 : f]);
}

static int raridade_txt(const char *chave, char *dst, size_t n) {
  int pm = cqd_raridade(chave);
  if (pm < 0) return 0;
  if (pm < 10) snprintf(dst, n, i18n("%s · menos de 1%%"), nome_faixa(cqregra_faixa(pm)));
  else snprintf(dst, n, i18n("%s · %d%%"), nome_faixa(cqregra_faixa(pm)), pm / 10);
  return 1;
}

static void cabecalho(float a, const char *kick, const char *titulo) {
  texto(TXT_V2_KICK, kick, MG + ox, ANC(104.0f) + oy, 900.0f, MUDO, a);
  texto(TXT_NOV_TITULO, titulo, MG + ox, ANC(132.0f) + oy, 980.0f, PRI, a);
}

// ------------------------------------------------------------ cartas & hub
static void cartao(GfxRect r, const CqEntrada *e, int idx, float a) {
  float f = qf(C_CARD0 + idx), fr, fg, fb;
  Tinta p, s, mudo;
  char b[96];
  superficie(r, T21_R_CARD, f, a, &p, &s);
  mudo = MUDO;
  emblema_e(r.x + 20.0f, r.y + 42.0f, 118.0f, e, a);
  float x = r.x + 154.0f, w = CARD_W - 172.0f;
  kicker_card(e, x, r.y + 24.0f, w, a);
  bloco(TXT_ILHA_NOME_L, i18n(e->nome), p, x, r.y + 48.0f, w, 28.0f, a, 2);
  if (e->nivel >= 1) snprintf(b, sizeof b, i18n("%s · Nível %d"), i18n(PASSOS_REGUA[e->nivel - 1]), e->nivel);
  else               snprintf(b, sizeof b, "%s", i18n("A conquistar"));
  bloco(TXT_ILHA_SUB_L, b, s, x, r.y + 108.0f, w, 24.0f, a, 2);

  float barW = CARD_W - 40.0f;
  float frac = e->total > 0 ? fminf(1.0f, (float)e->vistos / (float)e->total) : (e->nivel >= 1 ? 1.0f : 0.0f);
  cor_hex(COR_FAM[e->familia], &fr, &fg, &fb);
  plrui_trilho((GfxRect){ r.x + 20.0f, r.y + CARD_H - 42.0f, barW, 4.0f }, frac, fr, fg, fb, a);
  for (int i = 0; i < CQ_NIVEIS; i++) {
    int feito = i < e->nivel;
    GfxRect dot = { r.x + 20.0f + (float)i * 18.0f, r.y + CARD_H - 28.0f, 12.0f, 12.0f };
    if (feito) gfx_cor(dot, 1.0f, fr, fg, fb, a);
    else       gfx_cor(dot, 1.0f, 0.24f, 0.26f, 0.30f, a);
  }
  if (e->total > 0) {
    snprintf(b, sizeof b, i18n("%d de %d"), e->vistos, e->total);
    texto_dir(TXT_ILHA_SUB, b, r.x + CARD_W - 20.0f, r.y + CARD_H - 32.0f,
              barW - CQ_NIVEIS * 18.0f - 10.0f, mudo, a);
  } else {
    texto_dir(TXT_ILHA_SUB, e->nivel >= 1 ? i18n("Ganho") : "", r.x + CARD_W - 20.0f,
              r.y + CARD_H - 32.0f, barW - 100.0f, mudo, a);
  }
}

static void retomar_card(float a) {
  int c = cand_retomar(), ligado = retomar_ligado();
  GfxRect p = r_retomar_card();
  superficie(p, T21_R_CARD, 0, a, NULL, NULL);
  plrui_kicker(i18n("Retomar"), p.x + 20.0f, p.y + 18.0f, MUDO.r, MUDO.g, MUDO.b, a);
  if (c < 0) {
    bloco(TXT_V2_18, i18n("Quando você começar uma jornada ou trilha, ela aparece aqui."),
          SEC, p.x + 20.0f, p.y + 56.0f, COL_W - 40.0f, 28.0f, a, 3);
    return;
  }
  emblema_e(p.x + 20.0f, p.y + 54.0f, 104.0f, &st.e[c], a);
  bloco(TXT_ILHA_NOME, i18n(st.e[c].nome), PRI, p.x + 140.0f, p.y + 56.0f,
        COL_W - 160.0f, 28.0f, a, 2);
  char b[64];
  if (st.e[c].total > 0) snprintf(b, sizeof b, i18n("%d de %d vistos"), st.e[c].vistos, st.e[c].total);
  else snprintf(b, sizeof b, i18n("Nível %d"), st.e[c].nivel);
  texto(TXT_V2_18, b, p.x + 140.0f, p.y + 116.0f, COL_W - 160.0f, SEC, a);
  float frac = st.e[c].total > 0 ? fminf(1.0f, (float)st.e[c].vistos / (float)st.e[c].total) : 0.0f;
  float fr, fg, fb;
  cor_hex(COR_FAM[st.e[c].familia], &fr, &fg, &fb);
  plrui_trilho((GfxRect){ p.x + 140.0f, p.y + 152.0f, COL_W - 160.0f, 5.0f }, frac, fr, fg, fb, a);
  GfxRect btn = r_retomar_btn();
  pilula(btn, i18n(st.e[c].vistos > 0 ? "Continuar" : "Começar"), "aj_play",
         qf(B_RETOMAR), 1, !ligado, a);
  if (ligado) alvo(btn, B_RETOMAR);
}

static void mapa_card(float a) {
  CqMapa m;
  GfxRect p = r_mapa_card();
  int d;
  cqd_mapa(&m);
  if (mapaDecada < 0 || mapaDecada >= CQD_DECADAS) {
    mapaDecada = 0;
    for (d = CQD_DECADAS - 1; d >= 0; d--) {
      if (m.decadaQtd[d] > 0) { mapaDecada = d; break; }
    }
  }

  superficie(p, T21_R_CARD, 0, a, NULL, NULL);
  texto(TXT_ILHA_NOME, i18n("Seu Mapa de Descobertas"), p.x + 22.0f, p.y + 18.0f,
        COL_W - 44.0f, PRI, a);

  for (d = 0; d < CQD_DECADAS; d++) {
    GfxRect br = r_decada_btn(d);
    float f = qf(B_DEC0 + d);
    int sel = (d == mapaDecada);
    int qtd = m.decadaQtd[d];
    float cr = 0.16f, cg = 0.18f, cb = 0.22f, ca = 0.65f;
    if (qtd > 0) {
      float t = qtd >= 6 ? 1.0f : (float)qtd / 6.0f;
      cr = 0.14f + 0.06f * t;
      cg = 0.34f + 0.34f * t;
      cb = 0.34f + 0.32f * t;
      ca = 0.85f;
    }
    if (sel) gfx_cor(br, 10.0f, cr + 0.08f, cg + 0.10f, cb + 0.10f, a);
    else     gfx_cor(br, 10.0f, cr, cg, cb, ca * a);
    if (f > 0.01f || sel)
      gfx_vidro_aro(br, 10.0f, sel ? 2.0f : 1.5f, 0.95f, 0.95f, 0.95f,
                    (f > 0.01f ? 0.85f : 0.45f) * a);

    char decLbl[12];
    snprintf(decLbl, sizeof decLbl, "%d", CQD_DECADA_INI + d * 10);
    TxtLinha l = txt_linha(TXT_V2_18, decLbl,
                           (qtd > 0 || sel) ? PRI.r : MUDO.r,
                           (qtd > 0 || sel) ? PRI.g : MUDO.g,
                           (qtd > 0 || sel) ? PRI.b : MUDO.b, 255);
    txt_desenhar_alpha(l, br.x + (br.w - (float)l.w) * 0.5f, br.y + 11.0f, a);
    alvo(br, B_DEC0 + d);
  }

  float infoY = p.y + 186.0f;
  if (!m.ok) {
    bloco(TXT_V2_18,
          i18n("Assista filmes do seu Diário para mapear décadas, países e idiomas."),
          SEC, p.x + 22.0f, infoY, COL_W - 44.0f, 26.0f, a, 3);
  } else {
    int anoSel = CQD_DECADA_INI + mapaDecada * 10;
    int qSel = m.decadaQtd[mapaDecada];
    char cab[96];
    if (qSel == 1) snprintf(cab, sizeof cab, i18n("%ds · %d título"), anoSel, qSel);
    else           snprintf(cab, sizeof cab, i18n("%ds · %d títulos"), anoSel, qSel);
    texto(TXT_ILHA_SUB, cab, p.x + 22.0f, infoY, COL_W - 44.0f, PRI, a);
    if (m.decadaEx[mapaDecada][0][0]) {
      char ex[144];
      if (m.decadaEx[mapaDecada][1][0])
        snprintf(ex, sizeof ex, "%s · %s", m.decadaEx[mapaDecada][0], m.decadaEx[mapaDecada][1]);
      else
        snprintf(ex, sizeof ex, "%s", m.decadaEx[mapaDecada][0]);
      bloco(TXT_V2_18, ex, SEC, p.x + 22.0f, infoY + 30.0f, COL_W - 44.0f, 24.0f, a, 2);
    } else if (qSel == 0) {
      texto(TXT_V2_18, i18n("Nenhum filme visto nesta década ainda."),
            p.x + 22.0f, infoY + 30.0f, COL_W - 44.0f, MUDO, a);
    }
  }

  static const char *const rot[3] = { "décadas", "países", "idiomas" };
  int val[3] = { m.decadas, m.paises, m.idiomas };
  float statY = p.y + p.h - 102.0f;
  gfx_cor((GfxRect){ p.x + 22.0f, statY - 12.0f, COL_W - 44.0f, 1.0f }, 0, 1, 1, 1, 0.12f * a);
  for (int i = 0; i < 3; i++) {
    float sx = p.x + 22.0f + (float)i * ((COL_W - 44.0f) / 3.0f);
    char b[16];
    snprintf(b, sizeof b, "%d", val[i]);
    texto(TXT_ILHA_TITULO, b, sx, statY, 120.0f, m.ok ? PRI : MUDO, a);
    texto(TXT_V2_18, i18n(rot[i]), sx, statY + 46.0f, 130.0f, SEC, a);
  }
}

static void desenha_jornadas_hub(float a) {
  int cn = caca_n(), i;
  if (jorRevUlt != caca_revisao()) {
    jorRevUlt = caca_revisao();
    nSug = cqd_sugestoes_diario(sugs, 3);
    cqd_atualizar_local();
    cqd_carregar(&st);
  }
  if (cn > 0 && jorIdx >= cn) jorIdx = cn - 1;

  // Faixa de acoes ("Em andamento  < 1 / N >"  |  "+ Cacar pessoa" "+ Nova trilha / Colecao")
  texto(TXT_ILHA_TITULO, i18n(cn > 0 ? "Em andamento" : "Pelo seu Diário"),
        MG + ox, JOR_BAR_Y + oy + 8.0f, cn > 1 ? 218.0f : 560.0f, PRI, a);
  if (cn > 1) {
    GfxRect antR = r_jor_ant(), proxR = r_jor_prox();
    char pag[36];
    pilula(antR, "\xe2\x80\xb9", NULL, qf(B_JOR_ANT), 0, 0, a);
    alvo(antR, B_JOR_ANT);
    snprintf(pag, sizeof pag, "%d / %d", jorIdx + 1, cn);
    texto(TXT_V2_18, pag, ox + MG + 300.0f, JOR_BAR_Y + oy + 14.0f, 64.0f, SEC, a);
    pilula(proxR, "\xe2\x80\xba", NULL, qf(B_JOR_PROX), 0, 0, a);
    alvo(proxR, B_JOR_PROX);
  }
  {
    GfxRect rc = r_jor_cacar(), rn = r_jor_nova();
    pilula(rc, i18n("+ Caçar pessoa"), NULL, qf(B_JOR_CACAR), 0, 0, a);
    alvo(rc, B_JOR_CACAR);
    pilula(rn, i18n("+ Nova trilha / Coleção"), NULL, qf(B_JOR_NOVA), 0, 0, a);
    alvo(rn, B_JOR_NOVA);
  }

  // Hero principal (1+ ativas) ou Hero editorial (0 ativas)
  if (cn > 0) {
    CacaInfo ci;
    CacaFilme prox;
    int temProx = caca_proximo_filme(jorIdx, &prox) >= 0;
    GfxRect mr = r_jor_main();
    if (!caca_info(jorIdx, &ci)) memset(&ci, 0, sizeof ci);
    if (temProx) desenha_backdrop_vidro(mr, &prox, a);
    superficie(mr, T21_R_CARD, 0, a, NULL, NULL);

    char chave[96];
    caca_chave(ci.tipo, ci.alvo, ci.lista, chave, sizeof chave);
    int nv = nivel_caca(&ci);
    int fam = fam_caca(ci.tipo, chave);
    CqEntrada eq;
    memset(&eq, 0, sizeof eq);
    snprintf(eq.chave, sizeof eq.chave, "%.80s", chave);
    eq.familia = fam;
    eq.nivel = nv;
    emblema_e(mr.x + 34.0f, mr.y + 40.0f, 156.0f, &eq, a);
    plrui_kicker(tipo_jornada_txt(ci.tipo), mr.x + 216.0f, mr.y + 32.0f,
                 MUDO.r, MUDO.g, MUDO.b, a);
    texto(TXT_NOV_TITULO, ci.nome[0] ? i18n(ci.nome) : chave,
          mr.x + 216.0f, mr.y + 62.0f, mr.w - 252.0f, PRI, a);

    char sub[128];
    if (ci.total > 0)
      snprintf(sub, sizeof sub, i18n("Nível %d · %d de %d títulos vistos"), nv, ci.vistos, ci.total);
    else if (ci.estado == CACA_CARREGANDO)
      snprintf(sub, sizeof sub, "%s", i18n("Carregando filmografia…"));
    else
      snprintf(sub, sizeof sub, i18n("Nível %d"), nv);
    texto(TXT_V2_24, sub, mr.x + 216.0f, mr.y + 122.0f, mr.w - 252.0f, SEC, a);

    desenha_regua_5(mr.x + 216.0f, mr.y + 178.0f, mr.w - 260.0f, nv, COR_FAM[fam], a);

    if (temProx) {
      int ano = prox.data > 1000 ? (int)(prox.data / 10000L) : 0;
      char ptxt[180];
      if (ano > 0) snprintf(ptxt, sizeof ptxt, i18n("Próximo a ver: %s (%d)"), prox.titulo, ano);
      else         snprintf(ptxt, sizeof ptxt, i18n("Próximo a ver: %s"), prox.titulo);
      texto(TXT_ILHA_NOME, ptxt, mr.x + 216.0f, mr.y + 258.0f, mr.w - 252.0f, PRI, a);
    } else if (ci.total > 0 && ci.vistos >= ci.total) {
      texto(TXT_ILHA_NOME, i18n("Todos os títulos vistos"),
            mr.x + 216.0f, mr.y + 258.0f, mr.w - 252.0f, VERDE, a);
    }

    GfxRect bv = r_jor_ver(), bh = r_jor_home(ci.flags & CACA_F_FILEIRA), bd = r_jor_det(ci.flags & CACA_F_FILEIRA);
    pilula(bv, i18n("Próximo a ver"), "aj_play", qf(B_JOR_VER), 1, !temProx, a);
    alvo(bv, B_JOR_VER);
    pilula(bh, i18n((ci.flags & CACA_F_FILEIRA) ? "Na Home" : "Fixar na Home"), "aj_pin",
           qf(B_JOR_HOME), (ci.flags & CACA_F_FILEIRA) != 0, 0, a);
    alvo(bh, B_JOR_HOME);
    pilula(bd, i18n("Detalhes"), "aj_list-ordered", qf(B_JOR_DET), 0, 0, a);
    alvo(bd, B_JOR_DET);

    // Cartao lateral: proxima jornada ativa OU convite "Do seu Diario / Cacar pessoa"
    GfxRect lr = r_jor_lateral();
    superficie(lr, T21_R_CARD, qf(B_JOR_LATERAL), a, NULL, NULL);
    if (cn > 1) {
      int proxIdx = (jorIdx + 1) % cn;
      CacaInfo nx;
      if (caca_info(proxIdx, &nx)) {
        char nch[96], nsub[96];
        caca_chave(nx.tipo, nx.alvo, nx.lista, nch, sizeof nch);
        CqEntrada ne = {0};
        snprintf(ne.chave, sizeof ne.chave, "%.80s", nch);
        ne.familia = fam_caca(nx.tipo, nch);
        ne.nivel = nivel_caca(&nx);
        plrui_kicker(i18n("A seguir"), lr.x + 24.0f, lr.y + 26.0f, MUDO.r, MUDO.g, MUDO.b, a);
        emblema_e(lr.x + 24.0f, lr.y + 62.0f, 96.0f, &ne, a);
        bloco(TXT_ILHA_TITULO, nx.nome[0] ? i18n(nx.nome) : nch, PRI,
              lr.x + 136.0f, lr.y + 64.0f, lr.w - 160.0f, 32.0f, a, 2);
        snprintf(nsub, sizeof nsub, i18n("%d de %d vistos"), nx.vistos, nx.total);
        texto(TXT_V2_18, nsub, lr.x + 136.0f, lr.y + 134.0f, lr.w - 160.0f, SEC, a);
        CacaFilme nf;
        if (caca_proximo_filme(proxIdx, &nf) >= 0) {
          char np[128];
          snprintf(np, sizeof np, i18n("Próximo: %s"), nf.titulo);
          bloco(TXT_V2_18, np, SEC, lr.x + 24.0f, lr.y + 206.0f, lr.w - 48.0f, 26.0f, a, 2);
        }
        texto(TXT_ILHA_SUB, i18n("Abrir jornada"), lr.x + 24.0f, lr.y + lr.h - 52.0f,
              lr.w - 48.0f, PRI, a);
      }
    } else {
      plrui_kicker(i18n("Do seu Diário"), lr.x + 24.0f, lr.y + 28.0f, MUDO.r, MUDO.g, MUDO.b, a);
      bloco(TXT_ILHA_TITULO, i18n("Quem vem a seguir?"), PRI,
            lr.x + 24.0f, lr.y + 66.0f, lr.w - 48.0f, 36.0f, a, 2);
      bloco(TXT_V2_18, i18n("Acompanhe a filmografia de um diretor ou atriz em ordem cronológica."),
            SEC, lr.x + 24.0f, lr.y + 150.0f, lr.w - 48.0f, 28.0f, a, 3);
      texto(TXT_ILHA_SUB, i18n("Caçar pessoa"), lr.x + 24.0f, lr.y + lr.h - 54.0f,
            lr.w - 48.0f, PRI, a);
    }
    alvo(lr, B_JOR_LATERAL);
  } else {
    GfxRect mr = r_jor_main();
    superficie(mr, T21_R_CARD, 0, a, NULL, NULL);
    CqEntrada eq = {0};
    if (nSug > 0) { snprintf(eq.chave, sizeof eq.chave, "%.80s", sugs[0].chave); eq.familia = sugs[0].familia; eq.nivel = sugs[0].vistos > 0 ? 1 : 0; }
    else          { snprintf(eq.chave, sizeof eq.chave, "dir:0"); eq.familia = CQ_FAM_DIRETOR; eq.nivel = 0; }
    emblema_e(mr.x + 40.0f, mr.y + 52.0f, 164.0f, &eq, a);
    plrui_kicker(i18n("Pelo seu Diário"), mr.x + 232.0f, mr.y + 42.0f, MUDO.r, MUDO.g, MUDO.b, a);
    texto(TXT_NOV_TITULO, nSug > 0 ? i18n(sugs[0].nome) : i18n("Comece uma nova jornada"),
          mr.x + 232.0f, mr.y + 76.0f, mr.w - 280.0f, PRI, a);
    if (nSug > 0) {
      char sg[144];
      if (sugs[0].total > 0)
        snprintf(sg, sizeof sg, i18n("Você já viu %d de %d títulos desta jornada no seu Diário."),
                 sugs[0].vistos, sugs[0].total);
      else if (sugs[0].vistos > 0)
        snprintf(sg, sizeof sg, i18n("%d títulos já vistos no seu Diário."), sugs[0].vistos);
      else
        snprintf(sg, sizeof sg, "%s", i18n("Acompanhe um título de cada vez, no seu ritmo."));
      bloco(TXT_V2_24, sg, SEC, mr.x + 232.0f, mr.y + 150.0f, mr.w - 280.0f, 34.0f, a, 2);
    } else {
      bloco(TXT_V2_24, i18n("Escolha uma pessoa ou trilha curada para acompanhar seus filmes em ordem."),
            SEC, mr.x + 232.0f, mr.y + 150.0f, mr.w - 280.0f, 34.0f, a, 2);
    }
    GfxRect bc = r_jor_comecar();
    pilula(bc, i18n(nSug > 0 ? "Começar jornada" : "Caçar pessoa"), "aj_play",
           qf(B_JOR_COMECAR), 1, 0, a);
    alvo(bc, B_JOR_COMECAR);
  }

  // Fileira Sugestoes do Diario (ate 3 cards)
  texto(TXT_ILHA_TITULO, i18n("Sugestões do Diário"), MG + ox, ANC(740.0f) + oy, 600.0f, PRI, a);
  if (nSug == 0) {
    texto(TXT_V2_18, i18n("Todas as trilhas sugeridas já estão em andamento."),
          MG + ox, JOR_SUG_Y + oy + 20.0f, largura, MUDO, a);
  }
  for (i = 0; i < nSug && i < 3; i++) {
    const CqSugestao *s = &sugs[i];
    GfxRect sr = r_sug(i);
    float f = qf(B_SUG0 + i);
    Tinta p, sec;
    superficie(sr, T21_R_CARD, f, a, &p, &sec);
    CqEntrada eq = {0};
    snprintf(eq.chave, sizeof eq.chave, "%s", s->chave);
    eq.familia = s->familia;
    eq.nivel = s->vistos > 0 ? 1 : 0;
    emblema_e(sr.x + 20.0f, sr.y + 34.0f, 88.0f, &eq, a);
    bloco(TXT_ILHA_NOME, i18n(s->nome), p, sr.x + 124.0f, sr.y + 28.0f, sr.w - 144.0f, 30.0f, a, 2);
    char cnt[96];
    if (s->total > 0) snprintf(cnt, sizeof cnt, i18n("%d de %d vistos no Diário"), s->vistos, s->total);
    else if (s->vistos > 0) snprintf(cnt, sizeof cnt, i18n("%d vistos no Diário"), s->vistos);
    else snprintf(cnt, sizeof cnt, "%s", i18n("Trilha curada"));
    texto(TXT_V2_18, cnt, sr.x + 124.0f, sr.y + 104.0f, sr.w - 144.0f, sec, a);
    texto(TXT_ILHA_SUB, i18n("Começar jornada"), sr.x + 124.0f, sr.y + sr.h - 44.0f,
          sr.w - 144.0f, PRI, a);
    alvo(sr, B_SUG0 + i);
  }

  if (modalNova) {
    gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0, 0.04f, 0.05f, 0.07f, 0.72f * a);
    GfxRect mr = em((largura - 960.0f) * 0.5f, (NV_TELA_H - MODAL_H) * 0.5f, 960.0f, MODAL_H);
    plrui_material(mr, T21_R_SHEET, 1, a);
    texto(TXT_ILHA_TITULO, i18n("Nova trilha ou coleção"), mr.x + 32.0f, mr.y + 34.0f, 640.0f, PRI, a);
    GfxRect fc = r_mod_fechar();
    pilula(fc, i18n("Fechar"), NULL, qf(B_MOD_FECHAR), 0, 0, a);
    alvo(fc, B_MOD_FECHAR);
    int nt = caca_n_trilhas();
    int visM = nt - modalOff;
    if (visM > MODAL_LINHAS) visM = MODAL_LINHAS;
    for (i = 0; i < visM; i++) {
      CacaTrilha ct;
      GfxRect ir = r_mod_item(i);
      if (!caca_trilha(modalOff + i, &ct)) continue;
      superficie(ir, T21_R_ROW, qf(B_MOD_ITEM0 + i), a, NULL, NULL);
      float kw = plrui_kicker(tipo_jornada_txt(ct.tipo), ir.x + 22.0f, ir.y + 24.0f, MUDO.r, MUDO.g, MUDO.b, a);
      float nx = ir.x + fmaxf(192.0f, 22.0f + kw + 24.0f);
      float nw = fmaxf(200.0f, (ir.x + ir.w - 140.0f) - nx);
      texto(TXT_ILHA_NOME, i18n(ct.nome), nx, ir.y + 20.0f, nw, PRI, a);
      texto_dir(TXT_ILHA_SUB, i18n("Começar"), ir.x + ir.w - 24.0f, ir.y + 22.0f, 160.0f, PRI, a);
      alvo(ir, B_MOD_ITEM0 + i);
    }
  }
}

static void desenha_conquistas_hub(float a) {
  int i;
  if (!ajustes_conquistas()) {
    GfxRect r = em(MG, GRADE_Y, largura, 220.0f);
    superficie(r, T21_R_CARD, 0, a, NULL, NULL);
    texto(TXT_ILHA_TITULO, i18n("Conquistas desligadas"), r.x + 40.0f, r.y + 44.0f, r.w - 80.0f, PRI, a);
    bloco(TXT_V2_24,
          i18n("Ligue em Ajustes › Conquistas para ver seus emblemas."),
          SEC, r.x + 40.0f, r.y + 106.0f, r.w - 80.0f, 34.0f, a, 2);
    return;
  }

  for (i = 0; i < A_N; i++) {
    char b[16];
    GfxRect ar = r_aba(i);
    if (i) snprintf(b, sizeof b, "%d", contar(i));
    pilula(ar, i18n(tabs[i]), NULL, qf(T_ABA0 + i), i == aba, 0, a);
    if (i) texto_dir(TXT_ILHA_NUM, b, ar.x + ar.w - 14.0f, ar.y + 14.0f, 44.0f, SEC, a);
    alvo(ar, T_ABA0 + i);
  }
  {
    GfxRect ord = r_ordem();
    pilula(ord, i18n(ordem ? "Mais perto" : "Por nível"), "aj_funnel", qf(B_ORDEM), 0, 0, a);
    alvo(ord, B_ORDEM);
  }

  if (nvis == 0) {
    GfxRect r = em(MG, GRADE_Y, gradeW, 380.0f);
    superficie(r, T21_R_CARD, 0, a, NULL, NULL);
    texto(TXT_ILHA_TITULO, i18n("Nenhum emblema neste filtro ainda"),
          r.x + 40.0f, r.y + 140.0f, r.w - 80.0f, PRI, a);
    texto(TXT_V2_18, i18n("Assista filmes ou comece uma jornada para desbloquear emblemas."),
          r.x + 40.0f, r.y + 196.0f, r.w - 80.0f, SEC, a);
  } else {
    GfxRecorteAnt clip = gfx_recorte_dentro(ox + MG - 16.0f, oy + GRADE_Y - 16.0f,
                                            gradeW + 32.0f, PASSO_Y * LINHAS_VISIVEIS + 24.0f);
    for (i = 0; i < nvis; i++) {
      GfxRect r = r_card(i);
      float dy = (float)topo * PASSO_Y - scrollY;
      r.y += dy;
      if (r.y + r.h < oy + GRADE_Y - 24.0f || r.y > oy + GRADE_Y + PASSO_Y * LINHAS_VISIVEIS + 24.0f) continue;
      if (card_visivel(i)) {
        float e = ajustes_animacoes_reduzidas() ? 1.0f : revela_entra(1,
          revela_onda_atraso(i % colunas, i / colunas - topo), 1u + (Uint32)(tempo * 1000.0f));
        cartao(r, &st.e[vis[i]], i, a * e);
        alvo(r, C_CARD0 + i);
      }
    }
    gfx_recorte_voltar(clip);
  }

  retomar_card(a);
  mapa_card(a);
}

static void desenha_familias(float a) {
  for (int i = 0; i < CQ_FAM_N; i++) {
    GfxRect r = r_famcard(i);
    Tinta p, s;
    superficie(r, T21_R_CARD, qf(F_CARD0 + i), a, &p, &s);
    Tinta mudo = MUDO;
    emblema(r.x + 24.0f, r.y + 22.0f, 64.0f, i, 0, a);
    texto(TXT_ILHA_NOME, i18n(FAM[i].nome), r.x + 104.0f, r.y + 22.0f, r.w - 128.0f, p, a);
    texto(TXT_V2_18, i18n(FAM[i].lema), r.x + 104.0f, r.y + 56.0f, r.w - 128.0f, mudo, a);
    gfx_cor((GfxRect){ r.x + 24.0f, r.y + 102.0f, r.w - 48.0f, 1.0f }, 0, 1, 1, 1, 0.09f * a);
    for (int k = 0; k < 3; k++) {
      const FamLinha *l = &FAM[i].l[k];
      float y = r.y + 118.0f + (float)k * 52.0f, tw = r.w - 108.0f;
      emblema(r.x + 24.0f, y, 42.0f, i, l->breve ? 2 : 0, a);
      texto(TXT_ILHA_SUB, i18n(l->nome), r.x + 80.0f, y, tw, p, a);
      texto(TXT_V2_18, i18n(l->desc), r.x + 80.0f, y + 24.0f, tw, s, a);
    }
    alvo(r, F_CARD0 + i);
  }
}

static void desenha_detalhe(float a) {
  if (detIdx < 0 || detIdx >= st.n) return;
  const CqEntrada *e = &st.e[detIdx];
  float p = anim_suave(detP), sc = 0.96f + 0.04f * p, cA = a * p;
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0, 0.055f, 0.06f, 0.07f, 0.72f * cA);
  float w = fminf(920.0f, largura - 120.0f), h = 680.0f;
  float x0 = ox + MG + (largura - w) * 0.5f, y0 = oy + (NV_TELA_H - h) * 0.5f;
  gfx_transformar(x0 + w * 0.5f, y0 + h * 0.5f, sc, 0, 0);
  GfxRect m = { x0, y0, w, h };
  plrui_material(m, T21_R_SHEET, 1, cA);

  float cx = x0 + 180.0f;
  emblema_e(cx - 120.0f, y0 + (60.0f / sc), 240.0f, e, cA);
  char b[160], rtxt[96];
  categoria(e, b, sizeof b, 280.0f);
  {
    TxtLinha l = txt_linha_corta(TXT_V2_KICK, b, MUDO.r, MUDO.g, MUDO.b, 255, 280.0f);
    txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y0 + (322.0f / sc), cA);
  }
  snprintf(b, sizeof b, i18n("%s · Nível %d"), nome_nivel_arte(e->nivel), e->nivel);
  {
    TxtLinha l = txt_linha_corta(TXT_V2_24, b, SEC.r, SEC.g, SEC.b, 255, 280.0f);
    txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y0 + (354.0f / sc), cA);
  }
  if (raridade_txt(e->chave, rtxt, sizeof rtxt)) {
    TxtLinha l = txt_linha_corta(TXT_V2_18, rtxt, MUDO.r, MUDO.g, MUDO.b, 255, 280.0f);
    txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y0 + (392.0f / sc), cA);
  }

  float rx = x0 + 340.0f, rw = w - 380.0f;
  GfxRect fc = r_fechar();
  pilula(fc, i18n("Fechar"), NULL, qf(B_FECHAR), 0, 0, cA);
  alvo(fc, B_FECHAR);
  texto(TXT_NOV_TITULO, i18n(e->nome), rx, y0 + (116.0f / sc), rw - 20.0f, PRI, cA);
  if (e->total > 0) snprintf(b, sizeof b, i18n("%d de %d vistos"), e->vistos, e->total);
  else snprintf(b, sizeof b, i18n("Nível %d"), e->nivel);
  texto(TXT_V2_24, b, rx, y0 + (186.0f / sc), rw, SEC, cA);

  float fr, fg, fb;
  cor_hex(COR_FAM[e->familia], &fr, &fg, &fb);
  for (int i = 0; i < CQ_NIVEIS; i++) {
    int nv = i + 1, feito = e->nivel >= nv, alv = alvo_nivel(e, nv);
    float yy = y0 + ((246.0f + (float)i * 60.0f) / sc);
    GfxRect c = { rx, yy + 4.0f, 32.0f, 32.0f };
    if (feito) gfx_cor(c, 1.0f, fr, fg, fb, cA);
    else       gfx_cor(c, 1.0f, 0.22f, 0.24f, 0.28f, cA);
    char nb[16]; snprintf(nb, sizeof nb, "%d", nv);
    TxtLinha nl = txt_linha(TXT_V2_18, nb, feito ? 18 : SEC.r, feito ? 20 : SEC.g, feito ? 24 : SEC.b, 255);
    txt_desenhar_alpha(nl, c.x + (32.0f - (float)nl.w) * 0.5f, c.y + (32.0f - (float)nl.h) * 0.5f, cA);
    texto(TXT_ILHA_NOME, i18n(PASSOS_REGUA[i]), rx + 46.0f, yy + 2.0f, rw * 0.45f, PRI, cA);
    char est[64];
    if (feito) snprintf(est, sizeof est, "%s", i18n("Desbloqueado"));
    else if (e->total > 0) snprintf(est, sizeof est, i18n("Faltam %d"), alv > e->vistos ? alv - e->vistos : 1);
    else snprintf(est, sizeof est, "%s", i18n("Bloqueado"));
    texto_dir(TXT_ILHA_SUB_L, est, rx + rw, yy + 6.0f, 180.0f, feito ? PRI : MUDO, cA);
  }

  if (cqd_trilha_buscar(e->chave) || caca_por_chave(e->chave) >= 0) {
    GfxRect tr = r_trilha();
    pilula(tr, i18n("Ir para a jornada"), "aj_play", qf(B_DET_TRILHA), 1, 0, cA);
    alvo(tr, B_DET_TRILHA);
  }
  gfx_sem_transformar();
}

static void desenha_detalhe_jornada(float a) {
  CacaInfo ci;
  CacaFilme pf;
  if (jorRevUlt != caca_revisao()) {
    jorRevUlt = caca_revisao();
    reconstruir_rail_jdet(0);
  }
  int temProx = caca_proximo_filme(jorIdx, &pf) >= 0;
  if (!caca_info(jorIdx, &ci)) memset(&ci, 0, sizeof ci);
  char chave[96], kick[128];
  caca_chave(ci.tipo, ci.alvo, ci.lista, chave, sizeof chave);
  snprintf(kick, sizeof kick, "< %s / %s", i18n("Jornadas"), tipo_jornada_txt(ci.tipo));
  texto(TXT_V2_KICK, kick, ox + MG + 170.0f, oy + ANC(46.0f), 600.0f, MUDO, a);

  GfxRect hr = em(MG, JDET_HERO_Y, largura, JDET_HERO_H);
  if (temProx) desenha_backdrop_vidro(hr, &pf, a);
  superficie(hr, T21_R_CARD, 0, a, NULL, NULL);

  int nv = nivel_caca(&ci), fam = fam_caca(ci.tipo, chave);
  CqEntrada eq = {0};
  snprintf(eq.chave, sizeof eq.chave, "%.80s", chave);
  eq.familia = fam; eq.nivel = nv;
  emblema_e(hr.x + 32.0f, hr.y + 38.0f, 156.0f, &eq, a);
  texto(TXT_NOV_TITULO, ci.nome[0] ? i18n(ci.nome) : chave,
        hr.x + 216.0f, hr.y + 28.0f, hr.w - 252.0f, PRI, a);

  char stxt[128];
  if (ci.total > 0)
    snprintf(stxt, sizeof stxt, i18n("Nível %d · %s · %d de %d vistos"),
             nv, nv >= 1 ? i18n(PASSOS_REGUA[nv - 1]) : i18n("Em início"), ci.vistos, ci.total);
  else
    snprintf(stxt, sizeof stxt, i18n("Nível %d · carregando lista"), nv);
  texto(TXT_V2_24, stxt, hr.x + 216.0f, hr.y + 88.0f, hr.w - 252.0f, SEC, a);

  desenha_regua_5(hr.x + 216.0f, hr.y + 138.0f, hr.w - 260.0f, nv, COR_FAM[fam], a);
  texto(TXT_V2_18, i18n("Quase lá · 80% dos títulos ou só falta um"),
        hr.x + 216.0f, hr.y + 206.0f, hr.w - 260.0f, MUDO, a);

  GfxRect bv = r_jdet_ver();
  char vLbl[160];
  if (temProx) {
    int ano = pf.data > 1000 ? (int)(pf.data / 10000L) : 0;
    if (ano > 0) snprintf(vLbl, sizeof vLbl, i18n("Próximo a ver: %s (%d)"), pf.titulo, ano);
    else snprintf(vLbl, sizeof vLbl, i18n("Próximo a ver: %s"), pf.titulo);
  } else {
    snprintf(vLbl, sizeof vLbl, "%s", i18n("Jornada concluída"));
  }
  pilula(bv, vLbl, "aj_play", qf(B_DET_VER), 1, !temProx, a);
  alvo(bv, B_DET_VER);

  // Switches
  int swIds[8]; GfxRect swRs[8]; int nSw = 0;
  layout_jdet_switches(swIds, swRs, &nSw);
  for (int s = 0; s < nSw; s++) {
    int id = swIds[s], sel = 0;
    const char *txt = "", *ic = NULL;
    if (id == B_SW_HOME)   { sel = (ci.flags & CACA_F_FILEIRA) != 0; txt = sel ? "Na Home" : "Fixar na Home"; ic = "aj_pin"; }
    if (id == B_SW_COL)    { sel = (ci.flags & CACA_F_COLECAO) != 0; txt = sel ? "Coleção na Home" : "Criar coleção"; ic = "aj_folders"; }
    if (id == B_SW_DOC)    { sel = (ci.escopo & CACA_ESC_DOC) != 0; txt = "+ Documentários"; ic = "aj_film"; }
    if (id == B_SW_CURTA)  { sel = (ci.escopo & CACA_ESC_CURTA) != 0; txt = "+ Curtas"; ic = "aj_clapperboard"; }
    if (id == B_SW_AMIGOS) { sel = !(ci.flags & CACA_F_PRIVADA); txt = sel ? "Amigos veem" : "Privado"; ic = "aj_users"; }
    if (id == B_SW_PARAR)  { sel = 0; txt = "Parar"; ic = "aj_x"; }
    pilula(swRs[s], i18n(txt), ic, qf(id), sel, 0, a);
    alvo(swRs[s], id);
  }

  // Cabecalho da fileira de cartazes
  char ft[96];
  snprintf(ft, sizeof ft, i18n("Filmes da jornada · %d"), jdetNMap);
  texto(TXT_ILHA_TITULO, ft, MG + ox, JDET_FIL_Y + oy + 4.0f, 500.0f, PRI, a);
  GfxRect fo = r_fil_ordem(), ff = r_fil_falta();
  pilula(fo, i18n("Ordem de lançamento"), NULL, qf(B_FIL_ORDEM), !jdetSoFalta, 0, a);
  alvo(fo, B_FIL_ORDEM);
  pilula(ff, i18n("Só o que falta"), NULL, qf(B_FIL_FALTA), jdetSoFalta != 0, 0, a);
  alvo(ff, B_FIL_FALTA);

  // Fileira horizontal 2:3 centralizada
  GfxRecorteAnt clip = gfx_recorte_dentro(ox + MG - 12.0f, oy + JDET_RAIL_Y - 12.0f,
                                          largura + 24.0f, 332.0f);
  for (int m = 0; m < jdetNMap; m++) {
    CacaFilme f;
    GfxRect cr = r_filme_card(m);
    if (cr.x + cr.w < ox + MG - 24.0f || cr.x > ox + MG + largura + 24.0f) continue;
    if (!caca_filme(jorIdx, jdetMap[m], &f)) continue;
    float foc = qf(B_FILME0 + m);
    int ehProx = (m == jdetProxMapIdx);
    GfxRect pr = { cr.x, cr.y, RAIL_CARD_W, RAIL_CARD_H };

    CatItem tmp = {0};
    if (f.imdb[0]) {
      int ciIdx = cat_indice_por_imdb(f.imdb);
      if (ciIdx >= 0 && cat_item(ciIdx)) tmp = *cat_item(ciIdx);
      else snprintf(tmp.imdb, sizeof tmp.imdb, "%s", f.imdb);
    }
    if (f.poster[0]) snprintf(tmp.poster, sizeof tmp.poster, "%s", f.poster);
    arte_metahub_preencher(&tmp);

    GLuint pt = tmp.poster[0] ? tex_obter_larg(tmp.poster, RAIL_CARD_W) : 0;
    if (pt) {
      gfx_rect(pr, pt, GFX_CARD, foc, 12.0f, 0, 0.0f, 1, 1, 1, a);
    } else {
      gfx_cor(pr, 12.0f, 0.11f, 0.13f, 0.17f, a);
      gfx_icone((GfxRect){ pr.x + pr.w - 36.0f, pr.y + 12.0f, 22.0f, 22.0f }, "aj_film",
                1, 1, 1, 0.25f * a);
      bloco(TXT_ILHA_SUB_L, f.titulo, PRI, pr.x + 12.0f, pr.y + 72.0f, pr.w - 24.0f, 22.0f, a, 3);
    }
    if (foc > 0.01f || ehProx)
      gfx_vidro_aro(pr, 12.0f, foc > 0.01f ? 2.5f : 2.0f,
                    ehProx ? 0.90f : 1.0f, ehProx ? 0.74f : 1.0f, ehProx ? 0.30f : 1.0f, a);

    if (f.visto || ehProx) {
      GfxRect chip = { pr.x + 8.0f, pr.y + 8.0f, pr.w - 16.0f, 28.0f };
      Tinta chC = f.visto ? VERDE : OURO;
      float rC, gC, bC; cor_hex(chC, &rC, &gC, &bC);
      gfx_cor(chip, 8.0f, rC, gC, bC, 0.92f * a);
      texto(TXT_V2_KICK, i18n(f.visto ? "\xe2\x9c\x93 Visto" : "Próximo"),
            chip.x + 8.0f, chip.y + 6.0f, chip.w - 12.0f, PRI, a);
    }
    texto(TXT_ILHA_SUB, f.titulo, cr.x, cr.y + RAIL_CARD_H + 8.0f, RAIL_CARD_W, PRI, a);
    if (f.data > 1000) {
      char yb[24];
      snprintf(yb, sizeof yb, "%ld", f.data / 10000L);
      texto(TXT_V2_18, yb, cr.x, cr.y + RAIL_CARD_H + 34.0f, RAIL_CARD_W, MUDO, a);
    }
    if (cr.x >= ox + MG - 4.0f && cr.x + cr.w <= ox + MG + largura + 4.0f) alvo(cr, B_FILME0 + m);
  }
  gfx_recorte_voltar(clip);

  // Rodape com Amigos nesta jornada e status na Home
  char amigos[128] = "", rod[192] = "";
  int nAmg = cqd_amigos_na_trilha_nomes(chave, amigos, sizeof amigos);
  if (nAmg > 0) snprintf(rod, sizeof rod, i18n("Amigos nesta jornada · %s"), amigos);
  else if (!(ci.flags & CACA_F_PRIVADA)) snprintf(rod, sizeof rod, "%s", i18n("Visível para seus amigos no perfil"));
  else snprintf(rod, sizeof rod, "%s", i18n("Jornada privada · só você vê"));
  texto(TXT_V2_18, rod, MG + ox, RODAPE_Y + oy, 960.0f, SEC, a);

  if (ci.flags & CACA_F_FILEIRA)
    texto_dir(TXT_V2_18, i18n("Na Home · só o que falta"), ox + MG + largura, RODAPE_Y + oy, 500.0f, MUDO, a);
}

void conquistas_desenhar(Uint32 agora) {
  float a = anim_suave(entrada);
  if (a < 0.002f) return;
  TXT_INI();
  origem();
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.051f, 0.051f, 0.051f, entrada);

  GfxRect rv = r_voltar();
  pilula(rv, i18n("Voltar"), NULL, qf(B_VOLTAR), 0, 0, a);
  alvo(rv, B_VOLTAR);

  if (view == V_JDET) {
    desenha_detalhe_jornada(a);
    TXT_FIM();
    return;
  }

  if (view == V_FAM) {
    cabecalho(a, i18n("Perfil › Jornadas & Conquistas › Famílias"), i18n("Todas as famílias"));
    desenha_familias(a);
    texto(TXT_V2_18, i18n("Fora, por princípio: sequência de dias, horas assistidas, maratonas."),
          ox + MG, oy + ANC(1004.0f), largura, MUDO, a);
  } else {
    char kick[128];
    if (famF >= 0) {
      snprintf(kick, sizeof kick, "%s › %s", i18n("Perfil"), i18n("Jornadas & Conquistas"));
      cabecalho(a, kick, i18n(FAM[famF].nome));
    } else {
      snprintf(kick, sizeof kick, "%s › %s", i18n("Perfil"), i18n("Jornadas & Conquistas"));
      cabecalho(a, kick, i18n("Jornadas & Conquistas"));
    }

    if (hubSub == HUB_CONQUISTAS && ajustes_conquistas()) {
      GfxRect rfm = r_fams();
      pilula(rfm, i18n(famF >= 0 ? "Ver famílias" : "Todas as famílias"), "aj_folders",
             qf(B_FAMS), famF >= 0, 0, a);
      alvo(rfm, B_FAMS);
    }

    GfxRect sj = r_hub_seg(HUB_JORNADAS), sc = r_hub_seg(HUB_CONQUISTAS);
    pilula(sj, i18n("Jornadas"), NULL, qf(T_HUB_JOR), hubSub == HUB_JORNADAS, 0, a);
    alvo(sj, T_HUB_JOR);
    pilula(sc, i18n("Conquistas"), NULL, qf(T_HUB_CONQ), hubSub == HUB_CONQUISTAS, 0, a);
    alvo(sc, T_HUB_CONQ);

    if (hubSub == HUB_JORNADAS) desenha_jornadas_hub(a);
    else desenha_conquistas_hub(a);
  }

  if (detP > 0.002f) desenha_detalhe(a);
  (void)agora;
  TXT_FIM();
}

void conquistas_evento(const SDL_Event *e) { conquistas_evento_(e); }

// ------------------------------------------------------------ aviso pos-creditos
int conquistas_aviso_aberto(void) { return avAberto; }

int conquistas_aviso_recente(const char *chave, unsigned janelaMs) {
  unsigned dt;
  if (!avArmadoMs) return 0;
  dt = agoraMonoMs() - avArmadoMs;
  if (dt > janelaMs) return 0;
  if (chave && chave[0] && strcmp(avChave, chave)) return 0;
  return 1;
}

void conquistas_aviso_fechar(void) { avAberto = 0; avAlfa = 0.0f; }

void conquistas_aviso_armar(void) {
  CqEstado s;
  int i, n;
  if (!ajustes_conquistas_aviso()) return;
  cqd_atualizar_local();
  cqd_carregar(&s);
  n = cqregra_pendentes(&s);
  if (n <= 0) return;
  i = cqregra_proximo_aviso(&s);
  if (i < 0) return;
  // Evita dois avisos pos-creditos no mesmo evento caso caca.c ja tenha disparado.
  if (caca_aviso_recente(s.e[i].chave, 5000u) || caca_aviso_recente(NULL, 1500u)) {
    cqregra_marcar_avisados(&s);
    cqd_gravar(&s);
    return;
  }
  snprintf(avChave, sizeof avChave, "%s", s.e[i].chave);
  avFam = s.e[i].familia;
  avNivel = s.e[i].nivel;
  avVistos = s.e[i].vistos;
  avTotal = s.e[i].total;
  avArmadoMs = agoraMonoMs();
  if (n == 1) {
    const CqEntrada *e = &s.e[i];
    int nv = e->nivel < 1 ? 1 : e->nivel > CQ_NIVEIS ? CQ_NIVEIS : e->nivel;
    snprintf(avTitulo, sizeof avTitulo, i18n("Nível %d · %s"), nv, i18n(PASSOS_REGUA[nv - 1]));
    if (e->total > 0)
      snprintf(avSub, sizeof avSub, i18n("%s · %d de %d vistos · Voltar dispensa"),
               i18n(e->nome), e->vistos, e->total);
    else
      snprintf(avSub, sizeof avSub, i18n("%s · Voltar dispensa"), i18n(e->nome));
  } else {
    snprintf(avTitulo, sizeof avTitulo, i18n("%d conquistas novas"), n);
    snprintf(avSub, sizeof avSub, "%s", i18n("Perfil › Jornadas & Conquistas · Voltar dispensa"));
  }
  cqregra_marcar_avisados(&s);
  cqd_gravar(&s);
  avAberto = 1;
  avTempo = 0.0f;
  avAlfa = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f;
}

int conquistas_aviso_evento(const SDL_Event *e) {
  Uint32 agora;
  if (aberto || avAlfa < 0.002f) {
    avBackPress = 0; avBackUltimo = 0;
    return 0;
  }
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  if (!eh_voltar(e)) return 0;
  agora = SDL_GetTicks();
  if (e->type == SDL_KEYUP) {
    if (avBackPress) { avBackPress = 0; return 1; }
    return 0;
  }
  if (avAberto) { avAberto = 0; avBackPress = 1; avBackUltimo = agora; return 1; }
  if (avBackUltimo && agora - avBackUltimo < BACK_DEBOUNCE_MS) { avBackUltimo = agora; return 1; }
  return 0;
}

void conquistas_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  (void)agora;
  if (avAberto) {
    avTempo += dt;
    if (avTempo >= AVISO_S) avAberto = 0;
    avAlfa = red ? 1.0f : anim_rampa(avAlfa, 1.0f, dt, AVISO_FADE_MS);
  } else {
    avAlfa = red ? 0.0f : anim_rampa(avAlfa, 0.0f, dt, AVISO_FADE_MS);
  }
  if (!aberto && entrada < 0.002f) { entrada = 0.0f; return; }
  if (vistaAnim != (view == V_DET ? V_HUB : view)) {
    vistaAnim = (view == V_DET) ? V_HUB : view;
    tempo = 0.0f;
    entrada = 0.0f;
  }
  detP = red ? (float)(view == V_DET)
             : mov_mola_assenta(&detV, detP, (float)(view == V_DET), dt, MOV_MODAL_W, MOV_MODAL_Z);
  tempo += dt;
  for (int i = 0; i < MAX_FOCOS; i++)
    focos[i] = red ? (float)(aberto && foco == i)
                   : anim_mola(focos[i], (float)(aberto && foco == i), dt, NV_MOLA_FOCO);
  scrollY = anim_mola2_reduzida(&scrollV, scrollY, (float)topo * PASSO_Y, dt, NV_MOLA2_SCROLL, red);
  jdetScrollX = anim_mola2_reduzida(&jdetScrollV, jdetScrollX, jdetScrollAlvo, dt, NV_MOLA2_SCROLL, red);
  tabSel = anim_mola(tabSel, (foco >= T_ABA0 && foco < T_ABA0 + A_N) ? (float)(foco - T_ABA0) : (float)aba,
                     dt, NV_MOLA_FOCO);
  tabFoco = anim_mola(tabFoco, (float)(foco >= T_ABA0 && foco < T_ABA0 + A_N), dt, NV_MOLA_FOCO);
  if (red) { entrada = aberto ? 1.0f : 0.0f; return; }
  entrada = anim_rampa(entrada, aberto ? 1.0f : 0.0f, dt, aberto ? ABRIR_MS : FECHAR_MS);
}

void conquistas_aviso_desenhar(void) {
  float a = anim_suave(avAlfa), x, y, fr, fg, fb, f;
  GfxRect r;
  if (avAlfa < 0.002f || aberto) return;
  TXT_INI();
  ESCALA_SE_COUBER_INI(Q_W, Q_H);
  origem();
  x = 16.0f; y = Q_H - 72.0f - 156.0f;
  r = em(x, y, 820.0f, 156.0f);
  t21_ilha(r, T21_R_SHEET, a);

  CqEntrada eq = {0};
  snprintf(eq.chave, sizeof eq.chave, "%.80s", avChave);
  eq.familia = avFam >= 0 && avFam < CQ_FAM_N ? avFam : 0;
  eq.nivel = avNivel >= 1 ? avNivel : 1;
  emblema_e(r.x + 26.0f, r.y + 30.0f, 92.0f, &eq, a);

  cor_hex(COR_FAM[eq.familia], &fr, &fg, &fb);
  {
    Tinta kc = { (int)(fr * 255.0f), (int)(fg * 255.0f), (int)(fb * 255.0f) };
    texto(TXT_V2_KICK, i18n("Conquista nova"), r.x + 140.0f, r.y + 24.0f, 360.0f, kc, a);
  }
  texto(TXT_ILHA_NOME, avTitulo, r.x + 140.0f, r.y + 54.0f, 648.0f, PRI, a);
  texto(TXT_V2_18, avSub, r.x + 140.0f, r.y + 96.0f, 648.0f, SEC, a);
  if (!ajustes_animacoes_reduzidas()) {
    f = 1.0f - avTempo / AVISO_S;
    if (f < 0.0f) f = 0.0f;
    gfx_cor((GfxRect){ r.x + 26.0f, r.y + r.h - 16.0f, r.w - 52.0f, 4.0f }, 0.5f, 1, 1, 1, 0.10f * a);
    if (f > 0.0f)
      gfx_cor((GfxRect){ r.x + 26.0f, r.y + r.h - 16.0f, (r.w - 52.0f) * f, 4.0f },
              0.5f, fr, fg, fb, 0.85f * a);
  }
  ESCALA_SE_COUBER_FIM();
  TXT_FIM();
}
