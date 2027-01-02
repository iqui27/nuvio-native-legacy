// Fontes locais do Diario: conclusao do player e importacao dos vistos da
// conta nao podem fingir entrega quando o Diario recusa por falta de destino
// seguro. Disco, catalogo, conta e sinais adjacentes sao dubles.
#include "diariofontes.h"
#include "diario.h"
#include "contalib.h"
#include "catalogo.h"
#include "corviva.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static struct { char nome[96]; char *txt; } memArqs[256];
static int nMemArqs;
static ContaVisto vistos[4];
static int nVistos;
static unsigned revVistos;

static const char *memArqVer(const char *n) {
  for (int i = 0; i < nMemArqs; i++) if (!strcmp(memArqs[i].nome, n)) return memArqs[i].txt;
  return NULL;
}
char *dados_ler(const char *n) {
  const char *s = memArqVer(n);
  return s ? strdup(s) : NULL;
}
int dados_gravar(const char *n, const char *c) {
  for (int i = 0; i < nMemArqs; i++) {
    if (!strcmp(memArqs[i].nome, n)) {
      free(memArqs[i].txt);
      memArqs[i].txt = strdup(c ? c : "");
      return 1;
    }
  }
  if (nMemArqs < (int)(sizeof memArqs / sizeof memArqs[0])) {
    snprintf(memArqs[nMemArqs].nome, sizeof memArqs[nMemArqs].nome, "%s", n);
    memArqs[nMemArqs].txt = strdup(c ? c : "");
    nMemArqs++;
  }
  return 1;
}
int dados_apagar(const char *n) {
  for (int i = 0; i < nMemArqs; i++) {
    if (!strcmp(memArqs[i].nome, n)) {
      free(memArqs[i].txt);
      memArqs[i].txt = NULL;
      memArqs[i].nome[0] = 0;
      return 1;
    }
  }
  return 1;
}

int perfis_ativo(void) { return 1; }
void dormiu_player_passo(const char *id, char tipo, int t, int e, double pos,
                         double dur, int tocando, int concluiu, float dt) {
  (void)id; (void)tipo; (void)t; (void)e; (void)pos; (void)dur; (void)tocando; (void)concluiu; (void)dt;
}
void dormiu_player_saiu(double pos, double dur, int concluiu) { (void)pos; (void)dur; (void)concluiu; }
void farolsinal_saida(const char *id, char tipo, int temporada, int episodio,
                      long tmdb, double pos, double dur, int concluiu) {
  (void)id; (void)tipo; (void)temporada; (void)episodio; (void)tmdb; (void)pos; (void)dur; (void)concluiu;
}
int corviva_cena_paleta(CorvivaPaleta *p) { if (p) memset(p, 0, sizeof *p); return 0; }

static CatItem catFalso[130];
static unsigned revCatFalso;
static int nCatFalso, lidosCat, vistoCat[130];
unsigned cat_revisao_itens(void) { return revCatFalso; }
unsigned cat_revisao_conteudo(void) { return 0; }
int cat_n(void) { return nCatFalso; }
const CatItem *cat_item(int i) {
  assert(i >= 0 && i < nCatFalso);
  lidosCat++; vistoCat[i]++;
  return &catFalso[i];
}
int contalib_n(void) { return 0; }
const ContaLibItem *contalib_item(int i) { (void)i; return NULL; }
unsigned contalib_vistos_revisao(void) { return revVistos; }
int contalib_n_vistos(void) { return nVistos; }
const ContaVisto *contalib_visto(int i) { return i >= 0 && i < nVistos ? &vistos[i] : NULL; }

// O journal usa o hex completo do dono no nome; em vez de recomputar o
// SHA-256, procuramos o prefixo unico entre os arquivos do duple.
static const char *pendVer(void) {
  for (int i = 0; i < nMemArqs; i++)
    if (!strncmp(memArqs[i].nome, "diario-pend-u", 13) && memArqs[i].txt)
      return memArqs[i].txt;
  return NULL;
}

static void encherDiario(void) {
  static DiarioEntrada cheio[DIARIO_MAX];
  for (int i = 0; i < DIARIO_MAX; i++) {
    memset(&cheio[i], 0, sizeof cheio[i]);
    snprintf(cheio[i].id, sizeof cheio[i].id, "tt55%05d", i);
    cheio[i].tipo = DIARIO_FILME;
    cheio[i].origem = DIARIO_ORIG_PLAYER;
    cheio[i].quando = 1790000000LL + i;
    cheio[i].hora = -1;
  }
  assert(diario_adicionar_lote(1, cheio, DIARIO_MAX) == DIARIO_MAX);
}

