// Fluxo 07, secao J. D-pad e ponteiro compartilham os alvos de montar().
#include "conquistas.h"
#include "okgesto.h"
#include "idiomacod.h"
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
#include "corviva.h"
#include "padrao_nuvio.h"
#include "focovivo.h"
#include "ajustes.h"
#include "anim.h"
#include "fusao.h"
#include "f07_motion.h"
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
__attribute__((weak)) void caca_recarregar(int i) {
  (void)i;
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

// Interface abaixo de 100%: a pagina inteira na tela virtual (1920 / fator). Acima
// de 100% a geometria continua a da prancha e so o texto cresce.
static float cqFator(void) { float k = gfx_escala_txt(); return k < 1.0f ? k : 1.0f; }
#define CQ_INI() float cqAnt_ = gfx_escala(); gfx_escala_sair(cqFator())
#define CQ_FIM() gfx_escala_sair(cqAnt_)
#define CQ_ANC(v) ((v) / cqFator())            // fica no mesmo pixel real
#define CQ_SOBRA(v) (CQ_ANC(v) - (v))          // o que a medida ganha na tela virtual
#define CQ_X CQ_ANC(96.0f)
#define CQ_DIR CQ_ANC(1824.0f)
#define Q_W CQ_ANC(1920.0f)
#define Q_H CQ_ANC(1080.0f)
#define ABRIR_MS 320.0f
#define FECHAR_MS 180.0f
#define MAX_ITENS (CACA_FILMES_MAX + 24)   // a jornada inteira e o pe
#define MAX_FOCOS 900
#define BACK_DEBOUNCE_MS 250

enum {
  V_HUB = CONQUISTAS_VISTA_HUB,
  V_CAT = CONQUISTAS_VISTA_FAMILIAS,       // todas as jornadas
  V_JDET = CONQUISTAS_VISTA_JORNADA_DETALHE,
  V_BUSCA = CONQUISTAS_VISTA_BUSCA
};
enum { HUB_JORNADAS = 0, HUB_CONQUISTAS = 1 };
enum {
  T_ABA0 = 10,     // 10..14 (filtros de Todas as jornadas)
  B_JOR_CACAR = 18,
  B_JOR_NOVA = 19,
  B_SUG0 = 25,     // 25..27 (ate 3 sugestoes do Diario)
  B_JPIL0 = 36,    // 36..47 (CACA_MAX jornadas no pe do detalhe)
  B_NTVER = 48,
  B_NTMUS = 49,
  B_JNOVA = 50,
  B_JOPC = 51,
  B_JPROX = 52,
  B_JTENTAR = 53,
  B_NTFOT = 54,
  B_SW_HOME = 56,
  B_SW_COL = 57,
  B_SW_DOC = 58,
  B_SW_CURTA = 59,
  B_SW_AMIGOS = 60,
  B_SW_PARAR = 61,
  B_FIL_FALTA = 63,
  B_PAPEL_DIR = 65,
  B_PAPEL_ATOR,
  B_PAPEL_MUS,
  B_PAPEL_FOT,
  C_CARD0 = 100,   // 100..117 (os 18 cristais)
  C_BTN0 = 120,    // 120..121 (botoes do cristal escolhido)
  K_ITEM0 = 150,   // 150..197 (Todas as jornadas)
  B_TECLA0 = 250,
  B_PESSOA0 = 300,
  B_FILME0 = 400   // 400.. (cartazes da jornada)
};

typedef struct {
  int id;
  GfxRect r;
} Item;
typedef uint32_t Tinta;

static int aberto, view, hubSub = HUB_CONQUISTAS, foco;
static int jorVoltaVista = -1;        // de onde a jornada foi aberta: -1 fecha, V_HUB volta aos cristais
static float entrada;
static float focos[MAX_FOCOS], focosV[MAX_FOCOS];

static int jornada_sob_pergunta(void) {
  return view == V_JDET && (travaui_foco_espera() || travaui_foco_origem());
}

static float qf(int id) {
  if (view == V_JDET) {
    if (travaui_foco_espera()) return 0;
    if (travaui_foco_origem()) return (float)(foco == id);
  }
  return (id >= 0 && id < MAX_FOCOS) ? focos[id] : 0.0f;
}
static Uint32 backUltimo;
static int backPressionado, backVisto;
static CqEstado st;

static int jorIdx;
static int jdetSoFalta;
static int jdetMap[CACA_FILMES_MAX], jdetNMap, jdetProxMapIdx = -1, jorOpcoes, jorNotas;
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
static char chaveFoco[192], chaveJornada[96];
static char consulta[96];
static SpotPessoa resultados[SPP_MAX];
static int nPessoas, estadoBusca, ultimaTecla, cheia;
static unsigned gerBusca;
static int versaoAlvos;

static void invalidar_alvos(void) {
  versaoAlvos = versaoAlvos == INT_MAX ? 1 : versaoAlvos + 1;
}
static const char letras[] = "abcdefghijklmnopqrstuvwxyz-'";
enum { APAGAR = 29, LIMPAR };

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

#define PAPEL(p) PN_TXT(p)
#define PRI NV_C_GLASS_FG
#define SEC NV_C_GLASS_FG_66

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
  return aberto && view == V_BUSCA;
}
int conquistas_vista(void) {
  return view;
}
int conquistas_foco(void) {
  return foco;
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
  entrada = 0;
  view = V_HUB;
  hubSub = HUB_CONQUISTAS;
  foco = 0;
  chaveFoco[0] = chaveJornada[0] = consulta[0] = 0;
  nPessoas = jorIdx = jdetSoFalta = jorOpcoes = jorNotas = jdetNMap = nSug = 0;
  jdetProxMapIdx = -1;
  jorRevUlt = 0;
  pediuTitulo = 0;
  pediuImdb[0] = 0;
  memset(&pediuFilme, 0, sizeof pediuFilme);
  memset(&st, 0, sizeof st);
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

static int alvo_nivel(const CqEntrada *e, int n) {
  if (n == 1) return 1;
  if (n == 2) return e->total > 0 ? (e->total + 1) / 2 : 1;
  if (n == 3) return e->total > 0 ? (e->total * 3 + 3) / 4 : 1;
  return e->total > 0 ? e->total : 1;
}

static const char *tipo_jornada_txt(int tipo) {
  switch (tipo) {
    case CACA_DIRECAO:
    case CACA_ATUACAO:
    case CACA_MUSICA:
    case CACA_FOTOGRAFIA: return i18n("Pessoa");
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
  if (caca_tipo_pessoa(tipo)) return CQ_FAM_DIRETOR;
  if (tipo == CACA_TRILHA && chave &&
      (strstr(chave, "oscar") || strstr(chave, "premio") || strstr(chave, "award")))
    return CQ_FAM_PREMIO;
  return CQ_FAM_TRILHA;
}

static void reconstruir_rail_jdet(int snap);

// Coordenadas das pranchas em 1920 x 1080, ancoradas na tela virtual (CQ_ANC).
static void poe(Item *it, int *n, int id, GfxRect r) {
  if (*n < MAX_ITENS) it[(*n)++] = (Item){id, r};
}

static const char *const familias[CQ_FAM_N] = {"trilhas", "diretores",  "explorador",
                                               "premios", "comunidade", "temporadas"};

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
  return nSug ? B_SUG0 : B_JOR_CACAR;
}

// O texto diante da camada ativa: 1 quando a pagina ja desenha no fator dele.
static float escala_texto(void) { return gfx_escala_txt() / gfx_escala(); }

static float largura(TxtEstilo est, const char *s) {
  float escala = escala_texto();
  TXT_INI();
  float w = txt_largura(est, s) * escala;
  TXT_FIM();
  return w;
}

static int jor_montar(Item *it);
static int jor_mover(int dx, int dy);
static void jor_opcoes_abrir(void);
static void jor_opcoes_fechar(void);
static void jor_toque_iniciar(void);
static void notas_fechar(void);
static int pesNotas, pesNotasFilme;       // a busca veio de um nome das Notas: o Voltar devolve
static void notas_ok(void);
static float jorToqueMs;
static int jorToqueSolto;
static void ui_chave(int id, char *s, size_t tam);
static void chave_item(int id, char *s, size_t tam) {
  static const char *const controles[] = {[B_SW_HOME] = "interruptor:fixar",
                                          [B_SW_COL] = "interruptor:lista",
                                          [B_SW_DOC] = "interruptor:documentarios",
                                          [B_SW_CURTA] = "interruptor:curtas",
                                          [B_SW_AMIGOS] = "interruptor:visibilidade",
                                          [B_SW_PARAR] = "parar",
                                          [B_FIL_FALTA] = "falta"};
  s[0] = 0;
  if (id >= B_SW_HOME && id <= B_FIL_FALTA && controles[id])
    snprintf(s, tam, "jornada:%s/%s", chaveJornada, controles[id]);
  else if (id >= B_JPIL0 && id < B_JPIL0 + CACA_MAX) {
    CacaInfo ci;
    char k[96] = "";
    if (caca_info(id - B_JPIL0, &ci)) caca_chave(ci.tipo, ci.alvo, ci.lista, k, sizeof k);
    snprintf(s, tam, "jornada:%s", k);
  } else if (id >= B_JNOVA && id <= B_JTENTAR) {
    static const char *const JOR_PE[] = {"nova", "opcoes", "proxima", "tentar"};
    snprintf(s, tam, "jornada:%s", JOR_PE[id - B_JNOVA]);
  } else if (id == B_NTVER || id == B_NTMUS || id == B_NTFOT)
    snprintf(s, tam, "notas:%s", id == B_NTVER ? "assistir" : id == B_NTMUS ? "musica" : "fotografia");
  else if (id >= B_FILME0 && id < B_FILME0 + jdetNMap) {
    CacaFilme f;
    if (!caca_filme(jorIdx, jdetMap[id - B_FILME0], &f)) return;
    if (f.tmdb > 0)
      snprintf(s, tam, "jornada:%s/filme:%ld", chaveJornada, f.tmdb);
    else
      snprintf(s, tam, "jornada:%s/filme:%s", chaveJornada, f.imdb);
  } else ui_chave(id, s, tam);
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
  if (foco >= B_PESSOA0 && consulta[0])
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

// --------------------------------------------------------------- foco / eventos
static void ok(void);
static void voltar(void);
static void atualizar_dados(void);

static void abrir_detalhe_jornada(int idx) {
  int cn = caca_n();
  if (idx < 0 || idx >= cn) return;
  jorIdx = idx;
  jdetSoFalta = jorOpcoes = jorNotas = 0;
  view = V_JDET;
  reconstruir_rail_jdet(1);
  foco = jdetNMap ? B_FILME0 + (jdetProxMapIdx >= 0 ? jdetProxMapIdx : jdetNMap - 1) : B_JPIL0 + jorIdx;
}

int conquistas_segmento(void) { return hubSub; }

static int eh_voltar(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
         e->key.keysym.scancode == NV_SCANCODE_BACK;
}

static void pt_foco(int id, int revisao) {
  if (!aberto || jornada_sob_pergunta()) return;
  atualizar_dados();
  if (revisao != versaoAlvos) return;
  foco = id;
  guardar_foco();
}

static void pt_ativar(int id, int revisao) {
  if (!aberto || jornada_sob_pergunta()) return;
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
  gfx_cor(r, fminf(.5f, raio / r.h), canal(t, 24), canal(t, 16), canal(t, 8), canal(t, 0) * a);
}

// A linha e branca e a cor entra no desenho: a tinta do foco anda sem rasterizar.
static void texto_tom(TxtLinha l, float x, float y, Tinta t, float a) {
  float escala = escala_texto();
  l.w /= escala; l.h /= escala;
  TXT_INI();
  txt_desenhar_tom(l, x / escala, y / escala, canal(t, 24), canal(t, 16), canal(t, 8), a * canal(t, 0));
  TXT_FIM();
}

static TxtLinha linha_corta(TxtEstilo est, const char *s, float w) {
  float escala = escala_texto();
  TXT_INI();
  TxtLinha l = txt_linha_corta(est, s, 255, 255, 255, 255, w / escala);
  TXT_FIM();
  l.w *= escala; l.h *= escala;
  return l;
}

static void texto(TxtEstilo est, const char *s, float x, float y, float w, Tinta t, float a) {
  texto_tom(linha_corta(est, s, w), x, y, t, a);
}

static void centro(TxtEstilo est, const char *s, GfxRect r, Tinta t, float a) {
  TxtLinha l = linha_corta(est, s, r.w - 12);
  texto_tom(l, r.x + (r.w - l.w) * .5f, r.y + (r.h - l.h) * .5f, t, a);
}

static void corpo(const char *s, float x, float y, float w, float a) {
  float escala = escala_texto();
  TXT_INI();
  txt_bloco_corta(PAPEL(BODY), s, T21_TEXT_R, T21_TEXT_G, T21_TEXT_B, x / escala, y / escala, w / escala, 30,
                  a * .88f, 4);
  TXT_FIM();
}

static Tinta tinta_entre(Tinta de, Tinta ate, float f) {
  Tinta r = 0;
  for (int k = 0; k < 32; k += 8)
    r |= (Tinta)(anim_mistura((float)((de >> k) & 255), (float)((ate >> k) & 255), f) + .5f) << k;
  return r;
}
static Tinta tinta_foco(void) {
  return pn_tinta_foco();
}

// Botao (sel 0) ou aba (T_ABA0..): a placa do padrao. Devolve a tinta do texto.
static Tinta capsula(GfxRect r, int id, int sel, float a) {
  float f = qf(id);
  pn_material(pn_maior(r, 4, 2, f), 0, (float)sel, f, a);
  return pn_tinta_botao(PRI, f);
}

static void foto(GfxRect r, const char *url, float raio, float a) {
  GLuint t = url && *url ? tex_obter_larg(url, r.w) : 0;
  float k = arte_chega(url, t != 0, SDL_GetTicks());
  if (k < 1) {
    cor(r, raio, NV_C_SOLID_INFO, a);
    gfx_luz_canto(r, gfx_raio_px(r, raio), r.w / 2, 0, r.h, 1, 1, 1, .12f * a);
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

static int alvo_nivel(const CqEntrada *e, int n);
static void busca_abrir(int volta);
static int pesPapel[];
#include "jornadatexto.h"
#include "jornada.inc"
#include "cristaisui.inc"

static int montar(Item *it) { return view == V_JDET ? jor_montar(it) : ui_montar(it); }

static void ui_chave(int id, char *s, size_t tam) {
  if (id >= B_SUG0 && id < B_SUG0 + nSug) snprintf(s, tam, "sugestao:%s", sugs[id - B_SUG0].lista[0] ? sugs[id - B_SUG0].lista : sugs[id - B_SUG0].chave);
  else if (id == B_JOR_CACAR) snprintf(s, tam, "acao:pessoa");
  else if (id == B_JOR_NOVA) snprintf(s, tam, "acao:todas");
  else if (id >= T_ABA0 && id < T_ABA0 + CF_N) snprintf(s, tam, "todas:filtro:%d", id - T_ABA0);
  else if (id >= B_PAPEL_DIR && id <= B_PAPEL_FOT) snprintf(s, tam, "papel:%d", id - B_PAPEL_DIR);
  else if (id >= C_BTN0 && id < C_BTN0 + 2) snprintf(s, tam, "cristal:botao:%d", id - C_BTN0);
  else if (id >= C_CARD0 && id < C_CARD0 + CR_N) snprintf(s, tam, "cristal:%s:%d", familias[(id - C_CARD0) / 3], (id - C_CARD0) % 3);
  else if (id >= K_ITEM0 && id < K_ITEM0 + catNVis) {
    CacaTrilha t;
    char k[96] = "";
    if (caca_trilha(catVis[id - K_ITEM0], &t)) cat_chave(&t, k, sizeof k);
    snprintf(s, tam, "todas:%s", k);
  } else if (id >= B_TECLA0 && id < B_TECLA0 + 28) {
    if (id - B_TECLA0 < 26) snprintf(s, tam, "busca:tecla:%c", letras[id - B_TECLA0]);
    else snprintf(s, tam, "busca:tecla:%s", id - B_TECLA0 == 26 ? "espaco" : "apagar");
  } else if (id >= B_PESSOA0 && id < B_PESSOA0 + pes_total()) snprintf(s, tam, "pessoa:%s", pes(id - B_PESSOA0)->nome);
}

static void mover(int dx, int dy) {
  if (view == V_JDET) jor_mover(dx, dy);
  else ui_mover(dx, dy);
}

static void voltar(void) {
  invalidar_alvos();
  if (view != V_JDET) { ui_voltar(); return; }
  if (jorNotas) { notas_fechar(); return; }
  if (jorOpcoes) { jor_opcoes_fechar(); return; }
  if (jorVoltaVista == V_HUB) {           // aberta por um cristal
    jorVoltaVista = -1;
    view = V_HUB; hubSub = HUB_CONQUISTAS; foco = C_CARD0 + crSel;
  } else aberto = 0;
}

static void ok(void) {
  invalidar_alvos();
  if (view != V_JDET) { ui_ok(); return; }
  if (jorNotas) { notas_ok(); return; }
  if (foco >= B_JPIL0 && foco < B_JPIL0 + CACA_MAX) {
    if (jdetNMap) foco = B_FILME0 + (jdetProxMapIdx >= 0 ? jdetProxMapIdx : jdetNMap - 1);
    return;
  }
  if (foco >= B_FILME0) {
    CacaFilme f;
    if (!jor_filme(foco - B_FILME0, &f)) return;
    pediuFilme = f;
    snprintf(pediuImdb, sizeof pediuImdb, "%s", f.imdb);
    pediuTitulo = 1;
    return;
  }
  switch (foco) {
    case B_JOPC: jor_opcoes_abrir(); break;
    case B_JTENTAR: caca_recarregar(jorIdx); foco = B_JPIL0 + jorIdx; break;
    case B_JNOVA: catalogo_abrir(V_JDET); break;
    case B_JPROX: {
      const CqSugestao g = sugs[0];
      int novo = nSug ? caca_criar(g.tipo, g.alvo, g.lista, g.nome, "") : -1;
      if (novo >= 0) ui_criada(novo);
      break; }
    case B_SW_HOME: caca_alternar(jorIdx, CACA_F_FILEIRA); break;
    case B_SW_COL: caca_alternar(jorIdx, CACA_F_COLECAO); break;
    case B_SW_AMIGOS: caca_alternar(jorIdx, CACA_F_PRIVADA); break;
    case B_SW_DOC: caca_alternar_escopo(jorIdx, CACA_ESC_DOC); reconstruir_rail_jdet(1); break;
    case B_SW_CURTA: caca_alternar_escopo(jorIdx, CACA_ESC_CURTA); reconstruir_rail_jdet(1); break;
    case B_FIL_FALTA: jdetSoFalta = !jdetSoFalta; reconstruir_rail_jdet(1); break;
    case B_SW_PARAR:
      caca_parar(jorIdx);
      cqd_atualizar_local();
      carregar_emblemas();
      jorOpcoes = 0;
      ir_raiz();
      break;
  }
}

static void abrir_base(void) {
  if (aberto && view == V_BUSCA) spotpessoa_pedir("", SDL_GetTicks());
  cqd_sincronizar_servidor();
  cqd_atualizar_local();
  carregar_emblemas();
  invalidar_alvos();
  aberto = 1;
  uiVista = -1;
  jorVoltaVista = -1;
  backPressionado = backVisto = 0;
  carregar_sugestoes();
  jorRevUlt = caca_revisao();
  jorIdx = chaveJornada[0] ? caca_por_chave(chaveJornada) : 0;
  if (jorIdx < 0 || jorIdx >= caca_n()) jorIdx = 0;
}

// Cristais, com o ultimo escolhido; na primeira vez, o melhor que ja tem.
void conquistas_abrir_grade(void) {
  abrir_base();
  view = V_HUB;
  hubSub = HUB_CONQUISTAS;
  cristais_montar();
  if (!crSlot[crSel].obtido)
    for (int i = 0, m = 0; i < CR_N; i++) if (crSlot[i].obtido && crSlot[i].nivel > m) { m = crSlot[i].nivel; crSel = i; }
  foco = C_CARD0 + crSel;
  guardar_foco();
}

void conquistas_abrir_jornadas(int focoCaca) {
  abrir_base();
  if (focoCaca >= 0 && focoCaca < caca_n()) jorIdx = focoCaca;
  ir_raiz();
  guardar_foco();
}

void conquistas_abrir(void) { if (hubSub == HUB_CONQUISTAS) conquistas_abrir_grade(); else conquistas_abrir_jornadas(-1); }
void conquistas_abrir_do_perfil(void) { conquistas_abrir_jornadas(-1); }

// Direto na busca de pessoas; Voltar fecha.
void conquistas_abrir_pessoas(void) {
  abrir_base();
  busca_abrir(-1);
  guardar_foco();
}

void conquistas_abrir_emblema(const char *chave) {
  conquistas_abrir_grade();
  const CqEntrada *e = cqregra_buscar(&st, chave);
  for (int k = 0, achou = 0; e && k < 3 && !achou; k++)      // o cristal mais especifico desta chave
    if (cr_serve(e, k) && !FAM[e->familia].l[k].breve) { crSel = e->familia * 3 + k; achou = e->familia != CQ_FAM_TRILHA || k; }
  foco = C_CARD0 + crSel;
  guardar_foco();
}

void conquistas_ocultar(void) {
  if (aberto && view == V_BUSCA) spotpessoa_pedir("", SDL_GetTicks());
  invalidar_alvos();
  aberto = 0;
  entrada = 0;
  jorOpcoes = jorNotas = 0;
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
  if (conquistas_editando_pessoa() && e->type == SDL_TEXTINPUT) {
    digitar(e->text.text, -1);
    return;
  }
  if (e->type == SDL_KEYUP && jorToqueMs > 0 && (okgesto_tecla_ok(e->key.keysym.sym) || e->key.keysym.sym == SDLK_SELECT)) {
    jorToqueSolto = 1;             // jor_passo abre depois do afundar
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
  if (k == SDLK_LEFT) mover(-1, 0);
  else if (k == SDLK_RIGHT) mover(1, 0);
  else if (k == SDLK_UP) mover(0, -1);
  else if (k == SDLK_DOWN) mover(0, 1);
  else if (view == V_JDET && !jorOpcoes && !jorNotas && (k == SDLK_MENU || k == SDLK_APPLICATION)) {
    if (!e->key.repeat) jor_opcoes_abrir();
  } else if (!e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT)) {
    if (view == V_JDET && !jorOpcoes && foco >= B_FILME0) jor_toque_iniciar();
    else ok();
  }
}

// Reaplica a identidade salva antes de a fila de rede substituir os dados.
static void atualizar_dados(void) {
  if (view == V_BUSCA && consulta[0] && gerBusca != spotpessoa_geracao()) {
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
  if (view == V_JDET) {
    if (idx < 0) {
      jorNotas = jorOpcoes = 0;
      ir_raiz();
    } else {
      reconstruir_rail_jdet(0);
      if (foco >= B_FILME0)
        foco = recuperar(B_FILME0, jdetNMap, jdetNMap ? B_FILME0 : B_JPIL0 + jorIdx);
      else if (foco >= B_JPIL0 && foco < B_JPIL0 + CACA_MAX)
        foco = B_JPIL0 + jorIdx;
    }
  } else if (view == V_CAT) {
    catalogo_montar();
    if (foco >= K_ITEM0) foco = recuperar(K_ITEM0, catNVis, catNVis ? K_ITEM0 : T_ABA0);
  } else if (view == V_HUB && foco >= B_SUG0 && foco < B_SUG0 + 3)
    foco = recuperar(B_SUG0, nSug, inicial_jornada());
  guardar_foco();
}

void conquistas_evento(const SDL_Event *e) {
  if (!aberto || jornada_sob_pergunta()) return;
  atualizar_dados();
  if (e->type == SDL_KEYDOWN) invalidar_alvos();
  conquistas_evento_(e);
  guardar_foco();
}

int conquistas_teste_itens(int *ids, GfxRect *rs, int max) {
  CQ_INI();
  Item it[MAX_ITENS];
  int n = montar(it), i;
  float k = gfx_escala();
  for (i = 0; i < n && i < max; i++) {
    ids[i] = it[i].id;
    rs[i] = (GfxRect){it[i].r.x * k, it[i].r.y * k, it[i].r.w * k, it[i].r.h * k};
  }
  CQ_FIM();
  return i;
}

void conquistas_desenhar_cristal(float x, float y, float lado, int fam, int nivel, float a) {
  cristal_desenhar(x, y, lado, fam, nivel, CR_METAL_NIVEL, a);
}

static void fundoPagina(float a) {
  GfxRect tela = {0, 0, Q_W, Q_H};
  cor(tela, 0, ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL, a);
  if (ajustes_vidro())
    gfx_luz_canto(tela, 0, 154, 22, 1536, canal(NV_C_HERO_PURPLE, 24), canal(NV_C_HERO_PURPLE, 16),
                  canal(NV_C_HERO_PURPLE, 8), .33f * a);
}

void conquistas_desenhar_foco_trava(void) {
  if (!aberto || view != V_JDET || !focoTrava.id || focoTrava.id != foco ||
      quadroTrava != gfx_quadro_n || !travaui_foco_origem()) return;
  Item item = focoTrava;
  focoTrava.id = 0;
  CQ_INI();
  if (item.id >= B_FILME0) {
    if (item.id - B_FILME0 < jdetNMap) jor_filmes(1, item.id - B_FILME0);
  } else
    jor_item(item, 1);
  CQ_FIM();
}

void conquistas_desenhar(Uint32 agora) {
  (void)agora;
  focoTrava.id = 0;
  float a = anim_suave(entrada);
  if (a < .002f) return;
  CQ_INI();
  fundoPagina(a);
  if (view == V_JDET) detalhe_jornada(a); else ui_desenhar(a);
  Item itens[MAX_ITENS];
  int n = aberto && !jornada_sob_pergunta() ? montar(itens) : 0;
  for (int i = 0; i < n; i++) {
    GfxRect r = itens[i].r;
    ponteiro_alvo(r.x, r.y, r.w, r.h, pt_foco, pt_ativar, itens[i].id, versaoAlvos);
  }
  if (!travaui_cobre_ilha()) relogio(NV_TELA_W - CQ_ANC(REL_MARGEM_D), CQ_ANC(REL_TOPO), 0, a);
  CQ_FIM();
}

// ------------------------------------------------------------ celebracao pos-creditos
// Lote 6 (Fluxo 07): 3 niveis, faixas de raridade, fila de 6 vagas, A-12. Todo o
// codigo esta em celebracao.inc e compila junto deste arquivo em todas as plataformas.
#define CEL_ROTULAR(it) do { if ((it)->n > 1) \
  snprintf((it)->titulo, sizeof (it)->titulo, i18n("%d conquistas novas"), (it)->n); } while (0)
#include "celebracao.inc"

int conquistas_toque_proprio(void) { return aberto && view == V_JDET; }

void conquistas_atualizar(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  celPasso(dt);
  if (!aberto && entrada < .002f) {
    entrada = 0;
    jor_mural_liberar();
    return;
  }
  if (aberto) {
    if (view == V_BUSCA) spotpessoa_atualizar(agora);
    atualizar_dados();
  }
  for (int i = 0; i < MAX_FOCOS; i++) {
    float ativo = (float)(aberto && !pn_fora && foco == i);
    focos[i] = red ? ativo : pn_anda(&focosV[i], focos[i], ativo, dt);
  }
  if (view == V_JDET) jor_passo(dt, red);
  ui_passo(f07_dt(dt), red, agora);
  entrada = fusao_rampa(entrada, (float)aberto, dt, aberto ? ABRIR_MS : FECHAR_MS);
}
