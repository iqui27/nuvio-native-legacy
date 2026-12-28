#include "vistoep.h"
#define NV_DUBLE_SESSAO
#define NV_DUBLE_CONTAPEND
#include "perfisessao.h"
#include "contapend.h"

#include "js.h"
#include <limits.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// TETO. Uma pessoa que acompanha 100 series com 50 episodios cada tem 5000
// entradas; a 24 bytes sao 120 KB, que cabem com folga ate no heap FIXO de
// 256 MiB do alvo Tizen (tools/tizen.sh). O teto existe para uma resposta
// absurda nao virar consumo sem limite, e nao porque 8000 seja um numero
// especial. Estourado, o mapa PARA DE CRESCER e diz no log — o que ja entrou
// continua valendo, porque meio mapa e melhor que nenhum.
#define VE_LOTE VE_LOTE_MAX

// Two answers per episode. `visto`: the person and every source but Simkl.
// `smk`: Simkl's, which always arrives as the show's whole set
// (vistoep_simkl), so what Simkl drops goes without touching what another
// source said, whichever of them wrote first. Watched = either.
typedef struct { char id[16]; short temp, ep; unsigned char visto, smk; VistoOrigem origem; } Marca;
enum { SMK_VISTO = 1, SMK_SO = 2 /* nobody but Simkl knows this row */, SMK_NOVO = 4,
       SMK_TEM = 8 /* Simkl has it, though the person's "not watched" wins */ };
static int marcado(const Marca *m) { return m->visto || (m->smk & SMK_VISTO); }
static Marca *mapa;
static int n, cap, avisouTeto;
// Sobe a cada mudanca de estado no mapa (vistoep_revisao).
static unsigned revisao;
// TRAVA DO MAPA. Escrevem nele o fio de extras (extras.c, parte 0, ao abrir a
// pagina de uma serie) e o fio principal (sync_passo, player, episodios,
// agenda, logout); le o desenho do detalhe. Sem ela o realloc de definir()
// num fio soltava o vetor que o outro estava lendo ou escrevendo — o ASAN
// pegou no Mac (heap-use-after-free em achar, lido pelo desenho do detalhe
// enquanto o fio de extras crescia o mapa). Toda funcao publica trava; as
// estaticas (achar, definir) supoem a trava tomada.
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
// Fila de entrada da trava: quem espera nela segura esta segunda mutex ate
// conseguir a primeira, entao um leitor em laco nao pode passar na frente de
// um escritor ja enfileirado quando a procura indexada ficou muito curta.
static pthread_mutex_t filaTrava = PTHREAD_MUTEX_INITIALIZER;
static void veTravar(void) {
  pthread_mutex_lock(&filaTrava);
  pthread_mutex_lock(&trava);
  pthread_mutex_unlock(&filaTrava);
}
static void veDestravar(void) { pthread_mutex_unlock(&trava); }

// So o id do titulo. "tt123:2:8" e "tt123" tem de casar: o primeiro e o formato
// que CatItem.imdb carrega num item de "Continuar assistindo", e quem chama
// daqui nem sempre sabe qual dos dois tem na mao. O corte vale so para o
// sufixo numerico de episodio: "tmdb:123" e "kitsu:12" sao ids inteiros de
// titulo, nao temporadas/episodios — cortar no primeiro ':' fundiria series
// diferentes do mesmo provedor.
static void base(const char *origem, char *dst, size_t tam) {
  size_t k;
  const char *ult, *sep, *p;
  if (!dst || !tam) return;
  dst[0] = 0;
  if (!origem) return;
  k = strlen(origem);
  ult = strrchr(origem, ':');
  if (ult && ult[1] >= '0' && ult[1] <= '9') {
    for (p = ult + 1; *p >= '0' && *p <= '9'; p++) {}
    if (!*p) {
      sep = ult;
      while (sep > origem && sep[-1] >= '0' && sep[-1] <= '9') sep--;
      if (sep > origem && sep[-1] == ':' && sep < ult) {
        size_t tituloN = (size_t)(sep - 1 - origem);
        if (!strncmp(origem, "tt", 2) || memchr(origem, ':', tituloN))
          k = tituloN;
      }
    }
  }
  if (k >= tam) k = tam - 1;
  memcpy(dst, origem, k);
  dst[k] = 0;
}

