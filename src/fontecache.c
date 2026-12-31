#include "fontecache.h"
#include "addons.h"
#include "livetv_regras.h"
#include "player.h"
#include "perfisessao.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#if defined(__GNUC__) || defined(__clang__)
extern int addons_consultar_sessao(const char *, const char *, const char *, int,
    int (*)(void *), void *, Stream **, uint64_t) NV_PERFIL_OPCIONAL;
#endif
// O relogio e um macro para o teste poder avancar o tempo sem dormir. No app
// e SDL_GetTicks, o mesmo relogio de stream_idade_ms.
#ifndef FC_AGORA
#define FC_AGORA() SDL_GetTicks()
#endif

typedef struct {
  char id[64], tipo[16], base[NV_ADDON_URL_MAX];
} ChaveCanal;

typedef struct {
  char id[64], tipo[16], origem[NV_ADDON_URL_MAX];
  Stream *lista;          // malloc de n * sizeof(Stream); NULL = vaga
  int     n;
  uint64_t sessao;
  Uint32  quando;         // FC_AGORA() de quando a lista chegou
} Entrada;

// TUDO ABAIXO E COMPARTILHADO entre o fio da UI (engatilhar/pegar/avancar), o
// fio da busca principal (guardar) e o fio do prefetch. Uma trava so, no
// padrao de addTrava/legTrava em addons.c: as secoes sao curtas e nenhuma faz
// rede com a trava tomada.
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Entrada cache[FONTECACHE_MAX];
typedef struct {
  Entrada resposta;
  FontecacheEscopo escopo;
} EntradaVod;
static EntradaVod vod[FONTECACHE_VOD_MAX];
static unsigned vodGeracao;

// Os pedidos do guia: no maximo dois (um vizinho de cada lado). Substituidos
// inteiros a cada engatilhar — o foco mudou, os vizinhos de antes nao
// interessam mais.
static ChaveCanal focoAtual, pend[2], emCurso;
static unsigned fila;
static int pendente[2];
static FontecachePermite permiteVizinho;
static Uint32 pedidoEm, inicioVizinho;

// O prefetch em curso. `emCurso` e o id na rede; `cancelar` e lido pelo fio de
// rede entre um addon e outro; `criado` diz se ha um pthread_t para juntar
// (o padrao de fioLegCriado), porque um fio terminado que ninguem junta vaza.
static pthread_t fio;
static int    vivo, criado;
static int    cancelar, prefetchAdotado;
static int    emCursoVod;
static FontecacheEscopo preEscopo;
static uint64_t preSessao, pendSessao;

static int expirada(const Entrada *e, Uint32 agora) {
  return (Uint32)(agora - e->quando) > FONTECACHE_VALIDADE_MS;
}

// Com a trava tomada.
static void soltar(Entrada *e) {
  free(e->lista);
  memset(e, 0, sizeof *e);
}

// Com a trava tomada. Indice por origem, id e tipo, ou -1. Expiradas
// que encontra pelo caminho sao soltas na hora — memoria que nao serve mais
// nao fica ocupada esperando alguem pedir justamente aquele canal.
static int achar(const char *id, const char *tipo, const char *base, Uint32 agora) {
  int i, r = -1;
  for (i = 0; i < FONTECACHE_MAX; i++) {
    if (!cache[i].lista) continue;
    if (!nv_perfil_fonte_atual(cache[i].sessao) || expirada(&cache[i], agora)) { soltar(&cache[i]); continue; }
    if (!strcmp(cache[i].id, id) && !strcmp(cache[i].tipo, tipo) &&
        !strcmp(cache[i].origem, base)) r = i;
  }
  return r;
}

static int chaveValida(const char *id, const char *tipo, const char *base) {
  return id && *id && nv_tipo_canal(tipo) && strlen(id) < sizeof emCurso.id &&
         strlen(tipo) < sizeof emCurso.tipo && base && strlen(base) < sizeof emCurso.base;
}

