// Ver mdbponte.h. Nada aqui fala com a rede no fio da UI: enfileirar e
// uma gravacao pequena em disco; o fio proprio faz os POSTs e o pull.
#include "mdbponte.h"
#include "mdblist_sync.h"
#include "traktscrobble.h"
#include "visto.h"
#include "vistoep.h"
#include "salvos.h"
#include "extras.h"
#include "aiojson.h"
#include "js.h"
#include "perfisessao.h"

#include <ctype.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

extern void cat_historico_definir_id(const char *imdb, const char *tipo, int visto);

// ---------------------------------------------------------------- utilidades

// "tt123", "tt123:2:8" e prefixos maiores: a base e sempre o imdb do titulo.
static void baseId(const char *id, char *dst, size_t tam) {
  size_t n = strcspn(id ? id : "", ":");
  if (n >= tam) n = tam - 1;
  memcpy(dst, id ? id : "", n);
  dst[n] = 0;
}

static int imdbValido(const char *id) {
  return id && id[0] == 't' && id[1] == 't' && isdigit((unsigned char)id[2]);
}

// ISO 8601 com milissegundos, o formato que o backend valida em `quando`.
static void agoraIso(char out[MDB_DATA_TAM]) {
  time_t t = time(NULL);
  struct tm utc;
  gmtime_r(&t, &utc);
  char base[24];
  strftime(base, sizeof base, "%Y-%m-%dT%H:%M:%S", &utc);
  snprintf(out, MDB_DATA_TAM, "%s.000+00:00", base);
}

static int temCredencial(void) {
  return extras_mdblist_tem_chave() && mdblist_sync_geracao() != 0;
}

// Enfileira e devolve se entrou. Erro de fila cheia/sessao so sai no log —
// o gesto local ja foi aplicado pelo chamador e a conta Nuvio continua
// sendo a fonte duravel dele.
static int enfileirar(MdbEvento *e) {
  unsigned long long ger = mdblist_sync_geracao();
  if (!ger) return 0;
  MdbResultado r = mdblist_sync_enfileirar(ger, e);
  if (r.estado != MDB_OK) {
    printf("[mdb] enfileirar op %d recusado: estado %d\n", (int)e->operacao, (int)r.estado);
    return 0;
  }
  mdbponte_kick();
  return 1;
}

// --------------------------------------------------------------- push: visto

// Ouvinte visto_ao_marcar: titulo inteiro (pares NULL) ou lote de episodios.
// Roda no fio de quem marcou, antes da rede dos outros destinos — entao so
// enfileira. Series usam os ids do TITULO com temporada/episodio numerados,
// a forma que /sync/watched entende (ver contrato do harness mdblist_sync).
static void aoMarcarVisto(const char *imdb, const char *tipo, const VistoPar *pares,
                          int n, int visto) {
  if (!temCredencial() || !imdbValido(imdb)) return;
  char base[24];
  baseId(imdb, base, sizeof base);
  char quando[MDB_DATA_TAM];
  agoraIso(quando);
  int serie = tipo && !strcmp(tipo, "series");
  if (pares && n > 0) {
    int enviados = 0;
    for (int i = 0; i < n; i++) {
      if (pares[i].episodio <= 0) continue;
      MdbEvento e = {0};
      e.operacao = visto ? MDB_MARCAR_VISTO : MDB_REMOVER_VISTO;
      e.midia = MDB_EPISODIO;
      snprintf(e.ids.imdb, sizeof e.ids.imdb, "%s", base);
      e.temporada = pares[i].temporada;
      e.episodio = pares[i].episodio;
      snprintf(e.quando, sizeof e.quando, "%s", quando);
      enviados += enfileirar(&e);
    }
    if (enviados) printf("[mdb] visto episodios enfileirados: %d de %d (%s)\n", enviados, n, base);
    return;
  }
  MdbEvento e = {0};
  e.operacao = visto ? MDB_MARCAR_VISTO : MDB_REMOVER_VISTO;
  e.midia = serie ? MDB_SERIE : MDB_FILME;
  snprintf(e.ids.imdb, sizeof e.ids.imdb, "%s", base);
  snprintf(e.quando, sizeof e.quando, "%s", quando);
  if (enfileirar(&e)) printf("[mdb] visto titulo enfileirado: %s (%s)\n", base, visto ? "marcar" : "desmarcar");
}

// ----------------------------------------------------------- push: watchlist