// Indice aberto por (id, temporada, episodio): a importacao de um historico
// cheio fazia uma varredura linear por episodio novo. O vetor guarda posicoes,
// nao ponteiros, entao o realloc do mapa nao o invalida; so esquecer() e
// vistoep_simkl() removem episodio, e os dois descartam o indice inteiro.
static int *idx;
static int idxCap, idxInutil;

static unsigned idxHash(const char *id, int t, int e) {
  unsigned h = 2166136261u;
  while (*id) { h ^= (unsigned char)*id++; h *= 16777619u; }
  h ^= (unsigned)t; h *= 16777619u;
  h ^= (unsigned)e; h *= 16777619u;
  return h;
}

static int idxMesmo(int pos, const char *id, int t, int e) {
  return mapa[pos].temp == t && mapa[pos].ep == e && !strcmp(mapa[pos].id, id);
}

static void idxPorEm(int *v, int cap, int pos) {
  size_t h = idxHash(mapa[pos].id, mapa[pos].temp, mapa[pos].ep) & (size_t)(cap - 1);
  while (v[h] >= 0) h = (h + 1) & (size_t)(cap - 1);
  v[h] = pos;
}

static void idxSoltar(void) {
  free(idx);
  idx = NULL;
  idxCap = 0;
}

static int idxPreparar(int precisa) {
  int quer = 512, *nv, i;
  if (idxInutil) return 0;
  while (quer < precisa * 2) quer *= 2;
  if (idx && idxCap >= quer) return 1;
  nv = (int *)malloc((size_t)quer * sizeof *nv);
  if (!nv) {
    idxSoltar();
    idxInutil = 1;
    return 0;
  }
  for (i = 0; i < quer; i++) nv[i] = -1;
  for (i = 0; i < n; i++) idxPorEm(nv, quer, i);
  idxSoltar();
  idx = nv;
  idxCap = quer;
  return 1;
}

static int achar(const char *id, int t, int e) {
  int i;
  if (n >= 32 && idxPreparar(n + 1)) {
    size_t h = idxHash(id, t, e) & (size_t)(idxCap - 1);
    for (;;) {
      int pos = idx[h];
      if (pos < 0) return -1;
      if (idxMesmo(pos, id, t, e)) return pos;
      h = (h + 1) & (size_t)(idxCap - 1);
    }
  }
  // Sem memoria para o indice: o percurso de contingencia original.
  for (i = 0; i < n; i++)
    if (mapa[i].temp == t && mapa[i].ep == e && !strcmp(mapa[i].id, id)) return i;
  return -1;
}

// The row of an episode, made when it is not there yet; -1 = invalid or full.
// The caller raises the revision: once for the row and its mark together.
static int linhaDe(const char *id, int temporada, int episodio) {
  int i;
  if (!id[0] || temporada < 0 || temporada > SHRT_MAX ||
      episodio < 1 || episodio > SHRT_MAX) return -1;
  i = achar(id, temporada, episodio);
  if (i >= 0) return i;
  if (n >= VE_MAX) {
    if (!avisouTeto) {
      avisouTeto = 1;
      printf("[vistoep] teto de %d episodios; o mapa para de crescer\n", VE_MAX);
      fflush(stdout);
    }
    return -1;
  }
  if (n == cap) {
    int novo = cap ? cap * 2 : 256;
    Marca *m;
    if (novo > VE_MAX) novo = VE_MAX;
    m = (Marca *)realloc(mapa, (size_t)novo * sizeof *m);
    if (!m) return -1;
    mapa = m; cap = novo;
  }
  memset(&mapa[n], 0, sizeof mapa[n]);
  snprintf(mapa[n].id, sizeof mapa[n].id, "%s", id);
  mapa[n].temp = (short)temporada;
  mapa[n].ep = (short)episodio;
  mapa[n].smk = SMK_SO;
  n++;
  if (idx) idxPorEm(idx, idxCap, n - 1);
  return n - 1;
}

