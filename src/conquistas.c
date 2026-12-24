// Fluxo 07, secao J. D-pad e ponteiro compartilham os alvos de montar().
#include "conquistas.h"
#include "relogiocap.h"
#include "spotpessoa.h"
#include "buscanorm.h"
#include "descoberta.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "plrilha.h"
#include "conquistasdados.h"
#include "conquistasarte.h"
#include "conquista.h"
#include "artemetahub.h"
#include "catalogo.h"
#include "tex_cache.h"
#include "ajustes.h"
#include "anim.h"
#include "fusao.h"
#include "f07_motion.h"
#include "movimento.h"
#include "revela.h"
#include "botoes.h"
#include "focovivo.h"
#include "idioma.h"
#include "ponteiro.h"
#include "text.h"
#include "trilhas.h"
#include "trilhasdados.h"
#define NV_TXT_TELA
#include "tela21.h"
#include "artechega.h"
#include <limits.h>
#include <float.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// A Pergunta S-05 pode cobrir J-05. Os testes isolados nao vinculam Travas.
__attribute__((weak)) int travaui_foco_espera(void) { return 0; }
__attribute__((weak)) int travaui_foco_origem(void) { return 0; }
__attribute__((weak)) int travaui_cobre_ilha(void) { return 0; }

// Opcionais em binarios que linkam conquistas.c sem caca.c ou catalogo.c.
__attribute__((weak)) int caca_n(void) {
  return 0;
}
__attribute__((weak)) int caca_info(int i, CacaInfo *saida) {
  (void)i;
  (void)saida;
  return 0;
}
__attribute__((weak)) int caca_n_filmes(int i) {
  (void)i;
  return 0;
}
__attribute__((weak)) int caca_filme(int i, int j, CacaFilme *saida) {
  (void)i;
  (void)j;
  (void)saida;
  return 0;
}
__attribute__((weak)) int caca_proximo_filme(int i, CacaFilme *saida) {
  (void)i;
  (void)saida;
  return -1;
}
__attribute__((weak)) int caca_criar(int tipo, long alvo, const char *lista, const char *nome,
                                     const char *foto) {
  (void)tipo;
  (void)alvo;
  (void)lista;
  (void)nome;
  (void)foto;
  return -1;
}
__attribute__((weak)) void caca_parar(int i) {
  (void)i;
}
__attribute__((weak)) void caca_alternar_escopo(int i, int bit) {
  (void)i;
  (void)bit;
}
__attribute__((weak)) int caca_alternar(int i, int marca) {
  (void)i;
  (void)marca;
  return 0;
}
__attribute__((weak)) void caca_chave(int tipo, long alvo, const char *lista, char *dst, size_t tam) {
  (void)tipo;
  (void)alvo;
  (void)lista;
  if (dst && tam) dst[0] = 0;
}
__attribute__((weak)) int caca_por_chave(const char *chave) {
  (void)chave;
  return -1;
}
__attribute__((weak)) int caca_n_trilhas(void) {
  return 0;
}
__attribute__((weak)) int caca_trilha(int i, CacaTrilha *saida) {
  (void)i;
  (void)saida;
  return 0;
}
__attribute__((weak)) unsigned caca_revisao(void) {
  return 0u;
}
__attribute__((weak)) int caca_aviso_recente(const char *chave, unsigned janelaMs) {
  (void)chave;
  (void)janelaMs;
  return 0;
}
__attribute__((weak)) int cat_indice_por_imdb(const char *imdb) {
  (void)imdb;
  return -1;
}
__attribute__((weak)) const CatItem *cat_item(int idx) {
  (void)idx;
  return NULL;
}

#define Q_W 1920.0f
#define Q_H 1080.0f
#define ABRIR_MS 320.0f
#define FECHAR_MS 180.0f
#define PILULA_H 56.0f
#define MAX_ITENS 48
#define MAX_FOCOS 900
#define BACK_DEBOUNCE_MS 250
#define MODAL_LINHAS 7
#define RAIL_CARD_W 296.0f
#define RAIL_CARD_H 494.0f
#define RAIL_CARD_GAP 8.0f
#define RAIL_STEP (RAIL_CARD_W + RAIL_CARD_GAP)

enum {
  V_HUB = CONQUISTAS_VISTA_HUB,
  V_FAM = CONQUISTAS_VISTA_FAMILIAS,
  V_DET = CONQUISTAS_VISTA_DETALHE,
  V_JDET = CONQUISTAS_VISTA_JORNADA_DETALHE,
  V_BUSCA = CONQUISTAS_VISTA_BUSCA
};
enum { A_N = A_EXPLORACAO + 1 };
enum { HUB_JORNADAS = 0, HUB_CONQUISTAS = 1 };
enum {
  B_FAMS = 2,
  B_ORDEM,
  B_RETOMAR,
  B_FECHAR = 5,
  B_DET_TRILHA = 6,
  T_HUB_JOR = 7,
  T_HUB_CONQ = 8,
  T_ABA0 = 10, // 10..14 (filtros da aba Conquistas)
  B_JOR_ANT = 16,
  B_JOR_PROX = 17,
  B_JOR_CACAR = 18,
  B_JOR_NOVA = 19,
  B_JOR_VER = 20,
  B_JOR_HOME = 21,
  B_JOR_DET = 22,
  B_SUG0 = 25,  // 25..27 (ate 3 sugestoes do Diario)
  F_CARD0 = 30, // 30..35 (6 familias)
  B_DET_VER = 55,
  B_SW_HOME = 56,
  B_SW_COL = 57,
  B_SW_DOC = 58,
  B_SW_CURTA = 59,
  B_SW_AMIGOS = 60,
  B_SW_PARAR = 61,
  B_FIL_ORDEM = 62,
  B_FIL_FALTA = 63,
  B_PAPEL_DIR = 65,
  B_PAPEL_ATOR,
  B_MOD_ITEM0 = 70, // 70..76 (MODAL_LINHAS linhas)
  C_CARD0 = 100,    // 100..(100+CQ_MAX-1)
  B_TECLA0 = 250,
  B_PESSOA0 = 300,
  B_FILME0 = 400 // 400.. (cartazes no Detalhe da Jornada)
};

typedef struct {
  int id;
  GfxRect r;
} Item;
typedef uint32_t Tinta;

static int aberto, view, hubSub = HUB_CONQUISTAS, hubPerfilUlt = -1, aba, ordem, famF = -1, topo, foco, detIdx, famAnt;
static float entrada, detP;
// Transicoes do Fluxo 07: T3 detalhe (500 ms B + crossfade 120-280), T2 segmentado
// (Jornadas <-> Conquistas, 320 ms expo) e T7 Cacar pessoa (dip 0-120 / M=120 / 200 expo).
static float detMs;
static int detVista, detOrigem, detOrigemSub;
static const GfxRect heroiJ = {96, 228, 1728, 420};
static const GfxRect cristalHeroi = {152, 284, 168, 168}, cristalCabecalho = {96, 56, 128, 128};
static const GfxRect cristalVitrine = {212, 244, 324, 324};
static struct {
  F07Morph movimento;
  SDL_Keycode fila;
  float bloqueioOK;
  GfxRect origem;
  int detalhe, alvo, viajando, capturar;
  GLuint blur;
  unsigned contexto;
} t3;
static F07Folha t1Nova;
static GLuint t1Blur;
static unsigned t1Contexto;
static const GfxRect folhaNova = {520, 120, 880, 840};
static F07Seg t2Seg;
static int t2De, t2Descer, hubPrev = -1, viewPrev = -1;
static float t2FadeMs, t2Idade;
static float t2_dx(int sub);
static F07Dip t7Dip;
typedef struct {
  float alfa, x;
} T7Pose;
static T7Pose t7_pose(void);
static T7Pose t7Inicio;
static int t7Revertendo;
static SDL_Keycode t7Fila;
static float focos[MAX_FOCOS];

static int jornada_sob_pergunta(void) {
  return view == V_JDET && (travaui_foco_espera() || travaui_foco_origem());
}

static float qf(int id) {
  if (view == V_JDET) {
    if (travaui_foco_espera()) return 0;
    if (travaui_foco_origem()) return (float)(foco == id);
  }
  if (t1Nova.dir || t2Seg.ativo || t3.movimento.dir || t7Dip.ativo) return (float)(foco == id);
  return (id >= 0 && id < MAX_FOCOS) ? focos[id] : 0.0f;
}
// O TAMANHO sai do mesmo foco (movimento.h), com a mola que passa um pouco e volta; a luz
// fica em focos[]. O alvo do ponteiro e sempre o do repouso.
static AnimBorda cqBordaX, cqBordaY;   // seta alem do ultimo item
static GfxTransforma cqItemIni(GfxRect r, int id, float max) {
  if (view == V_JDET && travaui_foco_espera()) return gfx_transforma_ler();
  // No T3 o cristal parte do cartao em repouso: o cartao nao pode estar crescido.
  int meu = aberto && foco == id && !t3.movimento.dir;
  GfxTransforma t = gfx_item_ini(r, foco_vivo_escala(focos, id, meu, max));
  if (meu && (cqBordaX.x != 0.f || cqBordaY.x != 0.f)) gfx_transformar_sobre(0, 0, 1, cqBordaX.x, cqBordaY.x);
  return t;
}
// Cresce o padrao, mas nunca mais que 12 px de cada lado: e o respiro entre os cartoes.
static float cq_max(GfxRect r) { return fminf(NV_FOCUS_SCALE, 1.f + 24.f / r.w); }
static Uint32 backUltimo;
static int backPressionado, backVisto;
static CqEstado st;
static int vis[CQ_MAX], nvis;
enum { colunas = 4, linhasVis = 2 };

// Estado especifico de Jornadas, Modal e Detalhe.
static int jorIdx;
static int modalNova, modalOff, modalAntFoco;
static int jdetSoFalta;
static float jdetScrollX, jdetScrollV, jdetScrollAlvo;
static int jdetMap[CACA_FILMES_MAX], jdetNMap, jdetProxMapIdx = -1;
static CqSugestao sugs[3];
static int nSug;
// Copias das URLs, pois os ponteiros do catalogo so valem por um quadro.
static struct {
  int n;
  char poster[3][NV_ARTE_URL_MAX];
  char foto[512];
} previas[3];
static unsigned revisaoPrevias;
static Uint32 ultimaPrevia;
static unsigned jorRevUlt;
static int pediuTitulo;
static char pediuImdb[32];
static CacaFilme pediuFilme;

// Celebracao pos-creditos (celebracao.inc): so a chave e o instante de armar.
static char avChave[96];
static unsigned avArmadoMs;

// IDs de desenho sao enderecos do quadro. A identidade sobrevive a reordenacoes.
static char chaveFoco[192], chaveJornada[96], chaveDetalhe[CQ_CHAVE_MAX + 1];
static int origemJornada;
static char chaveOrigem[96];
static char consulta[96];
static SpotPessoa resultados[SPP_MAX], escolhida;
static int nPessoas, estadoBusca, ultimaTecla, cheia;
static unsigned gerBusca;
static int versaoAlvos;

static void invalidar_alvos(void) {
  versaoAlvos = versaoAlvos == INT_MAX ? 1 : versaoAlvos + 1;
}
static const char letras[] = "abcdefghijklmnopqrstuvwxyz-'";
enum { ESPACO = 28, APAGAR, LIMPAR, N_TECLAS };

typedef struct {
  const char *nome, *desc;
  int breve;
} FamLinha;
typedef struct {
  const char *nome, *lema;
  FamLinha l[3];
} FamInfo;
static const FamInfo FAM[CQ_FAM_N] = {
    {"Trilhas e listas",
     "termine uma jornada",
     {{"Primeiro passo", "Veja o primeiro filme de uma trilha", 0},
      {"Trilha completa", "Veja todos os filmes de uma trilha", 0},
      {"Lista concluída", "Termine uma lista com 10 filmes ou mais", 0}}},
    {"Diretores",
     "conheça uma obra inteira",
     {{"De ponta a ponta", "Veja todos os longas de um diretor", 0},
      {"Retrospectiva", "Veja 5 filmes de um diretor, em ordem", 0},
      {"Mesmo olhar", "Veja 3 filmes seguidos do mesmo diretor", 0}}},
    {"Explorador",
     "saia da sua rota",
     {{"Décadas", "Veja filmes de 8 décadas diferentes", 0},
      {"Volta ao mundo", "Veja filmes de 10 países", 0},
      {"Do silêncio", "Veja 3 filmes anteriores a 1930", 0}}},
    {"Prêmios · Caça",
     "os vencedores, em ordem",
     {{"Melhor Filme, em ordem", "Os vencedores do Oscar de Melhor Filme", 0},
      {"Top 250", "Veja 25, 50, 100 ou 250 do top do TMDB", 0},
      {"Melhor Filme Internacional", "Os vencedores do Oscar Internacional", 0}}},
    {"Comunidade",
     "acompanhe com amigos",
     {{"Amigos na trilha", "Veja jornadas que seus amigos acompanham", 0},
      {"Perfil público", "Compartilhe suas conquistas no perfil", 0},
      {"Lista adotada", "Pessoas acompanham a mesma jornada", 1}}},
    {"Temporadas",
     "opcional, sem pressa",
     {{"Outubro do terror", "Oito filmes de terror, no seu tempo", 1},
      {"Março das diretoras", "Trilha de março, aberta o ano todo", 1},
      {"Palma em maio", "Trilha de maio, com o Festival de Cannes", 1}}},
};

static const char *const PASSOS_REGUA[CQ_NIVEIS] = {"1º passo", "Metade", "Quase lá", "Concluída", "Em ordem"};

#define PAPEL(p) txt_papel(NV_TXT_##p##_SIZE, NV_TXT_##p##_WEIGHT)
#define PRI NV_C_GLASS_FG
#define SEC NV_C_GLASS_FG_66
#define RAIL_W 904.0f

static unsigned agoraMonoMs(void) {
#if !defined(__STRICT_ANSI__) && defined(CLOCK_MONOTONIC)
  struct timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
    unsigned ms =
        (unsigned)((unsigned long long)ts.tv_sec * 1000ULL + (unsigned long long)(ts.tv_nsec / 1000000L));
    return ms ? ms : 1u;
  }
#endif
  {
    unsigned ms = (unsigned)((unsigned long long)time(NULL) * 1000ULL);
    return ms ? ms : 1u;
  }
}

int conquistas_aberto(void) {
  return aberto;
}
int conquistas_editando_pessoa(void) {
  return aberto && view == V_BUSCA && !escolhida.tmdb;
}
int conquistas_vista(void) {
  return view;
}
int conquistas_foco(void) {
  return foco;
}
int conquistas_aba(void) {
  return aba;
}
int conquistas_topo(void) {
  return topo;
}
int conquistas_filtradas(void) {
  return nvis;
}
int conquistas_abrir_trilha(const char *chave) {
  return trilhas_abrir(chave);
}

int conquistas_pediu_titulo(char *imdb, size_t tam, CacaFilme *filmeOut) {
  if (!pediuTitulo) return 0;
  pediuTitulo = 0;
  if (imdb && tam > 0) snprintf(imdb, tam, "%s", pediuImdb);
  if (filmeOut) *filmeOut = pediuFilme;
  return 1;
}

void conquistas_teste_esquecer(void) {
  aberto = 0;
  entrada = detP = detMs = 0.0f;
  memset(&t3, 0, sizeof t3);
  t1Nova = (F07Folha){0};
  memset(&t2Seg, 0, sizeof t2Seg);
  t7Dip = (F07Dip){0};
  t7Fila = 0;
  t7Revertendo = 0;
  hubPrev = viewPrev = -1;
  view = V_HUB;
  hubSub = HUB_CONQUISTAS;
  hubPerfilUlt = -1;
  aba = A_TODAS;
  ordem = 0;
  famF = -1;
  topo = 0;
  foco = T_HUB_CONQ;
  detIdx = 0;
  chaveFoco[0] = chaveJornada[0] = chaveDetalhe[0] = 0;
  origemJornada = 0;
  consulta[0] = 0;
  nPessoas = 0;
  escolhida.tmdb = 0;
  jorIdx = 0;
  modalNova = 0;
  modalOff = 0;
  jdetSoFalta = 0;
  jdetScrollX = jdetScrollV = jdetScrollAlvo = 0.0f;
  jdetNMap = 0;
  jdetProxMapIdx = -1;
  nSug = 0;
  jorRevUlt = 0;
  pediuTitulo = 0;
  pediuImdb[0] = 0;
  memset(&pediuFilme, 0, sizeof pediuFilme);
  memset(&st, 0, sizeof st);
  nvis = 0;
  memset(focos, 0, sizeof focos);
  avArmadoMs = 0;
  avChave[0] = 0;
  backPressionado = backVisto = 0;
  backUltimo = 0;
}

// --------------------------------------------------------------- dados / filtros
static void carregar_emblemas(void) {
  cqd_carregar(&st);
  // Top 250 e uma trilha nos dados locais e uma regra de Premios no hub.
  for (int i = 0; i < st.n; i++)
    if (!strcmp(st.e[i].chave, "top:tmdb")) st.e[i].familia = CQ_FAM_PREMIO;
}

static int ganha(const CqEntrada *e) {
  return e->nivel >= 1;
}
static int andando(const CqEntrada *e) {
  return e->total > 0 && e->vistos < e->total;
}

static int pertence(const CqEntrada *e, int a) {
  switch (a) {
    case A_GANHAS: return ganha(e);
    case A_ANDAMENTO: return andando(e);
    case A_PREMIOS: return e->familia == CQ_FAM_PREMIO;
    case A_EXPLORACAO: return e->familia == CQ_FAM_EXPLORADOR || e->familia == CQ_FAM_TRILHA;
    default: return 1;
  }
}

static int chave_ordem(const CqEntrada *e) {
  int f = andando(e) ? e->total - e->vistos : 9999;
  return !ordem ? -e->nivel * 10000 - (int)(e->vistos * 100LL / (e->total ? e->total : 1)) : f;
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
    for (j = i; j > 0 && chave_ordem(&st.e[vis[j - 1]]) > ck; j--)
      vis[j] = vis[j - 1];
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
  return n;
}

