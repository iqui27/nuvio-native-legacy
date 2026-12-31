#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "catalogo.h"
#include "mediaurl.h"

static uint64_t farolTentativaSeq, ultimaFonteTentativa, ultimoFarolTentativa;
static uint64_t identidade = 1, sessao = 1, itemIdentidade = 1, ultimaFonteIdentidade;
static char ultimaFonteUrl[NV_MEDIA_URL_MAX];
static int ultimaFonteTemCabs, ultimaFonteTemItem, ultimaFonteIdx, ultimaFonteEpT, ultimaFonteEpE;
static int temUltimoFarol = 1, temFixo = 1, epT, epE, bloqueado;
static CatItem ultimaFonteItem, itemFixo;

uint64_t perfis_identidade_geracao(void) { return identidade; }
uint64_t nv_perfil_sessao_ler(void) { return sessao; }
int nv_perfil_sessao_atual(uint64_t s) { return s == sessao; }
static const CatItem *item(void) { return temFixo ? &itemFixo : NULL; }
static int idxAtual(void) { return 0; }
int cat_indice_titulo(const char *imdb, int p) { (void)imdb; return p; }
int player_aberto(void) { return 0; }
const char *video_cabecalhos(void) { return ""; }
int travaui_segura(const char *i, int ix, int t, int e, int *p, int *n) {
  (void)i; (void)ix; (void)t; (void)e; (void)p; (void)n; return bloqueado;
}
void extplayer_atualizar_apps(void) {}
int extplayer_n_apps(void) { return 1; }
#include "externo.inc"

int main(void) {
  snprintf(itemFixo.imdb, sizeof itemFixo.imdb, "tt1");
  snprintf(itemFixo.tipo, sizeof itemFixo.tipo, "series");
  epT = epE = 1;
  farolTentativaIniciar();
  assert(!ultimaFonteIdentidade);
  farolFonteRegistrar("https://cdn.invalid/a.mkv", 0);
  ultimoFarolTentativa = farolTentativaSeq;
  assert(player_externo_disponivel_tentativa(farolTentativaSeq));
  // Token renovado: a sessão avança, quem assiste é a mesma pessoa.
  sessao++;
  assert(player_externo_disponivel_tentativa(farolTentativaSeq));
  // O PIN continua valendo.
  bloqueado = 1;
  assert(!player_externo_disponivel_tentativa(farolTentativaSeq));
  bloqueado = 0;
  // Outro perfil ou outra conta, mesmo que um título novo já esteja aberto.
  identidade++;
  assert(!player_externo_disponivel_tentativa(farolTentativaSeq));
  itemIdentidade = identidade;
  assert(!player_externo_disponivel_tentativa(farolTentativaSeq));
  farolTentativaIniciar();
  farolFonteRegistrar("https://cdn.invalid/b.mkv", 0);
  ultimoFarolTentativa = farolTentativaSeq;
  assert(player_externo_disponivel_tentativa(farolTentativaSeq));
  puts("player externo: segue a identidade, não a sessão: OK");
  return 0;
}