// `pessoa`: a gesture. It answers for every source, so its "not watched" drops
// Simkl's mark as well; a source speaks only for itself.
static int definir(const char *imdb, int temporada, int episodio, int visto, int pessoa) {
  char id[16];
  int i, antes, linhas = n;
  base(imdb, id, sizeof id);
  if ((i = linhaDe(id, temporada, episodio)) < 0) return 0;
  antes = marcado(&mapa[i]);
  mapa[i].visto = visto ? 1 : 0;
  mapa[i].smk &= (unsigned char)~SMK_SO;
  if (pessoa && !visto) mapa[i].smk = 0;
  if (n != linhas || marcado(&mapa[i]) != antes) revisao++;
  return 1;
}

// O JUIZ DAS DESMARCACOES (vistonao.c), injetado por app.c. Ponteiros e nao
// include: este arquivo entra sozinho em uma duzia de testes, e o juiz precisa
// de perfil, sessao e disco. Sem juiz ligado nada e barrado — o comportamento
// de antes. SEMPRE chamados FORA da trava do mapa: eles tem a trava deles e
// gravam em disco, e o desenho le o mapa a cada quadro.
static int  (*lapBarra)(const char *imdb, int temporada, int episodio, long long remotoMs);
static void (*lapGesto)(const char *imdb, const VistoPar *pares, int n, int visto);

void vistoep_lapides(int (*barra)(const char *, int, int, long long),
                     void (*gesto)(const char *, const VistoPar *, int, int)) {
  lapBarra = barra;
  lapGesto = gesto;
}

void vistoep_definir(const char *imdb, int temporada, int episodio, int visto) {
  veTravar();
  definir(imdb, temporada, episodio, visto, 1);
  veDestravar();
  // MARCAR AQUI E A PESSOA (o player ao concluir o episodio): assistir de novo
  // desfaz a desmarcacao. O 0 daqui nao cria uma — quem desmarca e o gesto da
  // tela (vistoep_aplicar / vistoep_marcar_lote), e leitor de rede nao passa
  // por esta funcao (vistoep_fonte).
  if (visto && lapGesto && episodio >= 1 && episodio <= SHRT_MAX &&
      temporada >= 0 && temporada <= SHRT_MAX) {
    VistoPar par;
    par.temporada = (short)temporada;
    par.episodio = (short)episodio;
    lapGesto(imdb, &par, 1, 1);
  }
}

static int estado(const char *imdb, int temporada, int episodio) {
  char id[16];
  int i;
  base(imdb, id, sizeof id);
  if (!id[0]) return -1;
  i = achar(id, temporada, episodio);
  return i < 0 ? -1 : marcado(&mapa[i]);
}
int vistoep_estado(const char *imdb, int temporada, int episodio) {
  int r;
  veTravar();
  r = estado(imdb, temporada, episodio);
  veDestravar();
  return r;
}

int vistoep_so_simkl(const char *imdb, int temporada, int episodio) {
  char id[16];
  int i, r;
  base(imdb, id, sizeof id);
  if (!id[0]) return 0;
  veTravar();
  i = achar(id, temporada, episodio);
  r = i >= 0 && marcado(&mapa[i]) && !mapa[i].visto;
  veDestravar();
  return r;
}

int vistoep_origem(const char *imdb, int temporada, int episodio, VistoOrigem *o) {
  char id[16];
  int i;
  *o = (VistoOrigem){0};
  base(imdb, id, sizeof id);
  if (!id[0]) return 0;
  veTravar();
  i = achar(id, temporada, episodio);
  if (i >= 0) *o = mapa[i].origem;
  veDestravar();
  return o->entrada > 0;
}

// ------------------------------------------------------------------ fontes

