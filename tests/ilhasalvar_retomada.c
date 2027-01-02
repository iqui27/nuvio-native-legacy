// Retomada de "Onde o + salva?" apos reinicio e fila remota single-flight.
// Compila salvos.c e ilhasalvar.c reais sem rede, sem disco e sem GL.
//
//   bash tests/ilhasalvar_retomada.sh
#define SDL_MAIN_HANDLED
#include "salvos.h"
#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "descoberta.h"
#include "idioma.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "sessao.h"
#include "simkl.h"
#include "simklauth.h"
#include "trakt.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Stubs e implementacao real de ilhasalvar.c.
int trakt_operacao_estado(int tipo);
#include "../src/ilhasalvar.c"
#include "../src/amigoperfil.c"

// ------------------------------------------------------------------ relogio
static Uint32 fakeTicks = 1000u;
Uint32 SDL_GetTicks(void) { return fakeTicks; }

// ------------------------------------------------------------------ disco EM MEMORIA
#define NARQ 32
static struct {
  char nome[64];
  char *c;
} arqs[NARQ];

static int achaArq(const char *nome) {
  for (int i = 0; i < NARQ; i++)
    if (arqs[i].c && !strcmp(arqs[i].nome, nome)) return i;
  return -1;
}

static void limparArqs(void) {
  for (int i = 0; i < NARQ; i++) {
    free(arqs[i].c);
    arqs[i].c = NULL;
    arqs[i].nome[0] = 0;
  }
}

const char *dados_dir(void) { return "/mem"; }

char *dados_ler(const char *nome) {
  int i = achaArq(nome);
  if (i < 0 || !arqs[i].c) return NULL;
  size_t n = strlen(arqs[i].c);
  char *out = (char *)malloc(n + 1);
  assert(out);
  memcpy(out, arqs[i].c, n + 1);
  return out;
}

int dados_gravar(const char *nome, const char *conteudo) {
  int i = achaArq(nome);
  if (i < 0) {
    for (int j = 0; j < NARQ; j++) {
      if (!arqs[j].c) { i = j; break; }
    }
    assert(i >= 0);
    snprintf(arqs[i].nome, sizeof arqs[i].nome, "%s", nome);
  }
  free(arqs[i].c);
  size_t n = strlen(conteudo);
  arqs[i].c = (char *)malloc(n + 1);
  assert(arqs[i].c);
  memcpy(arqs[i].c, conteudo, n + 1);
  return 1;
}

int dados_apagar(const char *nome) {
  int i = achaArq(nome);
  if (i < 0) return 0;
  free(arqs[i].c);
  arqs[i].c = NULL;
  arqs[i].nome[0] = 0;
  return 1;
}

static int arqTem(const char *nome) { return achaArq(nome) >= 0; }

// ------------------------------------------------------------------ catalogo
#define TEST_CAT_CAP 64
static CatItem cat[TEST_CAT_CAP];
static int catN = 4;

static CatItem fazerItem(int num, const char *tipo) {
  CatItem ci;
  memset(&ci, 0, sizeof ci);
  snprintf(ci.imdb, sizeof ci.imdb, "tt9%06d", num);
  snprintf(ci.tipo, sizeof ci.tipo, "%s", tipo && tipo[0] ? tipo : "movie");
  snprintf(ci.titulo, sizeof ci.titulo, "Ficticio %d", num);
  return ci;
}

static void registrarCatalogo(const CatItem *ci) {
  if (!ci || !ci->imdb[0]) return;
  if (cat_indice_por_imdb(ci->imdb) >= 0) return;
  assert(catN < TEST_CAT_CAP);
  cat[catN++] = *ci;
}

static void iniciarCatalogo(void) {
  static const struct {
    const char *imdb;
    const char *tipo;
    const char *titulo;
  } seed[4] = {
    {"tt2543164", "movie",  "Arrival"},
    {"tt0078748", "series", "Alien"},
    {"tt0133093", "movie",  "Matrix"},
    {"tt0816692", "movie",  "Interstellar"},
  };
  memset(cat, 0, sizeof cat);
  catN = 4;
  for (int i = 0; i < 4; i++) {
    snprintf(cat[i].imdb, sizeof cat[i].imdb, "%s", seed[i].imdb);
    snprintf(cat[i].tipo, sizeof cat[i].tipo, "%s", seed[i].tipo);
    snprintf(cat[i].titulo, sizeof cat[i].titulo, "%s", seed[i].titulo);
  }
}

static void zerarMarcasCatalogo(void) {
  for (int i = 0; i < catN; i++) {
    cat[i].naLista = 0;
    cat[i].fontes = 0;
    cat[i].listaFontes = 0;
  }
}

int cat_n(void) { return catN; }
const CatItem *cat_item(int i) { return i >= 0 && i < catN ? &cat[i] : NULL; }

int cat_indice_por_imdb(const char *imdb) {
  if (!imdb || !imdb[0]) return -1;
  for (int i = 0; i < catN; i++)
    if (salvos_mesmo_titulo(cat[i].imdb, imdb)) return i;
  return -1;
}

int cat_definir_na_lista_na_fonte_imdb(const char *imdb, int naLista, int fonte);

static unsigned bitListaCatFonte(int fonte) {
  if (fonte == CAT_FONTE_TRAKT) return 1u << AJ_SALVOS_TRAKT;
  if (fonte == CAT_FONTE_SIMKL) return 1u << AJ_SALVOS_SIMKL;
  if (fonte == CAT_FONTE_NUVIO) return 1u << AJ_SALVOS_LOCAL;
  return 0;
}

static void sincronizarFontesCat(int i) {
  cat[i].fontes = ((cat[i].listaFontes & (1u << AJ_SALVOS_LOCAL)) ? CAT_FONTE_NUVIO : 0) |
                  ((cat[i].listaFontes & (1u << AJ_SALVOS_TRAKT)) ? CAT_FONTE_TRAKT : 0) |
                  ((cat[i].listaFontes & (1u << AJ_SALVOS_SIMKL)) ? CAT_FONTE_SIMKL : 0);
  cat[i].naLista = cat[i].listaFontes != 0;
}

static void definirNaListaFonteCat(int i, int naLista, int fonte) {
  unsigned bit = 1u << fonte;
  if (naLista) cat[i].listaFontes |= bit;
  else cat[i].listaFontes &= ~(bit | (1u << AJ_SALVOS_LOCAL));
  sincronizarFontesCat(i);
}

void cat_definir_na_lista(int i, int naLista) {
  if (i < 0 || i >= catN) return;
  definirNaListaFonteCat(i, naLista, ajustes_fonte_biblioteca());
}

int cat_definir_na_lista_imdb(const char *imdb, int naLista) {
  return cat_definir_na_lista_na_fonte_imdb(imdb, naLista, ajustes_fonte_biblioteca());
}

int cat_definir_na_lista_na_fonte_imdb(const char *imdb, int naLista, int fonte) {
  int mud = 0;
  if (fonte < AJ_SALVOS_LOCAL || fonte > AJ_SALVOS_SIMKL) return 0;
  for (int i = 0; i < catN; i++) {
    if (salvos_mesmo_titulo(cat[i].imdb, imdb)) {
      definirNaListaFonteCat(i, naLista, fonte);
      mud++;
    }
  }
  return mud;
}

int cat_marcar_fonte_imdb(const char *imdb, int fonte) {
  int mud = 0;
  unsigned bit = bitListaCatFonte(fonte);
  if (!bit) return 0;
  for (int i = 0; i < catN; i++) {
    if (salvos_mesmo_titulo(cat[i].imdb, imdb)) {
      cat[i].listaFontes |= bit;
      sincronizarFontesCat(i);
      mud++;
    }
  }
  return mud;
}

// ------------------------------------------------------------------ ajustes / contas
static int ajDest = AJ_SALVOS_LOCAL;
static int traktAtivo = 1;
static int simklAtivo = 1;
static int traktSessaoMortaTeste;
static int traktRecusadaTeste;
static int simklPtwContem = 1;
static int simklPtwPronto = 1;
static int simklPtwConclusivo = 1;
static int simklPtwEscrito;

int layout_modo_mobile(void) { return 0; }
int ajustes_fonte_biblioteca(void) {
  return ajustes_fonte_resolver(ajDest, traktAtivo, simklAtivo);
}
void ajustes_definir_salvos_destino(int destino) { ajDest = destino; }
int ajustes_salvos_no_trakt(void) { return ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT; }
int ajustes_salvos_no_simkl(void) { return ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL; }
int trakt_ativo(void) { return traktAtivo; }
int trakt_sessao_e_morta(void) { return traktSessaoMortaTeste; }
int trakt_recusada(void) { return traktRecusadaTeste; }
int simkl_ativo(void) { return simklAtivo; }
int simkl_na_plantowatch(const char *imdb) { (void)imdb; return simklPtwContem; }
int simkl_plantowatch_pronto(void) { return simklPtwPronto; }
int simkl_plantowatch_conclusivo(void) { return simklPtwPronto && simklPtwConclusivo; }
int simkl_plantowatch_remocao_provada(const char *imdb) {
  (void)imdb;
  return simklPtwContem && (simkl_plantowatch_conclusivo() || simklPtwEscrito);
}
int sessao_logada(void) { return 1; }
const char *i18n(const char *s) { return s ? s : ""; }
void desc_remontar_fileiras(void) {}
static char atividadeLog[256][24];
static int atividadeAdd[256];
static int nAtividadeLog;
void atividade_salvo(const CatItem *ci, int salvar) {
  if (!ci || nAtividadeLog >= 256) return;
  salvos_id_titulo(ci->imdb, atividadeLog[nAtividadeLog], sizeof atividadeLog[nAtividadeLog]);
  atividadeAdd[nAtividadeLog] = !!salvar;
  nAtividadeLog++;
}