static int mesmoCanal(const ChaveCanal *a, const ChaveCanal *b) {
  return !strcmp(a->id, b->id) && !strcmp(a->tipo, b->tipo) && !strcmp(a->base, b->base);
}

static void limparFila(void) {
  memset(&focoAtual, 0, sizeof focoAtual);
  memset(pend, 0, sizeof pend);
  pendente[0] = pendente[1] = 0;
  permiteVizinho = NULL;
  pendSessao = 0;
  fila++;
}

// Com a trava tomada. Assume a lista inteira na entrada da mesma chave (a
// lista nova substitui a velha), senao uma vaga, senao a MAIS ANTIGA — que e
// a mais perto de expirar e a que menos provavelmente o proximo zap quer.
static void guardarSemTrava(const char *id, const char *tipo, const char *base,
                            Stream *lista, int n, Uint32 agora) {
  int i, alvo = achar(id, tipo, base, FC_AGORA());
  if (alvo < 0)
    for (i = 0; i < FONTECACHE_MAX; i++) if (!cache[i].lista) { alvo = i; break; }
  if (alvo < 0) {
    alvo = 0;
    for (i = 1; i < FONTECACHE_MAX; i++)
      if ((Sint32)(cache[i].quando - cache[alvo].quando) < 0) alvo = i;
  }
  soltar(&cache[alvo]);
  snprintf(cache[alvo].id, sizeof cache[alvo].id, "%s", id);
  snprintf(cache[alvo].tipo, sizeof cache[alvo].tipo, "%s", tipo);
  snprintf(cache[alvo].origem, sizeof cache[alvo].origem, "%s", base);
  cache[alvo].lista = lista;
  cache[alvo].n = n;
  cache[alvo].quando = agora;
  cache[alvo].sessao = nv_perfil_sessao_ler();
}

void fontecache_canal_guardar(const char *id, const char *tipo, const char *base,
                             const Stream *lista, int n, uint64_t sessao, unsigned geracao) {
  base = base ? base : "";
  if (!chaveValida(id, tipo, base) || !lista || n <= 0 || n > FONTECACHE_FONTES_MAX) return;
  Uint32 quando = FC_AGORA();
  Stream *copia = malloc(sizeof(Stream) * (size_t)n);
  if (!copia) return;
  memcpy(copia, lista, sizeof(Stream) * (size_t)n);
  if (nv_perfil_fonte_travar(sessao)) {
    pthread_mutex_lock(&trava);
    if (geracao == vodGeracao) {
      guardarSemTrava(id, tipo, base, copia, n, quando);
      copia = NULL;
    }
    pthread_mutex_unlock(&trava);
    nv_perfil_sessao_destravar();
  }
  free(copia);
}

void fontecache_guardar_sessao(const char *id, const char *tipo, const Stream *lista, int n, uint64_t sessao) {
  fontecache_canal_guardar(id, tipo, "", lista, n, sessao, fontecache_vod_geracao());
}

void fontecache_guardar(const char *id, const char *tipo, const Stream *lista, int n) {
  fontecache_guardar_sessao(id, tipo, lista, n, nv_perfil_sessao_ler());
}

static int pegarCanal(const char *id, const char *tipo, const char *base,
                      Stream **lista, int *n, Uint32 *idade, int adotar) {
  int i, r = FC_NADA;
  Uint32 agora;
  base = base ? base : "";
  if (idade) *idade = 0;
  if (lista) *lista = NULL;
  if (n) *n = 0;
  if (!chaveValida(id, tipo, base)) return FC_NADA;
  pthread_mutex_lock(&trava);
  agora = FC_AGORA();
  i = achar(id, tipo, base, agora);
  if (i >= 0) {
    // CONSOME: a entrada sai do cache e a propriedade da lista passa ao
    // chamador, sem copiar.
    if (lista) { *lista = cache[i].lista; cache[i].lista = NULL; }
    if (n) *n = cache[i].n;
    if (idade) *idade = agora - cache[i].quando;
    soltar(&cache[i]);
    r = FC_ACERTO;
  } else if (vivo && !emCursoVod && !cancelar && nv_perfil_fonte_atual(preSessao) &&
             !strcmp(emCurso.id, id) && !strcmp(emCurso.tipo, tipo) && !strcmp(emCurso.base, base)) {
    // Mesmo se o transporte demorar a concluir, a UI nao aguardara alem
    // do orcamento original da antecipacao. A busca normal segue livre.
    if ((Uint32)(agora - inicioVizinho) >= FONTECACHE_VIZINHO_S * 1000u) cancelar = 1;
    else {
      if (adotar) prefetchAdotado = 1;
      r = FC_EM_CURSO;
    }
  }
  pthread_mutex_unlock(&trava);
  return r;
}