static void contarFonte(VistoFonte *c, int temporada, int episodio, int entrou, int juiz) {
  if (juiz > 0) {
    if (c->bloqueados < VE_FONTE_PARES) {
      c->par[c->bloqueados].temporada = (short)temporada;
      c->par[c->bloqueados].episodio = (short)episodio;
    }
    c->bloqueados++;
  } else if (entrou) {
    c->vistos++;
    if (juiz < 0) c->venceu++;
  }
}

// What a source says, after the person's own gestures. `*juiz` as in lapBarra.
static int julgar(const char *imdb, int temporada, int episodio, int visto,
                  long long remotoMs, int *juiz) {
  *juiz = 0;
  // Both remote states must respect persisted gestures, including restored marks.
  if (contapend_estado)
    visto = contapend_estado(imdb, "series", temporada, episodio, remotoMs, visto);
  if (visto && lapBarra) *juiz = lapBarra(imdb, temporada, episodio, remotoMs);
  return *juiz > 0 ? 0 : visto;
}

int vistoep_fonte(const char *imdb, int temporada, int episodio, int visto,
                  long long remotoMs, VistoFonte *c) {
  int ok, juiz;
  visto = julgar(imdb, temporada, episodio, visto, remotoMs, &juiz);
  veTravar();
  ok = definir(imdb, temporada, episodio, visto, 0);
  veDestravar();
  if (c) contarFonte(c, temporada, episodio, ok && visto, juiz);
  return ok;
}

int vistoep_simkl(const char *imdb, const VistoPar *pares, const VistoOrigem *origens,
                  const long long *ms, int np, VistoFonte *c, uint64_t sessao) {
  char id[16];
  unsigned char *sim;
  int i, w, k = 0;
  base(imdb, id, sizeof id);
  if (!id[0] || np < 0) return -1;
  sim = calloc((size_t)np + 1, 1);
  if (!sim) return -1;
  // The judges first, one at a time: they may write to disk (see lapBarra).
  for (i = 0; i < np; i++) {
    int juiz;
    if (!nv_perfil_sessao_travar(sessao)) { free(sim); return -1; }
    sim[i] = julgar(imdb, pares[i].temporada, pares[i].episodio, 1, ms ? ms[i] : 0, &juiz) != 0;
    if (c) contarFonte(c, pares[i].temporada, pares[i].episodio, sim[i], juiz);
    nv_perfil_sessao_destravar();
  }
  if (!nv_perfil_sessao_travar(sessao)) { free(sim); return -1; }
  veTravar();
  for (i = 0; i < np; i++) {
    int p = sim[i] ? linhaDe(id, pares[i].temporada, pares[i].episodio)
                   : achar(id, pares[i].temporada, pares[i].episodio);
    if (p < 0) continue;
    mapa[p].smk |= sim[i] ? SMK_NOVO : SMK_TEM;
    mapa[p].origem = origens ? origens[i] : (VistoOrigem){0};
  }
  // The set is replaced. A row that was only Simkl's leaves the map: it may be
  // a number of another list of the show, which "mark the season" must not see.
  for (i = w = 0; i < n; i++) {
    if (!strcmp(mapa[i].id, id)) {
      int antes = marcado(&mapa[i]), novo = mapa[i].smk & SMK_NOVO;
      if (!(mapa[i].smk & (SMK_NOVO | SMK_TEM))) mapa[i].origem = (VistoOrigem){0};
      mapa[i].smk = (unsigned char)((mapa[i].smk & SMK_SO) | (novo ? SMK_VISTO : 0));
      if (marcado(&mapa[i]) != antes) revisao++;
      if (mapa[i].smk == SMK_SO) continue;
      k += novo != 0;
    }
    if (w != i) mapa[w] = mapa[i];
    w++;
  }
  if (w != n) { n = w; idxSoltar(); }
  veDestravar();
  nv_perfil_sessao_destravar();
  free(sim);
  return k;
}