// ------------------------------------------------------------------ ilha stubs
static int ilhaTemAviso;
static char ilhaChave[64];
static int ilhaModalAberto;
static int ilhaModalVisivel;

void ilha_avisar_ex(const IlhaAvisoEx *a) {
  ilhaTemAviso = 1;
  snprintf(ilhaChave, sizeof ilhaChave, "%s", a && a->chave ? a->chave : "");
}

void ilha_retirar(const char *chave) {
  if (ilhaTemAviso && chave && !strcmp(ilhaChave, chave)) {
    ilhaTemAviso = 0;
    ilhaChave[0] = 0;
  }
}

int ilha_tem(const char *chave) {
  return ilhaTemAviso && chave && !strcmp(ilhaChave, chave);
}

int ilha_modal_aberto(void) { return ilhaModalAberto; }
int ilha_modal_visivel(void) { return ilhaModalVisivel; }
static IlhaAcao ultimaAcao;
static void *ultimaAcaoCtx;
static int temUltimaAcao;
void ilhaacao_feita(const IlhaAcao *a) {
  free(ultimaAcaoCtx);
  ultimaAcaoCtx = NULL;
  if (!a) return;
  ultimaAcao = *a;
  if (a->ctx && a->ctxN) {
    ultimaAcaoCtx = malloc(a->ctxN);
    assert(ultimaAcaoCtx != NULL);
    memcpy(ultimaAcaoCtx, a->ctx, a->ctxN);
    ultimaAcao.ctx = ultimaAcaoCtx;
  }
  temUltimaAcao = 1;
}
static void desfazerAgora(void) {
  void *ctx;
  assert(temUltimaAcao && ultimaAcao.desfazer);
  assert(ultimaAcao.voltarMantem);
  temUltimaAcao = 0;
  ctx = ultimaAcaoCtx;
  ultimaAcaoCtx = NULL;
  ultimaAcao.desfazer(ctx);
  free(ctx);
}

static void copiarAcaoAtual(IlhaAcao *dst, void **dstCtx) {
  assert(temUltimaAcao && ultimaAcaoCtx && ultimaAcao.ctxN);
  *dst = ultimaAcao;
  *dstCtx = malloc(ultimaAcao.ctxN);
  assert(*dstCtx != NULL);
  memcpy(*dstCtx, ultimaAcaoCtx, ultimaAcao.ctxN);
  dst->ctx = *dstCtx;
}

// ------------------------------------------------------------------ remote spies
typedef struct {
  char id[24];
  char tipo[8];
  int add;
} RemoteWrite;

static RemoteWrite traktLog[256];
static RemoteWrite simklLog[256];
static int nTraktLog;
static int nSimklLog;
static int traktSingleFlight;
static int simklSingleFlight;
static int traktOpEstado;
static int simklOpEstado;
static int traktFalharSync;
static int simklFalharSync;
static int traktProximoAddCriou = 1;
typedef struct {
  int usado;
  uint64_t autoria;
  char id[24];
  char tipo[8];
} TraktCriacaoTeste;
static TraktCriacaoTeste traktCriacoes[32];
static int traktCriacaoRodizio;
static char traktTokenTest[128];
static char simklTokenTest[400];

int trakt_conta_assinatura(char out[65]) {
  Sha s;
  unsigned char dig[32];
  if (!traktTokenTest[0]) return 0;
  sha_ini(&s);
  sha_add(&s, (const unsigned char *)traktTokenTest, strlen(traktTokenTest));
  sha_fim(&s, dig);
  hex(dig, 32, out);
  memset(dig, 0, sizeof dig);
  memset(&s, 0, sizeof s);
  return 1;
}

unsigned long long simklauth_credencial_copiar(char *dst, size_t tam) {
  if (dst && tam) snprintf(dst, tam, "%s", simklTokenTest);
  return 1;
}

int trakt_operacao_estado(int tipo) { return tipo == 1 ? traktOpEstado : 0; }
int simkl_lista_estado(void) { return simklOpEstado; }

static int imdbValidoSimklStub(const char *s) {
  int i;
  if (!s || s[0] != 't' || s[1] != 't' || !s[2]) return 0;
  for (i = 2; s[i] && s[i] != ':'; i++) if (s[i] < '0' || s[i] > '9') return 0;
  return i < 20;
}

static int traktWriteImpl(const char *imdb, const char *tipo, int adicionar,
                          uint64_t autoria) {
  if (!traktAtivo || !imdb || imdb[0] != 't') return 0;
  if (traktSingleFlight && traktOpEstado == 1) return 0;
  if (traktFalharSync > 0) {
    traktFalharSync--;
    traktOpEstado = 3;
    return 0;
  }
  assert(nTraktLog < 256);
  salvos_id_titulo(imdb, traktLog[nTraktLog].id, sizeof traktLog[nTraktLog].id);
  snprintf(traktLog[nTraktLog].tipo, sizeof traktLog[nTraktLog].tipo, "%s",
           tipo && tipo[0] ? tipo : "movie");
  traktLog[nTraktLog].add = !!adicionar;
  nTraktLog++;
  if (adicionar) {
    if (traktProximoAddCriou && autoria) {
      int livre = -1;
      for (int i = 0; i < 32; i++) {
        if (traktCriacoes[i].usado && traktCriacoes[i].autoria == autoria) { livre = i; break; }
        if (livre < 0 && !traktCriacoes[i].usado) livre = i;
      }
      if (livre < 0) livre = traktCriacaoRodizio++ % 32;
      memset(&traktCriacoes[livre], 0, sizeof traktCriacoes[livre]);
      traktCriacoes[livre].usado = 1;
      traktCriacoes[livre].autoria = autoria;
      snprintf(traktCriacoes[livre].id, sizeof traktCriacoes[livre].id, "%s", traktLog[nTraktLog - 1].id);
      snprintf(traktCriacoes[livre].tipo, sizeof traktCriacoes[livre].tipo, "%s", traktLog[nTraktLog - 1].tipo);
    }
    traktProximoAddCriou = 1;
  } else {
    for (int i = 0; i < 32; i++)
      if (traktCriacoes[i].usado &&
          !strcmp(traktCriacoes[i].id, traktLog[nTraktLog - 1].id) &&
          !strcmp(traktCriacoes[i].tipo, traktLog[nTraktLog - 1].tipo))
        memset(&traktCriacoes[i], 0, sizeof traktCriacoes[i]);
  }
  traktOpEstado = traktSingleFlight ? 1 : 2;
  return 1;
}

int trakt_watchlist_tipo(const char *imdb, const char *tipo, int adicionar) {
  return traktWriteImpl(imdb, tipo, adicionar, 0);
}

int trakt_watchlist_tipo_autoria(const char *imdb, const char *tipo, int adicionar,
                                 uint64_t autoria) {
  return traktWriteImpl(imdb, tipo, adicionar, autoria);
}

int trakt_watchlist_criou(const char *imdb, const char *tipo, uint64_t autoria) {
  char id[24];
  if (!imdb || !autoria || traktOpEstado != 2) return 0;
  salvos_id_titulo(imdb, id, sizeof id);
  for (int i = 0; i < 32; i++)
    if (traktCriacoes[i].usado && traktCriacoes[i].autoria == autoria &&
        !strcmp(id, traktCriacoes[i].id) &&
        !strcmp(tipo && tipo[0] ? tipo : "movie", traktCriacoes[i].tipo))
      return 1;
  return 0;
}

int simkl_lista_tipo(const char *imdb, const char *tipo, int adicionar) {
  if (!simklAtivo || !imdbValidoSimklStub(imdb) ||
      (!adicionar && !simkl_plantowatch_remocao_provada(imdb))) {
    simklOpEstado = SMK_OP_FALHA;
    return 0;
  }
  if (simklSingleFlight && simklOpEstado == SMK_OP_PENDENTE) return 0;
  if (simklFalharSync > 0) {
    simklFalharSync--;
    simklOpEstado = SMK_OP_FALHA;
    return 0;
  }
  assert(nSimklLog < 256);
  salvos_id_titulo(imdb, simklLog[nSimklLog].id, sizeof simklLog[nSimklLog].id);
  snprintf(simklLog[nSimklLog].tipo, sizeof simklLog[nSimklLog].tipo, "%s",
           tipo && tipo[0] ? tipo : "movie");
  simklLog[nSimklLog].add = !!adicionar;
  nSimklLog++;
  simklOpEstado = simklSingleFlight ? SMK_OP_PENDENTE : SMK_OP_CONFIRMADA;
  return 1;
}

int simkl_lista_criou(const char *imdb, const char *tipo) {
  (void)imdb; (void)tipo;
  return 0;
}

// ------------------------------------------------------------------ helpers
static void limparEspioes(void) {
  nTraktLog = nSimklLog = 0;
  traktOpEstado = 0;
  simklOpEstado = SMK_OP_NENHUMA;
  traktFalharSync = 0;
  simklFalharSync = 0;
}

static void resetCenario(int perfil) {
  limparArqs();
  iniciarCatalogo();
  ajDest = AJ_SALVOS_LOCAL;
  traktAtivo = 1;
  simklAtivo = 1;
  traktSingleFlight = 0;
  simklSingleFlight = 0;
  traktSessaoMortaTeste = 0;
  traktRecusadaTeste = 0;
  traktProximoAddCriou = 1;
  memset(traktCriacoes, 0, sizeof traktCriacoes);
  simklPtwContem = 1;
  simklPtwPronto = 1;
  simklPtwConclusivo = 1;
  simklPtwEscrito = 0;
  fakeTicks = 1000u;
  ilhaTemAviso = 0;
  ilhaChave[0] = 0;
  ilhaModalAberto = 0;
  ilhaModalVisivel = 0;
  free(ultimaAcaoCtx);
  ultimaAcaoCtx = NULL;
  temUltimaAcao = 0;
  nAtividadeLog = 0;
  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-a");
  snprintf(simklTokenTest, sizeof simklTokenTest, "simkl-conta-a");
  limparEspioes();
  ilhasalvar_abrir_sessao();
  salvos_esquecer();
  salvos_perfil(perfil == 1 ? 2 : 1);
  salvos_perfil(perfil);
  salvos_iniciar();
  assert(salvos_n() == 0);
}