int fontecache_canal_pegar(const char *id, const char *tipo, const char *base,
                          Stream **lista, int *n, Uint32 *idade) {
  return pegarCanal(id, tipo, base, lista, n, idade, 1);
}

int fontecache_pegar(const char *id, const char *tipo, Stream **lista, int *n) {
  return pegarCanal(id, tipo, "", lista, n, NULL, 0);
}

int fontecache_n(void) {
  int i, k = 0;
  pthread_mutex_lock(&trava);
  Uint32 agora = FC_AGORA();
  for (i = 0; i < FONTECACHE_MAX; i++)
    if (cache[i].lista && nv_perfil_fonte_atual(cache[i].sessao) && !expirada(&cache[i], agora)) k++;
  pthread_mutex_unlock(&trava);
  return k;
}

static int ehVod(const char *tipo) {
  return tipo && (!strcmp(tipo, "movie") || !strcmp(tipo, "series"));
}

static int mesmoEscopo(const FontecacheEscopo *a, const FontecacheEscopo *b) {
  return nv_perfil_fonte_mesma(a->sessao, b->sessao) && a->perfil == b->perfil && a->addons == b->addons &&
         a->geracao == b->geracao && !strcmp(a->conta, b->conta);
}

// Com a trava. Uma troca de conta/perfil/configuracao tambem solta os dados
// anteriores, em vez de deixa-los ocupados ate alguem pedir o mesmo titulo.
static void podarVod(const FontecacheEscopo *escopo, Uint32 agora) {
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++) {
    Entrada *e = &vod[i].resposta;
    if (e->lista && ((Uint32)(agora - e->quando) >= FONTECACHE_VOD_VALIDADE_MS ||
                    !mesmoEscopo(&vod[i].escopo, escopo)))
      soltar(e);
  }
}

unsigned fontecache_vod_geracao(void) {
  unsigned g;
  pthread_mutex_lock(&trava);
  g = vodGeracao;
  pthread_mutex_unlock(&trava);
  return g;
}

void fontecache_vod_limpar(void) {
  pthread_mutex_lock(&trava);
  vodGeracao++;
  if (vivo) cancelar = 1;
  limparFila();
  for (int i = 0; i < FONTECACHE_MAX; i++) soltar(&cache[i]);
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++) soltar(&vod[i].resposta);
  pthread_mutex_unlock(&trava);
}