void vistoep_simkl_esquecer(void) {
  int i, w;
  veTravar();
  for (i = w = 0; i < n; i++) {
    if (marcado(&mapa[i]) && !mapa[i].visto) revisao++;
    if (mapa[i].smk & SMK_SO) continue;
    mapa[i].smk = 0;
    mapa[i].origem = (VistoOrigem){0};
    if (w != i) mapa[w] = mapa[i];
    w++;
  }
  if (w != n) { n = w; idxSoltar(); }
  veDestravar();
}

int vistoep_fonte_se_sessao(const char *imdb, int temporada, int episodio,
                          int visto, long long remotoMs, VistoFonte *c,
                          uint64_t sessao) {
  int ok;
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  ok = vistoep_fonte(imdb, temporada, episodio, visto, remotoMs, c);
  nv_perfil_sessao_destravar();
  return ok;
}

void vistoep_fonte_log(const char *imdb, const char *fonte, const VistoFonte *c) {
  char quais[VE_FONTE_PARES * 10 + 8];
  size_t u = 0;
  int i, k;
  if (!imdb || !fonte || !c) return;
  quais[0] = 0;
  k = c->bloqueados < VE_FONTE_PARES ? c->bloqueados : VE_FONTE_PARES;
  for (i = 0; i < k && u + 12 < sizeof quais; i++)
    u += (size_t)snprintf(quais + u, sizeof quais - u, "%sT%dE%d", i ? " " : ": ",
                          c->par[i].temporada, c->par[i].episodio);
  if (c->bloqueados > k && u + 5 < sizeof quais) snprintf(quais + u, sizeof quais - u, " ...");
  if (c->vistos)
    printf("[visto] marcado por %s-importacao pos=0 dur=0 assistido=0s id=%s n=%d (sem reproducao local)\n",
           fonte, imdb, c->vistos);
  printf("[vistoep] %s: %s +%d (bloqueados %d%s; remoto mais novo %d)\n", imdb, fonte,
         c->vistos, c->bloqueados, quais, c->venceu);
  fflush(stdout);
}

int vistoep_contar(const char *imdb) {
  char id[16];
  int i, k = 0;
  base(imdb, id, sizeof id);
  if (!id[0]) return 0;
  veTravar();
  for (i = 0; i < n; i++) if (marcado(&mapa[i]) && !strcmp(mapa[i].id, id)) k++;
  veDestravar();
  return k;
}

int vistoep_contar_sem_simkl(const char *imdb) {
  char id[16];
  int i, k = 0;
  base(imdb, id, sizeof id);
  if (!id[0]) return 0;
  veTravar();
  for (i = 0; i < n; i++) if (mapa[i].visto && !strcmp(mapa[i].id, id)) k++;
  veDestravar();
  return k;
}

int vistoep_total(const char *imdb) {
  char id[16];
  int i, k = 0;
  base(imdb, id, sizeof id);
  if (!id[0]) return 0;
  veTravar();
  for (i = 0; i < n; i++) if (!strcmp(mapa[i].id, id)) k++;
  veDestravar();
  return k;
}

int vistoep_conhecido(const char *imdb) {
  char id[16];
  int i;
  base(imdb, id, sizeof id);
  if (!id[0]) return 0;
  veTravar();
  for (i = 0; i < n; i++) if (!strcmp(mapa[i].id, id)) break;
  i = i < n;
  veDestravar();
  return i;
}

int vistoep_marcar_lote(const char *imdb, const VistoPar *pares, int qtd, int visto) {
  int i, mudou = 0;
  if (!pares) return 0;
  veTravar();
  for (i = 0; i < qtd; i++) {
    if (estado(imdb, pares[i].temporada, pares[i].episodio) == (visto ? 1 : 0)) {
      // Already watched, perhaps only by Simkl: now the person says so too.
      if (visto) definir(imdb, pares[i].temporada, pares[i].episodio, 1, 1);
      continue;
    }
    mudou += definir(imdb, pares[i].temporada, pares[i].episodio, visto, 1);
  }
  veDestravar();
  // O LOTE INTEIRO, e nao so o que mudou de estado: o gesto fala de todos
  // (ver vistoep_aplicar).
  if (lapGesto && qtd > 0) lapGesto(imdb, pares, qtd, visto);
  return mudou;
}