static void reiniciarApp(int perfil) {
  simklPtwEscrito = 0;
  ilhaTemAviso = 0;
  ilhaChave[0] = 0;
  ilhaModalAberto = 0;
  ilhaModalVisivel = 0;
  zerarMarcasCatalogo();
  ilhasalvar_abrir_sessao();
  salvos_perfil(perfil == 1 ? 2 : 1);
  salvos_perfil(perfil);
  salvos_iniciar();
}

static void trocarPerfil(int novoPerfil) {
  ilhaTemAviso = 0;
  ilhaChave[0] = 0;
  ilhaModalAberto = 0;
  ilhaModalVisivel = 0;
  zerarMarcasCatalogo();
  ilhasalvar_abrir_sessao();
  salvos_perfil(novoPerfil);
  salvos_iniciar();
}

static int uniaoTem(const char *imdb) {
  SalvosEntrada ent[64];
  int n = salvos_uniao(ent, 64);
  for (int i = 0; i < n; i++) {
    if (ent[i].local >= 0) {
      const SalvoItem *si = salvos_item(ent[i].local);
      if (si && salvos_mesmo_titulo(si->id, imdb)) return 1;
    }
    if (ent[i].cat >= 0) {
      const CatItem *ci = cat_item(ent[i].cat);
      if (ci && salvos_mesmo_titulo(ci->imdb, imdb)) return 1;
    }
  }
  return 0;
}

// ------------------------------------------------------------------ casos 1..10
static void caso1_trakt_apos_reinicio(void) {
  resetCenario(1);
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1); // Arrival
  assert(salvos_tem(cat[0].imdb));

  reiniciarApp(1);
  limparEspioes();

  assert(ilhasalvar_perguntar(&cat[1], 1) == 1); // Alien
  assert(ilhasalvar_pergunta_aberta());
  ilhasalvar_acao("salvar:onde", 2); // Trakt

  assert(!ilhasalvar_pergunta_aberta());
  assert(nTraktLog == 2 && nSimklLog == 0);
  assert(!strcmp(traktLog[0].id, "tt2543164") && !strcmp(traktLog[0].tipo, "movie") && traktLog[0].add == 1);
  assert(!strcmp(traktLog[1].id, "tt0078748") && !strcmp(traktLog[1].tipo, "series") && traktLog[1].add == 1);
  assert((cat[0].listaFontes & (1u << AJ_SALVOS_TRAKT)) != 0);
  assert((cat[1].listaFontes & (1u << AJ_SALVOS_TRAKT)) != 0);
  assert(uniaoTem("tt2543164") && uniaoTem("tt0078748"));
  assert(arqTem("salvar-perguntado.txt") && !arqTem("salvar-pendente.txt"));
  puts("caso 1 OK: A -> reiniciar -> B -> Trakt envia A e B");
}

static void caso2_simkl_single_flight(void) {
  resetCenario(1);
  simklSingleFlight = 1;

  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  reiniciarApp(1);
  limparEspioes();

  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  ilhasalvar_acao("salvar:onde", 3); // Simkl

  assert(nSimklLog == 1 && nTraktLog == 0);
  assert(!strcmp(simklLog[0].id, "tt2543164") && !strcmp(simklLog[0].tipo, "movie") && simklLog[0].add == 1);
  assert(simklOpEstado == SMK_OP_PENDENTE);

  // Enquanto ocupado, passo nao pode duplicar nem perder B.
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1);

  // Ao concluir A, proximo passo drena B imediatamente.
  simklOpEstado = SMK_OP_CONFIRMADA;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 2 && nTraktLog == 0);
  assert(!strcmp(simklLog[1].id, "tt0078748") && !strcmp(simklLog[1].tipo, "series") && simklLog[1].add == 1);
  assert(uniaoTem("tt2543164") && uniaoTem("tt0078748"));
  puts("caso 2 OK: A -> reiniciar -> B -> Simkl drena respeitando single-flight");
}

static void caso3_dedup_episodio(void) {
  resetCenario(1);
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);

  reiniciarApp(1);
  limparEspioes();

  CatItem ep = cat[0];
  snprintf(ep.imdb, sizeof ep.imdb, "tt2543164:1:1");
  snprintf(ep.tipo, sizeof ep.tipo, "series");
  assert(ilhasalvar_perguntar(&ep, 1) == 1);
  ilhasalvar_acao("salvar:onde", 2);

  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, "tt2543164") && traktLog[0].add == 1);
  puts("caso 3 OK: mesmo titulo com sufixo :1:1 deduplica apos reinicio");
}

static void caso4_remocao_antes_de_responder(void) {
  // 4a: salva A -> reinicia -> remove A antes de salvar B -> salva B -> Trakt.
  resetCenario(1);
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  reiniciarApp(1);
  assert(!ilhasalvar_perguntar(&cat[0], 0));
  salvos_definir(&cat[0], 0);
  assert(!salvos_tem(cat[0].imdb));
  limparEspioes();
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, "tt0078748"));
  assert(!salvos_tem(cat[0].imdb) && !uniaoTem(cat[0].imdb));

  // 4b: salva A -> reinicia -> salva B -> remove A antes de escolher -> Trakt.
  resetCenario(1);
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  reiniciarApp(1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  assert(!ilhasalvar_perguntar(&cat[0], 0));
  salvos_definir(&cat[0], 0);
  limparEspioes();
  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, "tt0078748"));
  assert(!salvos_tem(cat[0].imdb) && !uniaoTem(cat[0].imdb));

  // 4c: salva A -> reinicia -> remove A diretamente em salvos_definir -> salva B -> Trakt.
  resetCenario(1);
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  reiniciarApp(1);
  salvos_definir(&cat[0], 0);
  limparEspioes();
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, "tt0078748"));
  assert(!salvos_tem(cat[0].imdb) && !uniaoTem(cat[0].imdb));
  puts("caso 4 OK: remocao previa ou tardia antes de responder nao ressuscita A");
}

static void caso5_isolamento_perfis(void) {
  resetCenario(1);
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1); // Perfil 1 salva Arrival

  trocarPerfil(2);
  limparEspioes();
  assert(salvos_perfil_atual() == 2 && salvos_n() == 0);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1); // Perfil 2 salva Alien
  ilhasalvar_acao("salvar:onde", 2); // Trakt no Perfil 2

  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, "tt0078748"));
  assert(salvos_tem(cat[1].imdb) && !salvos_tem(cat[0].imdb) && salvos_n() == 1);

  trocarPerfil(1);
  assert(salvos_tem(cat[0].imdb) && !salvos_tem(cat[1].imdb) && salvos_n() == 1);
  puts("caso 5 OK: perfil 2 nao envia pendencia do perfil 1");
}

static void caso6_ida_e_volta_perfil(void) {
  resetCenario(1);
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1); // Perfil 1 salva Arrival

  trocarPerfil(2);
  trocarPerfil(1);
  limparEspioes();

  assert(ilhasalvar_perguntar(&cat[1], 1) == 1); // Perfil 1 salva Alien
  ilhasalvar_acao("salvar:onde", 2);

  assert(nTraktLog == 2);
  assert(!strcmp(traktLog[0].id, "tt2543164") && !strcmp(traktLog[1].id, "tt0078748"));
  puts("caso 6 OK: ida e volta de perfil preserva pendencia do perfil 1");
}

static void caso7_segundo_mais_mesma_sessao(void) {
  resetCenario(1);
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  ilhasalvar_acao("salvar:onde", 2);

  assert(nTraktLog == 2);
  assert(!strcmp(traktLog[0].id, "tt2543164") && !strcmp(traktLog[1].id, "tt0078748"));
  puts("caso 7 OK: segundo + na mesma sessao com pergunta aberta envia ambos");
}

static void caso8_desfazer_cancela_fila_remota(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);

  reiniciarApp(1);
  limparEspioes();

  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, "tt2543164"));
  assert(traktOpEstado == 1); // Arrival em voo, Alien na fila

  // Usuario desfaz/remove Alien antes da primeira escrita terminar.
  ilhasalvar_executar(&cat[1], 0);
  assert(!salvos_tem(cat[1].imdb));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  fakeTicks += 150;
  ilhasalvar_passo(fakeTicks);

  for (int i = 0; i < nTraktLog; i++) {
    if (!strcmp(traktLog[i].id, "tt0078748"))
      assert(traktLog[i].add == 0);
  }
  assert(salvos_tem(cat[0].imdb) && !salvos_tem(cat[1].imdb));
  puts("caso 8 OK: desfazer/remover cancela item ainda na fila remota");
}

static void caso9_multiplos_reinicios_single_flight(void) {
  resetCenario(1);
  traktSingleFlight = 1;

  assert(ilhasalvar_perguntar(&cat[0], 1) == 1); // Arrival
  reiniciarApp(1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1); // Alien
  reiniciarApp(1);
  limparEspioes();

  assert(ilhasalvar_perguntar(&cat[2], 1) == 1); // Matrix
  ilhasalvar_acao("salvar:onde", 2);

  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, "tt2543164"));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, "tt0078748"));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 3 && !strcmp(traktLog[2].id, "tt0133093"));
  assert(uniaoTem("tt2543164") && uniaoTem("tt0078748") && uniaoTem("tt0133093"));
  puts("caso 9 OK: multiplos reinicios drenam A, B e C em ordem");
}