int main(void) {
  CatItem ci;
  DiarioEntrada out;

  diario_iniciar();
  diario_dono("fontes-owner");

  // Nomes do catalogo em fatias: nenhum quadro le mais de 48, todos entram, e
  // uma revisao nova no meio da volta pede outra volta sem pular ninguem.
  nCatFalso = 130;
  for (int i = 0; i < nCatFalso; i++) {
    snprintf(catFalso[i].imdb, sizeof catFalso[i].imdb, "ttfatia%03d", i);
    snprintf(catFalso[i].tipo, sizeof catFalso[i].tipo, "movie");
    snprintf(catFalso[i].titulo, sizeof catFalso[i].titulo, "Fatia %d", i);
  }
  revCatFalso = 1;
  diariofontes_passo();
  assert(lidosCat == 48);
  revCatFalso = 2;                       // mudou com a volta pela metade
  for (int q = 0; q < 3; q++) { lidosCat = 0; diariofontes_passo(); assert(lidosCat <= 48); }
  for (int i = 0; i < nCatFalso; i++) assert(vistoCat[i] >= 1);
  lidosCat = 0; diariofontes_passo(); assert(lidosCat == 0);   // parado, nao rele
  nCatFalso = 0; revCatFalso = 3; diariofontes_passo();        // esvaziou: nada a ler
  nCatFalso = 5; revCatFalso = 4; diariofontes_passo();        // encolheu: cursor volta
  assert(lidosCat == 5);

  encherDiario();

  // Player concluido com o Diario no teto: a vez nao entra, mas gravado=0
  // deixa a mesma conclusao tentar de novo quando houver espaco.
  memset(&ci, 0, sizeof ci);
  snprintf(ci.imdb, sizeof ci.imdb, "ttplayerfull");
  snprintf(ci.tipo, sizeof ci.tipo, "movie");
  snprintf(ci.titulo, sizeof ci.titulo, "Filme do player");
  snprintf(ci.meta, sizeof ci.meta, "2026");
  diariofontes_player_passo(&ci, 0, 0, 90, 100, 1, 1, 1.0f);
  assert(!diario_por_titulo(1, "ttplayerfull", NULL, 0));
  assert(diario_apagar(1, "tt5500000", 0, 0, 1790000000LL) == 1);
  sleep(2);
  diariofontes_player_passo(&ci, 0, 0, 95, 100, 1, 1, 1.0f);
  assert(diario_por_titulo(1, "ttplayerfull", NULL, 0));
  assert(diario_n(1) == DIARIO_MAX);

  // Importacao da conta com o Diario no teto: a revisao nao e consumida; com
  // espaco e depois do backoff curto da bancada, a mesma revisao entra.
  memset(&vistos[0], 0, sizeof vistos[0]);
  snprintf(vistos[0].id, sizeof vistos[0].id, "ttcontafull");
  snprintf(vistos[0].tipo, sizeof vistos[0].tipo, "movie");
  vistos[0].vistoMs = 1790005000000LL;
  nVistos = 1;
  revVistos = 7;
  diariofontes_passo();
  assert(!diario_por_titulo(1, "ttcontafull", NULL, 0));
  memset(&out, 0, sizeof out);
  assert(diario_por_titulo(1, "ttplayerfull", &out, 0));
  assert(diario_apagar(1, "ttplayerfull", 0, 0, out.quando) == 1);
  sleep(2);
  diariofontes_passo();
  assert(diario_por_titulo(1, "ttcontafull", NULL, 0));

  // Lacuna do reinicio: o player conclui com o Diario no teto e o app morre
  // antes de qualquer nova tentativa. O journal duravel entrega a vez depois
  // do arranque, sem a pessoa fazer nada — e sem furar o teto enquanto cheio.
  assert(diario_n(1) == DIARIO_MAX);
  memset(&ci, 0, sizeof ci);
  snprintf(ci.imdb, sizeof ci.imdb, "ttplayerrestart");
  snprintf(ci.tipo, sizeof ci.tipo, "series");
  snprintf(ci.titulo, sizeof ci.titulo, "Serie do restart");
  diariofontes_player_passo(&ci, 1, 7, 900, 1000, 1, 1, 1.0f);
  diariofontes_player_saiu(900, 1000, 1);   // o app fecha em seguida
  assert(!diario_por_titulo(1, "ttplayerrestart", NULL, 0));
  assert(pendVer() != NULL && strstr(pendVer(), "ttplayerrestart") != NULL);
  assert(diario_apagar(1, "tt5500004", 0, 0, 1790000004LL) == 1);
  diario_esquecer();                        // memoria do processo morre; arquivos ficam
  assert(!diario_por_titulo(1, "ttplayerrestart", NULL, 0));
  diario_passo();                           // arranque: replay do journal
  diario_gravar_agora();
  memset(&out, 0, sizeof out);
  assert(diario_por_titulo(1, "ttplayerrestart", &out, 1) == 1);
  assert(out.temporada == 1 && out.episodio == 7);
  assert(out.origem == DIARIO_ORIG_PLAYER);

  printf("diariofontes: ok\n");
  return 0;
}