int vistoep_ajustar_vistos(int baseTrakt, int contarBase, int contarAgora, int exibidos) {
  int v = baseTrakt + (contarAgora - contarBase);
  if (v > exibidos) v = exibidos;
  return v < 0 ? 0 : v;
}

int vistoep_primeiro_nao_visto(const char *imdb, int *temporada, int *episodio) {
  char id[16];
  int i, bt = 0, be = 0;
  base(imdb, id, sizeof id);
  if (!id[0]) return 0;
  veTravar();
  for (i = 0; i < n; i++) {
    if (marcado(&mapa[i]) || mapa[i].temp < 1 || strcmp(mapa[i].id, id)) continue;
    if (!bt || mapa[i].temp < bt || (mapa[i].temp == bt && mapa[i].ep < be)) {
      bt = mapa[i].temp; be = mapa[i].ep;
    }
  }
  veDestravar();
  if (!bt) return 0;
  if (temporada) *temporada = bt;
  if (episodio) *episodio = be;
  return 1;
}

int vistoep_aplicar(const char *imdb, const VistoPar *lote, int n, int visto,
                    VistoPar *envio, int *ja) {
  int i, k = 0;
  if (ja) *ja = 0;
  if (!lote || !envio || n < 1) return 0;
  veTravar();
  for (i = 0; i < n; i++) {
    if (estado(imdb, lote[i].temporada, lote[i].episodio) == (visto ? 1 : 0)) {
      if (ja) (*ja)++;
      if (visto) definir(imdb, lote[i].temporada, lote[i].episodio, 1, 1);
      continue;
    }
    if (definir(imdb, lote[i].temporada, lote[i].episodio, visto, 1)) envio[k++] = lote[i];
  }
  veDestravar();
  // O GESTO VAI PARA O JUIZ COM O LOTE INTEIRO, e nao so com `envio`. Um
  // episodio que ja estava 0 aqui (o Trakt nao o tem) pode estar "visto" em
  // outra fonte que este mapa nao leu; "desmarcar a temporada" fala de todos.
  // Marcar solta a desmarcacao de todos pelo mesmo motivo.
  if (lapGesto) lapGesto(imdb, lote, n, visto);
  return k;
}

// O GESTO NO TITULO INTEIRO ("marcar/desmarcar a serie", visto.c). Nao mexe no
// estado do mapa — isso continua vindo da proxima leitura, como antes —, so
// avisa o juiz: marcar a serie SOLTA toda desmarcacao dela (senao um episodio
// desmarcado ontem ficaria de fora de "marquei tudo"); desmarcar a serie guarda
// a desmarcacao de cada episodio que o mapa tem como visto (senao a fonte que
// nao aplicar o remove traz a serie inteira de volta).
void vistoep_titulo_gesto(const char *imdb, int visto) {
  char id[16];
  VistoPar *pares;
  int i, k = 0;
  if (!lapGesto) return;
  base(imdb, id, sizeof id);
  if (!id[0]) return;
  if (visto) { lapGesto(id, NULL, 0, 1); return; }
  veTravar();
  for (i = 0; i < n; i++) if (marcado(&mapa[i]) && !strcmp(mapa[i].id, id)) k++;
  pares = k ? (VistoPar *)malloc(sizeof *pares * (size_t)k) : NULL;
  k = 0;
  if (pares)
    for (i = 0; i < n; i++)
      if (marcado(&mapa[i]) && !strcmp(mapa[i].id, id)) {
        pares[k].temporada = mapa[i].temp;
        pares[k].episodio = mapa[i].ep;
        k++;
      }
  veDestravar();
  if (pares && k) lapGesto(id, pares, k, 0);
  free(pares);
}