static void caso10_marcador_legado(void) {
  resetCenario(1);
  assert(dados_gravar("salvos-intro.txt", "1\n"));
  assert(dados_gravar("salvar-pendente.txt", "1\n"));

  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  ilhasalvar_acao("salvar:onde", 2);

  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, "tt0078748"));
  assert(arqTem("salvar-perguntado.txt") && !arqTem("salvar-pendente.txt"));
  puts("caso 10 OK: marcador legado 1\\n compatibilizado sem fantasma");
}

static void caso11_acima_do_limite_antigo_e_perfis(void) {
  resetCenario(1);
  CatItem p1[25], p2[6];
  for (int i = 0; i < 24; i++) {
    p1[i] = fazerItem(i + 1, (i % 2) ? "series" : "movie");
    registrarCatalogo(&p1[i]);
    assert(ilhasalvar_perguntar(&p1[i], 1) == 1);
    if (i == 11) reiniciarApp(1);
  }

  trocarPerfil(2);
  limparEspioes();
  for (int i = 0; i < 6; i++) {
    p2[i] = fazerItem(101 + i, (i % 2) ? "movie" : "series");
    registrarCatalogo(&p2[i]);
    assert(ilhasalvar_perguntar(&p2[i], 1) == 1);
  }
  assert(ilhasalvar_pergunta_aberta());
  ilhasalvar_acao("salvar:onde", 2); // Trakt no Perfil 2

  assert(nTraktLog == 6 && nSimklLog == 0);
  for (int i = 0; i < 6; i++) {
    assert(!strcmp(traktLog[i].id, p2[i].imdb));
    assert(uniaoTem(p2[i].imdb));
  }
  assert(!arqTem("salvar-fila-remota.txt"));
  // Pendencias do Perfil 1 nao podem ter sido apagadas pela resposta do Perfil 2.
  assert(arqTem("salvar-pendente.txt"));
  {
    char *pend = dados_ler("salvar-pendente.txt");
    assert(pend);
    for (int i = 0; i < 24; i++) assert(strstr(pend, p1[i].imdb) != NULL);
    for (int i = 0; i < 6; i++) assert(strstr(pend, p2[i].imdb) == NULL);
    free(pend);
  }

  // Perfil 1 retorna, salva o 25o item e a pergunta ainda deve abrir para ele.
  trocarPerfil(1);
  limparEspioes();
  simklSingleFlight = 1;
  p1[24] = fazerItem(25, "series");
  registrarCatalogo(&p1[24]);
  assert(ilhasalvar_perguntar(&p1[24], 1) == 1);
  assert(ilhasalvar_pergunta_aberta());
  ilhasalvar_acao("salvar:onde", 3); // Simkl no Perfil 1

  assert(nSimklLog == 1 && nTraktLog == 0);
  for (int step = 0; step < 30 && nSimklLog < 25; step++) {
    simklOpEstado = SMK_OP_CONFIRMADA;
    fakeTicks += 16;
    ilhasalvar_passo(fakeTicks);
  }
  simklOpEstado = SMK_OP_CONFIRMADA;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);

  assert(nTraktLog == 0 && nSimklLog == 25);
  for (int i = 0; i < 25; i++) {
    assert(!strcmp(simklLog[i].id, p1[i].imdb));
    assert(!strcmp(simklLog[i].tipo, p1[i].tipo));
    assert(simklLog[i].add == 1);
    assert(uniaoTem(p1[i].imdb));
  }
  assert(!arqTem("salvar-pendente.txt") && !arqTem("salvar-fila-remota.txt"));
  puts("caso 11 OK: >16 pendencias entre dois perfis preservam e drenam 25 + 6 itens");
}

static void caso12_falha_envio_assincrono_e_recuperacao(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  reiniciarApp(1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[2], 1) == 1);
  limparEspioes();

  ilhasalvar_acao("salvar:onde", 2); // Trakt
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, "tt2543164"));
  assert(arqTem("salvar-fila-remota.txt"));

  // Envio assincrono de A falha: precisa permanecer no disco e esperar 200 ms.
  traktOpEstado = 3;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1);
  assert(arqTem("salvar-fila-remota.txt"));

  fakeTicks += 100;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1);

  fakeTicks += 110;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, "tt2543164") && traktOpEstado == 1);

  // Confirma A, depois B, depois C.
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 3 && !strcmp(traktLog[2].id, "tt0078748"));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 4 && !strcmp(traktLog[3].id, "tt0133093"));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  for (int i = 0; i < 3; i++) {
    assert((cat[i].listaFontes & (1u << AJ_SALVOS_TRAKT)) != 0);
    assert(uniaoTem(cat[i].imdb));
  }
  puts("caso 12 OK: falha assincrona retem A no disco, aguarda backoff e drena A/B/C");
}

static void caso13_falha_persistente_nao_bloqueia_proximo_e_retoma_reinicio(void) {
  resetCenario(1);
  simklSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();

  ilhasalvar_acao("salvar:onde", 3); // Simkl: A sai (#1)
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, "tt2543164"));

  const Uint32 backoffs[5] = {200u, 400u, 800u, 1600u, 3200u};
  for (int tent = 0; tent < 5; tent++) {
    simklOpEstado = SMK_OP_FALHA;
    fakeTicks += 16;
    ilhasalvar_passo(fakeTicks);
    assert(arqTem("salvar-fila-remota.txt"));
    int logsAntes = nSimklLog;
    fakeTicks += backoffs[tent] / 2u;
    ilhasalvar_passo(fakeTicks);
    assert(nSimklLog == logsAntes);
    fakeTicks += backoffs[tent] / 2u + 5u;
    ilhasalvar_passo(fakeTicks);
    if (tent < 4) {
      assert(nSimklLog == logsAntes + 1);
      assert(!strcmp(simklLog[nSimklLog - 1].id, "tt2543164"));
    } else {
      // Apos 5 falhas na sessao, A fica salvo para o proximo arranque e B avanca.
      assert(nSimklLog == logsAntes + 1);
      assert(!strcmp(simklLog[nSimklLog - 1].id, "tt0078748"));
    }
  }

  simklOpEstado = SMK_OP_CONFIRMADA;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 6); // Nao retenta A na mesma sessao.
  assert(uniaoTem(cat[1].imdb));
  {
    char *q = dados_ler("salvar-fila-remota.txt");
    assert(q && strstr(q, cat[0].imdb) != NULL && strstr(q, cat[1].imdb) == NULL);
    free(q);
  }

  // Ao reiniciar o app, A volta a tentar automaticamente no primeiro passo.
  reiniciarApp(1);
  limparEspioes();
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, "tt2543164"));
  simklOpEstado = SMK_OP_CONFIRMADA;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert((cat[0].listaFontes & (1u << AJ_SALVOS_SIMKL)) != 0);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 13 OK: 5 falhas em A nao travam B e retomam A apos reinicio");
}

static void caso14_fechar_app_enquanto_fila_escoa(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  reiniciarApp(1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[2], 1) == 1);
  reiniciarApp(1);
  limparEspioes();

  assert(ilhasalvar_perguntar(&cat[3], 1) == 1);
  ilhasalvar_acao("salvar:onde", 2); // Trakt: A sai em voo (#1)
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb) && traktOpEstado == 1);

  // Fecha app com A ainda em voo: fila inteira precisa reiniciar do item A.
  reiniciarApp(1);
  limparEspioes();
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[1].imdb));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 3 && !strcmp(traktLog[2].id, cat[2].imdb) && traktOpEstado == 1);
  assert(uniaoTem(cat[0].imdb) && uniaoTem(cat[1].imdb));
  {
    char *q = dados_ler("salvar-fila-remota.txt");
    assert(q && !strstr(q, cat[0].imdb) && !strstr(q, cat[1].imdb) &&
           strstr(q, cat[2].imdb) && strstr(q, cat[3].imdb));
    free(q);
  }

  // Novo fechamento com C em voo; reabre com traktAtivo ainda 0 no arranque.
  reiniciarApp(1);
  limparEspioes();
  traktAtivo = 0;
  for (int i = 0; i < 5; i++) {
    fakeTicks += 100;
    ilhasalvar_passo(fakeTicks);
    assert(nTraktLog == 0);
    assert(arqTem("salvar-fila-remota.txt"));
  }

  traktAtivo = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[2].imdb));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[3].imdb));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  assert((cat[2].listaFontes & (1u << AJ_SALVOS_TRAKT)) != 0);
  assert((cat[3].listaFontes & (1u << AJ_SALVOS_TRAKT)) != 0);
  assert(uniaoTem(cat[2].imdb) && uniaoTem(cat[3].imdb));
  for (int i = 0; i < 4; i++) assert(salvos_tem(cat[i].imdb));
  puts("caso 14 OK: fechamento/reabertura no meio da fila retoma exatamente o que faltou");
}

static void caso15_troca_perfil_enquanto_fila_escoa(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[2], 1) == 1);
  limparEspioes();

  ilhasalvar_acao("salvar:onde", 2); // Trakt: Perfil 1 inicia A em voo
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb));

  // Troca para Perfil 2 enquanto fila do Perfil 1 ainda escoa.
  trocarPerfil(2);
  limparEspioes();
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 0);

  // Perfil 2 remover A nao pode cancelar nem apagar A do Perfil 1.
  assert(!ilhasalvar_perguntar(&cat[0], 0));
  assert(arqTem("salvar-fila-remota.txt"));

  trocarPerfil(1);
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb));
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[1].imdb));
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 3 && !strcmp(traktLog[2].id, cat[2].imdb));
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 15 OK: troca de perfil pausa fila do perfil 1 sem perder nem vazar ao perfil 2");
}