static int guardarVodSemTrava(const char *id, const char *tipo, const char *origem,
                            const FontecacheEscopo *escopo,
                            const Stream *lista, int n, Uint32 quando) {
  int alvo = -1;
  Uint32 agora = FC_AGORA();
  Stream *copia;
  size_t bytes;
  origem = origem ? origem : "";
  if (!id || !*id || !ehVod(tipo) || !escopo || !lista || n <= 0 ||
      strlen(id) >= sizeof vod[0].resposta.id ||
      strlen(origem) >= sizeof vod[0].resposta.origem ||
      (size_t)n > FONTECACHE_VOD_BYTES / sizeof(Stream) ||
      (Uint32)(agora - quando) >= FONTECACHE_VOD_VALIDADE_MS) return 0;
  bytes = sizeof(Stream) * (size_t)n;
  if (!nv_perfil_fonte_atual(escopo->sessao) || escopo->geracao != vodGeracao) return 0;
  podarVod(escopo, agora);
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++)
    if (vod[i].resposta.lista && !strcmp(vod[i].resposta.id, id) &&
        !strcmp(vod[i].resposta.tipo, tipo) && !strcmp(vod[i].resposta.origem, origem)) {
      alvo = i; break;
    }
  if (alvo < 0)
    for (int i = 0; i < FONTECACHE_VOD_MAX; i++)
      if (!vod[i].resposta.lista) { alvo = i; break; }
  if (alvo < 0) {
    alvo = 0;
    for (int i = 1; i < FONTECACHE_VOD_MAX; i++)
      if ((Uint32)(agora - vod[i].resposta.quando) >
          (Uint32)(agora - vod[alvo].resposta.quando)) alvo = i;
  }
  // Solta antes de alocar: mesmo a substituicao respeita o teto do cache.
  soltar(&vod[alvo].resposta);
  copia = malloc(bytes);
  if (copia) {
    Entrada *e = &vod[alvo].resposta;
    memcpy(copia, lista, bytes);
    snprintf(e->id, sizeof e->id, "%s", id);
    snprintf(e->tipo, sizeof e->tipo, "%s", tipo);
    e->lista = copia; e->n = n; e->quando = quando;
    vod[alvo].escopo = *escopo;
    snprintf(vod[alvo].resposta.origem, sizeof vod[alvo].resposta.origem, "%s", origem);
  }
  return copia != NULL;
}

void fontecache_vod_guardar(const char *id, const char *tipo, const char *origem,
                            const FontecacheEscopo *escopo,
                            const Stream *lista, int n, Uint32 quando) {
  pthread_mutex_lock(&trava);
  guardarVodSemTrava(id, tipo, origem, escopo, lista, n, quando);
  pthread_mutex_unlock(&trava);
}

int fontecache_vod_pegar(const char *id, const char *tipo, const char *origem,
                        const FontecacheEscopo *escopo,
                        Stream **lista, int *n, Uint32 *idade) {
  int r = FC_NADA;
  Uint32 agora = FC_AGORA();
  if (lista) *lista = NULL;
  if (n) *n = 0;
  if (idade) *idade = 0;
  if (!id || !*id || !ehVod(tipo) || !escopo || !lista || !n) return FC_NADA;
  origem = origem ? origem : "";
  pthread_mutex_lock(&trava);
  if (!nv_perfil_fonte_atual(escopo->sessao) || escopo->geracao != vodGeracao) { pthread_mutex_unlock(&trava); return FC_NADA; }
  podarVod(escopo, agora);
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++) {
    Entrada *e = &vod[i].resposta;
    if (!e->lista || strcmp(e->id, id) || strcmp(e->tipo, tipo) ||
        strcmp(vod[i].resposta.origem, origem)) continue;
    *lista = malloc(sizeof(Stream) * (size_t)e->n);
    if (*lista) {
      memcpy(*lista, e->lista, sizeof(Stream) * (size_t)e->n);
      *n = e->n;
      if (idade) *idade = agora - e->quando;
      r = FC_ACERTO;
    }
    break;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

void fontecache_vod_apagar(const char *id, const char *tipo, const char *origem,
                          const FontecacheEscopo *escopo) {
  if (!id || !tipo || !escopo) return;
  origem = origem ? origem : "";
  pthread_mutex_lock(&trava);
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++) {
    Entrada *e = &vod[i].resposta;
    if (e->lista && mesmoEscopo(&vod[i].escopo, escopo) &&
        !strcmp(e->id, id) && !strcmp(e->tipo, tipo) &&
        !strcmp(vod[i].resposta.origem, origem)) soltar(e);
  }
  pthread_mutex_unlock(&trava);
}

// --- o fio de prefetch ------------------------------------------------------------