// Ouvinte salvos_ao_definir: so gestos (a aplicacao de sync passa gesto=0 e
// nao ecoa de volta). "Salvos" e a watchlist do app — a issue #720 pede os
// rastreadores trabalhando ao mesmo tempo, entao o gesto vale para o MDBList
// qualquer que seja o destino remoto escolhido no "+" (Trakt, Simkl, conta).
// Serie inteira: so o id do titulo — episodio nao entra em watchlist.
static void aoSalvar(const CatItem *ci, int salvo) {
  if (!temCredencial() || !ci || !imdbValido(ci->imdb)) return;
  if (strcmp(ci->tipo, "movie") && strcmp(ci->tipo, "series")) return;
  char base[24];
  baseId(ci->imdb, base, sizeof base);
  MdbEvento e = {0};
  e.operacao = salvo ? MDB_ADD_WATCHLIST : MDB_REMOVER_WATCHLIST;
  e.midia = !strcmp(ci->tipo, "series") ? MDB_SERIE : MDB_FILME;
  snprintf(e.ids.imdb, sizeof e.ids.imdb, "%s", base);
  if (ci->tmdb > 0) e.ids.tmdb = ci->tmdb;
  if (enfileirar(&e))
    printf("[mdb] watchlist enfileirada: %s (%s)\n", base, salvo ? "adicionar" : "remover");
}

// ------------------------------------------------------------ push: scrobble

// O player chama SCR_EV_TOCANDO a cada quadro depois do limiar inicial — quem
// decide se sai scrobble e a maquina de estados, a mesma do scrobble_decidir
// do Trakt/Simkl: um start por reproducao, pause/stop so com start em pe e
// dentro da faixa que o servidor aceita (1%..80% para pause; acima disso o
// encerramento e stop). Sem isso cada quadro regravava a fila no disco e
// reenviava start durante a mesma reproducao.
static struct {
  char id[64];
  int ativo;
} scr;

// Aceita como pause: a faixa em que um pause faz sentido — abaixo de 1% ainda
// nao ha nada assistido; a partir de 80% o encerramento certo e o stop.
static int pausaAceita(double pct) { return pct >= 1.0 && pct < 80.0; }

void mdbponte_scrobble(int evento, const char *id, const CatItem *ci,
                       double posSeg, double durSeg) {
  if (!temCredencial() || !id || !imdbValido(id)) return;
  if (!isfinite(posSeg) || !isfinite(durSeg) || durSeg < 120.0 || posSeg < 0.0) return;
  double pct = posSeg / durSeg * 100.0;
  // Posicao alem da duracao (metadado de duracao ruim) nao invalida o
  // scrobble: o teto do servidor e 100%, nao um erro.
  if (pct > 100.0) pct = 100.0;
  if (pct < 0.0) pct = 0.0;
  int mesmo = !strcmp(scr.id, id);
  MdbOperacao op;
  switch (evento) {
    case SCR_EV_TOCANDO:
      if (scr.ativo && mesmo) return;
      snprintf(scr.id, sizeof scr.id, "%s", id);
      scr.ativo = 1;
      op = MDB_SCROBBLE_START;
      break;
    case SCR_EV_PONTO:
      // Checkpoint: refresca o progresso do Now Watching — sai como start
      // com o progresso novo, como o Trakt ja faz.
      if (!scr.ativo || !mesmo || !pausaAceita(pct)) return;
      op = MDB_SCROBBLE_START;
      break;
    case SCR_EV_PAUSOU:
      if (!scr.ativo || !mesmo) return;
      scr.ativo = 0;
      if (!pausaAceita(pct)) return;
      op = MDB_SCROBBLE_PAUSE;
      break;
    case SCR_EV_SAIU:
      scr.ativo = 0;
      snprintf(scr.id, sizeof scr.id, "%s", id);
      if (pct >= 80.0) op = MDB_SCROBBLE_STOP;
      else if (pausaAceita(pct)) op = MDB_SCROBBLE_PAUSE;
      else return;
      break;
    default: return;
  }
  char base[24];
  baseId(id, base, sizeof base);
  MdbEvento e = {0};
  e.operacao = op;
  snprintf(e.ids.imdb, sizeof e.ids.imdb, "%s", base);
  if (ci && ci->tmdb > 0) e.ids.tmdb = ci->tmdb;
  // Episodio numerado: "tt123:T:E", a mesma forma que o player passa ao Simkl.
  int t = 0, ep = 0;
  const char *dois = strchr(id, ':');
  int numerado = dois && sscanf(dois + 1, "%d:%d", &t, &ep) == 2 && ep > 0;
  if (!numerado && ci && !strcmp(ci->tipo, "series")) {
    // Scrobble de serie sem episodio numerado nao existe no MDBList (o backend
    // so aceita MDB_FILME/MDB_EPISODIO em scrobble): sem par T:E nao ha o que
    // enfileirar — o visto da conclusao vai pelo gesto, nao pelo scrobble.
    if (op == MDB_SCROBBLE_START) scr.ativo = 0;   // nada saiu: nao trava a reproducao
    return;
  }
  if (numerado) {
    e.midia = MDB_EPISODIO;
    e.temporada = t;
    e.episodio = ep;
  } else {
    e.midia = MDB_FILME;
  }
  e.progresso = (unsigned)(pct * 100.0 + 0.5);
  // Fila cheia/erro no start: desfaz o "ativo" para o proximo quadro tentar
  // de novo — gravar so acontece quando ha vaga, entao a retentativa e barata.
  if (!enfileirar(&e) && op == MDB_SCROBBLE_START) scr.ativo = 0;
}