static void caso16_falha_sincrona_e_id_nao_imdb(void) {
  // (a) Falha sincrona 2x em A retenta apos backoff e confirma na 3a tentativa.
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  limparEspioes();
  traktFalharSync = 2;

  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 0 && arqTem("salvar-fila-remota.txt"));

  fakeTicks += 205;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 0 && arqTem("salvar-fila-remota.txt"));

  fakeTicks += 405;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb));
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));

  // (b) tmdb:555 fica salvo localmente sem travar Simkl para tt0078748.
  resetCenario(1);
  simklSingleFlight = 1;
  CatItem tmdb;
  memset(&tmdb, 0, sizeof tmdb);
  snprintf(tmdb.imdb, sizeof tmdb.imdb, "tmdb:555");
  snprintf(tmdb.tipo, sizeof tmdb.tipo, "movie");
  snprintf(tmdb.titulo, sizeof tmdb.titulo, "Tmdb Local Only");
  registrarCatalogo(&tmdb);

  assert(ilhasalvar_perguntar(&tmdb, 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();
  ilhasalvar_acao("salvar:onde", 3); // Simkl

  assert(salvos_tem("tmdb:555") && salvos_tem(cat[1].imdb));
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, cat[1].imdb));
  simklOpEstado = SMK_OP_CONFIRMADA;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 16 OK: falha sincrona recupera e ID tmdb:555 nao trava fila Simkl");
}

static void caso17_desfazer_ou_logout_limpa_fila_persistida(void) {
  // (a) Remover B enquanto fila escoa evita reenvio de B mesmo apos reiniciar.
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();

  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb));
  assert(!ilhasalvar_perguntar(&cat[1], 0));
  salvos_definir(&cat[1], 0);
  assert(!salvos_tem(cat[1].imdb));

  reiniciarApp(1);
  limparEspioes();
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb));
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !arqTem("salvar-fila-remota.txt"));

  // (b) Logout (salvos_esquecer) limpa entradas orfas em salvar-fila-remota.txt.
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();
  ilhasalvar_acao("salvar:onde", 2);
  assert(arqTem("salvar-fila-remota.txt"));

  salvos_esquecer();
  reiniciarApp(1);
  limparEspioes();
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 0 && nSimklLog == 0);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 17 OK: remocao e logout limpam fila persistida sem reenvio fantasma");
}


static void caso18_social_recebe_todos_os_primeiros_salvos(void) {
  resetCenario(1);
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[2], 1) == 1);

  ilhasalvar_acao("salvar:onde", 2);

  assert(nAtividadeLog == 3);
  assert(!strcmp(atividadeLog[0], cat[0].imdb) && atividadeAdd[0] == 1);
  assert(!strcmp(atividadeLog[1], cat[1].imdb) && atividadeAdd[1] == 1);
  assert(!strcmp(atividadeLog[2], cat[2].imdb) && atividadeAdd[2] == 1);
  puts("caso 18 OK: Social registra os tres primeiros salvos, nao so o pendente");
}

static void caso19_remocao_enquanto_adicao_esta_em_voo(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();

  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb) && traktLog[0].add == 1);
  assert(traktOpEstado == 1);

  ilhasalvar_executar(&cat[0], 0);
  assert(!salvos_tem(cat[0].imdb));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  fakeTicks += 150;
  ilhasalvar_passo(fakeTicks);
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  fakeTicks += 150;
  ilhasalvar_passo(fakeTicks);

  int temRemocao = 0;
  for (int i = 0; i < nTraktLog; i++)
    if (!strcmp(traktLog[i].id, cat[0].imdb) && traktLog[i].add == 0) temRemocao = 1;
  assert(temRemocao);
  puts("caso 19 OK: remocao cancela a adicao em voo e vai para o provedor");
}

static void caso20_troca_de_conta_nao_reprova_fila(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();

  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb));
  assert(arqTem("salvar-fila-remota.txt"));

  reiniciarApp(1);
  limparEspioes();
  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-b");
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);

  assert(nTraktLog == 0);
  // contrato novo: a troca de conta NAO apaga — os itens ficam suspensos no
  // disco, sem jamais serem entregues a conta substituta. Se a conta original
  // voltar (ou a migracao por renovacao confirmar identidade), retomam.
  assert(arqTem("salvar-fila-remota.txt"));
  { char *f = dados_ler("salvar-fila-remota.txt");
    assert(f && strstr(f, cat[1].imdb));   // pendencia intacta, so suspensa
    free(f); }
  puts("caso 20 OK: fila assinada nao vai a conta substituta e fica suspensa, nao apagada");
}

static void caso21_escrita_externa_entra_na_fila_durante_replay(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();

  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb));
  assert(traktOpEstado == 1);

  salvos_definir(&cat[2], 1);
  assert(ilhasalvar_remoto_fila(&cat[2], 1) == 1);
  assert(nTraktLog == 1);   // nao corta a frente da retomada em voo

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[1].imdb));
  assert(traktOpEstado == 1);

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 3 && !strcmp(traktLog[2].id, cat[2].imdb));
  assert(traktLog[2].add == 1);
  puts("caso 21 OK: escrita da pagina entra na fila atras da retomada");
}


static void caso22_renovacao_legitima_preserva_fila(void) {
  // 22a: reinicio com a fila persistida; a renovacao comprovada reassina antes
  // de o provedor novo voltar a drenar.
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();
  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && traktOpEstado == 1);
  assert(arqTem("salvar-fila-remota.txt"));

  reiniciarApp(1);
  limparEspioes();
  assert(ilhasalvar_remoto_reassinar_renovacao(
           1, AJ_SALVOS_TRAKT, "trakt-conta-a", "trakt-conta-a-renovada") > 0);
  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-a-renovada");

  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb) && traktLog[0].add == 1);
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[1].imdb) && traktLog[1].add == 1);
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));

  // 22b: a mesma renovacao tambem atualiza a operacao ja em voo, nao so as
  // linhas ainda paradas no arquivo.
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();
  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && traktOpEstado == 1);

  assert(ilhasalvar_remoto_reassinar_renovacao(
           1, AJ_SALVOS_TRAKT, "trakt-conta-a", "trakt-conta-a-renovada") > 0);
  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-a-renovada");
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[1].imdb) && traktLog[1].add == 1);
  puts("caso 22 OK: renovacao legitima reassina fila persistida e operacao em voo");
}

static void caso23_prova_errada_nao_reassina_fila(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  assert(ilhasalvar_perguntar(&cat[1], 1) == 1);
  limparEspioes();
  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && traktOpEstado == 1);

  assert(ilhasalvar_remoto_reassinar_renovacao(
           1, AJ_SALVOS_TRAKT, "nao-e-a-credencial-antiga", "trakt-conta-b") == 0);
  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-b");
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);

  assert(nTraktLog == 1);   // so a adicao antiga ja enviada; nada novo sai na conta incerta
  // contrato novo: prova divergente nao reassina E a fila nao se apaga —
  // pendencias ficam suspensas ate a identidade ser confirmada
  assert(arqTem("salvar-fila-remota.txt"));
  puts("caso 23 OK: prova divergente nao reassina; fila suspensa, nao apagada");
}


static void caso24_sessao_morta_pausa_mas_nao_perde_envios(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  limparEspioes();
  ilhasalvar_acao("salvar:onde", 2);
  assert(nTraktLog == 1 && traktOpEstado == 1);

  // Um 401 marca a sessao como morta antes da renovacao terminar. A fila nao
  // pode sair com a credencial recusada, mas tambem nao pode ser descartada.
  traktSessaoMortaTeste = 1;
  salvos_definir(&cat[1], 1);
  assert(ilhasalvar_remoto_fila(&cat[1], 1) == 1);
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  fakeTicks += 1000;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1);
  assert(arqTem("salvar-fila-remota.txt"));

  assert(ilhasalvar_remoto_reassinar_renovacao(
           1, AJ_SALVOS_TRAKT, "trakt-conta-a", "trakt-conta-a-renovada") > 0);
  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-a-renovada");
  traktSessaoMortaTeste = 0;
  traktRecusadaTeste = 0;
  simklPtwContem = 1;
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[1].imdb) && traktLog[1].add == 1);
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 24 OK: sessao morta pausa envios e renovacao retoma sem perda");
}



static void caso25_desconexao_libera_outro_provedor(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  simklSingleFlight = 1;

  salvos_definir(&cat[0], 1);
  salvos_definir(&cat[1], 1);
  filaRemotaGarantirCarregada();
  assert(enfileirarRemoto(1, cat[0].imdb, cat[0].tipo, AJ_SALVOS_TRAKT, 1, 1));
  assert(enfileirarRemoto(1, cat[1].imdb, cat[1].tipo, AJ_SALVOS_SIMKL, 1, 1));
  filaRemotaGravar();

  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb));
  assert(nSimklLog == 0 && traktOpEstado == 1);

  // Trakt desconecta com a escrita em voo. A vaga single-flight nao pode ficar
  // refem de uma credencial ausente: a fila continua pausada para o Trakt, mas
  // o item do Simkl tem de sair na conta dele.
  traktAtivo = 0;
  traktTokenTest[0] = 0;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);

  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, cat[1].imdb));
  assert(nTraktLog == 1);
  puts("caso 25 OK: desconexao de um provedor libera a fila do outro sem reprova cruzada");
}

static void caso26_trakt_recusada_pausa_ate_renovacao(void) {
  resetCenario(1);
  traktSingleFlight = 1;

  salvos_definir(&cat[0], 1);
  filaRemotaGarantirCarregada();
  assert(enfileirarRemoto(1, cat[0].imdb, cat[0].tipo, AJ_SALVOS_TRAKT, 1, 1));
  filaRemotaGravar();

  // Um 401 marcado na credencial significa renovacao pendente. A fila nao pode
  // continuar gastando tentativas com esse access token ate a renovacao voltar.
  traktRecusadaTeste = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 0 && arqTem("salvar-fila-remota.txt"));

  assert(ilhasalvar_remoto_reassinar_renovacao(
           1, AJ_SALVOS_TRAKT, "trakt-conta-a", "trakt-conta-a-renovada") > 0);
  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-a-renovada");
  traktRecusadaTeste = 0;

  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb) && traktLog[0].add == 1);
  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 26 OK: Trakt recusado pausa sem gastar tentativas e renovacao retoma");
}

