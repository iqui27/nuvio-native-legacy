// Prova ponta a ponta do wiring mdbponte (#720/#762) contra um servidor
// MDBList de mentira em 127.0.0.1, no mesmo molde de mdblist_sync.sh:
//   1. gesto "marcar visto" (filme e lote de episodios) vira POST /sync/watched;
//   2. scrobble do player vira /scrobble/start|pause|stop com o progresso certo;
//   3. desmarcar vira POST /sync/watched/remove;
//   4. o pull aplica o snapshot no estado local: filme em cat_historico e
//      episodio em vistoep_fonte, com o watched_at em milissegundos.
#include "mdbponte.h"
#include "mdblist_sync.h"
#include "traktscrobble.h"
#include "vistoep.h"
#include "dados.h"
#include <assert.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATA "2026-11-01T12:34:56.123+00:00"
#define APIKEY "mock-key+&secret"

// ---- stubs de sessao (mesmo molde de tests/mdblist_sync.c) -----------------
static _Atomic uint64_t sessaoAtiva;
uint64_t perfis_sessao_geracao(void) { return atomic_load(&sessaoAtiva); }
int perfis_sessao_atual(uint64_t sessao) { return sessao == perfis_sessao_geracao(); }
int perfis_sessao_travar(uint64_t sessao) { return perfis_sessao_atual(sessao); }
void perfis_sessao_destravar(void) {}

// ---- stubs dos pontos de aplicacao local ------------------------------------
static int filmesVistos;
static char ultimoFilme[24];
void cat_historico_definir_id(const char *imdb, const char *tipo, int visto) {
  if (!strcmp(tipo, "movie") && visto) { filmesVistos++; snprintf(ultimoFilme, sizeof ultimoFilme, "%s", imdb); }
}

static int epsVistos;
static int ultT = -1, ultE = -1;
static long long ultMs = -1;
int vistoep_fonte_se_sessao(const char *imdb, int temporada, int episodio,
                            int visto, long long remotoMs, VistoFonte *c,
                            uint64_t sessao) {
  (void)sessao;
  assert(imdb[0] == 't' && visto == 1);
  epsVistos++;
  ultT = temporada; ultE = episodio; ultMs = remotoMs;
  if (c) c->vistos++;
  return 1;
}
void vistoep_fonte_log(const char *imdb, const char *fonte, const VistoFonte *c) {
  (void)imdb; (void)fonte; (void)c;
}

// ---- stub do registro de ouvintes: captura o callback do mdbponte -----------
typedef void (*VistoOuvinte)(const char *, const char *, const VistoPar *, int, int);
static VistoOuvinte ouvinte;
void visto_ao_marcar(VistoOuvinte fn) { ouvinte = fn; }

int extras_mdblist_tem_chave(void) { return 1; }

// ---- stub do registro de salvos: captura o callback de watchlist -----------
typedef void (*SalvosOuvinte)(const CatItem *, int);
static SalvosOuvinte ouvinteSalvos;
void salvos_ao_definir(SalvosOuvinte fn) { ouvinteSalvos = fn; }