static int cand_retomar(void) {
  int i, m = -1, mf = 9999;
  for (i = 0; i < st.n; i++) {
    const CqEntrada *e = &st.e[i];
    if (!andando(e) || !e->vistos) continue;
    if (!cqd_trilha_buscar(e->chave) && caca_por_chave(e->chave) < 0) continue;
    if (e->total - e->vistos < mf) {
      mf = e->total - e->vistos;
      m = i;
    }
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
  if (n == 1) return 1;
  if (n == 2) return e->total > 0 ? (e->total + 1) / 2 : 1;
  if (n == 3) return e->total > 0 ? (e->total * 3 + 3) / 4 : 1;
  return e->total > 0 ? e->total : 1;
}

static const char *tipo_jornada_txt(int tipo) {
  switch (tipo) {
    case CACA_DIRECAO:
    case CACA_ATUACAO: return i18n("Pessoa");
    case CACA_SAGA: return i18n("Saga");
    case CACA_TOP_TMDB: return i18n("Coleção");
    case CACA_LISTA_TRAKT: return i18n("Lista");
    case CACA_TRILHA: return i18n("Trilha");
    default: return i18n("Jornada");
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
  if (tipo == CACA_TOP_TMDB) return CQ_FAM_PREMIO;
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
  float railW = RAIL_W;
  float maxSc = (float)jdetNMap * RAIL_STEP - RAIL_CARD_GAP - railW;
  if (maxSc < 0.0f) maxSc = 0.0f;
  // Mantem os vistos imediatamente anteriores a esquerda e os proximos a direita.
  float pos = (float)alvo * RAIL_STEP - (railW * 0.5f - RAIL_CARD_W * 0.5f);
  if (pos < 0.0f) pos = 0.0f;
  if (pos > maxSc) pos = maxSc;
  jdetScrollAlvo = pos;
  if (snap || ajustes_animacoes_reduzidas()) {
    jdetScrollX = pos;
    jdetScrollV = 0.0f;
  }
}

static void garantir_rail_card_visivel(int m) {
  float railW = RAIL_W;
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

// Coordenadas das pranchas em 1920 x 1080, dentro da escala de tela.
static void poe(Item *it, int *n, int id, GfxRect r) {
  if (*n < MAX_ITENS) it[(*n)++] = (Item){id, r};
}

static const char *const tabs[A_N] = {"Todas", "Ganhas", "Em andamento", "Prêmios", "Exploração"};
static const char *const familias[CQ_FAM_N] = {"trilhas", "diretores",  "explorador",
                                               "premios", "comunidade", "temporadas"};

static int tem_proximo(void) {
  return caca_proximo_filme(jorIdx, NULL) >= 0;
}

static void atualizar_previas(void) {
  revisaoPrevias = cat_revisao_itens();
  ultimaPrevia = SDL_GetTicks();
  int ativas = caca_n();
  memset(previas, 0, sizeof previas);
  for (int i = 0; i < nSug; i++) {
    const CqSugestao *s = &sugs[i];
    const CqTrilha *tr = cqd_trilha_buscar(s->chave);
    if (tr && !ativas) {
      // Procura arte no trecho recente. As trilhas grandes reservam o ultimo espaco para +N.
      int limite = tr->n > 3 ? 2 : tr->n;
      for (int j = tr->n - 1; j >= 0 && j >= tr->n - 6 && previas[i].n < limite; j--) {
        int idx = cat_indice_por_imdb(tr->p[j].imdb);
        const CatItem *c = idx >= 0 ? cat_item(idx) : NULL;
        if (c && c->poster[0]) snprintf(previas[i].poster[previas[i].n++], NV_ARTE_URL_MAX, "%s", c->poster);
      }
      continue;
    }
    if (s->tipo != CACA_DIRECAO && s->tipo != CACA_ATUACAO && ativas) continue;
    int n = cat_n();
    for (int j = 0; j < n; j++) {
      const CatItem *c = cat_item(j);
      if (!c || strcmp(c->tipo, "movie")) continue;
      int corresponde = (s->tipo == CACA_DIRECAO && !strcmp(c->direcao, s->nome)) ||
                        (s->tipo == CACA_SAGA && s->nome[0] && strstr(c->titulo, s->nome));
      for (int k = 0; s->alvo && s->tipo != CACA_SAGA && k < c->nElenco; k++) {
        if (c->elenco[k].tmdb != s->alvo) continue;
        if (s->tipo == CACA_ATUACAO) corresponde = 1;
        if (c->elenco[k].foto[0]) snprintf(previas[i].foto, sizeof previas[i].foto, "%s", c->elenco[k].foto);
      }
      if (ativas) {
        if (previas[i].foto[0]) break;
      } else if (corresponde && c->poster[0] && c->imdb[0]) {
        snprintf(previas[i].poster[previas[i].n++], NV_ARTE_URL_MAX, "%s", c->poster);
        if (previas[i].n == 3) break;
      }
    }
  }
}

static void carregar_sugestoes(void) {
  nSug = cqd_sugestoes_diario(sugs, 3);
  atualizar_previas();
}

static int inicial_jornada(void) {
  if (caca_n()) return tem_proximo() ? B_JOR_VER : B_JOR_DET;
  return nSug ? B_SUG0 : B_JOR_CACAR;
}

static int inicial_conquistas(void) {
  if (!ajustes_conquistas()) return B_FAMS;
  return nvis ? C_CARD0 : T_ABA0 + aba;
}

static int tem_trilha(void) {
  if (detIdx < 0 || detIdx >= st.n) return 0;
  const char *ch = st.e[detIdx].chave;
  return cqd_trilha_buscar(ch) || caca_por_chave(ch) >= 0;
}

static GfxRect r_filme_card(int m) {
  return (GfxRect){72 + m * RAIL_STEP - jdetScrollX, 420, RAIL_CARD_W, RAIL_CARD_H};
}

static GfxRect r_sug(int i) {
  if (!caca_n()) return (GfxRect){72 + i * 592, 360, 568, 412};
  return (GfxRect){96 + i * 584, 756, 560, 144};
}

static GfxRect r_card(int i) {
  return (GfxRect){72 + i % colunas * 446, 476 + (i / colunas - topo) * 264, 438, 252};
}

static GfxRect r_tecla(int i) {
  // Grade local de J-06/J-18. O hit-test e o desenho compartilham a mesma malha.
  GfxRect r = {96, 232, 78, 78};
  const float passo = r.w + NV_SP_FLOW00_CAPTION;
  if (i < ESPACO) {
    r.x += i % 7 * passo;
    r.y += i / 7 * passo;
  } else {
    r.y += 4 * passo;
    r.w = 250;
    if (i != ESPACO) {
      r.x += r.w + NV_SP_FLOW00_CAPTION;
      r.w = 160;
      if (i == LIMPAR) r.x += r.w + NV_SP_FLOW00_CAPTION;
    }
  }
  return r;
}

static GfxRect r_pessoa(int i) {
  GfxRect r = {816, 196, 1032, 120};
  r.y += i * (r.h + NV_SP_ICON_LABEL);
  return r;
}
// O tamanho da folha anda na mola das folhas; o alfa segue no relogio do T1.
static float t1Forma, t1FormaV;
static float topoRola, topoRolaV, modalRola, modalRolaV;   // onde a grade e a lista estao agora
static float t1_escala(void) {
  return t1Nova.red ? 1 : f07_folha_escala(t1Forma);
}

static GfxRect t1_alvo(GfxRect r) {
  float k = t1_escala();
  float cx = folhaNova.x + folhaNova.w / 2, cy = folhaNova.y + folhaNova.h / 2;
  return (GfxRect){cx + (r.x - cx) * k, cy + (r.y - cy) * k, r.w * k, r.h * k};
}

static GfxRect r_modal(int i) {
  return (GfxRect){568, 249 + i * 94, 784, 88};
}
static GfxRect r_familia(int i) {
  return (GfxRect){72 + i % 3 * 592, 184 + i / 3 * 420, 568, 396};
}

static const char *rotulo(int id, const CacaInfo *ci) {
  switch (id) {
    case B_SW_HOME: return i18n("Fixar na Home");
    case B_JOR_HOME: return i18n(ci->flags & CACA_F_FILEIRA ? "Na Home" : "Fixar na Home");
    case B_SW_COL: return i18n(ci->flags & CACA_F_COLECAO ? "Coleção na Home" : "Criar coleção");
    case B_SW_AMIGOS: return i18n(ci->flags & CACA_F_PRIVADA ? "Privado" : "Amigos veem");
    case B_SW_DOC: return i18n("+ Documentários");
    case B_SW_CURTA: return i18n("+ Curtas");
    case B_SW_PARAR: return i18n("Parar");
    case B_FIL_ORDEM: return i18n("Ordem de lançamento");
    case B_FIL_FALTA: return i18n("Só o que falta");
    case B_JOR_DET: return i18n("Detalhes");
    case B_JOR_CACAR: return i18n("Caçar pessoa");
    case B_JOR_NOVA: return i18n("Nova trilha ou coleção");
    case B_FAMS: return i18n("Todas as famílias");
    case B_ORDEM: return i18n(ordem ? "Mais perto" : "Por nível");
    case B_FECHAR: return i18n("Fechar");
    case B_DET_TRILHA: return i18n("Ir para a jornada");
    case B_PAPEL_DIR: return i18n("Diretor");
    case B_PAPEL_ATOR: return i18n("Atuação");
    case B_RETOMAR: {
      int c = cand_retomar();
      return i18n(c >= 0 && st.e[c].vistos ? "Continuar" : "Começar");
    }
    default: return "";
  }
}

static void assistir(char *s, size_t tam) {
  CacaFilme f;
  if (caca_proximo_filme(jorIdx, &f) >= 0 && f.titulo[0])
    snprintf(s, tam, i18n("Assistir %s"), f.titulo);
  else
    snprintf(s, tam, "%s", i18n("Assistir"));
}

static float largura(TxtEstilo est, const char *s) {
  TXT_INI();
  float w = txt_largura(est, s) * gfx_escala_txt();
  TXT_FIM();
  return w;
}

// J-01/T7: caixa de acao comum ao desenho e ao ponteiro em k4Ccn6 e NpXmu.
static const GfxRect acaoCacar = {1252, 132, 223, PILULA_H};
static const Item hubSegmento[] = {
  { .id = T_HUB_JOR, .r = {100, 136, 163, 48} },
  { .id = T_HUB_CONQ, .r = {267, 136, 258, 48} }
};

static int montar_hub(Item *it) {
  int n = 0;
  for (size_t i = 0; i < sizeof hubSegmento / sizeof hubSegmento[0]; i++)
    poe(it, &n, hubSegmento[i].id, hubSegmento[i].r);
  if (hubSub == HUB_JORNADAS) {
    int cn = caca_n();
    poe(it, &n, B_JOR_CACAR, acaoCacar);
    poe(it, &n, B_JOR_NOVA, (GfxRect){1484, 132, 320, PILULA_H});
    if (cn) {
      float x = 360;
      if (tem_proximo()) {
        char s[256];
        assistir(s, sizeof s);
        float w = fminf(largura(PAPEL(BODY_L), s) + 92, 412);
        poe(it, &n, B_JOR_VER, (GfxRect){x, 536, w, PILULA_H});
        x += w + 12;
      }
      poe(it, &n, B_JOR_HOME, (GfxRect){x, 536, 218, PILULA_H});
      poe(it, &n, B_JOR_DET, (GfxRect){x + 230, 536, 178, PILULA_H});
      if (jorIdx > 0) poe(it, &n, B_JOR_ANT, (GfxRect){1586, 536, 56, PILULA_H});
      if (jorIdx + 1 < cn) poe(it, &n, B_JOR_PROX, (GfxRect){1699, 536, 56, PILULA_H});
    }
    for (int i = 0; i < nSug; i++)
      poe(it, &n, B_SUG0 + i, r_sug(i));
  } else {
    poe(it, &n, B_FAMS, (GfxRect){1553, 132, 210, PILULA_H});
    if (!ajustes_conquistas()) return n;
    float x = 96;
    for (int i = 0; i < A_N; i++) {
      float w = fminf(260, largura(PAPEL(BODY_L), i18n(tabs[i])) + 84);
      poe(it, &n, T_ABA0 + i, (GfxRect){x, 228, w, PILULA_H});
      x += w + 12;
    }
    poe(it, &n, B_ORDEM, (GfxRect){1662, 228, 162, PILULA_H});
    if (nvis && retomar_ligado()) poe(it, &n, B_RETOMAR, (GfxRect){1568, 356, 228, PILULA_H});
    for (int i = topo * colunas; i < nvis && i < (topo + linhasVis) * colunas; i++)
      poe(it, &n, C_CARD0 + i, r_card(i));
  }
  return n;
}

static int jdet_tem_sinopse(void) {
  CacaFilme prox;
  if (caca_proximo_filme(jorIdx, &prox) < 0 || !prox.imdb[0]) return 0;
  int idx = cat_indice_por_imdb(prox.imdb);
  const CatItem *item = idx >= 0 ? cat_item(idx) : NULL;
  return item && item->sinopse[0] != '\0';
}

static int montar(Item *it) {
  int n = 0;
  CacaInfo ci = {0};
  caca_info(jorIdx, &ci);
  if (view == V_BUSCA) {
    if (escolhida.tmdb) {
      poe(it, &n, B_PAPEL_DIR, (GfxRect){668, 532, 280, PILULA_H});
      poe(it, &n, B_PAPEL_ATOR, (GfxRect){972, 532, 280, PILULA_H});
      return n;
    }
    for (int i = 0; i < N_TECLAS; i++)
      poe(it, &n, B_TECLA0 + i, r_tecla(i));
    for (int i = 0; i < nPessoas; i++)
      poe(it, &n, B_PESSOA0 + i, r_pessoa(i));
    return n;
  }
  if (view == V_DET) {
    poe(it, &n, tem_trilha() ? B_DET_TRILHA : B_FECHAR, (GfxRect){720, 752, 268, PILULA_H});
    return n;
  }
  if (view == V_FAM) {
    for (int i = 0; i < CQ_FAM_N; i++)
      poe(it, &n, F_CARD0 + i, r_familia(i));
    return n;
  }
  if (view == V_JDET) {
    int pessoa = ci.tipo == CACA_DIRECAO || ci.tipo == CACA_ATUACAO;
    int ids[] = {B_SW_HOME, B_SW_COL, B_SW_AMIGOS, B_SW_DOC, B_SW_CURTA, B_SW_PARAR};
    float x = 96;
    for (int i = 0; i < 6; i++) {
      int id = ids[i];
      if (!pessoa && (id == B_SW_DOC || id == B_SW_CURTA)) continue;
      float w = largura(PAPEL(BODY_L), rotulo(id, &ci)) + (id == B_SW_PARAR ? 86 : 144);
      w = fminf(w, id == B_SW_PARAR ? 160 : pessoa ? 300 : 440);
      poe(it, &n, id, (GfxRect){x, 236, w, PILULA_H});
      x += w + 12;
    }
    float ordemW = fminf(340, largura(PAPEL(BODY_L), rotulo(B_FIL_ORDEM, &ci)) + 44);
    float faltaW = fminf(340, largura(PAPEL(BODY_L), rotulo(B_FIL_FALTA, &ci)) + 44);
    poe(it, &n, B_FIL_ORDEM, (GfxRect){96, 332, ordemW, 48});
    poe(it, &n, B_FIL_FALTA, (GfxRect){108 + ordemW, 332, faltaW, 48});
    if (tem_proximo()) {
      char s[256];
      assistir(s, sizeof s);
      float w = fminf(744, largura(PAPEL(BODY_L), s) + 92);
      float btnY = jdet_tem_sinopse() ? 600.0f : 542.0f;
      poe(it, &n, B_DET_VER, (GfxRect){1040, btnY, w, PILULA_H});
    }
    for (int i = 0; i < jdetNMap; i++) {
      GfxRect r = r_filme_card(i);
      float fim = fminf(r.x + r.w, 72 + RAIL_W);
      r.x = fmaxf(r.x, 72);
      r.w = fim - r.x;
      if (r.w >= 44) poe(it, &n, B_FILME0 + i, r);
    }
    return n;
  }
  if (modalNova) {
    int nt = caca_n_trilhas();
    if (layout_desktop_ativo())
      poe(it, &n, B_FECHAR, (GfxRect){1200, 152, 152, PILULA_H});
    for (int i = 0; i < MODAL_LINHAS && modalOff + i < nt; i++)
      poe(it, &n, B_MOD_ITEM0 + i, r_modal(i));
    return n;
  }
  return montar_hub(it);
}

static void chave_trilha(int i, char *dst, size_t tam) {
  CacaTrilha t;
  char k[96] = "";
  if (caca_trilha(i, &t)) caca_chave(t.tipo, t.alvo, t.lista, k, sizeof k);
  snprintf(dst, tam, "%s%s", !strncmp(k, "trilha:", 7) ? "" : "trilha:", k);
}

static void chave_item(int id, char *s, size_t tam) {
  static const char *const filtros[] = {"todas", "ganhas", "andamento", "premios", "exploracao"};
  static const char *const fixos[] = {
      [T_HUB_JOR] = "hub:jornadas",      [T_HUB_CONQ] = "hub:conquistas", [B_JOR_CACAR] = "acao:cacar",
      [B_JOR_NOVA] = "acao:nova-trilha", [B_FECHAR] = "conq:sair",        [B_ORDEM] = "conq:ordem",
      [B_FAMS] = "conq:familias",        [B_RETOMAR] = "conq:retomar",    [B_PAPEL_DIR] = "papel:direcao",
      [B_PAPEL_ATOR] = "papel:atuacao"};
  static const char *const controles[] = {[B_JOR_VER] = "proximo",
                                          [B_JOR_HOME] = "fixar",
                                          [B_JOR_DET] = "detalhes",
                                          [B_JOR_ANT] = "pagina-anterior",
                                          [B_JOR_PROX] = "pagina-proxima",
                                          [B_DET_VER] = "proximo",
                                          [B_SW_HOME] = "interruptor:fixar",
                                          [B_SW_COL] = "interruptor:lista",
                                          [B_SW_DOC] = "interruptor:documentarios",
                                          [B_SW_CURTA] = "interruptor:curtas",
                                          [B_SW_AMIGOS] = "interruptor:visibilidade",
                                          [B_SW_PARAR] = "parar",
                                          [B_FIL_ORDEM] = "ordem",
                                          [B_FIL_FALTA] = "falta"};
  s[0] = 0;
  if (id > 0 && id <= B_PAPEL_ATOR && fixos[id])
    snprintf(s, tam, "%s", fixos[id]);
  else if (id > 0 && id <= B_FIL_FALTA && controles[id])
    snprintf(s, tam, "jornada:%s/%s", chaveJornada, controles[id]);
  else if (id >= T_ABA0 && id < T_ABA0 + A_N)
    snprintf(s, tam, "conq:filtro:%s", filtros[id - T_ABA0]);
  else if (id >= F_CARD0 && id < F_CARD0 + CQ_FAM_N)
    snprintf(s, tam, "conq:familia:%s", familias[id - F_CARD0]);
  else if (id >= B_SUG0 && id < B_SUG0 + nSug) {
    const CqSugestao *sg = &sugs[id - B_SUG0];
    snprintf(s, tam, "sugestao:%s", sg->lista[0] ? sg->lista : sg->chave);
  } else if (id >= B_MOD_ITEM0 && id < B_MOD_ITEM0 + MODAL_LINHAS)
    chave_trilha(modalOff + id - B_MOD_ITEM0, s, tam);
  else if ((id >= C_CARD0 && id < C_CARD0 + nvis) || id == B_DET_TRILHA) {
    int idx = id == B_DET_TRILHA ? detIdx : vis[id - C_CARD0];
    if (idx < 0 || idx >= st.n) return;
    const CqEntrada *e = &st.e[idx];
    snprintf(s, tam, "conq:emblema:%s/%s%s", familias[e->familia], e->chave, id == B_DET_TRILHA ? "/ir" : "");
  } else if (id >= B_FILME0 && id < B_FILME0 + jdetNMap) {
    CacaFilme f;
    if (!caca_filme(jorIdx, jdetMap[id - B_FILME0], &f)) return;
    if (f.tmdb > 0)
      snprintf(s, tam, "jornada:%s/filme:%ld", chaveJornada, f.tmdb);
    else
      snprintf(s, tam, "jornada:%s/filme:%s", chaveJornada, f.imdb);
  } else if (id >= B_TECLA0 && id < B_TECLA0 + N_TECLAS) {
    int i = id - B_TECLA0;
    if (i < ESPACO)
      snprintf(s, tam, "busca:tecla:%c", letras[i]);
    else
      snprintf(s, tam, "busca:tecla:%s", i == ESPACO ? "espaco" : i == APAGAR ? "apagar" : "limpar");
  } else if (id >= B_PESSOA0 && id < B_PESSOA0 + nPessoas)
    snprintf(s, tam, "pessoa:%ld", resultados[id - B_PESSOA0].tmdb);
}

static void guardar_foco(void) {
  CacaInfo ci;
  chaveJornada[0] = 0;
  if (caca_info(jorIdx, &ci)) caca_chave(ci.tipo, ci.alvo, ci.lista, chaveJornada, sizeof chaveJornada);
  chave_item(foco, chaveFoco, sizeof chaveFoco);
}

const char *conquistas_foco_chave(void) {
  return aberto ? chaveFoco : "";
}

static int recuperar(int inicio, int quantidade, int padrao) {
  char chave[sizeof chaveFoco];
  for (int i = 0; i < quantidade; i++) {
    chave_item(inicio + i, chave, sizeof chave);
    if (chave[0] && !strcmp(chave, chaveFoco)) return inicio + i;
  }
  return padrao;
}

static void atualizar_pessoas(void) {
  invalidar_alvos();
  gerBusca = spotpessoa_geracao();
  estadoBusca = spotpessoa_n(consulta);
  nPessoas = 0;
  for (int i = 0; i < estadoBusca && nPessoas < SPP_MAX; i++) {
    SpotPessoa p;
    if (spotpessoa_item(consulta, i, &p) && p.tmdb > 0) resultados[nPessoas++] = p;
  }
  if (foco >= B_PESSOA0 && !escolhida.tmdb)
    foco = recuperar(B_PESSOA0, nPessoas, nPessoas ? B_PESSOA0 : ultimaTecla);
}

static void digitar(const char *texto, int tecla) {
  size_t n = strlen(consulta);
  if (tecla == LIMPAR)
    consulta[0] = 0;
  else if (tecla == APAGAR)
    busca_apagar_ultimo(consulta, n);
  else if (texto && n + strlen(texto) < sizeof consulta)
    strcpy(consulta + n, texto);
  cheia = 0;
  spotpessoa_pedir(consulta, SDL_GetTicks());
  atualizar_pessoas();
}

static void mover_busca(int dx, int dy) {
  if (escolhida.tmdb) {
    if (dx) foco = dx > 0 ? B_PAPEL_ATOR : B_PAPEL_DIR;
    return;
  }
  if (foco >= B_PESSOA0) {
    if (dx < 0)
      foco = ultimaTecla;
    else if (foco + dy >= B_PESSOA0 && foco + dy < B_PESSOA0 + nPessoas)
      foco += dy;
    return;
  }
  int i = foco - B_TECLA0;
  int col = i % 7;
  if (dx > 0 && (col == 6 || i == LIMPAR)) {
    if (nPessoas) {
      ultimaTecla = foco;
      foco = B_PESSOA0;
    }
  } else if (dx && col + dx >= 0 && i + dx < N_TECLAS)
    foco += dx;
  else if (dy < 0 && i >= 7) {
    // As três ações ocupam 3, 2 e 2 colunas. Subir retorna à letra central.
    foco = B_TECLA0 + (i < ESPACO ? i - 7 : 22 + 2 * (i - ESPACO));
  } else if (dy > 0 && i < ESPACO) {
    int acao = col < 3 ? ESPACO : col < 5 ? APAGAR : LIMPAR;
    foco = B_TECLA0 + (i < 21 ? i + 7 : acao);
  }
}

int conquistas_teste_itens(int *ids, GfxRect *rs, int max) {
  ESCALA_REAL_INI();
  Item it[MAX_ITENS];
  int n = montar(it), i;
  float dx = t7_pose().x;
  for (i = 0; i < n && i < max; i++) {
    float k = gfx_escala();
    ids[i] = it[i].id;
    if (modalNova) it[i].r = t1_alvo(it[i].r);
    float x = it[i].r.x + dx;
    if (it[i].id != T_HUB_JOR && it[i].id != T_HUB_CONQ) x += t2_dx(hubSub);
    rs[i] = (GfxRect){x * k, it[i].r.y * k, it[i].r.w * k, it[i].r.h * k};
  }
  ESCALA_REAL_FIM();
  return i;
}

// --------------------------------------------------------------- foco / eventos
static void garantir_visivel(void) {
  if (foco >= C_CARD0 && foco < C_CARD0 + CQ_MAX) {
    int lin = (foco - C_CARD0) / colunas;
    if (lin < topo) topo = lin;
    if (lin > topo + linhasVis - 1) topo = lin - (linhasVis - 1);
  }
}

static void mover_geo(int dx, int dy) {
  Item it[MAX_ITENS];
  int n = montar(it), i, cur = -1, melhor = -1;
  float cx, cy, bs = 1e9f;
  if (n <= 0) return;
  for (i = 0; i < n; i++)
    if (it[i].id == foco) cur = i;
  if (cur < 0) {
    foco = it[0].id;
    return;
  }
  cx = it[cur].r.x + it[cur].r.w * 0.5f;
  cy = it[cur].r.y + it[cur].r.h * 0.5f;
  for (i = 0; i < n; i++) {
    float ax, ay, along, cross, s;
    if (i == cur) continue;
    ax = it[i].r.x + it[i].r.w * 0.5f - cx;
    ay = it[i].r.y + it[i].r.h * 0.5f - cy;
    along = ax * (float)dx + ay * (float)dy;
    cross = dx ? fabsf(ay) : fabsf(ax);
    if (along < 1.0f || (dx && cross > (it[cur].r.h + it[i].r.h) * .5f)) continue;
    s = along + 3.0f * cross;
    if (s < bs) {
      bs = s;
      melhor = i;
    }
  }
  if (melhor >= 0) foco = it[melhor].id;
}

static void ok(void);

// T2. A placa e a pagina usam expo para a posicao. So o alfa cruza
// linearmente entre 60 e 220 ms. Cada propriedade retoma do valor atual.
static float t2_alfa(void) {
  F07Seg fade = t2Seg;
  fade.ms = t2FadeMs;
  return f07_seg_u(&fade);
}

static float t2_dx(int sub) {
  return t2Seg.red || !t2Seg.ativo ? 0 : (sub - t2Seg.atual) * NV_MOTION_SIDE_DX;
}

static void t2_ir(int destino) {
  if (hubSub == destino) return;
  int red = ajustes_animacoes_reduzidas();
  float placa = t2Seg.ativo ? t2Seg.atual : (float)hubSub;
  float alfa = 1 - t2_alfa();
  t2De = hubSub;
  hubSub = destino;
  t2Descer = 0;
  t2Idade = 0;
  t2Seg.atual = (float)t2De;
  f07_seg_ir(&t2Seg, (float)destino, red);
  t2Seg.atual = red ? destino : placa;
  t2Seg.ms = ABRIR_MS * f07_curva_expo_inv(fabsf(placa - t2De));
  t2FadeMs = red ? F07_REDUZIDO_MS * alfa
                 : alfa > 0 ? F07_REDUZIDO_MS / 2 + ABRIR_MS / 2 * alfa : 0;
}

static void t2_entrar(void) {
  t2Descer = 0;
  foco = hubSub == HUB_JORNADAS ? inicial_jornada() : inicial_conquistas();
  garantir_visivel();
  guardar_foco();
}

static void t2_passo(float dt) {
  if (!t2Seg.ativo) return;
  float ms = f07_dt(dt) * 1000;
  t2Idade += ms;
  t2FadeMs += ms;
  if (t2Seg.red)
    t2Seg.ativo = t2FadeMs < F07_REDUZIDO_MS;
  else {
    f07_seg_passo(&t2Seg, dt);
    if (t2FadeMs < NV_MOTION_SETTINGS_SCENE_MS) t2Seg.ativo = 1;
  }
  if (foco != T_HUB_JOR && foco != T_HUB_CONQ) t2Descer = 0;
  if (t2Descer && (!t2Seg.ativo || t2Idade >= ABRIR_MS / 2)) t2_entrar();
}

static void mover(int dx, int dy) {
  if (t2Seg.ativo && (foco == T_HUB_JOR || foco == T_HUB_CONQ)) {
    if (dy > 0) {
      if (t2Idade < ABRIR_MS / 2) t2Descer = 1;
      else t2_entrar();
      return;
    }
    if (dx || dy) t2Descer = 0;
  }
  if (view == V_BUSCA) {
    mover_busca(dx, dy);
    return;
  }
  if (view == V_DET) return;
  if (view == V_HUB && !modalNova && ((foco == T_HUB_JOR && dx > 0) || (foco == T_HUB_CONQ && dx < 0))) {
    foco = dx > 0 ? T_HUB_CONQ : T_HUB_JOR;
    ok();
    return;
  }

  if (view == V_HUB && hubSub == HUB_JORNADAS && modalNova) {
    int nt = caca_n_trilhas();
    if (dy != 0 && foco >= B_MOD_ITEM0 && foco < B_MOD_ITEM0 + MODAL_LINHAS) {
      int rel = foco - B_MOD_ITEM0;
      int absIdx = modalOff + rel + dy;
      if (absIdx < 0 || absIdx >= nt) {
        mover_geo(dx, dy);
        return;
      }
      if (absIdx < modalOff)
        modalOff = absIdx;
      else if (absIdx >= modalOff + MODAL_LINHAS)
        modalOff = absIdx - MODAL_LINHAS + 1;
      foco = B_MOD_ITEM0 + (absIdx - modalOff);
      return;
    }
    mover_geo(dx, dy);
    return;
  }

  if (view == V_JDET && foco == B_DET_VER && dx < 0 && jdetNMap) {
    foco = B_FILME0 + (jdetProxMapIdx >= 0 ? jdetProxMapIdx : 0);
    garantir_rail_card_visivel(foco - B_FILME0);
    return;
  }
  if (view == V_JDET && foco >= B_FILME0 && dx != 0) {
    int cur = foco - B_FILME0;
    int nxt = cur + dx;
    if (nxt >= 0 && nxt < jdetNMap) {
      foco = B_FILME0 + nxt;
      garantir_rail_card_visivel(nxt);
      if (ajustes_animacoes_reduzidas()) jdetScrollX = jdetScrollAlvo;
    } else if (dx > 0 && tem_proximo())
      foco = B_DET_VER;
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
    if (dx) return;
    if (dy > 0) {
      ni = i + colunas;
      if (ni >= nvis) {
        if (lin < (nvis - 1) / colunas)
          ni = nvis - 1;
        else
          return;
      }
      foco = C_CARD0 + ni;
      garantir_visivel();
      return;
    }
    if (dy < 0 && lin > 0) {
      foco = C_CARD0 + i - colunas;
      garantir_visivel();
      return;
    }
  }
  mover_geo(dx, dy);
  garantir_visivel();
}

// A seta que nao muda nada encontra a ponta: o item em foco cede e volta.
static void mover_ou_ceder(int dx, int dy) {
  int f = foco, v = view, s = hubSub, m = modalOff, d = t2Descer;
  mover(dx, dy);
  if (f != foco || v != view || s != hubSub || m != modalOff || d != t2Descer) return;
  anim_borda_bater(dx ? &cqBordaX : &cqBordaY, (float)(dx ? dx : dy));
}

// T3 nasce apenas do cartao ou heroi visivel. Atalhos externos e a lista
// de familias nao tem um elemento compartilhado para transportar.
static GfxRect t3_cartao(GfxRect r) {
  return (GfxRect){r.x + NV_SP_BLOCKS, r.y + NV_SP_BLOCKS, 112, 112};
}

static void t3_abrir(int detalhe) {
  if (t3.detalhe != detalhe || t3.alvo != foco) {
    memset(&t3, 0, sizeof t3);
    detMs = detP = 0;
    t3.capturar = 1;
  }
  t3.detalhe = detalhe;
  t3.alvo = foco;
  t3.origem = detalhe == V_JDET ? heroiJ : r_card(foco - C_CARD0);
  detVista = detalhe;
  detOrigem = V_HUB;
  detOrigemSub = hubSub;
  t3.fila = 0;
  // P5: um segundo OK nao aciona o destino, mesmo se o fade reduzido
  // terminar antes da janela de protecao de 300 ms.
  t3.bloqueioOK = 300.0f;
  f07_morph_abrir(&t3.movimento, ajustes_animacoes_reduzidas());
}

static void abrir_detalhe(int idx) {
  detIdx = idx;
  snprintf(chaveDetalhe, sizeof chaveDetalhe, "%s", st.e[idx].chave);
  view = V_DET;
  foco = tem_trilha() ? B_DET_TRILHA : B_FECHAR;
}

static void abrir_detalhe_jornada(int idx) {
  int cn = caca_n();
  if (idx < 0 || idx >= cn) return;
  origemJornada = view == V_BUSCA ? B_JOR_CACAR : foco;
  snprintf(chaveOrigem, sizeof chaveOrigem, "%s", chaveJornada);
  jorIdx = idx;
  jdetSoFalta = 0;
  view = V_JDET;
  reconstruir_rail_jdet(1);
  foco = jdetNMap ? B_FILME0 + (jdetProxMapIdx >= 0 ? jdetProxMapIdx : jdetNMap - 1) : B_SW_HOME;
}

static void iniciar_sugestao(int k) {
  if (k < 0 || k >= nSug) return;
  const CqSugestao *s = &sugs[k];
  int novo = caca_criar(s->tipo, s->alvo, s->lista, s->nome, "");
  if (novo >= 0) {
    jorIdx = novo;
    hubSub = HUB_JORNADAS;
    cqd_atualizar_local();
    carregar_emblemas();
    carregar_sugestoes();
    jorRevUlt = caca_revisao();
    foco = B_JOR_DET;
  }
}

static void iniciar_trilha_modal(int absIdx) {
  CacaTrilha ct;
  if (!caca_trilha(absIdx, &ct)) return;
  int novo = caca_criar(ct.tipo, ct.alvo, ct.lista, ct.nome, ct.foto);
  modalNova = 0;
  f07_folha_ir(&t1Nova, 0, ajustes_animacoes_reduzidas());
  if (novo >= 0) {
    t1Contexto = 0; // o heroi de origem mudou
    jorIdx = novo;
    hubSub = HUB_JORNADAS;
    cqd_atualizar_local();
    carregar_emblemas();
    carregar_sugestoes();
    jorRevUlt = caca_revisao();
    foco = inicial_jornada();
  } else {
    foco = modalAntFoco ? modalAntFoco : B_JOR_NOVA;
  }
}

// T7. Uma unica pagina viva. view, foco e os alvos continuam pertencendo
// a origem ate M, inclusive se Back interromper a saida.
static T7Pose t7_pose(void) {
  if (!t7Dip.ativo) return (T7Pose){1, 0};
  float lado = t7Dip.red ? 0 : (view == V_BUSCA ? NV_MOTION_SIDE_DX : -NV_MOTION_SIDE_DX);
  if (t7Revertendo) {
    float v = f07_curva_rev(f07_jan(t7Dip.ms, 0, t7Dip.fim));
    return (T7Pose){t7Inicio.alfa + (1 - t7Inicio.alfa) * v, t7Inicio.x * (1 - v)};
  }
  if (!t7Dip.passou) {
    float v = f07_dip_alfa_sai(&t7Dip);
    return (T7Pose){t7Inicio.alfa * v, t7Inicio.x * v + lado * (1 - v)};
  }
  float u = f07_dip_prog_ent(&t7Dip);
  float alfa = t7Dip.red ? u : f07_curva_B(f07_jan(t7Dip.ms - t7Dip.m, 0, NV_MOTION_FADE_REDUCED_MS));
  return (T7Pose){alfa, lado * (1 - f07_curva_expo(u))};
}

static void t7_transferir(void) {
  invalidar_alvos();
  if (view == V_HUB) {
    view = V_BUSCA;
    escolhida.tmdb = 0;
    foco = ultimaTecla = B_TECLA0;
    digitar(NULL, LIMPAR);
  } else {
    view = V_HUB;
    foco = B_JOR_CACAR;
  }
  guardar_foco();
}

static void t7_iniciar(void) {
  // Depois de M, o tempo de saida e proporcional ao alfa ja visivel.
  t7Inicio = t7_pose();
  t7Fila = 0;
  t7Revertendo = 0;
  f07_dip_iniciar(&t7Dip, NV_MOTION_FADE_REDUCED_MS, ABRIR_MS, ajustes_animacoes_reduzidas());
  t7Dip.fim -= t7Dip.m * (1 - t7Inicio.alfa);
  t7Dip.m *= t7Inicio.alfa;
  if (view == V_BUSCA) spotpessoa_pedir("", SDL_GetTicks());
  if (f07_dip_passo(&t7Dip, 0)) t7_transferir();
}

static void t7_reverter(void) {
  if (t7Revertendo) return;
  t7Inicio = t7_pose();
  t7Fila = 0;
  t7Revertendo = 1;
  t7Dip.fim = t7Dip.ms;
  t7Dip.ms = 0;
  t7Dip.ativo = t7Dip.fim > 0;
  if (view == V_BUSCA) spotpessoa_pedir(consulta, SDL_GetTicks());
}

static void voltar(void) {
  if (view == V_BUSCA) {
    if (escolhida.tmdb) {
      foco = ultimaTecla;
      for (int i = 0; i < nPessoas; i++)
        if (resultados[i].tmdb == escolhida.tmdb) foco = B_PESSOA0 + i;
      escolhida.tmdb = 0;
      cheia = 0;
      return;
    }
    t7_iniciar();
    return;
  }
  if (t3.detalhe && view == t3.detalhe) {
    t3.fila = 0;
    t3.bloqueioOK = 0;
    f07_morph_fechar(&t3.movimento, ajustes_animacoes_reduzidas());
  }
  if (view == V_DET) {
    int i;
    view = V_HUB;
    hubSub = HUB_CONQUISTAS;
    filtrar();
    foco = T_ABA0 + aba;
    for (i = 0; i < nvis; i++)
      if (!strcmp(st.e[vis[i]].chave, chaveDetalhe)) {
        foco = C_CARD0 + i;
        garantir_visivel();
      }
  } else if (view == V_JDET) {
    if (origemJornada == B_DET_TRILHA && detIdx >= 0 && detIdx < st.n) {
      abrir_detalhe(detIdx);
      return;
    }
    view = V_HUB;
    if (origemJornada == B_RETOMAR) {
      hubSub = HUB_CONQUISTAS;
      foco = nvis && retomar_ligado() ? B_RETOMAR : inicial_conquistas();
      return;
    }
    hubSub = HUB_JORNADAS;
    carregar_sugestoes();
    foco = origemJornada == B_JOR_CACAR || !caca_n() ? B_JOR_CACAR : B_JOR_DET;
  } else if (view == V_HUB && hubSub == HUB_JORNADAS && modalNova) {
    modalNova = 0;
    f07_folha_ir(&t1Nova, 0, ajustes_animacoes_reduzidas());
    foco = modalAntFoco ? modalAntFoco : B_JOR_NOVA;
  } else if (view == V_FAM) {
    view = V_HUB;
    hubSub = HUB_CONQUISTAS;
    foco = B_FAMS;
  } else if (famF >= 0) {
    famAnt = famF;
    famF = -1;
    aba = A_TODAS;
    topo = 0;
    filtrar();
    view = V_FAM;
    foco = F_CARD0 + famAnt;
  } else {
    aberto = 0;
  }
}

static int t3_invisivel(void) {
  return t3.movimento.dir > 0 && !t3.movimento.red && t3.movimento.s <= F07_REDUZIDO_MS;
}

static int t3_descarta_ok(void) {
  return t3.detalhe && view == t3.detalhe && t3.bloqueioOK > 0;
}

static void ok(void) {
  if (t3_descarta_ok()) return;
  invalidar_alvos();
  if (view == V_BUSCA) {
    if (escolhida.tmdb) {
      int tipo = foco == B_PAPEL_DIR ? CACA_DIRECAO : CACA_ATUACAO;
      int novo = caca_criar(tipo, escolhida.tmdb, "", escolhida.nome, escolhida.foto);
      if (novo < 0) {
        cheia = 1;
        return;
      }
      escolhida.tmdb = 0;
      spotpessoa_pedir("", SDL_GetTicks());
      abrir_detalhe_jornada(novo);
    } else if (foco >= B_PESSOA0 && foco < B_PESSOA0 + nPessoas) {
      escolhida = resultados[foco - B_PESSOA0];
      // caca_criar reencontra uma jornada existente pela chave de papel e pessoa.
      foco = B_PAPEL_DIR;
    } else if (foco >= B_TECLA0 && foco < B_TECLA0 + N_TECLAS) {
      int i = foco - B_TECLA0;
      char letra[2] = {i < ESPACO ? letras[i] : ' ', 0};
      digitar(letra, i);
    }
    return;
  }
  if (foco == B_DET_TRILHA && view == V_DET) {
    const char *ch = (detIdx >= 0 && detIdx < st.n) ? st.e[detIdx].chave : "";
    int cidx = caca_por_chave(ch);
    if (cidx >= 0) {
      abrir_detalhe_jornada(cidx);
      return;
    }
    conquistas_abrir_trilha(ch);
    return;
  }
  if (view == V_DET) {
    voltar();
    return;
  }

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
    if (foco == B_SW_HOME) {
      caca_alternar(jorIdx, CACA_F_FILEIRA);
      return;
    }
    if (foco == B_SW_COL) {
      caca_alternar(jorIdx, CACA_F_COLECAO);
      return;
    }
    if (foco == B_SW_DOC) {
      caca_alternar_escopo(jorIdx, CACA_ESC_DOC);
      reconstruir_rail_jdet(1);
      return;
    }
    if (foco == B_SW_CURTA) {
      caca_alternar_escopo(jorIdx, CACA_ESC_CURTA);
      reconstruir_rail_jdet(1);
      return;
    }
    if (foco == B_SW_AMIGOS) {
      caca_alternar(jorIdx, CACA_F_PRIVADA);
      return;
    }
    if (foco == B_SW_PARAR) {
      caca_parar(jorIdx);
      cqd_atualizar_local();
      carregar_emblemas();
      carregar_sugestoes();
      if (jorIdx >= caca_n()) jorIdx = caca_n() > 0 ? caca_n() - 1 : 0;
      view = V_HUB;
      hubSub = HUB_JORNADAS;
      foco = inicial_jornada();
      return;
    }
    if (foco == B_FIL_ORDEM) {
      jdetSoFalta = 0;
      reconstruir_rail_jdet(1);
      return;
    }
    if (foco == B_FIL_FALTA) {
      jdetSoFalta = 1;
      reconstruir_rail_jdet(1);
      return;
    }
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
    if (foco == B_FECHAR)
      voltar();
    else if (foco >= B_MOD_ITEM0 && foco < B_MOD_ITEM0 + MODAL_LINHAS)
      iniciar_trilha_modal(modalOff + (foco - B_MOD_ITEM0));
    return;
  }

  if (foco == T_HUB_JOR) {
    t2_ir(HUB_JORNADAS);
    famF = -1;
    if (jorIdx >= caca_n()) jorIdx = caca_n() > 0 ? caca_n() - 1 : 0;
    return;
  }
  if (foco == T_HUB_CONQ) {
    t2_ir(HUB_CONQUISTAS);
    filtrar();
    return;
  }

  if (view == V_HUB && hubSub == HUB_JORNADAS) {
    int cn = caca_n();
    if (foco == B_JOR_ANT || foco == B_JOR_PROX) {
      int idx = jorIdx + (foco == B_JOR_ANT ? -1 : 1);
      if (idx >= 0 && idx < cn) jorIdx = idx;
      if (jorIdx == 0)
        foco = B_JOR_PROX;
      else if (jorIdx == cn - 1)
        foco = B_JOR_ANT;
      return;
    }
    if (foco == B_JOR_CACAR) {
      t7_iniciar();
      return;
    }
    if (foco == B_JOR_NOVA) {
      int nt = caca_n_trilhas();
      if (!nt) return;
      modalAntFoco = B_JOR_NOVA;
      modalNova = 1;
      f07_folha_ir(&t1Nova, 1, ajustes_animacoes_reduzidas());
      modalOff = 0;
      foco = B_MOD_ITEM0;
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
    if (foco == B_JOR_HOME && cn > 0) {
      caca_alternar(jorIdx, CACA_F_FILEIRA);
      return;
    }
    if (foco == B_JOR_DET && cn > 0) {
      t3_abrir(V_JDET);
      abrir_detalhe_jornada(jorIdx);
      return;
    }
    if (foco >= B_SUG0 && foco < B_SUG0 + nSug) {
      iniciar_sugestao(foco - B_SUG0);
      return;
    }
    return;
  }

  if (foco == B_FAMS) {
    view = V_FAM;
    foco = F_CARD0;
    return;
  }
  if (foco == B_ORDEM) {
    ordem = !ordem;
    topo = 0;
    filtrar();
    return;
  }
  if (foco == B_RETOMAR) {
    int c = cand_retomar();
    if (c >= 0 && retomar_ligado()) {
      int ci = caca_por_chave(st.e[c].chave);
      if (ci >= 0)
        abrir_detalhe_jornada(ci);
      else
        conquistas_abrir_trilha(st.e[c].chave);
    }
    return;
  }
  if (foco >= T_ABA0 && foco < T_ABA0 + A_N) {
    aba = foco - T_ABA0;
    topo = 0;
    filtrar();
    return;
  }
  if (foco >= F_CARD0 && foco < F_CARD0 + CQ_FAM_N) {
    if (!ajustes_conquistas()) {
      voltar();
      return;
    }
    famF = foco - F_CARD0;
    aba = A_TODAS;
    topo = 0;
    view = V_HUB;
    hubSub = HUB_CONQUISTAS;
    filtrar();
    foco = nvis ? C_CARD0 : T_ABA0;
    return;
  }
  if (foco >= C_CARD0 && foco < C_CARD0 + CQ_MAX) {
    filtrar();
    if (foco - C_CARD0 < nvis) {
      t3_abrir(V_DET);
      abrir_detalhe(vis[foco - C_CARD0]);
    }
  }
}

void conquistas_abrir(void) {
  if (aberto && view == V_BUSCA) spotpessoa_pedir("", SDL_GetTicks());
  t7Dip.ativo = 0;
  t7Fila = 0;
  cqd_sincronizar_servidor();
  cqd_atualizar_local();
  carregar_emblemas();
  invalidar_alvos();
  aberto = 1;
  detP = detMs = 0;
  memset(&t3, 0, sizeof t3);
  hubPrev = viewPrev = -1;
  view = V_HUB;
  aba = A_TODAS;
  ordem = 0;
  famF = -1;
  topo = 0;
  detIdx = 0;
  modalNova = modalOff = 0;
  t1Nova = (F07Folha){0};
  t1Blur = 0;
  t2Seg = (F07Seg){.atual = (float)hubSub};
  t2Descer = 0;
  backPressionado = backVisto = 0;
  carregar_sugestoes();
  jorRevUlt = caca_revisao();
  jorIdx = chaveJornada[0] ? caca_por_chave(chaveJornada) : 0;
  if (jorIdx < 0 || jorIdx >= caca_n()) jorIdx = 0;
  filtrar();
  foco = hubSub == HUB_JORNADAS ? inicial_jornada() : inicial_conquistas();
  guardar_foco();
}

void conquistas_abrir_do_perfil(void) {
  int p = perfis_ativo();
  if (hubPerfilUlt != p) {
    hubPerfilUlt = p;
    hubSub = HUB_JORNADAS;
  }
  conquistas_abrir();
}

int conquistas_segmento(void) { return hubSub; }

void conquistas_abrir_jornadas(int focoCaca) {
  hubPerfilUlt = perfis_ativo();
  hubSub = HUB_JORNADAS;
  conquistas_abrir();
  if (focoCaca >= 0 && focoCaca < caca_n()) {
    foco = B_JOR_DET;
    abrir_detalhe_jornada(focoCaca);
    guardar_foco();
  }
}

void conquistas_ocultar(void) {
  if (aberto && view == V_BUSCA) spotpessoa_pedir("", SDL_GetTicks());
  t7Dip.ativo = 0;
  t7Fila = 0;
  invalidar_alvos();
  aberto = 0;
  entrada = 0;
  modalNova = 0;
  t1Nova = (F07Folha){0};
}

void conquistas_abrir_grade(void) {
  hubSub = HUB_CONQUISTAS;
  conquistas_abrir();
}

void conquistas_abrir_emblema(const char *chave) {
  conquistas_abrir_grade();
  const CqEntrada *e = cqregra_buscar(&st, chave);
  if (!e) {
    const CqTrilha *tr = cqd_trilha_buscar(chave);
    if (!tr) return;
    cqregra_registrar(&st, chave, CQ_FAM_PREMIO, tr->nome, 0, 0, tr->n, 0);
    e = cqregra_buscar(&st, chave);
  }
  if (e) abrir_detalhe((int)(e - st.e));
  guardar_foco();
}

static int eh_voltar(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
         e->key.keysym.scancode == NV_SCANCODE_BACK;
}

static void conquistas_evento_(const SDL_Event *e) {
  Uint32 agora = SDL_GetTicks();
  if (!aberto) {
    backPressionado = backVisto = 0;
    return;
  }
  if (e->type == SDL_KEYUP && eh_voltar(e)) {
    if (backPressionado) backPressionado = 0;
    return;
  }
  if (f07_dip_origem_ativa(&t7Dip)) {
    if (e->type != SDL_KEYDOWN) return;
    SDL_Keycode k = e->key.keysym.sym;
    if (eh_voltar(e)) {
      if (!e->key.repeat && !backPressionado) {
        backPressionado = backVisto = 1;
        backUltimo = agora;
        t7_reverter();
      }
    } else if (!t7Revertendo &&
               (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN ||
                (!e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT)))) {
      t7Fila = k; // So a ultima direcao ou OK vai ao destino, em M+1 quadro.
    }
    return;
  }
  if (conquistas_editando_pessoa() && e->type == SDL_TEXTINPUT) {
    digitar(e->text.text, -1);
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  // No Linux, main.c converte Backspace em AC_BACK mas conserva a tecla fisica.
  if (conquistas_editando_pessoa() && consulta[0] && e->key.keysym.scancode != NV_SCANCODE_BACK &&
      (e->key.keysym.sym == SDLK_BACKSPACE || e->key.keysym.sym == SDLK_DELETE ||
       (e->key.keysym.sym == SDLK_AC_BACK && e->key.keysym.scancode == SDL_SCANCODE_BACKSPACE))) {
    digitar(NULL, APAGAR);
    return;
  }
  if (eh_voltar(e)) {
    if (e->key.repeat) return;
    if (!backVisto)
      backVisto = 1;
    else if (agora - backUltimo < BACK_DEBOUNCE_MS)
      return;
    backPressionado = 1;
    backUltimo = agora;
    voltar();
    return;
  }
  SDL_Keycode k = e->key.keysym.sym;
  if (t3_invisivel() && (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN)) {
    t3.fila = k;
    return;
  }
  if (k == SDLK_LEFT)
    mover_ou_ceder(-1, 0);
  else if (k == SDLK_RIGHT)
    mover_ou_ceder(1, 0);
  else if (k == SDLK_UP)
    mover_ou_ceder(0, -1);
  else if (k == SDLK_DOWN)
    mover_ou_ceder(0, 1);
  else if (k == SDLK_TAB) {
    if (view == V_HUB && !modalNova) {
      foco = hubSub == HUB_JORNADAS ? T_HUB_CONQ : T_HUB_JOR;
      ok();
      foco = hubSub == HUB_JORNADAS ? inicial_jornada() : inicial_conquistas();
      garantir_visivel();
    }
  } else if (!e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT))
    ok();
}

// Reaplica a identidade salva antes de a fila de rede substituir os dados.
static void atualizar_dados(void) {
  // Uma resposta tardia nao substitui a pessoa ainda visivel durante o Back.
  if (view == V_BUSCA && !f07_dip_origem_ativa(&t7Dip) && gerBusca != spotpessoa_geracao()) {
    atualizar_pessoas();
    guardar_foco();
  }
  if (jorRevUlt == caca_revisao()) {
    if (view == V_HUB && hubSub == HUB_JORNADAS && revisaoPrevias != cat_revisao_itens() &&
        SDL_GetTicks() - ultimaPrevia >= 500)
      atualizar_previas();
    return;
  }
  invalidar_alvos();
  jorRevUlt = caca_revisao();
  int idx = caca_por_chave(chaveJornada);
  jorIdx = idx >= 0 ? idx : 0;
  cqd_atualizar_local();
  carregar_emblemas();
  carregar_sugestoes();
  filtrar();
  if (chaveDetalhe[0]) {
    const CqEntrada *e = cqregra_buscar(&st, chaveDetalhe);
    detIdx = e ? (int)(e - st.e) : -1;
  }
  if (view == V_DET) {
    if (detIdx < 0)
      voltar();
    else
      foco = tem_trilha() ? B_DET_TRILHA : B_FECHAR;
  } else if (view == V_JDET) {
    if (idx < 0)
      voltar();
    else {
      reconstruir_rail_jdet(0);
      if (foco >= B_FILME0) {
        foco = recuperar(B_FILME0, jdetNMap, jdetNMap ? B_FILME0 : B_SW_HOME);
        if (foco >= B_FILME0) garantir_rail_card_visivel(foco - B_FILME0);
      } else if (foco == B_DET_VER && !tem_proximo())
        foco = B_SW_HOME;
    }
  } else if (modalNova) {
    int nt = caca_n_trilhas();
    int pos = 0;
    for (int i = 0; i < nt; i++) {
      char key[128];
      chave_trilha(i, key, sizeof key);
      if (!strcmp(key, chaveFoco)) {
        pos = i;
        break;
      }
    }
    if (!nt)
      voltar();
    else if (foco != B_FECHAR) {
      if (pos < modalOff) modalOff = pos;
      if (pos >= modalOff + MODAL_LINHAS) modalOff = pos - MODAL_LINHAS + 1;
      foco = B_MOD_ITEM0 + pos - modalOff;
    }
  } else if (view == V_HUB) {
    if (foco >= C_CARD0)
      foco = recuperar(C_CARD0, nvis, inicial_conquistas());
    else if (foco >= B_SUG0 && foco < B_SUG0 + 3)
      foco = recuperar(B_SUG0, nSug, inicial_jornada());
    else if (foco == B_RETOMAR && (!nvis || !retomar_ligado()))
      foco = inicial_conquistas();
    else if (foco == B_JOR_VER && (idx < 0 || !tem_proximo()))
      foco = inicial_jornada();
    else if ((foco == B_JOR_DET || foco == B_JOR_HOME) && idx < 0)
      foco = inicial_jornada();
    else if ((foco == B_JOR_ANT && !jorIdx) || (foco == B_JOR_PROX && jorIdx + 1 >= caca_n()))
      foco = inicial_jornada();
    garantir_visivel();
  }
  guardar_foco();
}

void conquistas_evento(const SDL_Event *e) {
  if (!aberto || jornada_sob_pergunta()) return;
  atualizar_dados();
  if (e->type == SDL_KEYDOWN) invalidar_alvos();
  conquistas_evento_(e);
  guardar_foco();
}

static void t7_passo(float dt) {
  // No reduzido um quadro lento pode cruzar M e o fim ao mesmo tempo.
  // Nesse caso a fila ainda pertence ao proximo quadro, mesmo em repouso.
  if (!t7Dip.ativo && !t7Fila) return;
  int avancou = dt > 0;
  // Evita adiar a transferencia um quadro por arredondamento de dt em float
  // (por exemplo, 103,3 ms + 16,7 ms pode ficar um ULP aquem de 120 ms).
  float limite = t7Dip.passou || t7Revertendo ? t7Dip.fim : t7Dip.m;
  float proximo = t7Dip.ms + f07_dt(dt) * 1000;
  if (proximo < limite && limite - proximo <= 2 * FLT_EPSILON * limite) {
    t7Dip.ms = limite;
    dt = 0;
  }
  if (t7Revertendo) {
    t7Dip.ms = fminf(t7Dip.fim, t7Dip.ms + f07_dt(dt) * 1000);
    if (t7Dip.ms >= t7Dip.fim) t7Dip.ativo = 0;
    return;
  }
  if (f07_dip_passo(&t7Dip, dt)) {
    t7_transferir();
  } else if (t7Dip.passou && t7Fila && avancou) {
    SDL_Event ev = {.type = SDL_KEYDOWN};
    ev.key.keysym.sym = t7Fila;
    t7Fila = 0;
    conquistas_evento(&ev);
  }
}

static void pt_foco(int id, int revisao) {
  if (!aberto || jornada_sob_pergunta() || t3_invisivel()) return;
  atualizar_dados();
  if (revisao != versaoAlvos) return;
  foco = id;
  guardar_foco();
}

static void pt_ativar(int id, int revisao) {
  if (!aberto || jornada_sob_pergunta() || t3_descarta_ok()) return;
  atualizar_dados();
  if (revisao != versaoAlvos) return;
  foco = id;
  ok();
  guardar_foco();
}

static float canal(Tinta t, int shift) {
  return ((t >> shift) & 255) / 255.0f;
}

static void cor(GfxRect r, float raio, Tinta t, float a) {
  gfx_cor(r, raio / fminf(r.w, r.h), canal(t, 24), canal(t, 16), canal(t, 8), canal(t, 0) * a);
}

// A linha e branca e a cor entra no desenho: a tinta do foco anda sem rasterizar.
static void texto_tom(TxtLinha l, float x, float y, Tinta t, float a) {
  float escala = gfx_escala_txt();
  l.w /= escala; l.h /= escala;
  TXT_INI();
  txt_desenhar_tom(l, x / escala, y / escala, canal(t, 24), canal(t, 16), canal(t, 8), a * canal(t, 0));
  TXT_FIM();
}

static void texto(TxtEstilo est, const char *s, float x, float y, float w, Tinta t, float a) {
  texto_tom(t21_texto_linha(est, s, 255, 255, 255, 255, w), x, y, t, a);
}

static void centro(TxtEstilo est, const char *s, GfxRect r, Tinta t, float a) {
  TxtLinha l = t21_texto_linha(est, s, 255, 255, 255, 255, r.w - 12);
  texto_tom(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, t, a);
}

static void corpo(const char *s, float x, float y, float w, float a) {
  float escala = gfx_escala_txt();
  TXT_INI();
  txt_bloco_corta(PAPEL(BODY), s, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, x / escala, y / escala, w / escala, 30,
                  a * .88f, 4);
  TXT_FIM();
}

// A camada do alvo acompanha o deslocamento, mas nao o alfa da pagina.
static float alfa_alvo(int id, float pagina) {
  return foco == id && (t7Dip.ativo || (t3.movimento.dir && t3.movimento.red)) ? 1 : pagina;
}

static void linha_acesa(GfxRect r, float f, float a);
static void linha_foco(GfxRect r, int id, float a) { linha_acesa(r, qf(id), a); }
static void linha_acesa(GfxRect r, float f, float a) {
  if (f <= 0) return;
  cor(r, 24, ajustes_vidro() ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS, f * a);
  if (ajustes_vidro()) gfx_anel(r, 24.0f / fminf(r.w, r.h), 1.0f, 1, 1, 1, 0.14f * f * a);
}

static Tinta tinta_entre(Tinta de, Tinta ate, float f) {
  Tinta r = 0;
  for (int k = 0; k < 32; k += 8)
    r |= (Tinta)(anim_mistura((float)((de >> k) & 255), (float)((ate >> k) & 255), f) + .5f) << k;
  return r;
}
static Tinta tinta_foco(void) {
  float rr, gg, bb;
  return ajustes_acento_tinta(&rr, &gg, &bb) < .5f ? NV_C_GLASS_TINTA : NV_C_ACCENT_INK;
}

static Tinta capsula(GfxRect r, int id, int sel, float a) {
  float f = qf(id), rr, gg, bb;
  int vidro = ajustes_vidro();
  if (id >= B_SW_HOME && id <= B_SW_AMIGOS && f > 0) {
    cor(r, r.h / 2, vidro ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a * (1 - f));
    cor(r, r.h / 2, vidro ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS, a * f);
    return PRI;
  }
  Tinta repouso = id == B_SW_PARAR ? NV_C_STATUS_RED : !sel && (id == B_FIL_FALTA || id == B_FIL_ORDEM) ? SEC : PRI;
  if (sel && id != T_HUB_JOR && id != T_HUB_CONQ)
    cor(r, r.h / 2, vidro ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
  else if (id == B_SW_PARAR)
    cor(r, r.h / 2, NV_C_STATUS_RED_TINT, a);
  else if (id >= B_TECLA0 && id < B_TECLA0 + N_TECLAS)
    cor(r, r.h / 2, vidro ? NV_C_GLASS_KEY : NV_C_SOLID_KEY, a);
  else if (id != T_HUB_JOR && id != T_HUB_CONQ && id != B_FIL_FALTA && id != B_FIL_ORDEM &&
           !(id >= T_ABA0 && id < T_ABA0 + A_N)) {
    cor(r, r.h / 2, vidro ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);   // sem contorno (regra de foco unica)
  }
  if (f <= 0) return repouso;
  ajustes_acento_tinta(&rr, &gg, &bb);
  gfx_cor(r, T21_R_PILL, rr, gg, bb, f * a);
  return tinta_entre(repouso, tinta_foco(), f);
}

static void foto(GfxRect r, const char *url, float raio, float a) {
  GLuint t = url && *url ? tex_obter_larg(url, r.w) : 0;
  float k = arte_chega(url, t != 0, SDL_GetTicks());
  if (k < 1) {
    cor(r, raio, NV_C_SOLID_INFO, a);
    gfx_luz_canto(r, raio / fminf(r.w, r.h), r.w / 2, 0, r.h, 1, 1, 1, .12f * a);
  }
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    GfxModo modo = raio * 2 == r.h && r.h == r.w ? GFX_AVATAR : GFX_ARTE_M6;
    gfx_rect(r, t, modo, 0, 0, 0, raio / r.h, 1, 1, 1, a * k);
    gfx_tex_aspect_atual = 0;
  }
}
static char dirArteCq[256];
void conquistas_arte_dir(const char *d) {
  snprintf(dirArteCq, sizeof dirArteCq, "%s", d && d[0] ? d : ".");
}

#include "cristal.inc"

static void emblema(float x, float y, float lado, const CqEntrada *e, float a) {
  cristal_desenhar(x, y, lado, e->familia, e->nivel, CR_METAL_NIVEL, a);
}

static void relogio(float direita, float y, int aviso, float a) {
  if (!ajustes_relogio_ligado()) return;
  char hora[32];
  plrilha_hora_atual(hora, sizeof hora);
  float w = rel_largura(hora);
  if (!aviso)
    cor((GfxRect){direita - w, y, w, REL_H}, REL_H / 2, ajustes_vidro() ? NV_C_GLASS_ISLAND : NV_C_GLASS_SOLID, a);
  rel_desenhar(direita - REL_PAD, y + REL_H / 2, hora, a);
}

static void regua(float x, float y, int nivel, float a) {
  cor((GfxRect){x + 8, y + 6, 744, 3}, 1, NV_C_GLASS_SEG_ON, a);
  // No primeiro passo o trilho já indica progresso até a metade da jornada.
  if (nivel > 0) {
    float feito = nivel == 1 ? 112 : (nivel - 1) * 186;
    cor((GfxRect){x + 8, y + 6, feito, 3}, 1, PRI, a);
  }
  for (int i = 0; i < CQ_NIVEIS; i++) {
    float cx = x + 8 + i * 186;
    cor((GfxRect){cx - 7, y, 14, 14}, 7, i < nivel ? PRI : NV_C_SOLID_SEG_ON, a);
    const char *s = i18n(PASSOS_REGUA[i]);
    float tx = fminf(x + 760 - largura(PAPEL(CAPTION), s), fmaxf(x, cx - 32));
    texto(PAPEL(CAPTION), s, tx, y + 26, 156, i < nivel ? PRI : SEC, a);
  }
}

static void dados_jornada(CacaInfo *ci, CqEntrada *e) {
  caca_info(jorIdx, ci);
  caca_chave(ci->tipo, ci->alvo, ci->lista, e->chave, sizeof e->chave);
  e->familia = fam_caca(ci->tipo, e->chave);
  e->nivel = nivel_caca(ci);
}

// A trilha local traz IMDb e ano antes da carga do catalogo e da filmografia.
static void arte_filme(const CacaFilme *f, CatItem *arte) {
  int idx = f->imdb[0] ? cat_indice_por_imdb(f->imdb) : -1;
  const CatItem *c = idx >= 0 ? cat_item(idx) : NULL;
  if (c)
    *arte = *c;
  else {
    memset(arte, 0, sizeof *arte);
    snprintf(arte->imdb, sizeof arte->imdb, "%s", f->imdb);
  }
  if (f->poster[0]) snprintf(arte->poster, sizeof arte->poster, "%s", f->poster);
  arte_metahub_preencher(arte);
}

static const char *estado_lista(int estado) {
  if (estado == CACA_ERRO) return i18n("Erro");
  if (estado == CACA_CARREGANDO) return i18n("Carregando filmografia…");
  return i18n("Nenhum título neste filtro");
}

static void heroi(float a) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  CacaFilme pf = {0};
  dados_jornada(&ci, &e);
  int prox = caca_proximo_filme(jorIdx, &pf) >= 0;
  GfxRect r = heroiJ;
  if (!t3.viajando) cor(r, NV_R_CONTAINER, NV_C_GLASS_SOLID, a);
  CatItem arte;
  if (prox) arte_filme(&pf, &arte);
  if (ajustes_vidro() && !t3.viajando) {
    cor(r, NV_R_CONTAINER, NV_C_GLASS_BG, a);
    gfx_luz_canto(r, 24.0f / r.h, 820, -120, 1500, GFX_TOK_RGB(NV_C_GLASS_FG), .03f * a);
    gfx_anel(r, 24.0f / r.h, 1.0f, 1, 1, 1, .10f * a);
  }
  if (!t3.viajando) emblema(cristalHeroi.x, cristalHeroi.y, cristalHeroi.w, &e, a);
  char s[256], nv[96];
  snprintf(nv, sizeof nv, i18n("nível %d de %d"), e.nivel, CQ_NIVEIS);
  if (e.nivel >= 4)
    snprintf(s, sizeof s, "%s · %s · %s", tipo_jornada_txt(ci.tipo), nv, i18n(PASSOS_REGUA[e.nivel - 1]));
  else
    snprintf(s, sizeof s, "%s · %s", tipo_jornada_txt(ci.tipo), nv);
  texto(PAPEL(CAPTION), s, 360, 280, 820, SEC, a);
  texto(PAPEL(DISPLAY), i18n(ci.nome), 360, 306, 830, PRI, a);
  snprintf(s, sizeof s, i18n("%d de %d títulos vistos"), ci.vistos, ci.total);
  texto(PAPEL(BODY), ci.estado == CACA_CARREGANDO ? i18n("Carregando filmografia…") : s, 360, 358, 820,
        NV_C_GLASS_FG_88, a);
  regua(360, 424, e.nivel, a);
  gfx_cor((GfxRect){1222, 284, 1, 308}, 0, 1, 1, 1, .10f * a);
  if (prox) {
    texto(PAPEL(CAPTION), i18n("Próximo a ver"), 1276, 284, 492, SEC, a);
    GfxRect pr = {1276, 317, 108, 162};
    foto(pr, arte.poster, 12, a);
    if (ajustes_vidro()) gfx_anel(pr, 12.0f / pr.h, 1.0f, 1, 1, 1, .12f * a);
    texto(PAPEL(TITLE), pf.titulo, 1404, 366, 372, PRI, a);
    if (arte.meta[0])
      texto(PAPEL(CAPTION), arte.meta, 1404, 404, 368, SEC, a);
    else if (pf.data > 0) {
      snprintf(s, sizeof s, "%ld", pf.data / 10000);
      texto(PAPEL(CAPTION), s, 1404, 404, 368, SEC, a);
    }
  } else if (ci.total && ci.vistos == ci.total) {
    gfx_icone((GfxRect){1276, 348, 32, 32}, "aj_circle-check", GFX_TOK_RGB(NV_C_GREEN), a);
    texto(PAPEL(TITLE), i18n("Todos os títulos vistos"), 1276, 390, 510, PRI, a);
    if (e.nivel < CQ_NIVEIS)
      texto(PAPEL(CAPTION), i18n("Falta ver em ordem para o nível Em ordem"), 1276, 435, 500, SEC, a);
  } else
    corpo(estado_lista(ci.estado), 1276, 312, 472, a);
  if (caca_n() > 1) {
    snprintf(s, sizeof s, i18n("%d de %d"), jorIdx + 1, caca_n());
    centro(PAPEL(CAPTION), s, (GfxRect){1637, 536, 68, 56}, SEC, a);
    if (!jorIdx) {
      cor((GfxRect){1586, 536, 56, 56}, 28, NV_C_GLASS_INFO, a);
      centro(PAPEL(TITLE), "‹", (GfxRect){1586, 536, 56, 56}, SEC, .45f * a);
    }
    if (jorIdx + 1 == caca_n()) {
      cor((GfxRect){1699, 536, 56, 56}, 28, NV_C_GLASS_INFO, a);
      centro(PAPEL(TITLE), "›", (GfxRect){1699, 536, 56, 56}, SEC, .45f * a);
    }
  }
}

static void sugestao(int i, float a) {
  GfxRect r = r_sug(i);
  const CqSugestao *s = &sugs[i];
  CqEntrada e = {.familia = s->familia, .nivel = cqregra_nivel(s->vistos, s->total, 0)};
  if (e.nivel < 1) e.nivel = 1;
  snprintf(e.chave, sizeof e.chave, "%.*s", CQ_CHAVE_MAX, s->chave);
  GfxTransforma tr = cqItemIni(r, B_SUG0 + i, cq_max(r));
  linha_foco(r, B_SUG0 + i, a);
  float x = r.x + (caca_n() ? 0 : 24), y = r.y + 24;
  if (caca_n() && previas[i].foto[0]) {
    GfxRect pr = {x, y, 96, 96};
    gfx_rect((GfxRect){x - 16.0f, y - 4.0f, 128.0f, 128.0f}, 0, GFX_SOMBRA, 0.5f, 0.0f, 0.0f, 0.5f,
             0.0f, 0.0f, 0.0f, 0.67f * a);
    foto(pr, previas[i].foto, 48, a);
    gfx_luz_canto(pr, 0.5f, 48.0f, 2.0f, 22.0f, 1.0f, 1.0f, 1.0f, 0.25f * a);
    gfx_anel(pr, 0.5f, 1.5f, 1.0f, 1.0f, 1.0f, (ajustes_vidro() ? 0.18f : 0.14f) * a);
  } else if (s->tipo == CACA_SAGA) {
    e.familia = CQ_FAM_TRILHA;
    emblema(x, y, 96, &e, a);
  } else
    emblema(x, y, 96, &e, a);
  texto(caca_n() ? PAPEL(BODY_L) : PAPEL(TITLE), i18n(s->nome), x + 120, y + 20, r.w - 144, PRI, a);
  char progresso[96], sub[192];
  snprintf(progresso, sizeof progresso, i18n("%d de %d vistos"), s->vistos, s->total);
  const char *tipo = s->familia == CQ_FAM_PREMIO ? i18n("Coleção") : tipo_jornada_txt(s->tipo);
  if (s->total > 0)
    snprintf(sub, sizeof sub, "%s · %s", tipo, progresso);
  else
    snprintf(sub, sizeof sub, "%s", tipo);
  texto(PAPEL(CAPTION), sub, x + 120, y + 54, r.w - 158, SEC, a);
  if (caca_n()) { gfx_transforma_por(tr); return; }
  for (int j = 0; j < 3; j++) {
    GfxRect poster = {x + 176 * j, y + 120, 160, 240};
    if (j >= previas[i].n) {
      if (s->total > j) {
        snprintf(sub, sizeof sub, "+%d", s->total - j);
        cor(poster, 14, ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, a);
        centro(PAPEL(TITLE), sub, poster, SEC, a);
      }
      break;
    }
    foto(poster, previas[i].poster[j], 14, a);
  }
  gfx_transforma_por(tr);
}

static void jornadas(float a) {
  if (caca_n())
    heroi(a);
  else
    corpo(i18n("Escolha uma pessoa ou trilha curada para acompanhar seus filmes em ordem."), 96, 286, 960, a);
  texto(PAPEL(TITLE), i18n("Pelo seu Diário"), 96, caca_n() ? 700 : 236, 900, PRI, a);
  if (!nSug)
    corpo(i18n("Todas as trilhas sugeridas já estão em andamento."), 96, caca_n() ? 766 : 370, 1280, a);
  for (int i = 0; i < nSug; i++)
    sugestao(i, a);
  int ganhos = contar(A_GANHAS);
  if (!ganhos || !ajustes_conquistas()) return;
  texto(PAPEL(CAPTION), i18n("Últimos emblemas"), 96, 958, 150, SEC, a);
  int ultimos[3] = {-1, -1, -1};
  for (int i = 0; i < st.n; i++) {
    if (!ganha(&st.e[i])) continue;
    for (int j = 0; j < 3; j++) {
      if (ultimos[j] >= 0 && st.e[ultimos[j]].ganho >= st.e[i].ganho) continue;
      for (int k = 2; k > j; k--)
        ultimos[k] = ultimos[k - 1];
      ultimos[j] = i;
      break;
    }
  }
  float x = 220;
  for (int j = 0; j < 3 && ultimos[j] >= 0; j++, x += 72)
    emblema(x, 940, 56, &st.e[ultimos[j]], a);
  char s[96];
  snprintf(s, sizeof s, i18n("%d de %d ganhos"), ganhos, st.n);
  texto(PAPEL(CAPTION), s, x, 958, 600, SEC, a);
}

static void nova_trilha(float a) {
  int nt = caca_n_trilhas();
  t21_ilha_folha(folhaNova, T21_R_MODAL, a);
  texto(PAPEL(TITLE), i18n("Nova trilha ou coleção"), 568, 160, 620, PRI, a);
  char s[128];
  snprintf(s, sizeof s, i18n("%d de %d"), modalOff + MODAL_LINHAS < nt ? modalOff + MODAL_LINHAS : nt, nt);
  texto(PAPEL(CAPTION), s, 568, 206, 660, SEC, a);
  GfxRecorteAnt rec = gfx_recorte_dentro(folhaNova.x, 249, folhaNova.w, 94 * MODAL_LINHAS);
  for (int j = (int)modalRola; j < modalRola + MODAL_LINHAS && j < nt; j++) {
    CacaTrilha t;
    if (!caca_trilha(j, &t)) continue;
    int i = j - modalOff;
    GfxRect r = r_modal(i);
    r.y += (modalOff - modalRola) * 94;
    // A lista rola ate a linha em foco; a que sobra em cada ponta apaga no caminho.
    float ponta = anim_clamp(fminf(1.f + j - modalRola, modalRola + MODAL_LINHAS - j), 0.f, 1.f);
    int meu = modalNova && foco == B_MOD_ITEM0 + i;
    float linha = (meu ? 1 : a) * ponta;
    // Linha larga nao cresce: acende e afunda no OK. A luz e da trilha, nao da posicao.
    float aceso = foco_vivo(&modalOff, j, meu);
    GfxTransforma tm = gfx_item_ini(r, foco_vivo_escala(&modalOff, j, meu, 1.f));
    if (meu && cqBordaY.x != 0.f) gfx_transformar_sobre(0, 0, 1, 0, cqBordaY.x);
    linha_acesa(r, aceso, linha);
    CqEntrada e = {.nivel = 1};
    caca_chave(t.tipo, t.alvo, t.lista, e.chave, sizeof e.chave);
    const CqEntrada *progresso = cqregra_buscar(&st, e.chave);
    e.familia = progresso ? progresso->familia : fam_caca(t.tipo, e.chave);
    emblema(r.x + 20, r.y + 15, 64, &e, linha);
    texto(PAPEL(BODY_L), i18n(t.nome), r.x + 108, r.y + 18, 670, PRI, linha);
    const CqTrilha *tr = cqd_trilha_buscar(e.chave);
    int total = progresso && progresso->total ? progresso->total
                : tr                          ? tr->n
                : t.tipo == CACA_TOP_TMDB     ? 250
                                              : 0;
    const char *tipo = e.familia == CQ_FAM_TEMPORADA      ? i18n("Temporada")
                       : tr || e.familia == CQ_FAM_PREMIO ? i18n("Coleção")
                                                          : tipo_jornada_txt(t.tipo);
    if (total) {
      char qtd[96];
      if (progresso && progresso->vistos)
        snprintf(qtd, sizeof qtd, i18n("%d títulos · você viu %d"), total, progresso->vistos);
      else
        snprintf(qtd, sizeof qtd, i18n("%d títulos"), total);
      snprintf(s, sizeof s, "%s · %s", tipo, qtd);
    } else
      snprintf(s, sizeof s, "%s", tipo);
    texto(PAPEL(CAPTION), s, r.x + 108, r.y + 52, 650, SEC, linha);
    gfx_transforma_por(tm);
  }
  gfx_recorte_voltar(rec);
  if (nt > MODAL_LINHAS) {
    cor((GfxRect){568, 922, 784, 4}, 2, NV_C_GLASS_SEG_ON, a);
    cor((GfxRect){568 + 784.f * modalOff / nt, 922, 784.f * MODAL_LINHAS / nt, 4}, 2, SEC, a);
  }
}

static void descricao_nivel(const CqEntrada *e, char *s, size_t tam) {
  char nivel[128];
  if (e->nivel)
    snprintf(nivel, sizeof nivel, i18n("Nível %d · %s"), e->nivel, i18n(PASSOS_REGUA[e->nivel - 1]));
  else
    snprintf(nivel, sizeof nivel, "%s", i18n("A conquistar"));
  const char *familia = FAM[e->familia].nome;
  if (e->familia == CQ_FAM_PREMIO) familia = "Prêmios";
  if (e->familia == CQ_FAM_TRILHA) familia = "Trilhas";
  snprintf(s, tam, "%s · %s", i18n(familia), nivel);
}

static void conquistas_hub(float a) {
  if (!ajustes_conquistas()) {
    gfx_icone((GfxRect){96, 300, 40, 40}, "aj_eye-off", 1, 1, 1, .66f * a);
    texto(PAPEL(TITLE), i18n("Conquistas desligadas"), 96, 360, 1080, PRI, a);
    corpo(i18n("Os emblemas ficam guardados. Para vê-los de novo, ligue as conquistas em Ajustes › Conta e "
               "serviços."),
          96, 414, 900, a);
    return;
  }
  if (!nvis) {
    gfx_icone((GfxRect){938, 440, 44, 44}, "aj_star", 1, 1, 1, .66f * a);
    centro(PAPEL(TITLE), i18n("Nenhum emblema neste filtro ainda"), (GfxRect){96, 500, 1728, 44}, PRI, a);
    centro(PAPEL(BODY), i18n("Assista filmes ou comece uma jornada para desbloquear emblemas."),
           (GfxRect){96, 554, 1728, 40}, SEC, a);
    return;
  }
  char s[256];
  int c = cand_retomar();
  GfxRect ban = {96, 316, 1728, 136};
  cor(ban, 24, ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_GLASS_SOLID, a);
  if (ajustes_vidro()) gfx_anel(ban, 24.0f / ban.h, 1.0f, 1, 1, 1, .10f * a);
  if (c >= 0) {
    const CqEntrada *e = &st.e[c];
    emblema(120, 340, 88, e, a);
    CacaInfo ci;
    int idx = caca_por_chave(e->chave);
    if (idx >= 0 && caca_info(idx, &ci) && strcmp(ci.nome, e->nome))
      snprintf(s, sizeof s, "%s · %s", i18n(e->nome), i18n(ci.nome));
    else
      snprintf(s, sizeof s, "%s", i18n(e->nome));
    texto(PAPEL(BODY_L), s, 232, 341, 1190, PRI, a);
    float frac = e->total ? fminf(1, (float)e->vistos / e->total) : 0;
    GfxRect bar = {232, 381, 640, 6};
    cor(bar, 3, NV_C_GLASS_SEG_ON, a);
    if (frac > 0.0f) cor((GfxRect){bar.x, bar.y, fmaxf(bar.h, bar.w * frac), bar.h}, 3, PRI, a);
    char cont[96], nivel[96];
    snprintf(cont, sizeof cont, i18n("%d de %d vistos"), e->vistos, e->total);
    if (e->nivel)
      snprintf(nivel, sizeof nivel, i18n("Nível %d · %s"), e->nivel, i18n(PASSOS_REGUA[e->nivel - 1]));
    else
      snprintf(nivel, sizeof nivel, "%s", i18n("A conquistar"));
    snprintf(s, sizeof s, "%s · %s", nivel, cont);
    texto(PAPEL(CAPTION), s, 232, 398, 1090, SEC, a);
  } else
    corpo(i18n("Quando você começar uma jornada ou trilha, ela aparece aqui."), 136, 365, 1450, a);
  // A grade rola ate a fileira nova; a que sobra em cada ponta apaga no caminho.
  GfxRecorteAnt rec = gfx_recorte_dentro(0, 476 - NV_SP_ICON_LABEL * 2, Q_W, Q_H);
  for (int i = (int)topoRola * colunas; i < nvis && i / colunas < topoRola + linhasVis; i++) {
    const CqEntrada *e = &st.e[vis[i]];
    GfxRect r = r_card(i);
    r.y += (topo - topoRola) * 264;
    float alfa = alfa_alvo(C_CARD0 + i, a) *
                 anim_clamp(fminf(1.f + i / colunas - topoRola, topoRola + linhasVis - i / colunas), 0.f, 1.f);
    GfxTransforma tr = cqItemIni(r, C_CARD0 + i, cq_max(r));
    if (!t3.viajando || vis[i] != detIdx) {
      GfxRect cr = t3_cartao(r);
      linha_foco(r, C_CARD0 + i, alfa);
      emblema(cr.x, cr.y, cr.w, e, alfa);
    }
    texto(PAPEL(BODY_L), i18n(e->nome), r.x + 24, r.y + 148, r.w - 48, e->nivel ? PRI : SEC, alfa);
    descricao_nivel(e, s, sizeof s);
    texto(PAPEL(CAPTION), s, r.x + 24, r.y + 182, r.w - 48, SEC, alfa);
    gfx_transforma_por(tr);
  }
  gfx_recorte_voltar(rec);
}

// Identifica regras por tipo e chave persistida, inclusive quando o titulo vem da rede.
static void marcar_regras(const CqEntrada *e, int obtida[3]) {
  const char *chave = e->chave;
  switch (e->familia) {
    case CQ_FAM_TRILHA:
      obtida[0] = 1;
      if (e->nivel >= 4) {
        if (!strncmp(chave, "trakt:", 6))
          obtida[2] |= e->total >= 10;
        else
          obtida[1] = 1;
      }
      break;
    case CQ_FAM_DIRETOR: obtida[0] |= !strncmp(chave, "dir:", 4); break;
    case CQ_FAM_EXPLORADOR:
      obtida[0] |= !strcmp(chave, "trilha:decadas") || !strcmp(chave, "exp:decadas");
      obtida[1] |= !strcmp(chave, "trilha:mundo");
      obtida[2] |= !strcmp(chave, "trilha:silent");
      break;
    case CQ_FAM_PREMIO:
      obtida[0] |= !strcmp(chave, "trilha:oscar-melhor-filme");
      obtida[1] |= !strcmp(chave, "top:tmdb");
      obtida[2] |= !strcmp(chave, "trilha:oscar-filme-internacional");
      break;
    case CQ_FAM_COMUNIDADE:
      obtida[0] |= !strcmp(chave, "trilha:friends");
      obtida[1] |= !strcmp(chave, "trilha:public");
      break;
  }
}

static void todas_familias(float a) {
  texto(PAPEL(DISPLAY), i18n("Todas as famílias"), 96, 62, 1400, PRI, a);
  texto(PAPEL(CAPTION), i18n("Fora, por princípio: sequência de dias, horas assistidas, maratonas."), 96, 116,
        1550, SEC, a);
  for (int i = 0; i < CQ_FAM_N; i++) {
    GfxRect r = r_familia(i);
    GfxTransforma tr = cqItemIni(r, F_CARD0 + i, cq_max(r));
    linha_foco(r, F_CARD0 + i, a);
    CqEntrada e = {.familia = i};
    int ganhos = 0, obtida[3] = {0};
    for (int j = 0; ajustes_conquistas() && j < st.n; j++) {
      const CqEntrada *item = &st.e[j];
      if (item->familia != i || !ganha(item)) continue;
      if (e.nivel < item->nivel) e = *item;
      marcar_regras(item, obtida);
    }
    ganhos = obtida[0] + obtida[1] + obtida[2];
    if (!e.nivel) e.nivel = 1;
    emblema(r.x + 28, r.y + 28, 80, &e, a);
    texto(PAPEL(TITLE), i18n(FAM[i].nome), r.x + 136, r.y + 32, 404, PRI, a);
    char sub[200], qtd[64];
    snprintf(qtd, sizeof qtd, i18n("%d de %d"), ganhos, 3);
    if (ajustes_conquistas())
      snprintf(sub, sizeof sub, "%s · %s", i18n(FAM[i].lema), qtd);
    else
      snprintf(sub, sizeof sub, "%s", i18n(FAM[i].lema));
    texto(PAPEL(CAPTION), sub, r.x + 136, r.y + 76, 414, SEC, a);
    for (int j = 0; j < 3; j++) {
      const FamLinha *regra = &FAM[i].l[j];
      float y = r.y + 124 + 44 * j;
      int ganho = !regra->breve && obtida[j];
      gfx_icone((GfxRect){r.x + 28, y + 4, 22, 22}, ganho ? "aj_circle-check" : "aj_circle", 1, 1, 1,
                ganho ? a : .45f * a);
      texto(PAPEL(BODY_L), i18n(regra->nome), r.x + 64, y, 480, PRI, a);
    }
    gfx_transforma_por(tr);
  }
}

static void detalhe_emblema(float a) {
  if (detIdx < 0 || detIdx >= st.n) return;
  CqEntrada e = st.e[detIdx];
  char s[256];
  int vidro = ajustes_vidro();
  // Vitrine optica (J-11): 556x748 em (96,156), r=36, refratando a cor ativa do cristal.
  GfxRect vit = {96.0f, 156.0f, 556.0f, 748.0f};
  if (vidro) {
    cor(vit, 36.0f, NV_C_TEXT_PRIMARY, (3.0f / 255.0f) * a);
    gfx_luz_canto(vit, 36.0f / vit.w, vit.w * 0.5f, 0.0f, vit.h, 1.0f, 1.0f, 1.0f, 0.032f * a);
    gfx_anel(vit, 36.0f / vit.w, 1.0f, GFX_TOK_RGB(NV_C_GLASS_DIVIDER), GFX_TOK_A(NV_C_GLASS_DIVIDER) * a);
  } else {
    cor(vit, 36.0f, NV_C_SOLID_INFO, a);
    gfx_anel(vit, 36.0f / vit.w, 1.0f, GFX_TOK_RGB(NV_C_SOLID_SEG_ON), a);
  }
  {
    float cr, cg, cb;
    cristal_cor_ativa(e.familia, e.nivel > 0 ? e.nivel : 1, CR_METAL_NIVEL, &cr, &cg, &cb);
    gfx_luz_canto(vit, 36.0f / vit.w, 48.0f + 230.0f, 36.0f + 253.0f, 240.0f,
                  cr, cg, cb, (e.nivel > 0 ? 0.18f : 0.05f) * a);
  }
  if (!t3.viajando) emblema(cristalVitrine.x, cristalVitrine.y, cristalVitrine.w, &e, a);
  { // Escala optica N1-N5 em (32,536) relativo = (128,692) tela, 492x180, r=24.
    GfxRect esc = {128.0f, 692.0f, 492.0f, 180.0f};
    char escTit[64], rotNv[16];
    const char *nvWord = i18n("Nível");
    char nvPref = (nvWord && nvWord[0] >= 'A' && nvWord[0] <= 'Z') ? nvWord[0] : 'N';
    if (vidro)
      gfx_cor(esc, 24.0f / esc.h, 0.0f, 0.0f, 0.0f, (51.0f / 255.0f) * a);
    else
      cor(esc, 24.0f, NV_C_BG_NEUTRAL, a);
    gfx_anel(esc, 24.0f / esc.h, 1.0f, 1.0f, 1.0f, 1.0f, (18.0f / 255.0f) * a);
    snprintf(escTit, sizeof escTit, "%s · %c1–%c5", i18n("Escala"), nvPref, nvPref);
    texto(PAPEL(CAPTION), escTit, esc.x + 16.0f, esc.y + 14.0f,
          esc.w - 32.0f, NV_C_GLASS_FG_66, a);
    for (int k = 0; k < 5; k++) {
      int nv = k + 1;
      GfxRect mc = { esc.x + 16.0f + (float)k * 94.0f, esc.y + 48.0f, 84.0f, 114.0f };
      if (e.nivel == nv)
        cor(mc, 16.0f, vidro ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
      cristal_desenhar(mc.x + 13.0f, mc.y + 10.0f, 58.0f, e.familia, nv, CR_METAL_NIVEL, a);
      Tinta tc = k == 3 ? NV_C_GOLD
               : k == 4 ? NV_C_AC_GRAFITE
               : e.nivel == nv ? NV_C_GLASS_FG
               : e.nivel > nv  ? NV_C_GLASS_FG_66
                               : NV_C_GLASS_FG_45;
      const char *rot = k == 3 ? i18n("Ouro") : (k == 4 ? "Plat." : rotNv);
      if (k < 3) snprintf(rotNv, sizeof rotNv, "%c%d", nvPref, nv);
      centro(PAPEL(MIN), rot,
             (GfxRect){ mc.x, mc.y + 76.0f, mc.w, 28.0f }, tc, a);
    }
  }
  descricao_nivel(&e, s, sizeof s);
  texto(PAPEL(CAPTION), s, 720, 180, 1000, SEC, a);
  texto(PAPEL(DISPLAY), i18n(e.nome), 720, 218, 1040, PRI, a);
  char cont[96];
  snprintf(cont, sizeof cont, i18n("%d de %d vistos"), e.vistos, e.total);
  CacaInfo ci;
  int idx = caca_por_chave(e.chave);
  if (idx >= 0 && caca_info(idx, &ci) && ci.tipo == CACA_DIRECAO) {
    snprintf(cont, sizeof cont, i18n("%d de %d"), e.vistos, e.total);
    snprintf(s, sizeof s, "%s. %s: %s.", i18n(FAM[CQ_FAM_DIRETOR].l[0].desc), ci.nome, cont);
  } else if (idx >= 0 && caca_info(idx, &ci))
    snprintf(s, sizeof s, "%s · %s", i18n(ci.nome), cont);
  else
    snprintf(s, sizeof s, "%s", cont);
  if (e.total) corpo(s, 720, 284, 820, a);

  for (int i = 0; i < CQ_NIVEIS; i++) {

    float y = 392 + i * 64;
    int ganhou = i < e.nivel;
    GfxRect numero = {736, y + 12, 40, 40};
    cor(numero, 20, ganhou ? PRI : NV_C_GLASS_CHIP, a);
    snprintf(s, sizeof s, "%d", i + 1);
    centro(PAPEL(CAPTION), s, numero, ganhou ? NV_C_GLASS_TINTA : SEC, a);
    const char *passo = i18n(PASSOS_REGUA[i]);
    texto(PAPEL(BODY_L), passo, 796, y + 18, 520, PRI, a);
    int faltam = alvo_nivel(&e, i + 1) - (i == 4 ? 0 : e.vistos);
    if (ganhou)
      snprintf(s, sizeof s, "%s", i18n("Desbloqueado"));
    else if (e.total && faltam > 0)
      snprintf(s, sizeof s, i18n("Faltam %d"), faltam);
    else
      snprintf(s, sizeof s, "%s", i18n("A conquistar"));
    texto(PAPEL(CAPTION), s, 816 + fminf(520, largura(PAPEL(BODY_L), passo)), y + 22, 350, SEC, a);
  }
}

// T-04: o alvo da origem passa para cima do veu sem duplicar texto ou
// registrar o ponteiro na camada do modal. So vale neste mesmo quadro.
static Item focoTrava;
static unsigned quadroTrava;

static int adiar_foco_trava(Item item) {
  if (view != V_JDET || !aberto || item.id != foco || !travaui_foco_origem()) return 0;
  focoTrava = item;
  quadroTrava = gfx_quadro_n;
  return 1;
}

static void desenhar_filmes_jornada(float a, const Item *soFoco) {
  // A folga em cima e embaixo e do cartao em foco, que cresce.
  GfxRecorteAnt rec = gfx_recorte_dentro(72, 420 - NV_SP_ICON_LABEL * 2, RAIL_W, RAIL_CARD_H + NV_SP_ICON_LABEL * 4);
  char s[256];
  int inicio = soFoco ? soFoco->id - B_FILME0 : 0;
  int fim = soFoco ? inicio + 1 : jdetNMap;
  for (int i = inicio; i < fim; i++) {
    GfxRect r = soFoco ? soFoco->r : r_filme_card(i);
    CacaFilme f;
    if (r.x + r.w < 72 || r.x > 72 + RAIL_W || !caca_filme(jorIdx, jdetMap[i], &f)) continue;
    if (!soFoco && adiar_foco_trava((Item){B_FILME0 + i, r})) continue;
    float alfa = alfa_alvo(B_FILME0 + i, a);
    GfxTransforma tr = cqItemIni(r, B_FILME0 + i, cq_max(r));
    linha_foco(r, B_FILME0 + i, alfa);
    CatItem arte;
    if (!f.poster[0]) arte_filme(&f, &arte);
    foto((GfxRect){r.x + 12, r.y + 12, 272, 408}, f.poster[0] ? f.poster : arte.poster, 16, alfa);
    texto(PAPEL(BODY_L), f.titulo, r.x + 12, r.y + 436, 272, PRI, alfa);
    const char *estado = f.visto ? i18n("Visto") : i == jdetProxMapIdx ? i18n("próximo") : "";
    if (f.data)
      snprintf(s, sizeof s, "%ld%s%s", f.data / 10000, estado[0] ? " · " : "", estado);
    else
      snprintf(s, sizeof s, "%s", estado);
    if (f.visto) gfx_icone((GfxRect){r.x + 12, r.y + 466, 16, 16}, "aj_check", GFX_TOK_RGB(NV_C_GREEN), alfa);
    texto(PAPEL(CAPTION), s, r.x + (f.visto ? 34 : 12), r.y + 464, 250, SEC, alfa);
    gfx_transforma_por(tr);
  }
  gfx_recorte_voltar(rec);
}

static void detalhe_jornada(float a) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  dados_jornada(&ci, &e);
  if (!t3.viajando) emblema(cristalCabecalho.x, cristalCabecalho.y, cristalCabecalho.w, &e, a);
  char s[256], nivel[96], progresso[96];
  snprintf(nivel, sizeof nivel, i18n("Nível %d · %s"), e.nivel,
           i18n(PASSOS_REGUA[e.nivel ? e.nivel - 1 : 0]));
  snprintf(progresso, sizeof progresso, i18n("%d de %d vistos"), ci.vistos, ci.total);
  snprintf(s, sizeof s, "%s · %s · %s", tipo_jornada_txt(ci.tipo), nivel, progresso);
  if (ci.estado == CACA_CARREGANDO) {
    snprintf(nivel, sizeof nivel, i18n("Nível %d · carregando lista"), e.nivel);
    snprintf(s, sizeof s, "%s · %s", tipo_jornada_txt(ci.tipo), nivel);
  } else if (!ci.total)
    snprintf(s, sizeof s, "%s", tipo_jornada_txt(ci.tipo));
  texto(PAPEL(CAPTION), s, 256, 62, 1350, SEC, a);
  texto(PAPEL(DISPLAY), i18n(ci.nome), 256, 96, 1350, PRI, a);
  int completa = ci.total > 0 && ci.vistos == ci.total;
  if (completa) {
    texto(PAPEL(CAPTION), i18n("Jornada concluída"), 256, 158, 1300, SEC, a);
  } else if (e.nivel >= 3) {
    snprintf(s, sizeof s, "%s · %s", i18n(PASSOS_REGUA[3]), i18n("Todos os títulos vistos"));
    texto(PAPEL(CAPTION), s, 256, 158, 1300, SEC, a);
  } else {
    texto(PAPEL(CAPTION), i18n("Quase lá · 80% dos títulos ou só falta um"), 256, 158, 1300, SEC, a);
  }
  texto(PAPEL(CAPTION), i18n(ci.flags & CACA_F_PRIVADA ? "Privado" : "Visível para seus amigos no perfil"),
        96, 990, 1500, SEC, a);
  if (!caca_n_filmes(jorIdx)) {
    if (ci.estado != CACA_CARREGANDO) {
      corpo(estado_lista(ci.estado), 96, 420, 1340, a);
      return;
    }
    for (int i = 0; i < 5; i++)
      cor((GfxRect){96 + 280 * i, 420, 272, 408}, 16, ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, a);
    gfx_icone((GfxRect){96, 846, 22, 22}, "aj_loader", 1, 1, 1, a);
    texto(PAPEL(BODY_L), i18n("Carregando filmografia…"), 128, 842, 1400, PRI, a);
    return;
  }
  desenhar_filmes_jornada(a, NULL);
  CacaFilme prox;
  if (caca_proximo_filme(jorIdx, &prox) >= 0) {
    texto(PAPEL(CAPTION), i18n("Próximo a ver"), 1040, 440, 760, SEC, a);
    texto(PAPEL(TITLE), prox.titulo, 1040, 482, 764, PRI, a);
    int idx = prox.imdb[0] ? cat_indice_por_imdb(prox.imdb) : -1;
    const CatItem *item = idx >= 0 ? cat_item(idx) : NULL;
    if (item && item->sinopse[0]) corpo(item->sinopse, 1040, 526, 640, a);
  } else if (completa) {
    gfx_icone((GfxRect){1040, 442, 32, 32}, "aj_circle-check", GFX_TOK_RGB(NV_C_GREEN), a);
    texto(PAPEL(TITLE), i18n("Jornada concluída"), 1084, 440, 720, PRI, a);
    snprintf(s, sizeof s, i18n("Os %d títulos vistos. O emblema Completa entrou nas suas conquistas."),
             ci.total);
    corpo(ajustes_conquistas() ? s : progresso, 1040, 490, 640, a);
  }
}

// O resultado da busca nao e uma filmografia completa. As contagens
// pertencem a jornada ativa, a previa ja resolvida ou ao historico do perfil.
static const char *legenda_pessoa(const SpotPessoa *p, char *destino, size_t tam) {
  int tipo = 0, total = 0, vistos = 0, ativa = 0, n = caca_n();
  for (int j = 0; j <= n; j++) {
    CacaInfo ci;
    if (!caca_info(j < n ? j : CACA_PREVIA, &ci) || ci.alvo != p->tmdb ||
        (ci.tipo != CACA_DIRECAO && ci.tipo != CACA_ATUACAO)) continue;
    ativa = j < n;
    tipo = ci.tipo;
    total = ci.total;
    vistos = ci.vistos;
    break;
  }
  if (!ativa && !total) {
    const int papeis[] = {CACA_DIRECAO, CACA_ATUACAO};
    for (size_t j = 0; j < sizeof papeis / sizeof papeis[0]; j++) {
      char chave[CQ_CHAVE_MAX + 1];
      caca_chave(papeis[j], p->tmdb, NULL, chave, sizeof chave);
      const CqEntrada *e = cqregra_buscar(&st, chave);
      if (!e || e->total <= 0) continue;
      tipo = papeis[j];
      total = e->total;
      vistos = e->vistos;
      break;
    }
  }
  if (!tipo || total <= 0 || vistos < 0 || vistos > total)
    return ativa ? i18n("Jornada em andamento") : p->conhecido;

  const char *formato = total == 1
      ? (vistos == 1 ? i18n("%d filme · %d visto") : i18n("%d filme · %d vistos"))
      : (vistos == 1 ? i18n("%d filmes · %d visto") : i18n("%d filmes · %d vistos"));
  char progresso[128];
  snprintf(progresso, sizeof progresso, formato, total, vistos);
  const char *papel = tipo == CACA_DIRECAO ? i18n("Diretor") : i18n("Atuação");
  if (ativa && vistos < total)
    snprintf(destino, tam, "%s · %s · %s", papel, progresso, i18n("jornada em andamento"));
  else
    snprintf(destino, tam, "%s · %s", papel, progresso);
  return destino;
}

static void busca_pessoas(float a) {
  texto(PAPEL(DISPLAY), i18n("Caçar pessoa"), 96, 62, 1300, PRI, a);
  cor((GfxRect){96, 136, 620, 64}, 32, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  gfx_icone((GfxRect){120, 156, 24, 24}, "aj_search", GFX_TOK_RGB(SEC), canal(SEC, 0) * a);
  texto(PAPEL(BODY_L), consulta, 160, 154, 522, PRI, a);
  float rr, gg, bb;
  ajustes_acento_tinta(&rr, &gg, &bb);
  float cursor = 160 + (consulta[0] ? NV_SP_BUTTONS : -NV_BORDER_FLOW00_FIELD);
  gfx_cor((GfxRect){cursor + fminf(520, largura(PAPEL(BODY_L), consulta)), 154, 2, 28}, 0, rr, gg, bb, a);
  for (int i = 0; i < N_TECLAS; ++i) {
    GfxRect r = r_tecla(i);
    char l[2] = {i < ESPACO ? letras[i] : 0, 0};
    const char *s = i < ESPACO ? l : i18n(i == ESPACO ? "Espaço" : i == APAGAR ? "Apagar" : "Limpar");
    int id = B_TECLA0 + i;
    float alfa = alfa_alvo(id, a);
    GfxTransforma tr = cqItemIni(r, id, cq_max(r));
    Tinta tinta = capsula(r, id, 0, alfa);
    centro(foco == id ? PAPEL(BODY_L_STRONG) : PAPEL(BODY_L), s, r, tinta, alfa);
    gfx_transforma_por(tr);
  }
  if (consulta[0]) texto(PAPEL(TITLE), i18n("Pessoas"), 840, 144, 920, PRI, a);
  if (!nPessoas && consulta[0]) {
    char termo[sizeof consulta];
    busca_normalizar(consulta, termo, sizeof termo);
    const char *estado;
    if (busca_codepoints(termo) < SPP_MIN_CP)
      estado = i18n("Digite pelo menos 3 letras.");
    else if (estadoBusca == SPP_FALHOU)
      estado = i18n("Sem conexão. Tente novamente.");
    else if (estadoBusca >= 0 || !desc_chave_tmdb()[0])
      estado = i18n("Nenhuma pessoa encontrada");
    else
      estado = i18n("Procurando…");
    corpo(estado, 840, 220, 920, a);
  }
  for (int i = 0; i < nPessoas; i++) {
    GfxRect r = r_pessoa(i);
    float alfa = alfa_alvo(B_PESSOA0 + i, a);
    GfxTransforma tr = cqItemIni(r, B_PESSOA0 + i, 1.f);
    linha_foco(r, B_PESSOA0 + i, alfa);
    const SpotPessoa *p = &resultados[i];
    foto((GfxRect){r.x + 24, r.y + 16, 88, 88}, p->foto, 44, alfa);
    float x = r.x + NV_SP_BLOCKS + 88 + NV_SP_ITEMS;
    texto(PAPEL(BODY_L), p->nome, x, r.y + 30 + NV_SP_ICON_LABEL, 848, PRI, alfa);
    char andamento[320];
    const char *sub = legenda_pessoa(p, andamento, sizeof andamento);
    texto(PAPEL(CAPTION), sub, x, r.y + r.h * .5f + NV_SP_ICON_LABEL, 848, SEC, alfa);
    gfx_transforma_por(tr);
  }
  if (escolhida.tmdb) {
    cor((GfxRect){0, 0, Q_W, Q_H}, 0, ajustes_vidro() ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, a);
    t21_ilha_folha((GfxRect){620, 420, 680, 248}, 32, a);
    centro(PAPEL(TITLE), escolhida.nome, (GfxRect){650, 450, 620, 58}, PRI, a);
    if (cheia) centro(PAPEL(BODY), i18n("Limite de jornadas atingido"), (GfxRect){650, 600, 620, 44}, PRI, a);
  }
}

static void botao_pecas(Item item, const CacaInfo *ci, float a);
static void botao(Item item, const CacaInfo *ci, float a) {
  int id = item.id;
  if ((id >= B_SUG0 && id < B_DET_VER) || id >= B_MOD_ITEM0) return;
  GfxTransforma tr = cqItemIni(item.r, id, id == B_JOR_ANT || id == B_JOR_PROX ? NV_MOTION_FOCUS_CIRCLE : cq_max(item.r));
  botao_pecas(item, ci, a);
  gfx_transforma_por(tr);
}
static void botao_pecas(Item item, const CacaInfo *ci, float a) {
  GfxRect r = item.r;
  int id = item.id;
  a = alfa_alvo(id, a);
  char s[256];
  const char *nome = rotulo(id, ci), *icone = NULL;
  int sel = 0;
  if (id == T_HUB_JOR || id == T_HUB_CONQ) {
    char cont[64];
    if (id == T_HUB_JOR)
      snprintf(cont, sizeof cont, "%d", caca_n());
    else
      snprintf(cont, sizeof cont, i18n("%d de %d"), contar(A_GANHAS), st.n);
    nome = i18n(id == T_HUB_JOR ? "Jornadas" : "Conquistas");
    sel = (id == T_HUB_JOR) == (hubSub == HUB_JORNADAS);
    Tinta t = capsula(r, id, sel, a);
    float w = largura(PAPEL(CAPTION), cont);
    texto(PAPEL(BODY_L), nome, r.x + 22, r.y + 10, r.w - w - 52, sel ? t : tinta_entre(SEC, tinta_foco(), qf(id)), a);
    texto(PAPEL(CAPTION), cont, r.x + r.w - w - 22, r.y + 14, w + 2, tinta_entre(SEC, tinta_foco(), qf(id)), a);
    return;
  }
  if (id >= T_ABA0 && id < T_ABA0 + A_N) {
    int k = id - T_ABA0;
    snprintf(s, sizeof s, "%d", contar(k));
    sel = k == aba;
    Tinta t = capsula(r, id, sel, a);
    float w = largura(PAPEL(CAPTION), s);
    texto(PAPEL(BODY_L), i18n(tabs[k]), r.x + 22, r.y + 14, r.w - 54 - w, sel ? t : tinta_entre(SEC, tinta_foco(), qf(id)), a);
    texto(PAPEL(CAPTION), s, r.x + r.w - 22 - w, r.y + 18, w + 2, tinta_entre(SEC, tinta_foco(), qf(id)), a);
    return;
  }
  switch (id) {
    case B_JOR_CACAR: icone = "aj_user"; break;
    case B_JOR_NOVA: icone = "aj_plus"; break;
    case B_JOR_VER:
    case B_DET_VER:
      assistir(s, sizeof s);
      nome = s;
      icone = "aj_play";
      break;
    case B_JOR_HOME: icone = "aj_pin"; break;
    case B_JOR_DET: icone = "aj_list"; break;
    case B_JOR_ANT: nome = "‹"; break;
    case B_JOR_PROX: nome = "›"; break;
    case B_FAMS: icone = "aj_layout-grid"; break;
    case B_RETOMAR: icone = "aj_play"; break;
    case B_ORDEM: icone = "aj_arrow-up-down"; break;
    case B_FIL_ORDEM: sel = !jdetSoFalta; break;
    case B_FIL_FALTA: sel = jdetSoFalta; break;
    case B_SW_HOME: icone = "aj_pin"; break;
    case B_SW_COL: icone = "aj_library"; break;
    case B_SW_AMIGOS: icone = "aj_users"; break;
    case B_SW_DOC: icone = "aj_film"; break;
    case B_SW_CURTA: icone = "aj_clapperboard"; break;
    case B_SW_PARAR: icone = "aj_square"; break;
    case B_DET_TRILHA: icone = "aj_play"; break;
  }
  Tinta t = capsula(r, id, sel, a);
  if (id >= B_SW_HOME && id <= B_SW_AMIGOS) {
    int ligado = (id == B_SW_HOME && (ci->flags & CACA_F_FILEIRA)) ||
                 (id == B_SW_COL && (ci->flags & CACA_F_COLECAO)) ||
                 (id == B_SW_AMIGOS && !(ci->flags & CACA_F_PRIVADA)) ||
                 (id == B_SW_DOC && (ci->escopo & CACA_ESC_DOC)) ||
                 (id == B_SW_CURTA && (ci->escopo & CACA_ESC_CURTA));
    float x = r.x + r.w - 70;
    GfxRect trilho = {x, r.y + 12, 52, 32};
    if (ligado) {
      float rr, gg, bb;
      ajustes_acento_tinta(&rr, &gg, &bb);
      gfx_cor(trilho, .5f, rr, gg, bb, a);
    } else
      cor(trilho, 16, NV_C_GLASS_SEG_ON, a);
    cor((GfxRect){x + (ligado ? 24 : 4), r.y + 16, 24, 24}, 12, PRI, a);
    r.w -= 64;
  }
  if (icone) {
    TxtEstilo est = id == B_JOR_CACAR && foco == id ? PAPEL(BODY_L_STRONG) : PAPEL(BODY_L);
    float x = r.x + fmaxf(16, (r.w - largura(est, nome) - 34) / 2);
    if (id == B_JOR_CACAR) {
      // A lupa ocupa o canto inferior direito da silhueta no mesmo bloco de 24 px.
      x -= NV_SP_ICON_LABEL;
      float lado = NV_SP_BLOCKS, lupa = lado * .5f;
      float y = r.y + (r.h - lado) * .5f;
      GfxRect pessoa = {x - NV_BORDER_FLOW00_FIELD, y, lado, lado};
      GfxRecorteAnt rec = gfx_recorte_dentro(pessoa.x, y, lado, lupa);
      gfx_icone(pessoa, icone, GFX_TOK_RGB(t), a);
      gfx_recorte_voltar(rec);
      // O ombro direito termina antes da lente.
      rec = gfx_recorte_dentro(pessoa.x, y + lupa, lupa + NV_BORDER_FLOW00_FIELD, lupa);
      gfx_icone(pessoa, icone, GFX_TOK_RGB(t), a);
      gfx_recorte_voltar(rec);
      float fio = NV_BORDER_FLOW00_HAIRLINE;
      gfx_icone((GfxRect){x + lupa, y + lupa, lupa - fio, lupa - fio}, "aj_search", GFX_TOK_RGB(t), a);
      // A lupa pequena mantem o traco de 2 px da silhueta.
      float lente = lupa - 2 * NV_BORDER_FLOW00_FIELD;
      gfx_anel((GfxRect){x + lupa + fio, y + lupa + fio, lente, lente}, .5f, NV_BORDER_FLOW00_FIELD,
               GFX_TOK_RGB(t), a);
    } else
      gfx_icone((GfxRect){x, r.y + 16, 24, 24}, icone, GFX_TOK_RGB(t), a);
    texto(est, nome, x + 34, r.y + 14, r.x + r.w - x - 46, t, a);
  } else
    centro(PAPEL(BODY_L), nome, r, t, a);
}

static void desenharCabecalhoHub(float a, int ptr, float dx) {
  int vidro = ajustes_vidro();
  texto(PAPEL(DISPLAY), i18n(famF >= 0 ? FAM[famF].nome : "Jornadas & Conquistas"), 96, 62, 1500, PRI, a);
  cor((GfxRect){96, 132, 433, 56}, 28, vidro ? NV_C_GLASS_SEG : NV_C_SOLID_SEG, a);
  // A placa passa sob os dois rotulos. No reduzido, ela assume a aba selecionada.
  float k = t2Seg.ativo && !t2Seg.red ? f07_c01(t2Seg.atual) : (float)(hubSub == HUB_CONQUISTAS);
  GfxRect de = hubSegmento[0].r, para = hubSegmento[1].r;
  GfxRect placa = { de.x + (para.x - de.x) * k, de.y, de.w + (para.w - de.w) * k, de.h };
  cor(placa, placa.h / 2, vidro ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, a);
  for (size_t i = 0; i < sizeof hubSegmento / sizeof hubSegmento[0]; i++) {
    Item item = hubSegmento[i];
    GfxRect r = item.r;
    botao(item, NULL, a);
    if (ptr && aberto && !modalNova) ponteiro_alvo(r.x + dx, r.y, r.w, r.h, pt_foco, pt_ativar, item.id, versaoAlvos);
  }
}

// T1: a folha e o veu usam o mesmo relogio. O foco e o input pertencem
// ao destino desde o evento, mesmo quando a abertura inverte em pleno voo.
static void desenharNova(float a, int ptr) {
  int vidro = ajustes_vidro();
  // O foco devolvido ao botao no Back nao deve invalidar o fundo da folha.
  // Enquanto aberta, o cache global detecta mudancas de arte e rolagem.
  if (modalNova || t1Contexto != gfx_ctx_geracao()) {
    t1Contexto = gfx_ctx_geracao();
    t1Blur = vidro ? gfx_modal_blur_obter() : 0;
  }
  GLuint blur = vidro ? t1Blur : 0;
  float alfa = a * t1Nova.v;
  cor((GfxRect){0, 0, Q_W, Q_H}, 0, vidro ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, alfa);
  float k = t1_escala();
  int transformar = k != 1 && !gfx_transformado();
  if (transformar)
    gfx_transformar(folhaNova.x + folhaNova.w / 2, folhaNova.y + folhaNova.h / 2, k, 0, 0);
  GLuint anterior = blur ? gfx_vidro_fonte_fixa(blur) : 0;
  nova_trilha(alfa);
  if (blur) gfx_vidro_fonte_fixa(anterior);
  if (modalNova) {
    Item itens[MAX_ITENS];
    int n = montar(itens);
    for (int i = 0; i < n; i++) {
      GfxRect r = transformar ? t1_alvo(itens[i].r) : itens[i].r;
      if (itens[i].id == B_FECHAR) botao(itens[i], NULL, foco == B_FECHAR ? a : alfa);
      if (ptr && aberto) ponteiro_alvo(r.x, r.y, r.w, r.h, pt_foco, pt_ativar, itens[i].id, versaoAlvos);
    }
  }
  if (transformar) gfx_sem_transformar();
}

static void desenharCorpo(float a, int ptr, float dx) {
  CacaInfo ci = {0};
  caca_info(jorIdx, &ci);
  if (view == V_BUSCA)
    busca_pessoas(a);
  else if (view == V_FAM)
    todas_familias(a);
  else if (view == V_DET)
    detalhe_emblema(a);
  else if (view == V_JDET)
    detalhe_jornada(a);
  else {
    if (hubSub == HUB_JORNADAS)
      jornadas(a);
    else
      conquistas_hub(a);
  }
  Item itens[MAX_ITENS];
  int n = modalNova ? montar_hub(itens) : montar(itens);
  if (jornada_sob_pergunta()) ptr = 0;
  for (int i = 0; i < n; i++) {
    if (itens[i].id == T_HUB_JOR || itens[i].id == T_HUB_CONQ) continue;
    if (itens[i].id < B_FILME0 && adiar_foco_trava(itens[i])) continue;
    GfxRect r = itens[i].r;
    botao(itens[i], &ci, a);
    if (ptr && aberto && !modalNova)
      ponteiro_alvo(r.x + dx, r.y, r.w, r.h, pt_foco, pt_ativar, itens[i].id, versaoAlvos);
  }
  if ((modalNova || t1Nova.v > 0) && view == V_HUB && hubSub == HUB_JORNADAS) desenharNova(a, ptr);
}

static void desenharVista(int v, int sub, float a, float dx, int cabecalho, int ptr) {
  int v0 = view, s0 = hubSub;
  view = v;
  hubSub = sub;
  if (dx != 0.0f) gfx_transformar(0.0f, 0.0f, 1.0f, dx, 0.0f);
  if (v == V_HUB && cabecalho) desenharCabecalhoHub(a, ptr, dx);
  desenharCorpo(a, ptr, dx);
  if (dx != 0.0f) gfx_sem_transformar();
  view = v0;
  hubSub = s0;
}

static GfxRect t3_retangulo(GfxRect de, GfxRect para) {
  return (GfxRect){de.x + detP * (para.x - de.x), de.y + detP * (para.y - de.y),
                   de.w + detP * (para.w - de.w), de.h + detP * (para.h - de.h)};
}

static GfxRect t3_cristal(void) {
  return t3.detalhe == V_JDET ? t3_retangulo(cristalHeroi, cristalCabecalho)
                              : t3_retangulo(t3_cartao(t3.origem), cristalVitrine);
}

static void fundoPagina(float a) {
  GfxRect tela = {0, 0, Q_W, Q_H};
  cor(tela, 0, ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL, a);
  if (ajustes_vidro())
    gfx_luz_canto(tela, 0, 154, 22, 1536, canal(NV_C_HERO_PURPLE, 24), canal(NV_C_HERO_PURPLE, 16),
                  canal(NV_C_HERO_PURPLE, 8), .33f * a);
}

static void desenharDetalhe(float a) {
  int entrando = view == t3.detalhe, jornada = t3.detalhe == V_JDET;
  // O conteudo passa pelo mesmo ponto da geometria tambem na volta.
  float u = f07_morph_conteudo(&t3.movimento);
  int vidro = ajustes_vidro();
  t3.viajando = !t3.movimento.red && !gfx_transformado();
  GfxRect r = t3_retangulo(t3.origem, (GfxRect){0, 0, Q_W, Q_H});
  float raio = NV_R_CONTAINER * (1 - detP) / fminf(r.w, r.h);
  F07Cor c = f07_morph_material(&t3.movimento, vidro,
                               jornada ? NV_C_GLASS_SOLID : NV_C_GLASS_ROW_FOCUS, NV_C_GLASS_MODAL,
                               jornada ? NV_C_GLASS_SOLID : NV_C_SOLID_ROW_FOCUS, NV_C_GLASS_SOLID);
  if (t3.viajando && u < 1)
    gfx_cor(r, raio, c.r, c.g, c.b, a * c.a * (1 - detP));
  if (u < 1 || (t3.movimento.red && !entrando))
    desenharVista(V_HUB, detOrigemSub, a * (1 - u), 0, 1, !entrando);
  if (t3.capturar) {
    t3.capturar = 0;
    if (vidro && t3.viajando && entrando) {
      t3.contexto = gfx_ctx_geracao();
      t3.blur = gfx_modal_blur_obter();
    }
  }
  // O material crescente fica entre os dois conteudos. A pagina entra
  // no recorte da superficie, levando seu fundo e sem duplicar a Ilha.
  GfxRecorteAnt rec = {0};
  if (t3.viajando) {
    rec = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    if (u < 1) {
      float material = a * detP * (1 - u);
      if (vidro && t3.blur && t3.contexto == gfx_ctx_geracao()) {
        GLuint anterior = gfx_vidro_fonte_fixa(t3.blur);
        gfx_material_tv_regional(r, raio, GFX_MAT_MODAL, material, 1);
        gfx_vidro_fonte_fixa(anterior);
      }
      gfx_cor(r, raio, c.r, c.g, c.b, c.a * material);
      if (u > 0) fundoPagina(a * u);
    }
  }
  if (u > 0 || (t3.movimento.red && entrando))
    desenharVista(t3.detalhe, detOrigemSub, a * u, 0, 1, entrando);
  if (t3.viajando) {
    gfx_recorte_voltar(rec);
    // Uma textura no maior tamanho nativo (J-11 usa 324), sem trocar
    // de raster a cada faixa de tamanho no caminho.
    CacaInfo ci = {0};
    CqEntrada e = {0};
    if (jornada) dados_jornada(&ci, &e);
    else if (detIdx >= 0 && detIdx < st.n) e = st.e[detIdx];
    GfxRect cr = t3_cristal();
    float lado = jornada ? cristalHeroi.w : cristalVitrine.w;
    gfx_transformar(cr.x, cr.y, cr.w / lado, 0, 0);
    emblema(cr.x, cr.y, lado, &e, a);
    gfx_sem_transformar();
    t3.viajando = 0;
  }
}

void conquistas_desenhar_foco_trava(void) {
  if (!aberto || view != V_JDET || !focoTrava.id || focoTrava.id != foco ||
      quadroTrava != gfx_quadro_n || !travaui_foco_origem()) return;
  Item item = focoTrava;
  focoTrava.id = 0;
  ESCALA_REAL_INI();
  if (item.id >= B_FILME0) {
    if (item.id - B_FILME0 < jdetNMap) desenhar_filmes_jornada(1, &item);
  } else {
    CacaInfo ci = {0};
    caca_info(jorIdx, &ci);
    botao(item, &ci, 1);
  }
  ESCALA_REAL_FIM();
}

void conquistas_desenhar(Uint32 agora) {
  (void)agora;
  focoTrava.id = 0;
  float a = anim_suave(entrada);
  if (a < .002f) return;
  ESCALA_REAL_INI();
  fundoPagina(a);
  // A troca entre a grade e as páginas internas preserva o fundo e o relógio.
  float alfaRelogio = a;
  if (t7Dip.ativo && !gfx_transformado()) {
    T7Pose pose = t7_pose();
    desenharVista(view, hubSub, a * pose.alfa, pose.x, 1, t7Dip.passou);
  } else if (t3.detalhe && t3.movimento.dir) {
    desenharDetalhe(a);
  } else if (view == V_FAM || view == V_DET || (detP > 0.0f && !t3.detalhe)) {
    int noDetalhe = view == V_FAM || view == V_DET;
    if (detP < 1.0f)
      desenharVista(noDetalhe ? detOrigem : view, noDetalhe ? detOrigemSub : hubSub,
                    a * (1.0f - detP), 0.0f, 1, !noDetalhe);
    if (detP > 0.0f)
      desenharVista(noDetalhe ? view : detVista, hubSub, a * detP, 0.0f, 1, noDetalhe);
  } else if (t2Seg.ativo && view == V_HUB && !modalNova && !gfx_transformado()) {
    // T2 Jornadas <-> Conquistas: antigo sai 24 px / alfa 1->0 e novo entra 24 px / alfa 0->1,
    // crossfade 160 ms na janela 60-220 ms, nunca fade do preto.
    float u = t2_alfa();
    desenharVista(V_HUB, t2De, a * (1 - u), t2_dx(t2De), 0, 0);
    desenharVista(V_HUB, hubSub, a * u, t2_dx(hubSub), 0, 1);
    desenharCabecalhoHub(a, 1, 0);
  } else {
    desenharVista(view, hubSub, a, 0.0f, 1, 1);
  }
  if (!travaui_cobre_ilha()) relogio(NV_TELA_W - REL_MARGEM_D, REL_TOPO, 0, alfaRelogio);
  ESCALA_REAL_FIM();
}

// ------------------------------------------------------------ celebracao pos-creditos
// Lote 6 (Fluxo 07): 3 niveis, faixas de raridade, fila de 6 vagas, A-12. Todo o
// codigo esta em celebracao.inc e compila junto deste arquivo em todas as plataformas.
#define CEL_ROTULAR(it) do { if ((it)->n > 1) \
  snprintf((it)->titulo, sizeof (it)->titulo, i18n("%d conquistas novas"), (it)->n); } while (0)
#include "celebracao.inc"

void conquistas_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  celPasso(dt);
  if (!aberto && entrada < .002f) {
    entrada = 0;
    return;
  }
  if (aberto) {
    if (view == V_HUB && !modalNova && !t7Dip.ativo) t2_passo(dt);
    f07_folha_passo(&t1Nova, dt);
    if (t1Nova.v <= 0 && !modalNova) t1Forma = t1FormaV = 0;
    else if (modalNova) t1Forma = mov_mola_assenta(&t1FormaV, t1Forma, 1, dt, MOV_FOLHA);
    else t1Forma = mov_mola_assenta(&t1FormaV, t1Forma, 0, dt, MOV_SAIR);
    t7_passo(dt);
    if (view == V_BUSCA && !f07_dip_origem_ativa(&t7Dip)) spotpessoa_atualizar(agora);
    atualizar_dados();
  }
  int imediato = red || t1Nova.dir || t2Seg.ativo || t3.movimento.dir || t7Dip.ativo;
  for (int i = 0; i < MAX_FOCOS; i++) {
    float ativo = (float)(aberto && foco == i);
    focos[i] = imediato ? ativo : anim_mola(focos[i], ativo, dt, NV_MOLA_FOCO);
  }
  // Troca de aba, de familia ou volta de longe nao viaja: ja nasce no lugar.
  if (view != V_HUB || t2Seg.ativo || fabsf(topoRola - topo) > linhasVis) topoRola = topo, topoRolaV = 0;
  topoRola = anim_mola2_reduzida(&topoRolaV, topoRola, topo, dt, NV_MOLA2_SCROLL, red);
  if (fabsf(topoRola - topo) < .002f && fabsf(topoRolaV) < .02f) topoRola = topo;
  if (!modalNova || t1Nova.dir || fabsf(modalRola - modalOff) > MODAL_LINHAS) modalRola = modalOff, modalRolaV = 0;
  modalRola = anim_mola2_reduzida(&modalRolaV, modalRola, modalOff, dt, NV_MOLA2_SCROLL, red);
  if (fabsf(modalRola - modalOff) < .002f && fabsf(modalRolaV) < .02f) modalRola = modalOff;
  if (topoRola < 0) topoRola = 0;
  if (modalRola < 0) modalRola = 0;
  anim_borda_passo(&cqBordaX, dt, red);
  anim_borda_passo(&cqBordaY, dt, red);
  jdetScrollX = anim_mola2_reduzida(&jdetScrollV, jdetScrollX, jdetScrollAlvo, dt, NV_MOLA2_SCROLL, red);
  // T3 preserva as duas propriedades em uma reversao. A geometria segue B;
  // o conteudo cruza linearmente na janela de 120 a 280 ms.
  if (t3.detalhe && view != t3.detalhe &&
      (view != V_HUB || hubSub != detOrigemSub || t3.movimento.dir >= 0 || modalNova || t7Dip.ativo)) {
    memset(&t3, 0, sizeof t3);
    detMs = detP = 0;
  }
  if (t3.detalhe) {
    F07Morph *m = &t3.movimento;
    int terminou = f07_morph_passo(m, dt);
    detP = m->p;
    if (t3.bloqueioOK > 0) {
      t3.bloqueioOK -= f07_dt(dt) * 1000;
      if (t3.bloqueioOK < .0001f) t3.bloqueioOK = 0;
    }
    if (t3.fila && !t3_invisivel() && view == t3.detalhe) {
      SDL_Event ev = {.type = SDL_KEYDOWN};
      ev.key.keysym.sym = t3.fila;
      t3.fila = 0;
      conquistas_evento(&ev);
    }
    if (terminou) t3.blur = 0; // o cache volta a ficar disponivel para as outras folhas
    if (terminou && m->p == 0) memset(&t3, 0, sizeof t3);
  } else {
    int detalhe = view == V_FAM || view == V_DET;
    float topo_ms = red ? F07_REDUZIDO_MS : F07_T01_MS;
    float passo = f07_dt(dt) * 1000.0f;
    if (detalhe && view != viewPrev) {
      detVista = view;
      detOrigem = viewPrev < 0 ? V_HUB : viewPrev;
      detOrigemSub = hubPrev < 0 ? hubSub : hubPrev;
    }
    detMs = detalhe ? fminf(topo_ms, detMs + passo) : fmaxf(0.0f, detMs - passo);
    detP = f07_t3_u(detMs, red);
  }
  if (!aberto || view != V_HUB || modalNova || t7Dip.ativo) {
    t2Seg.ativo = t2Descer = 0;
    t2Seg.atual = (float)hubSub;
  }
  if (!aberto) t7Dip.ativo = 0;
  hubPrev = hubSub;
  viewPrev = view;
  entrada = fusao_rampa(entrada, (float)aberto, dt, aberto ? ABRIR_MS : FECHAR_MS);
}