static void caso27_reinicio_preserva_adicao_em_voo_antes_da_remocao(void) {
  resetCenario(1);
  simklSingleFlight = 1;

  assert(ilhasalvar_perguntar(&cat[0], 1) == 1);
  ilhasalvar_acao("salvar:onde", 3); // Simkl: adicao sai em voo
  assert(nSimklLog == 1 && simklLog[0].add == 1 && simklOpEstado == SMK_OP_PENDENTE);

  // A pessoa desfaz antes da resposta. O arquivo precisa lembrar que a remocao
  // desfaz uma adicao que pode ter chegado ao servidor; apos reinicio nao ha
  // como inferir isso so da ultima linha.
  simklPtwContem = 0;
  ilhasalvar_executar(&cat[0], 0);
  assert(!salvos_tem(cat[0].imdb));

  reiniciarApp(1);
  limparEspioes();
  simklPtwContem = 0;  // Plan to Watch ainda nao carregou no arranque
  simklPtwPronto = 0;

  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, cat[0].imdb) && simklLog[0].add == 1);
  assert(simklOpEstado == SMK_OP_PENDENTE);

  simklOpEstado = SMK_OP_CONFIRMADA;
  simklPtwContem = 1;  // a adicao confirmada entrou no Plan to Watch
  simklPtwEscrito = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 2 && !strcmp(simklLog[1].id, cat[0].imdb) && simklLog[1].add == 0);

  simklOpEstado = SMK_OP_CONFIRMADA;
  simklPtwContem = 0;  // a remocao confirmada saiu do Plan to Watch
  simklPtwEscrito = 0;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 27 OK: reinicio preserva adicao incerta antes da remocao Simkl");
}

static void caso28_remocao_isolada_espera_plantowatch_inicial(void) {
  resetCenario(1);
  simklSingleFlight = 1;
  ajustes_definir_salvos_destino(AJ_SALVOS_SIMKL);

  // O titulo ja estava nos Salvos e no Plan to Watch antes desta sessao. Nao
  // passa por nenhuma adicao: o estado local e so o fixture restaurado.
  salvos_definir(&cat[0], 1);
  simklOpEstado = SMK_OP_PENDENTE;  // outra escrita Simkl segura a fila nesta sessao
  ilhasalvar_executar(&cat[0], 0);
  assert(!salvos_tem(cat[0].imdb));
  assert(nSimklLog == 0);
  assert(arqTem("salvar-fila-remota.txt"));

  reiniciarApp(1);
  limparEspioes();
  simklPtwContem = 0;  // o arranque ainda nao leu o Plan to Watch
  simklPtwPronto = 0;

  // A janela inteira de backoff antiga cabe nestes 10 s. Uma remocao persistida
  // nao pode virar tentativa falha so porque a lista inicial ainda nao chegou.
  for (int i = 0; i < 6; i++) {
    fakeTicks += 2000;
    ilhasalvar_passo(fakeTicks);
  }
  assert(nSimklLog == 0);
  assert(nFilaRemota == 1 && filaRemota[0].tentativas == 0);

  // Quando a leitura real chega e confirma o titulo, a mesma remocao sai.
  simklPtwContem = 1;
  simklPtwPronto = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, cat[0].imdb) && simklLog[0].add == 0);
  simklOpEstado = SMK_OP_CONFIRMADA;
  simklPtwContem = 0;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 28 OK: remocao Simkl isolada espera o Plan to Watch inicial");
}

static void caso29_desfazer_remocao_nao_passa_antes_da_remocao_no_reinicio(void) {
  resetCenario(1);
  simklSingleFlight = 1;
  ajustes_definir_salvos_destino(AJ_SALVOS_SIMKL);

  // O titulo ja estava salvo e presente no Plan to Watch. A remocao sai em voo;
  // a pessoa desfaz antes da resposta, e um titulo independente tambem entra na
  // fila para provar que o bloqueio de ordem e por titulo, nao da fila inteira.
  salvos_definir(&cat[0], 1);
  ilhasalvar_executar(&cat[0], 0);
  assert(!salvos_tem(cat[0].imdb));
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, cat[0].imdb) && simklLog[0].add == 0);
  assert(simklOpEstado == SMK_OP_PENDENTE);

  ilhasalvar_executar(&cat[0], 1);
  assert(salvos_tem(cat[0].imdb));
  ilhasalvar_executar(&cat[1], 1);
  assert(salvos_tem(cat[1].imdb));
  assert(nSimklLog == 1);

  reiniciarApp(1);
  limparEspioes();
  simklPtwContem = 0;
  simklPtwPronto = 0;

  // Antes da leitura inicial, a adicao/desfazer do mesmo titulo nao pode passar
  // na frente da remocao incerta. Um titulo independente continua drenando.
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, cat[1].imdb) && simklLog[0].add == 1);

  simklOpEstado = SMK_OP_CONFIRMADA;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1);

  // A leitura inicial chega com o titulo ainda presente: a remocao antiga sai
  // antes, e so depois o desfazer/adição restaura a intencao final.
  simklPtwContem = 1;
  simklPtwPronto = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 2 && !strcmp(simklLog[1].id, cat[0].imdb) && simklLog[1].add == 0);

  simklOpEstado = SMK_OP_CONFIRMADA;
  simklPtwContem = 0;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 3 && !strcmp(simklLog[2].id, cat[0].imdb) && simklLog[2].add == 1);

  simklOpEstado = SMK_OP_CONFIRMADA;
  simklPtwContem = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 29 OK: desfazer remocao nao passa antes da remocao incerta no reinicio");
}

static void caso30_remocao_ja_aplicada_libera_desfazer_no_reinicio(void) {
  resetCenario(1);
  simklSingleFlight = 1;
  ajustes_definir_salvos_destino(AJ_SALVOS_SIMKL);

  salvos_definir(&cat[0], 1);
  ilhasalvar_executar(&cat[0], 0);
  assert(nSimklLog == 1 && simklLog[0].add == 0 && simklOpEstado == SMK_OP_PENDENTE);
  ilhasalvar_executar(&cat[0], 1);
  assert(salvos_tem(cat[0].imdb));
  assert(nSimklLog == 1);

  reiniciarApp(1);
  limparEspioes();
  simklPtwContem = 0;
  simklPtwPronto = 0;

  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 0);

  // A primeira leitura completa mostra que a remocao em voo ja tinha sido
  // aplicada antes do reinicio. Ela esta satisfeita e nao pode gastar retries;
  // so o desfazer/adição precisa sair para restaurar a intencao final.
  simklPtwPronto = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, cat[0].imdb) && simklLog[0].add == 1);

  simklOpEstado = SMK_OP_CONFIRMADA;
  simklPtwContem = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 30 OK: remocao ja aplicada libera o desfazer sem retry impossivel");
}

static void caso31_cache_inconclusivo_nao_descarta_remocao_isolada(void) {
  resetCenario(1);
  simklSingleFlight = 1;
  ajustes_definir_salvos_destino(AJ_SALVOS_SIMKL);

  // Remocao isolada persistida: o titulo ja estava no provedor antes da sessao.
  salvos_definir(&cat[0], 1);
  simklOpEstado = SMK_OP_PENDENTE;
  ilhasalvar_executar(&cat[0], 0);
  assert(!salvos_tem(cat[0].imdb));
  assert(nSimklLog == 0 && arqTem("salvar-fila-remota.txt"));

  reiniciarApp(1);
  limparEspioes();
  // O cache local ja tem uma resposta pronta, mas ela e velha/truncada ou de
  // outra sessao: pronta nao significa prova atual de ausencia.
  simklPtwContem = 0;
  simklPtwPronto = 1;
  simklPtwConclusivo = 0;

  for (int i = 0; i < 6; i++) {
    fakeTicks += 2000;
    ilhasalvar_passo(fakeTicks);
  }
  assert(nSimklLog == 0);
  assert(nFilaRemota == 1 && filaRemota[0].tentativas == 0);
  assert(arqTem("salvar-fila-remota.txt"));

  // Um titulo independente continua drenando enquanto a remocao espera prova.
  ilhasalvar_executar(&cat[1], 1);
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, cat[1].imdb) && simklLog[0].add == 1);
  simklOpEstado = SMK_OP_CONFIRMADA;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1 && nFilaRemota == 1);

  // Leitura completa e atual: o titulo esta la, entao a remocao sai uma vez.
  simklPtwContem = 1;
  simklPtwConclusivo = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 2 && !strcmp(simklLog[1].id, cat[0].imdb) && simklLog[1].add == 0);
  simklOpEstado = SMK_OP_CONFIRMADA;
  simklPtwContem = 0;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 31 OK: cache inconclusivo nao descarta nem executa remocao isolada");
}