static int cancelado(void *u) {
  int c;
  (void)u;
  pthread_mutex_lock(&trava); c = cancelar || !nv_perfil_fonte_atual(preSessao); pthread_mutex_unlock(&trava);
  return c;
}

static void *prefetch(void *u) {
  Stream *lista = NULL;
  ChaveCanal pedido;
  int n = -1, vodPedido;
  uint64_t sessao;
  FontecacheEscopo escopo;
  Uint32 inicio = FC_AGORA();
  (void)u;
  pthread_mutex_lock(&trava);
  pedido = emCurso;
  sessao = preSessao; vodPedido = emCursoVod; escopo = preEscopo;
  pthread_mutex_unlock(&trava);

  const char *id = pedido.id;
  if (!cancelado(NULL) && !vodPedido) {
    n = addons_consultar_vizinho(id, pedido.tipo, pedido.base, cancelado, NULL, &lista, sessao);
  } else if (vodPedido && !cancelado(NULL)) {
#if defined(__GNUC__) || defined(__clang__)
    if (!addons_consultar_sessao)
      n = addons_consultar(id, "series", "", FONTECACHE_FIOS, cancelado, NULL, &lista);
    else
#endif
      n = addons_consultar_sessao(id, "series", "", FONTECACHE_FIOS, cancelado, NULL, &lista, sessao);
  }

  // stream_extrair pode reservar 32 fontes para entregar uma. Retenha
  // somente n, mesmo no acerto transferido sem copia. Sem memoria, recua
  // para a busca normal em vez de ultrapassar o orcamento do cache.
  if (!vodPedido && lista && n > 0 && n <= FONTECACHE_FONTES_MAX) {
    Stream *compacta = realloc(lista, (size_t)n * sizeof *lista);
    if (compacta) lista = compacta;
    else n = 0;
  }
  int atual = nv_perfil_fonte_travar(sessao);
  pthread_mutex_lock(&trava);
  if (cancelar || !atual) {
    // Cedeu a um pedido real, ou o app esta fechando. O que veio pode estar
    // pela metade: fora.
    printf("[fontecache] %s: prefetch cedeu (%d fontes descartadas)\n", id, n > 0 ? n : 0);
  } else if (vodPedido) {
    if (guardarVodSemTrava(id, "series", "", &escopo, lista, n, FC_AGORA()))
      printf("[proximo] fontes do proximo pre-carregadas: %s %d fontes (%u ms)\n",
             id, n, (unsigned)(FC_AGORA() - inicio));
  } else if (lista && n > 0 && n <= FONTECACHE_FONTES_MAX) {
    guardarSemTrava(id, pedido.tipo, pedido.base, lista, n, FC_AGORA());
    lista = NULL;
    printf("[fontecache] %s: %d fontes engatilhadas\n", id, n);
  } else {
    // Nada ou erro: nao guarda. O pedido real vai a rede e ve por si.
    printf("[fontecache] %s: prefetch sem fontes\n", id);
  }
  memset(&emCurso, 0, sizeof emCurso);
  vivo = 0;
  pthread_mutex_unlock(&trava);
  if (atual) nv_perfil_sessao_destravar();
  free(lista);
  fflush(stdout);
  return NULL;
}