// ---------------------------------------------------------- pull: aplicacao

// Pagina ja recebida NAO vale depois de troca de perfil: sem esta trava os
// vistos da conta anterior cairiam no catalogo do perfil novo. O episodio tem
// o juiz de sessao do vistoep, mas o filme nao — entao a sessao e conferida
// item a item nos tres aplicadores.
static int sessaoVale(uint64_t sessao) {
  return sessao && nv_perfil_sessao_ler() == sessao;
}

// Filmes: a mesma aplicacao aditiva do pull do Trakt (contalib.c) — entra
// visto, nunca desmarca. Episodios passam pelo juiz de vistoep.
static int aplicarFilmes(const AioJsonDoc *d, const AioJsonNode *arr, uint64_t sessao) {
  (void)d;
  int n = 0;
  for (size_t i = 0; i < arr->u.arr.count && sessaoVale(sessao); i++) {
    const AioJsonNode *item = aiojson_arr_get(arr, i);
    const AioJsonNode *movie = aiojson_obj_get(item, "movie");
    if (!movie) movie = item;
    const AioJsonNode *ids = aiojson_obj_get(movie, "ids");
    char imdb[24] = "";
    aiojson_node_str(aiojson_obj_get(ids, "imdb"), imdb, sizeof imdb);
    if (!imdbValido(imdb)) continue;
    cat_historico_definir_id(imdb, "movie", 1);
    n++;
  }
  return n;
}

// Um episodio numerado vindo da fonte. `quando` ISO pode vir vazio (0 ms).
static void aplicarEpisodio(const char *imdb, int temporada, int episodio,
                            const char *quando, VistoFonte *c, uint64_t sessao) {
  if (episodio <= 0 || temporada < 0) return;
  long long ms = quando && quando[0] ? js_ms_iso(quando) : 0;
  vistoep_fonte_se_sessao(imdb, temporada, episodio, 1, ms, c, sessao);
}

// Formas aceitas do snapshot /sync/watched:
//   shows[]:    {show:{ids}, seasons:[{number, episodes:[{number, watched_at|last_watched_at}]}]}
//   episodes[]: {show:{ids}|episode:{ids}, season|season_number, episode|episode_number, ...}
// Episodio sem imdb do titulo nao entra: inventar serie pelo ids do episodio
// marcaria o titulo errado.
static int aplicarShows(const AioJsonDoc *d, const AioJsonNode *arr, uint64_t sessao) {
  int n = 0;
  for (size_t i = 0; i < arr->u.arr.count && sessaoVale(sessao); i++) {
    const AioJsonNode *item = aiojson_arr_get(arr, i);
    const AioJsonNode *show = aiojson_obj_get(item, "show");
    if (!show) show = item;
    const AioJsonNode *ids = aiojson_obj_get(show, "ids");
    char imdb[24] = "";
    aiojson_node_str(aiojson_obj_get(ids, "imdb"), imdb, sizeof imdb);
    if (!imdbValido(imdb)) continue;
    VistoFonte c = {0};
    const AioJsonNode *seasons = aiojson_obj_get(item, "seasons");
    if (seasons) {
      for (size_t s = 0; s < seasons->u.arr.count && sessaoVale(sessao); s++) {
        const AioJsonNode *temp = aiojson_arr_get(seasons, s);
        int64_t numero = -1;
        aiojson_node_int64(d, aiojson_obj_get(temp, "number"), &numero);
        const AioJsonNode *eps = aiojson_obj_get(temp, "episodes");
        if (!eps) continue;
        for (size_t j = 0; j < eps->u.arr.count; j++) {
          const AioJsonNode *ep = aiojson_arr_get(eps, j);
          int64_t epn = 0;
          aiojson_node_int64(d, aiojson_obj_get(ep, "number"), &epn);
          char quando[MDB_DATA_TAM] = "";
          if (!aiojson_node_str(aiojson_obj_get(ep, "last_watched_at"), quando, sizeof quando))
            aiojson_node_str(aiojson_obj_get(ep, "watched_at"), quando, sizeof quando);
          aplicarEpisodio(imdb, (int)numero, (int)epn, quando, &c, sessao);
        }
      }
    }
    vistoep_fonte_log(imdb, "mdb", &c);
    n += c.vistos;
  }
  return n;
}

