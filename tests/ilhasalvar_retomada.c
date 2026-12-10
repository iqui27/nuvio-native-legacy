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
#include "trakt.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Stubs e implementacao real de ilhasalvar.c.
int trakt_operacao_estado(int tipo);
#include "../src/ilhasalvar.c"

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
#define CAT_N 4
static CatItem cat[CAT_N];

static void iniciarCatalogo(void) {
  static const struct {
    const char *imdb;
    const char *tipo;
    const char *titulo;
  } seed[CAT_N] = {
    {"tt2543164", "movie",  "Arrival"},
    {"tt0078748", "series", "Alien"},
    {"tt0133093", "movie",  "Matrix"},
    {"tt0816692", "movie",  "Interstellar"},
  };
  memset(cat, 0, sizeof cat);
  for (int i = 0; i < CAT_N; i++) {
    snprintf(cat[i].imdb, sizeof cat[i].imdb, "%s", seed[i].imdb);
    snprintf(cat[i].tipo, sizeof cat[i].tipo, "%s", seed[i].tipo);
    snprintf(cat[i].titulo, sizeof cat[i].titulo, "%s", seed[i].titulo);
  }
}

static void zerarMarcasCatalogo(void) {
  for (int i = 0; i < CAT_N; i++) {
    cat[i].naLista = 0;
    cat[i].listaFontes = 0;
  }
}

int cat_n(void) { return CAT_N; }
const CatItem *cat_item(int i) { return i >= 0 && i < CAT_N ? &cat[i] : NULL; }

int cat_indice_por_imdb(const char *imdb) {
  if (!imdb || !imdb[0]) return -1;
  for (int i = 0; i < CAT_N; i++)
    if (salvos_mesmo_titulo(cat[i].imdb, imdb)) return i;
  return -1;
}

void cat_definir_na_lista(int i, int naLista) {
  if (i < 0 || i >= CAT_N) return;
  cat[i].naLista = !!naLista;
  if (!naLista) cat[i].listaFontes = 0;
}

int cat_definir_na_lista_imdb(const char *imdb, int naLista) {
  int mud = 0;
  for (int i = 0; i < CAT_N; i++) {
    if (salvos_mesmo_titulo(cat[i].imdb, imdb)) {
      cat[i].naLista = !!naLista;
      if (!naLista) cat[i].listaFontes = 0;
      mud++;
    }
  }
  return mud;
}

int cat_marcar_fonte_imdb(const char *imdb, int fonte) {
  int mud = 0;
  for (int i = 0; i < CAT_N; i++) {
    if (salvos_mesmo_titulo(cat[i].imdb, imdb)) {
      cat[i].naLista = 1;
      cat[i].listaFontes |= 1u << fonte;
      mud++;
    }
  }
  return mud;
}

// ------------------------------------------------------------------ ajustes / contas
static int ajDest = AJ_SALVOS_LOCAL;
static int traktAtivo = 1;
static int simklAtivo = 1;

int ajustes_fonte_biblioteca(void) {
  return ajustes_fonte_resolver(ajDest, traktAtivo, simklAtivo);
}
void ajustes_definir_salvos_destino(int destino) { ajDest = destino; }
int ajustes_salvos_no_trakt(void) { return ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT; }
int ajustes_salvos_no_simkl(void) { return ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL; }
int trakt_ativo(void) { return traktAtivo; }
int simkl_ativo(void) { return simklAtivo; }
int sessao_logada(void) { return 1; }
const char *i18n(const char *s) { return s ? s : ""; }
void desc_remontar_fileiras(void) {}
void atividade_salvo(const CatItem *ci, int salvar) { (void)ci; (void)salvar; }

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
void ilhaacao_feita(const IlhaAcao *a) { (void)a; }

// ------------------------------------------------------------------ remote spies
typedef struct {
  char id[24];
  char tipo[8];
  int add;
} RemoteWrite;

static RemoteWrite traktLog[32];
static RemoteWrite simklLog[32];
static int nTraktLog;
static int nSimklLog;
static int traktSingleFlight;
static int simklSingleFlight;
static int traktOpEstado;
static int simklOpEstado;

int trakt_operacao_estado(int tipo) { return tipo == 1 ? traktOpEstado : 0; }
int simkl_lista_estado(void) { return simklOpEstado; }

int trakt_watchlist_tipo(const char *imdb, const char *tipo, int adicionar) {
  if (!traktAtivo || !imdb || !imdb[0]) return 0;
  if (traktSingleFlight && traktOpEstado == 1) return 0;
  assert(nTraktLog < 32);
  salvos_id_titulo(imdb, traktLog[nTraktLog].id, sizeof traktLog[nTraktLog].id);
  snprintf(traktLog[nTraktLog].tipo, sizeof traktLog[nTraktLog].tipo, "%s",
           tipo && tipo[0] ? tipo : "movie");
  traktLog[nTraktLog].add = !!adicionar;
  nTraktLog++;
  traktOpEstado = traktSingleFlight ? 1 : 2;
  return 1;
}

int simkl_lista_tipo(const char *imdb, const char *tipo, int adicionar) {
  if (!simklAtivo || !imdb || !imdb[0]) return 0;
  if (simklSingleFlight && simklOpEstado == SMK_OP_PENDENTE) return 0;
  assert(nSimklLog < 32);
  salvos_id_titulo(imdb, simklLog[nSimklLog].id, sizeof simklLog[nSimklLog].id);
  snprintf(simklLog[nSimklLog].tipo, sizeof simklLog[nSimklLog].tipo, "%s",
           tipo && tipo[0] ? tipo : "movie");
  simklLog[nSimklLog].add = !!adicionar;
  nSimklLog++;
  simklOpEstado = simklSingleFlight ? SMK_OP_PENDENTE : SMK_OP_CONFIRMADA;
  return 1;
}

// ------------------------------------------------------------------ helpers
static void limparEspioes(void) {
  nTraktLog = nSimklLog = 0;
  traktOpEstado = 0;
  simklOpEstado = SMK_OP_NENHUMA;
}

static void resetCenario(int perfil) {
  limparArqs();
  iniciarCatalogo();
  ajDest = AJ_SALVOS_LOCAL;
  traktAtivo = 1;
  simklAtivo = 1;
  traktSingleFlight = 0;
  simklSingleFlight = 0;
  fakeTicks = 1000u;
  ilhaTemAviso = 0;
  ilhaChave[0] = 0;
  ilhaModalAberto = 0;
  ilhaModalVisivel = 0;
  limparEspioes();
  ilhasalvar_abrir_sessao();
  salvos_esquecer();
  salvos_perfil(perfil == 1 ? 2 : 1);
  salvos_perfil(perfil);
  salvos_iniciar();
  assert(salvos_n() == 0);
}

static void reiniciarApp(int perfil) {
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
  SalvosEntrada ent[16];
  int n = salvos_uniao(ent, 16);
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
  limparArqs();
  salvos_esquecer();
  puts("PASS: ilhasalvar_retomada (10/10)");
  return 0;
}