// SEM a trava. Arranca o proximo pedido pendente que ainda nao esta no cache,
// se nao ha fio no ar e o foco ja descansou. Quem chama ja garantiu que a
// busca principal esta ociosa e que o player nao esta carregando.
static void tentar(void) {
  pthread_mutex_lock(&trava);
  // Leia sob a trava. Um resultado publicado entre a leitura do relogio e a
  // entrada aqui poderia parecer ter quase 2^32 ms por subtracao sem sinal.
  Uint32 agora = FC_AGORA();
  if ((!pendente[0] && !pendente[1]) || vivo ||
      (Uint32)(agora - pedidoEm) < FONTECACHE_ESPERA_MS ||
      (Uint32)(agora - inicioVizinho) < FONTECACHE_INTERVALO_MS) {
    pthread_mutex_unlock(&trava);
    return;
  }
  if (!nv_perfil_fonte_atual(pendSessao) || (Uint32)(agora - pedidoEm) >= FONTECACHE_FILA_MS) {
    limparFila();
    pthread_mutex_unlock(&trava);
    return;
  }
  int k;
  for (k = 0; k < 2; k++) {
    if (!pendente[k]) continue;
    pendente[k] = 0;
    const ChaveCanal *c = &pend[k];
    if (achar(c->id, c->tipo, c->base, agora) < 0) break;
  }
  if (k == 2) { pthread_mutex_unlock(&trava); return; }
  unsigned geracaoFila = fila;
  FontecachePermite permite = permiteVizinho;
  ChaveCanal alvo = pend[k];
  int juntar = criado;
  pthread_mutex_unlock(&trava);

  // O fio anterior ja terminou (vivo == 0), mas ainda precisa ser juntado.
  if (juntar) pthread_join(fio, NULL);
  int autorizado = !permite || permite(alvo.id, alvo.tipo, alvo.base);

  pthread_mutex_lock(&trava);
  criado = 0;
  if (!autorizado || geracaoFila != fila || !nv_perfil_fonte_atual(pendSessao)) {
    pthread_mutex_unlock(&trava);
    return;
  }
  emCursoVod = prefetchAdotado = 0;
  preSessao = pendSessao;
  cancelar = 0;
  vivo = 1;
  emCurso = pend[k];
  inicioVizinho = FC_AGORA();
  if (pthread_create(&fio, NULL, prefetch, NULL) != 0) { vivo = 0; memset(&emCurso, 0, sizeof emCurso); }
  else criado = 1;
  pthread_mutex_unlock(&trava);
}

// Mesmo fio, limite de concorrencia e cancelamento do guia. Chamado pela UI;
// nunca ocupa o estado/resultado da busca real de addons.c.
int fontecache_precarregar_proximo(const char *id, const FontecacheEscopo *escopo) {
  int juntar, ok;
  if (!id || !*id || strlen(id) >= sizeof emCurso.id || !escopo || addons_ocupado()) return 0;
  pthread_mutex_lock(&trava);
  if (vivo) {
    // Posplay tenta novamente no quadro seguinte. Um vizinho que sobrou do
    // guia cede, sem interromper a lista ja adotada para um pedido real.
    if (!emCursoVod && !prefetchAdotado) { cancelar = 1; limparFila(); }
    pthread_mutex_unlock(&trava);
    return 0;
  }
  juntar = criado;
  pthread_mutex_unlock(&trava);
  if (juntar) pthread_join(fio, NULL);
  pthread_mutex_lock(&trava);
  criado = 0; cancelar = 0; vivo = 1; emCursoVod = 1;
  preEscopo = *escopo; preSessao = escopo->sessao;
  snprintf(emCurso.id, sizeof emCurso.id, "%s", id);
  // Vizinhos de um guia anterior nao devem arrancar durante o episodio.
  limparFila();
  ok = pthread_create(&fio, NULL, prefetch, NULL) == 0;
  if (ok) criado = 1;
  else { vivo = 0; memset(&emCurso, 0, sizeof emCurso); }
  pthread_mutex_unlock(&trava);
  return ok;
}

void fontecache_cancelar_proximo(void) {
  pthread_mutex_lock(&trava);
  if (emCursoVod && vivo) cancelar = 1;
  pthread_mutex_unlock(&trava);
}

static ChaveCanal copiarChave(const FontecacheCanal *c) {
  ChaveCanal r = {0};
  if (c && chaveValida(c->id, c->tipo, c->base)) {
    snprintf(r.id, sizeof r.id, "%s", c->id);
    snprintf(r.tipo, sizeof r.tipo, "%s", c->tipo);
    snprintf(r.base, sizeof r.base, "%s", c->base);
  }
  return r;
}