static int aplicarEpisodiosSolto(const AioJsonDoc *d, const AioJsonNode *arr, uint64_t sessao) {
  int n = 0;
  for (size_t i = 0; i < arr->u.arr.count && sessaoVale(sessao); i++) {
    const AioJsonNode *item = aiojson_arr_get(arr, i);
    const AioJsonNode *show = aiojson_obj_get(item, "show");
    if (!show) show = aiojson_obj_get(item, "episode");
    if (!show) continue;
    const AioJsonNode *ids = aiojson_obj_get(show, "ids");
    char imdb[24] = "";
    aiojson_node_str(aiojson_obj_get(ids, "imdb"), imdb, sizeof imdb);
    if (!imdbValido(imdb)) continue;
    int64_t t = -1, ep = 0;
    if (!aiojson_node_int64(d, aiojson_obj_get(item, "season"), &t))
      aiojson_node_int64(d, aiojson_obj_get(item, "season_number"), &t);
    if (!aiojson_node_int64(d, aiojson_obj_get(item, "episode"), &ep))
      aiojson_node_int64(d, aiojson_obj_get(item, "episode_number"), &ep);
    char quando[MDB_DATA_TAM] = "";
    if (!aiojson_node_str(aiojson_obj_get(item, "last_watched_at"), quando, sizeof quando))
      aiojson_node_str(aiojson_obj_get(item, "watched_at"), quando, sizeof quando);
    VistoFonte c = {0};
    aplicarEpisodio(imdb, (int)t, (int)ep, quando, &c, sessao);
    if (c.vistos) vistoep_fonte_log(imdb, "mdb", &c);
    n += c.vistos;
  }
  return n;
}

// Uma pagina validada pelo backend. Parse defensivo: pagina invalida so
// interrompe ESTA volta — a proxima sai na mesma cadencia de 6 h.
static int aplicarPagina(const char *json, uint64_t sessao) {
  AioJsonArena arena;
  AioJsonDoc d;
  if (!json || !aiojson_arena_init(&arena, AIOJSON_DEFAULT_ARENA_CAP)) return 0;
  int n = 0;
  if (aiojson_parse(&arena, json, strlen(json), &d) == AIOJSON_OK) {
    const AioJsonNode *movies = aiojson_obj_get(d.root, "movies");
    const AioJsonNode *shows = aiojson_obj_get(d.root, "shows");
    const AioJsonNode *eps = aiojson_obj_get(d.root, "episodes");
    if (movies) n += aplicarFilmes(&d, movies, sessao);
    if (shows) n += aplicarShows(&d, shows, sessao);
    if (eps) n += aplicarEpisodiosSolto(&d, eps, sessao);
  } else {
    printf("[mdb] pull: pagina de vistos invalida, volta ignorada\n");
  }
  aiojson_arena_free(&arena);
  return n;
}

// ------------------------------------------------------------- fio de fundo

#define MDB_PULL_INTERVALO_S (6 * 3600)
#define MDB_PASSO_S 60

static pthread_mutex_t travaFio = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t condFio = PTHREAD_COND_INITIALIZER;
static int fioVivo;
static time_t ultimoPull;
static unsigned long long gerDoPull;   // troca de perfil/conta rearma o pull
// Recuo do pull que falhou. O fio acorda a cada 60 s E a cada gesto, e cada
// tentativa recomeca da pagina 1: sem isto a cota da API iria embora em rajadas.
static time_t pullDepoisDe;
static int pullFalhas;