static void caso32_cache_inconclusivo_preserva_ordem_do_desfazer(void) {
  resetCenario(1);
  simklSingleFlight = 1;
  ajustes_definir_salvos_destino(AJ_SALVOS_SIMKL);

  salvos_definir(&cat[0], 1);
  ilhasalvar_executar(&cat[0], 0);
  assert(nSimklLog == 1 && simklLog[0].add == 0 && simklOpEstado == SMK_OP_PENDENTE);
  ilhasalvar_executar(&cat[0], 1);
  ilhasalvar_executar(&cat[1], 1);

  reiniciarApp(1);
  limparEspioes();
  simklPtwContem = 0;
  simklPtwPronto = 1;
  simklPtwConclusivo = 0;

  // Mesmo com o cache pronto, ele nao prova ausencia. O titulo independente
  // passa, mas nenhuma escrita do par remocao/desfazer pode sair por palpite.
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1 && !strcmp(simklLog[0].id, cat[1].imdb) && simklLog[0].add == 1);
  simklOpEstado = SMK_OP_CONFIRMADA;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 1 && nFilaRemota == 2);

  // A leitura completa confirma o titulo: remocao antiga antes, desfazer depois.
  simklPtwContem = 1;
  simklPtwConclusivo = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 2 && !strcmp(simklLog[1].id, cat[0].imdb) && simklLog[1].add == 0);
  simklOpEstado = SMK_OP_CONFIRMADA;
  simklPtwContem = 0;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 3 && !strcmp(simklLog[2].id, cat[0].imdb) && simklLog[2].add == 1);
  simklOpEstado = SMK_OP_CONFIRMADA;
  simklPtwContem = 1;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 32 OK: cache inconclusivo preserva ordem remover/desfazer por titulo");
}

static void caso34_desfazer_amigo_preserva_trakt_preexistente(void) {
  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  // A descoberta ja sabia que o titulo estava na Watchlist do Trakt antes da
  // acao; a lista local desta TV ainda nao tinha o salvo.
  cat[0].naLista = 1;
  cat[0].fontes = CAT_FONTE_TRAKT;
  cat[0].listaFontes = 1u << AJ_SALVOS_TRAKT;
  assert(!salvos_tem(cat[0].imdb));

  traktProximoAddCriou = 0;  // resposta equivalente a existing para item preexistente
  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(salvos_tem(cat[0].imdb));
  desfazerAgora();
  assert(!salvos_tem(cat[0].imdb));

  for (int i = 0; i < nTraktLog; i++)
    assert(!(salvos_mesmo_titulo(traktLog[i].id, cat[0].imdb) && !traktLog[i].add));
  assert(cat[0].naLista && (cat[0].listaFontes & (1u << AJ_SALVOS_TRAKT)));

  // Sem marca remota preexistente, o mesmo desfazer continua sendo o inverso
  // exato: cancela/remove a adicao que ele mesmo causou.
  limparEspioes();
  apAlternarSalvo(cat[1].imdb, cat[1].tipo, cat[1].titulo, cat[1].poster);
  assert(salvos_tem(cat[1].imdb));
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[1].imdb) && traktLog[0].add == 1);
  desfazerAgora();
  assert(!salvos_tem(cat[1].imdb));
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[1].imdb) && traktLog[1].add == 0);
  puts("caso 34 OK: desfazer no perfil de amigo preserva entrada Trakt preexistente");
}

static void caso35_destino_original_estavel_no_desfazer(void) {
  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(salvos_tem(cat[0].imdb));
  assert(nTraktLog == 1 && traktLog[0].add == 1 && nSimklLog == 0);
  assert((cat[0].listaFontes & (1u << AJ_SALVOS_TRAKT)) != 0);

  // O dono pode trocar a fonte da Biblioteca enquanto o aviso com Desfazer
  // continua na tela. O inverso tem de usar o destino capturado no salvar.
  ajustes_definir_salvos_destino(AJ_SALVOS_SIMKL);
  desfazerAgora();

  assert(!salvos_tem(cat[0].imdb));
  assert(nSimklLog == 0);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[0].imdb) && traktLog[1].add == 0);
  assert((cat[0].listaFontes & (1u << AJ_SALVOS_TRAKT)) == 0);
  puts("caso 35 OK: desfazer usa o destino original mesmo apos trocar a fonte");
}

static void caso36_origem_mista_sem_prova_no_destino_remove_adicao(void) {
  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  // naLista e compartilhado com a Agenda e com a uniao de origens. Presenca
  // somente no Simkl nao prova que a Watchlist do Trakt ja tinha o titulo.
  cat[0].naLista = 1;
  cat[0].fontes = CAT_FONTE_SIMKL;
  cat[0].listaFontes = 1u << AJ_SALVOS_SIMKL;
  assert(!salvos_tem(cat[0].imdb));

  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(nTraktLog == 1 && traktLog[0].add == 1);
  desfazerAgora();

  assert(!salvos_tem(cat[0].imdb));
  assert(nTraktLog == 2 && traktLog[1].add == 0);
  assert((cat[0].listaFontes & (1u << AJ_SALVOS_TRAKT)) == 0);
  assert((cat[0].listaFontes & (1u << AJ_SALVOS_SIMKL)) != 0);
  puts("caso 36 OK: origem mista sem prova no destino nao protege a adicao nova");
}

static void caso37_origem_mista_com_prova_no_destino_preserva_fontes(void) {
  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  // O mesmo titulo pode estar no Simkl e no Trakt. So a marca do destino
  // original protege a entrada preexistente; a outra fonte nao pode sumir.
  cat[0].naLista = 1;
  cat[0].fontes = CAT_FONTE_SIMKL | CAT_FONTE_TRAKT;
  cat[0].listaFontes = (1u << AJ_SALVOS_SIMKL) | (1u << AJ_SALVOS_TRAKT);
  assert(!salvos_tem(cat[0].imdb));

  traktProximoAddCriou = 0;  // resposta equivalente a existing para item preexistente
  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(nTraktLog == 1 && traktLog[0].add == 1);
  desfazerAgora();

  assert(!salvos_tem(cat[0].imdb));
  assert(nTraktLog == 1);
  assert((cat[0].listaFontes & (1u << AJ_SALVOS_TRAKT)) != 0);
  assert((cat[0].listaFontes & (1u << AJ_SALVOS_SIMKL)) != 0);
  puts("caso 37 OK: origem mista com prova preserva destino e fonte independente");
}

static void caso33_ausente_so_satisfaz_com_leitura_conclusiva(void) {
  resetCenario(1);
  simklSingleFlight = 1;
  ajustes_definir_salvos_destino(AJ_SALVOS_SIMKL);

  salvos_definir(&cat[0], 1);
  simklOpEstado = SMK_OP_PENDENTE;
  ilhasalvar_executar(&cat[0], 0);
  assert(nSimklLog == 0 && arqTem("salvar-fila-remota.txt"));

  reiniciarApp(1);
  limparEspioes();
  simklPtwContem = 0;
  simklPtwPronto = 1;
  simklPtwConclusivo = 1;

  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nSimklLog == 0);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 33 OK: ausencia em leitura completa/atual satisfaz remocao sem retry");
}

static void caso38_amigo_lista_parcial_preexistente_nao_remove(void) {
  const char *imdb = "tt8800001";  // fora do catalogo: a lista parcial nao o trouxe
  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  // No transporte ficticio o titulo ja existia na conta, entao a resposta da
  // adicao equivale a `existing` e nao prova criacao por ESTA operacao.
  assert(cat_indice_por_imdb(imdb) < 0);
  traktProximoAddCriou = 0;
  apAlternarSalvo(imdb, "movie", "Amigo remoto preexistente", "poster-amigo");
  assert(salvos_tem(imdb));
  assert(nTraktLog == 1 && traktLog[0].add == 1);

  desfazerAgora();
  assert(!salvos_tem(imdb));
  assert(nTraktLog == 1);   // nenhuma remocao remota saiu
  for (int i = 0; i < nTraktLog; i++)
    assert(!(salvos_mesmo_titulo(traktLog[i].id, imdb) && !traktLog[i].add));
  puts("caso 38 OK: amigo com lista parcial/preexistente nao perde entrada remota");
}

static void caso39_adicao_comprovadamente_nova_pode_desfazer_remoto(void) {
  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  traktProximoAddCriou = 1;  // resposta equivalente a added>0 para este titulo
  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(nTraktLog == 1 && traktLog[0].add == 1);
  desfazerAgora();

  assert(!salvos_tem(cat[0].imdb));
  assert(nTraktLog == 2 && traktLog[1].add == 0);
  puts("caso 39 OK: prova added>0 preserva Desfazer remoto legitimo");
}

static void caso40_resultado_desconhecido_nao_remove(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(nTraktLog == 1 && traktLog[0].add == 1 && traktOpEstado == 1);
  desfazerAgora();
  assert(!salvos_tem(cat[0].imdb));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  fakeTicks += 200;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1);   // a resposta chegou tarde demais para provar algo no Desfazer
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 40 OK: resultado desconhecido reverte local sem remover remoto");
}

static void caso42_conta_substituta_nao_herda_prova_de_criacao(void) {
  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  traktProximoAddCriou = 1;
  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(nTraktLog == 1 && traktLog[0].add == 1);
  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-b");  // conta ficticia substituta
  desfazerAgora();

  assert(!salvos_tem(cat[0].imdb));
  assert(nTraktLog == 1);
  puts("caso 42 OK: prova de criacao nao atravessa troca de conta");
}

static void caso41_desfazer_cancela_adicao_ainda_nao_enviada(void) {
  resetCenario(1);
  traktSingleFlight = 1;
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  salvos_definir(&cat[0], 1);
  assert(ilhasalvar_remoto_fila(&cat[0], 1) == 1);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb) && traktOpEstado == 1);

  apAlternarSalvo(cat[1].imdb, cat[1].tipo, cat[1].titulo, cat[1].poster);
  assert(salvos_tem(cat[1].imdb));
  assert(nTraktLog == 1);   // cat[1] ficou apenas na fila, ainda nao foi ao servico
  desfazerAgora();
  assert(!salvos_tem(cat[1].imdb));

  traktOpEstado = 2;
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  fakeTicks += 200;
  ilhasalvar_passo(fakeTicks);
  for (int i = 0; i < nTraktLog; i++)
    assert(strcmp(traktLog[i].id, cat[1].imdb) != 0);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 41 OK: adicao ainda nao enviada e cancelada sem tocar no servico");
}