// ORDEM DE EPISODIO E (temporada, numero), nesta ordem — nao o numero sozinho.
// A temporada 0 dos especiais fica ANTES da 1, que e onde o Trakt tambem a
// coloca; marcar "ate aqui" no episodio 3 da temporada 2 nao pode arrastar a
// temporada 3 so porque o numero dela e menor.
static int antesOuIgual(int t, int e, int tAlvo, int eAlvo) {
  if (t != tAlvo) return t < tAlvo;
  return e <= eAlvo;
}

static int intervalo(const char *imdb, int temporada, int episodio, int frente,
                     int agT, int agE, VistoPar *saida, int max) {
  char id[16];
  int i, k = 0;
  base(imdb, id, sizeof id);
  if (!id[0]) return 0;
  // `saida` NULO E MODO CONTAGEM, e `max` e ignorado nele. A tela precisa do
  // NUMERO antes de decidir se cabe pedir a acao ("Ate aqui (7 episodios)"), e
  // sem isto ela teria de alocar um vetor so para descobrir o tamanho — ou,
  // pior, passar max=0 e receber 0 sempre, que foi o primeiro erro aqui.
  veTravar();
  for (i = 0; i < n; i++) {
    if (strcmp(mapa[i].id, id)) continue;
    int t = mapa[i].temp, e = mapa[i].ep;
    if (frente ? !antesOuIgual(temporada, episodio, t, e)
               : !antesOuIgual(t, e, temporada, episodio)) continue;
    if (agT > 0 && agE > 0 && antesOuIgual(agT, agE, t, e)) continue;
    if (saida) {
      if (k >= max) break;
      saida[k].temporada = mapa[i].temp;
      saida[k].episodio = mapa[i].ep;
    }
    k++;
  }
  veDestravar();
  return k;
}

int vistoep_ate_aqui(const char *imdb, int temporada, int episodio,
                     VistoPar *saida, int max) {
  return intervalo(imdb, temporada, episodio, 0, 0, 0, saida, max);
}

int vistoep_temporada(const char *imdb, int temporada, VistoPar *saida, int max) {
  char id[16];
  int i, k = 0;
  base(imdb, id, sizeof id);
  if (!id[0]) return 0;
  veTravar();
  for (i = 0; i < n; i++) {                 // saida nula = contagem, ver acima
    if (mapa[i].temp != temporada || strcmp(mapa[i].id, id)) continue;
    if (saida) {
      if (k >= max) break;
      saida[k].temporada = mapa[i].temp;
      saida[k].episodio = mapa[i].ep;
    }
    k++;
  }
  veDestravar();
  return k;
}

int vistoep_lote(const char *imdb, int modo, int temporada, int episodio,
                 const VistoPar *cat, int nCat, int agT, int agE,
                 VistoPar *saida, int max) {
  static VistoPar buf[VE_LOTE];
  int k, i, j;
  if (saida && max < 1) return 0;
  if (modo == VE_LOTE_DAQUI)
    k = intervalo(imdb, temporada, episodio, 1, agT, agE, buf, VE_LOTE);
  else
    k = modo == VE_LOTE_ATE ? vistoep_ate_aqui(imdb, temporada, episodio, buf, VE_LOTE)
                           : vistoep_temporada(imdb, temporada, buf, VE_LOTE);
  for (i = 0; cat && i < nCat && k < VE_LOTE; i++) {
    int t = cat[i].temporada, e = cat[i].episodio, dentro;
    if (e < 1) continue;
    // Nao foi ao ar: a partir de (agT, agE), o proximo episodio da agenda.
    if (agT > 0 && agE > 0 && (t != agT ? t > agT : e >= agE)) continue;
    dentro = modo == VE_LOTE_DAQUI ? t >= 0 && antesOuIgual(temporada, episodio, t, e)
           : modo == VE_LOTE_ATE ? t > 0 && antesOuIgual(t, e, temporada, episodio)
                                : t == temporada;
    if (!dentro) continue;
    for (j = 0; j < k; j++) if (buf[j].temporada == t && buf[j].episodio == e) break;
    if (j < k) continue;
    buf[k].temporada = (short)t;
    buf[k].episodio = (short)e;
    k++;
  }
  if (saida) {
    if (k > max) k = max;
    memcpy(saida, buf, sizeof(VistoPar) * (size_t)(k > 0 ? k : 0));
  }
  return k;
}