static int puxarVistos(unsigned long long ger, uint64_t sessao) {
  MdbPagina pagina;
  char cursor[MDB_CURSOR_TAM] = "";
  int total = 0, paginas = 0;
  for (;;) {
    MdbResultado r = mdblist_sync_ler(ger, MDB_LE_WATCHED, NULL,
                                      cursor[0] ? cursor : NULL, 250, &pagina);
    if (r.estado != MDB_OK) {
      // O que ja entrou fica (a aplicacao so marca), mas o pull NAO conta como
      // feito: contar deixava o resto para dali a 6 h.
      printf("[mdb] pull de vistos recusado: estado %d http %d pagina %d\n",
             (int)r.estado, r.http, paginas + 1);
      // Sem resposta e sem pagina (sem rede, freio de 429 em pe) nao gastou
      // cota: a volta de 60 s serve. O resto dobra a espera, ate as 6 h.
      if (paginas || r.http) {
        int espera = MDB_PASSO_S << (pullFalhas < 9 ? pullFalhas++ : 9);
        if (espera > MDB_PULL_INTERVALO_S) espera = MDB_PULL_INTERVALO_S;
        pullDepoisDe = time(NULL) + espera;
      }
      return -1;
    }
    total += aplicarPagina(pagina.json, sessao);
    paginas++;
    int temMais = pagina.cursor[0] != 0;
    snprintf(cursor, sizeof cursor, "%s", pagina.cursor);
    mdblist_pagina_limpar(&pagina);
    if (!temMais || paginas >= 40) break;
  }
  pullFalhas = 0;
  pullDepoisDe = 0;
  printf("[mdb] pull de vistos: %d titulos/episodios aplicados em %d paginas\n", total, paginas);
  return total;
}

static void ciclo(void) {
  unsigned long long ger = mdblist_sync_geracao();
  if (!ger) return;
  // Drenagem: um item por enviar; freio em vazio, backoff ou rede.
  for (int i = 0; i < 64; i++) {
    MdbResultado r = mdblist_sync_enviar(ger);
    if (r.estado == MDB_OK) continue;
    if (r.estado != MDB_VAZIO && r.estado != MDB_SEM_CREDENCIAL && r.estado != MDB_SESSAO)
      printf("[mdb] drenagem parou: estado %d http %d\n", (int)r.estado, r.http);
    break;
  }
  // Pull de vistos na cadencia. A sessao vai na aplicacao dos episodios.
  time_t agora = time(NULL);
  if (ger != gerDoPull) { gerDoPull = ger; ultimoPull = 0; pullDepoisDe = 0; pullFalhas = 0; }
  if (agora - ultimoPull >= MDB_PULL_INTERVALO_S && agora >= pullDepoisDe) {
    uint64_t sessao = nv_perfil_sessao_ler();
    if (puxarVistos(ger, sessao) >= 0) ultimoPull = agora;
  }
}

static void *fioTrab(void *arg) {
  (void)arg;
  pthread_mutex_lock(&travaFio);
  for (;;) {
    pthread_mutex_unlock(&travaFio);
    ciclo();
    pthread_mutex_lock(&travaFio);
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    ts.tv_sec += MDB_PASSO_S;
    pthread_cond_timedwait(&condFio, &travaFio, &ts);
  }
  return NULL;
}

static void garantirFio(void) {
  pthread_mutex_lock(&travaFio);
  if (!fioVivo) {
    pthread_t t;
    if (!pthread_create(&t, NULL, fioTrab, NULL)) {
      pthread_detach(t);
      fioVivo = 1;
    }
  }
  pthread_cond_signal(&condFio);
  pthread_mutex_unlock(&travaFio);
}

void mdbponte_kick(void) {
  pthread_mutex_lock(&travaFio);
  if (fioVivo) pthread_cond_signal(&condFio);
  pthread_mutex_unlock(&travaFio);
}

// ------------------------------------------------------------ inicializacao

void mdbponte_iniciar(void) {
  static int ligado;
  if (!ligado) {
    ligado = 1;
    visto_ao_marcar(aoMarcarVisto);
    salvos_ao_definir(aoSalvar);
  }
  // O fio nasce mesmo sem credencial: a chave da conta pode chegar DEPOIS,
  // no primeiro ciclo de sync, e o ciclo() ja sai cedo enquanto a geracao
  // for zero. Custo parado: um despertar por minuto.
#ifdef NV_MDBLIST_TESTE
  // No harness o fio nao nasce: drenagem e pull sao sincronos, pelo teste.
  if (0) garantirFio();
#else
  garantirFio();
#endif
}

#ifdef NV_MDBLIST_TESTE
int mdbponte_teste_drenar(void) {
  unsigned long long ger = mdblist_sync_geracao();
  if (!ger) return (int)MDB_SESSAO;
  int ultimo = (int)MDB_VAZIO;
  for (int i = 0; i < 64; i++) {
    MdbResultado r = mdblist_sync_enviar(ger);
    ultimo = (int)r.estado;
    if (r.estado != MDB_OK) break;
  }
  return ultimo;
}

int mdbponte_teste_puxar(void) {
  unsigned long long ger = mdblist_sync_geracao();
  if (!ger) return -1;
  return puxarVistos(ger, nv_perfil_sessao_ler());
}
#endif