int main(int argc, char **argv) {
  assert(argc == 4);
  assert(setenv("NUVIO_DADOS", argv[2], 1) == 0);
  dados_iniciar(argv[2]);
  assert(mdblist_sync_teste_base(argv[1]));
  const char *esperado = argv[3];

  atomic_store(&sessaoAtiva, 1);
  unsigned long long ger = mdblist_sync_contexto("conta-mock", 1, 1);
  assert(ger);
  assert(mdblist_sync_apikey(ger, APIKEY).estado == MDB_OK);

  mdbponte_iniciar();
  assert(ouvinte != NULL);
  assert(ouvinteSalvos != NULL);

  if (!strcmp(esperado, "tudo")) {
    // 1. Filme inteiro visto.
    ouvinte("tt0111161", "movie", NULL, 0, 1);
    // 2. Lote de episodios visto (T2E3 e T2E4 da mesma serie).
    VistoPar pares[2] = {{2, 3}, {2, 4}};
    ouvinte("tt0903747", "series", pares, 2, 1);
    // 3. Desmarcar o filme.
    ouvinte("tt0111161", "movie", NULL, 0, 0);
    // 4. Watchlist: salva o filme e a serie, tira o filme.
    CatItem sv = {0};
    snprintf(sv.imdb, sizeof sv.imdb, "%s", "tt0111161");
    snprintf(sv.tipo, sizeof sv.tipo, "%s", "movie");
    sv.tmdb = 278;
    ouvinteSalvos(&sv, 1);
    snprintf(sv.imdb, sizeof sv.imdb, "%s", "tt0903747:2:3");  // id de episodio vira o do titulo
    snprintf(sv.tipo, sizeof sv.tipo, "%s", "series");
    sv.tmdb = 1399;
    ouvinteSalvos(&sv, 1);
    snprintf(sv.imdb, sizeof sv.imdb, "%s", "tt0111161");
    snprintf(sv.tipo, sizeof sv.tipo, "%s", "movie");
    ouvinteSalvos(&sv, 0);
    // Aplicacao remota de sync (gesto=0) nao passa por aqui: o ouvinte so ve
    // gestos por desenho do salvos.c — nada a testar nesse sentido.

    // Drena o bloco de vistos+watchlist antes dos scrobbles: scrobbles da
    // mesma midia coalescem na fila (o mais novo substitui os pendentes, por
    // desenho), entao cada passo do scrobble drena separado.
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    printf("[mdbponte-teste] vistos e watchlist drenados\n");

    // 5. Scrobbles do player seguindo a maquina de estados (mesma do Trakt):
    //    um start por reproducao; repeticao quadro a quadro NAO sai de novo.
    CatItem ci = {0};
    snprintf(ci.imdb, sizeof ci.imdb, "%s", "tt0903747");
    snprintf(ci.tipo, sizeof ci.tipo, "%s", "series");
    ci.tmdb = 1399;
    mdbponte_scrobble(SCR_EV_TOCANDO, "tt0903747:2:3", &ci, 125.0, 2500.0);   // 5%
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    // O player chama TOCANCO a cada quadro: repetido, nada novo enfileira.
    mdbponte_scrobble(SCR_EV_TOCANDO, "tt0903747:2:3", &ci, 130.0, 2500.0);
    mdbponte_scrobble(SCR_EV_TOCANDO, "tt0903747:2:3", &ci, 135.0, 2500.0);
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    // Checkpoint na mesma midia: refresca o progresso (sai como start).
    mdbponte_scrobble(SCR_EV_PONTO, "tt0903747:2:3", &ci, 1100.5, 2500.0);    // 44.02%
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    // Checkpoint de midia diferente sem start em pe: ignorado.
    mdbponte_scrobble(SCR_EV_PONTO, "tt0903747:2:9", &ci, 1100.5, 2500.0);
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    // Pausa na midia ativa.
    mdbponte_scrobble(SCR_EV_PAUSOU, "tt0903747:2:3", &ci, 1250.0, 2500.0);   // 50%
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    // Pausa repetida sem start em pe: ignorada.
    mdbponte_scrobble(SCR_EV_PAUSOU, "tt0903747:2:3", &ci, 1250.0, 2500.0);
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    // Filme: start e stop de conclusao (90% >= 80%).
    CatItem fm = {0};
    snprintf(fm.imdb, sizeof fm.imdb, "%s", "tt0111161");
    snprintf(fm.tipo, sizeof fm.tipo, "%s", "movie");
    fm.tmdb = 278;
    mdbponte_scrobble(SCR_EV_TOCANDO, "tt0111161", &fm, 500.0, 5000.0);       // 10%
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    mdbponte_scrobble(SCR_EV_SAIU, "tt0111161", &fm, 4500.0, 5000.0);         // 90% -> stop
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    // Saida cedo demais (<1%): nada sai.
    mdbponte_scrobble(SCR_EV_SAIU, "tt0111161", &fm, 20.0, 5000.0);
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    // Duracao suspeita/curta nao sai (guarda interna); id invalido tambem nao.
    mdbponte_scrobble(SCR_EV_SAIU, "tt0903747:2:3", &ci, 10.0, 60.0);
    mdbponte_scrobble(SCR_EV_TOCANDO, "xx-invalid", &fm, 100.0, 5000.0);
    assert(mdbponte_teste_drenar() == (int)MDB_VAZIO);
    printf("[mdbponte-teste] gestos drenados\n");

    int n = mdbponte_teste_puxar();
    assert(n == 2);   // 1 filme + 1 episodio do snapshot de mentira
    assert(filmesVistos == 1 && !strcmp(ultimoFilme, "tt0111161"));
    assert(epsVistos == 1 && ultT == 2 && ultE == 3);
    assert(ultMs == 1793536496123LL);   // 2026-11-01T12:34:56.123Z
    printf("[mdbponte-teste] pull aplicado\n");
    return 0;
  }

  assert(0);
  return 1;
}