int vistoep_n(void) {
  int r;
  veTravar(); r = n; veDestravar();
  return r;
}
unsigned vistoep_revisao(void) {
  unsigned r;
  veTravar(); r = revisao; veDestravar();
  return r;
}

void vistoep_esquecer(void) {
  veTravar();
  free(mapa); mapa = NULL; n = 0; cap = 0; avisouTeto = 0;
  idxSoltar();
  idxInutil = 0;
  revisao++;
  veDestravar();
}

// ------------------------------------------------------------------- Trakt

// /shows/<id>/progress/watched:
//   { aired, completed, seasons: [ { number, aired, completed,
//       episodes: [ { number, completed, last_watched_at } ] } ] }
//
// AQUI `completed` E EXPLICITO, e por isso este leitor escreve 0 TAMBEM. E a
// diferenca com um mapa montado de "o que foi assistido": ali a ausencia de um
// episodio nao prova nada, aqui a resposta enumera a serie inteira e diz sim ou
// nao para cada linha. Depois desta leitura, vistoep_estado so devolve -1 para
// serie que nunca foi consultada — e a tela pode confiar no 0.
int vistoep_ler_progresso(const char *imdb, const char *json) {
  const char *temps;
  const char *fim;
  VistoFonte conta;
  int total = 0;
  if (!imdb || !imdb[0] || !json) return -1;
  memset(&conta, 0, sizeof conta);
  fim = json + strlen(json);
  temps = js_array(json, fim, "seasons");
  if (!temps) { printf("[vistoep] %s: resposta sem \"seasons\"\n", imdb); fflush(stdout); return -1; }
  for (; temps && *temps == '{'; temps = js_prox(js_fim(temps))) {
    const char *ft = js_fim(temps), *eps;
    double temporada;
    int nt;
    if (!ft || ft > fim || ft[-1] != '}') return -1;
    temporada = js_num(temps, ft, "number", -1.0);
    if (!isfinite(temporada) || temporada < 0 || temporada > SHRT_MAX) continue;
    nt = (int)temporada;
    if (temporada != nt) continue;
    eps = js_array(temps, ft, "episodes");
    for (; eps && *eps == '{'; eps = js_prox(js_fim(eps))) {
      const char *fe = js_fim(eps);
      double episodio;
      char concluido[16], quando[40];
      int ne, feito;
      if (!fe || fe > ft || fe[-1] != '}') return -1;
      episodio = js_num(eps, fe, "number", -1.0);
      if (!isfinite(episodio) || episodio < 1 || episodio > SHRT_MAX) continue;
      ne = (int)episodio;
      if (episodio != ne) continue;
      // Somente a afirmacao explicita true/false define o estado. Procurar
      // "true" perto da chave lia strings como bool e falhava com espacos.
      if (!js_bruto(eps, fe, "completed", concluido, sizeof concluido)) continue;
      if (!strcmp(concluido, "true")) feito = 1;
      else if (!strcmp(concluido, "false")) feito = 0;
      else continue;
      // QUANDO o Trakt diz que foi visto: e o que deixa um visto de verdade,
      // feito em outro aparelho DEPOIS de a pessoa desmarcar aqui, ganhar.
      quando[0] = 0;
      if (feito) js_texto(eps, fe, "last_watched_at", quando, sizeof quando);
      total += vistoep_fonte(imdb, nt, ne, feito, quando[0] ? js_ms_iso(quando) : 0, &conta);
      if (fe >= ft) break;
    }
    if (ft >= fim) break;
  }
  printf("[vistoep] %s: %d episodios no mapa (%d vistos)\n",
         imdb, total, vistoep_contar(imdb));
  vistoep_fonte_log(imdb, "trakt", &conta);
  return total;
}