static void caso43_simkl_ambiguo_nao_remove_mas_remocao_explicita_segue(void) {
  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_SIMKL);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(nSimklLog == 1 && simklLog[0].add == 1);
  desfazerAgora();
  assert(!salvos_tem(cat[0].imdb));
  assert(nSimklLog == 1);  // 2xx/add-to-list nao prova que criou; nao vira "-"

  salvos_definir(&cat[0], 1);
  simklPtwContem = 1;
  simklPtwPronto = 1;
  simklPtwConclusivo = 1;
  ilhasalvar_executar(&cat[0], 0);
  assert(!salvos_tem(cat[0].imdb));
  assert(nSimklLog == 2 && simklLog[1].add == 0);
  puts("caso 43 OK: Simkl ambiguo nao desfaz remoto; remocao explicita continua");
}

static void caso45_fila_antes_do_aviso_mantem_autoria(void) {
  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  // Mesma ordem do menu contextual de producao: estado local, fila duravel e
  // so entao aviso. O contexto copiado no aviso carrega a autoria da escrita.
  salvos_definir(&cat[0], 1);
  atividade_salvo(&cat[0], 1);
  ilhasalvar_remoto_fila(&cat[0], 1);
  ilhasalvar_aviso(&cat[0], 1);
  cat_definir_na_lista_na_fonte_imdb(cat[0].imdb, 1, AJ_SALVOS_TRAKT);

  assert(nTraktLog == 1 && traktLog[0].add == 1);
  desfazerAgora();
  assert(!salvos_tem(cat[0].imdb));
  assert(nTraktLog == 2 && traktLog[1].add == 0);
  puts("caso 45 OK: fila antes do aviso conserva a autoria da mesma operacao");
}

static void caso44_prova_nao_atravessa_operacao_repetida(void) {
  IlhaAcao acaoA;
  void *ctxA = NULL;

  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  // A primeira resposta e ambigua/existing: ela nao prova autoria da entrada.
  traktProximoAddCriou = 0;
  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(nTraktLog == 1 && traktLog[0].add == 1);
  copiarAcaoAtual(&acaoA, &ctxA);

  // Uma segunda intencao nova pode criar a entrada e receber prova `added`
  // propria. Essa prova pertence a segunda operacao, nao ao titulo.
  salvos_definir(&cat[0], 0);
  traktProximoAddCriou = 1;
  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(nTraktLog == 2 && traktLog[0].add == 1 && traktLog[1].add == 1);

  // A acao antiga nao pode reivindicar a prova da segunda operacao.
  acaoA.desfazer(ctxA);
  free(ctxA);
  assert(nTraktLog == 2);

  // A acao nova ainda e o Desfazer legitimo da criacao que ela mesma causou.
  desfazerAgora();
  assert(nTraktLog == 3 && traktLog[2].add == 0);
  puts("caso 44 OK: prova added nao atravessa para outra operacao de adicao");
}

static void caso46_prova_de_um_aviso_sobrevive_a_outra_adicao(void) {
  IlhaAcao acaoA;
  void *ctxA = NULL;

  resetCenario(1);
  ajustes_definir_salvos_destino(AJ_SALVOS_TRAKT);
  assert(dados_gravar("salvar-perguntado.txt", "1\n"));

  apAlternarSalvo(cat[0].imdb, cat[0].tipo, cat[0].titulo, cat[0].poster);
  assert(nTraktLog == 1 && traktLog[0].add == 1);
  copiarAcaoAtual(&acaoA, &ctxA);

  apAlternarSalvo(cat[1].imdb, cat[1].tipo, cat[1].titulo, cat[1].poster);
  assert(nTraktLog == 2 && traktLog[1].add == 1);

  acaoA.desfazer(ctxA);
  free(ctxA);
  assert(nTraktLog == 3 && traktLog[2].add == 0 &&
         salvos_mesmo_titulo(traktLog[2].id, cat[0].imdb));
  puts("caso 46 OK: prova de um aviso sobrevive a outra adicao confirmada");
}


static int contarOcorrencias(const char *txt, const char *agulha) {
  int n = 0;
  const char *p;
  if (!txt || !agulha || !agulha[0]) return 0;
  p = txt;
  while ((p = strstr(p, agulha)) != NULL) {
    n++;
    p += strlen(agulha);
  }
  return n;
}

static void caso47_contas_distintas_mesmo_titulo_persistem(void) {
  char *q;
  char pad[32], prem[32];

  resetCenario(1);
  salvos_definir(&cat[0], 1);
  filaRemotaGarantirCarregada();

  // A conta original deixa uma remocao suspensa. Antes de ela voltar, a conta
  // substituta muda o mesmo titulo no mesmo perfil. Sao duas intencoes de
  // contas distintas; a segunda nao pode sobrescrever a primeira.
  snprintf(prem, sizeof prem, "\t%s\t0\t", cat[0].tipo);
  snprintf(pad, sizeof pad, "\t%s\t1\t", cat[0].tipo);
  assert(enfileirarRemoto(1, cat[0].imdb, cat[0].tipo, AJ_SALVOS_TRAKT, 0, 1));
  filaRemotaGravar();

  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-b");
  assert(enfileirarRemoto(1, cat[0].imdb, cat[0].tipo, AJ_SALVOS_TRAKT, 1, 1));
  filaRemotaGravar();

  q = dados_ler("salvar-fila-remota.txt");
  assert(q);
  assert(contarOcorrencias(q, cat[0].imdb) == 2);
  assert(contarOcorrencias(q, prem) == 1);
  assert(contarOcorrencias(q, pad) == 1);
  free(q);

  // Recarrega do disco com a conta substituta ativa: so a intencao dela sai.
  reiniciarApp(1);
  limparEspioes();
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 1 && !strcmp(traktLog[0].id, cat[0].imdb) && traktLog[0].add == 1);

  q = dados_ler("salvar-fila-remota.txt");
  assert(q);
  assert(contarOcorrencias(q, cat[0].imdb) == 1);
  assert(contarOcorrencias(q, prem) == 1);
  assert(contarOcorrencias(q, pad) == 0);
  free(q);

  // Quando a conta original retorna, a intencao suspensa dela ainda existe e
  // e reprovada na conta certa, nao entregue a substituta nem descartada.
  snprintf(traktTokenTest, sizeof traktTokenTest, "trakt-conta-a");
  fakeTicks += 16;
  ilhasalvar_passo(fakeTicks);
  assert(nTraktLog == 2 && !strcmp(traktLog[1].id, cat[0].imdb) && traktLog[1].add == 0);
  assert(!arqTem("salvar-fila-remota.txt"));
  puts("caso 47 OK: contas distintas no mesmo titulo persistem e a original retorna");
}

int main(void) {
  setvbuf(stdout, NULL, _IOLBF, 0);
  caso1_trakt_apos_reinicio();
  caso2_simkl_single_flight();
  caso3_dedup_episodio();
  caso4_remocao_antes_de_responder();
  caso5_isolamento_perfis();
  caso6_ida_e_volta_perfil();
  caso7_segundo_mais_mesma_sessao();
  caso8_desfazer_cancela_fila_remota();
  caso9_multiplos_reinicios_single_flight();
  caso10_marcador_legado();
  caso11_acima_do_limite_antigo_e_perfis();
  caso12_falha_envio_assincrono_e_recuperacao();
  caso13_falha_persistente_nao_bloqueia_proximo_e_retoma_reinicio();
  caso14_fechar_app_enquanto_fila_escoa();
  caso15_troca_perfil_enquanto_fila_escoa();
  caso16_falha_sincrona_e_id_nao_imdb();
  caso17_desfazer_ou_logout_limpa_fila_persistida();
  caso18_social_recebe_todos_os_primeiros_salvos();
  caso19_remocao_enquanto_adicao_esta_em_voo();
  caso20_troca_de_conta_nao_reprova_fila();
  caso21_escrita_externa_entra_na_fila_durante_replay();
  caso22_renovacao_legitima_preserva_fila();
  caso23_prova_errada_nao_reassina_fila();
  caso24_sessao_morta_pausa_mas_nao_perde_envios();
  caso25_desconexao_libera_outro_provedor();
  caso26_trakt_recusada_pausa_ate_renovacao();
  caso27_reinicio_preserva_adicao_em_voo_antes_da_remocao();
  caso28_remocao_isolada_espera_plantowatch_inicial();
  caso29_desfazer_remocao_nao_passa_antes_da_remocao_no_reinicio();
  caso30_remocao_ja_aplicada_libera_desfazer_no_reinicio();
  caso31_cache_inconclusivo_nao_descarta_remocao_isolada();
  caso32_cache_inconclusivo_preserva_ordem_do_desfazer();
  caso33_ausente_so_satisfaz_com_leitura_conclusiva();
  caso34_desfazer_amigo_preserva_trakt_preexistente();
  caso35_destino_original_estavel_no_desfazer();
  caso36_origem_mista_sem_prova_no_destino_remove_adicao();
  caso37_origem_mista_com_prova_no_destino_preserva_fontes();
  caso38_amigo_lista_parcial_preexistente_nao_remove();
  caso39_adicao_comprovadamente_nova_pode_desfazer_remoto();
  caso40_resultado_desconhecido_nao_remove();
  caso41_desfazer_cancela_adicao_ainda_nao_enviada();
  caso42_conta_substituta_nao_herda_prova_de_criacao();
  caso43_simkl_ambiguo_nao_remove_mas_remocao_explicita_segue();
  caso44_prova_nao_atravessa_operacao_repetida();
  caso45_fila_antes_do_aviso_mantem_autoria();
  caso46_prova_de_um_aviso_sobrevive_a_outra_adicao();
  caso47_contas_distintas_mesmo_titulo_persistem();
  limparArqs();
  ilhasalvar_abrir_sessao();
  salvos_esquecer();
  free(ultimaAcaoCtx);
  puts("PASS: ilhasalvar_retomada (47/47)");
  return 0;
}