void fontecache_vizinhos(const FontecacheCanal *foco, const FontecacheCanal *primeiro,
                         const FontecacheCanal *segundo, FontecachePermite permite) {
  ChaveCanal atual = copiarChave(foco), a = copiarChave(primeiro), b = copiarChave(segundo);
  if (mesmoCanal(&atual, &a)) a = (ChaveCanal){0};
  if (mesmoCanal(&atual, &b) || mesmoCanal(&a, &b)) b = (ChaveCanal){0};
  uint64_t sessao = nv_perfil_sessao_ler();
  pthread_mutex_lock(&trava);
  // Nao interromper o proximo episodio nem um pedido ja adotado pelo player.
  if (vivo && emCursoVod) { pthread_mutex_unlock(&trava); return; }
  if (vivo && !cancelar && !prefetchAdotado &&
      (!nv_perfil_fonte_mesma(preSessao, sessao) || (!mesmoCanal(&emCurso, &atual) &&
       !mesmoCanal(&emCurso, &a) && !mesmoCanal(&emCurso, &b)))) cancelar = 1;
  // Reconstruir a mesma grade nao reinicia o debounce nem repete uma falha.
  if (!nv_perfil_fonte_mesma(pendSessao, sessao) || permiteVizinho != permite || !mesmoCanal(&atual, &focoAtual) ||
      !mesmoCanal(&a, &pend[0]) || !mesmoCanal(&b, &pend[1])) {
    fila++;
    permiteVizinho = permite;
    focoAtual = atual; pend[0] = a; pend[1] = b;
    for (int k = 0; k < 2; k++)
      pendente[k] = pend[k].id[0] && (!vivo || cancelar || !mesmoCanal(&emCurso, &pend[k]));
    pedidoEm = FC_AGORA(); pendSessao = sessao;
  }
  pthread_mutex_unlock(&trava);
  // So addons_estado avanca a fila. Nem uma grade reconstruida com o
  // debounce vencido pode largar rede antes do OK/Zap deste quadro.
}

void fontecache_engatilhar(const char *idAntes, const char *baseAntes,
                           const char *idDepois, const char *baseDepois) {
  FontecacheCanal a = {idAntes, "tv", baseAntes ? baseAntes : ""};
  FontecacheCanal b = {idDepois, "tv", baseDepois ? baseDepois : ""};
  fontecache_vizinhos(NULL, &b, &a, NULL);
}

void fontecache_sair_guia(void) {
  pthread_mutex_lock(&trava);
  limparFila();
  if (vivo && !emCursoVod) cancelar = 1;
  pthread_mutex_unlock(&trava);
}

void fontecache_avancar(void) {
  if (player_carregando()) return;
  tentar();
}

void fontecache_ceder(void) {
  pthread_mutex_lock(&trava);
  if (vivo) cancelar = 1;
  pthread_mutex_unlock(&trava);
}

void fontecache_abrir_sessao(void) {
  int i;
  pthread_mutex_lock(&trava);
  cancelar = 1;
  limparFila();
  for (i = 0; i < FONTECACHE_MAX; i++) soltar(&cache[i]);
  vodGeracao++;
  for (i = 0; i < FONTECACHE_VOD_MAX; i++) soltar(&vod[i].resposta);
  pthread_mutex_unlock(&trava);
}

void fontecache_encerrar(void) {
  int juntar, i;
  pthread_mutex_lock(&trava);
  cancelar = 1;
  juntar = criado;
  limparFila();
  pthread_mutex_unlock(&trava);
  if (juntar) pthread_join(fio, NULL);
  pthread_mutex_lock(&trava);
  criado = vivo = 0;
  memset(&emCurso, 0, sizeof emCurso);
  for (i = 0; i < FONTECACHE_MAX; i++) soltar(&cache[i]);
  vodGeracao++;
  for (i = 0; i < FONTECACHE_VOD_MAX; i++) soltar(&vod[i].resposta);
  pthread_mutex_unlock(&trava);
}
