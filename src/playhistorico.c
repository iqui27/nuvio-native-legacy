#include "playhistorico.h"
#ifdef NV_PLAYHISTORICO_ATIVO
#include "aquecer.h"
#include "perfisessao.h"
#include "redemarca.h"
#include "streams.h"
#include "vazao.h"
#include <pthread.h>
#include <string.h>

// Somente observações locais da sessão nesta rede. Não há arquivo, I/O,
// telemetria, título, nome de arquivo, URL ou identificador de vídeo na janela.
// A origem é a rota entregue ao player, sem presumir o destino de redirects.
enum { AMOSTRAS = 48, POR_ROTA = 7, MINIMO = 3, VALIDADE_MS = 6 * 3600 * 1000 };
typedef struct {
  uint64_t origem, addon, container, qualidade, visual, encode, audio;
  int altura;
  unsigned formato;
} Rota;
typedef struct {
  Rota rota;
  uint64_t quando;
  unsigned ms;  // zero representa falha confirmada
} Observacao;
typedef struct {
  Observacao amostras[AMOSTRAS];
  int n;
} Foto;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Foto historico;
static Observacao aberta;
static uint64_t rede, perfil, ultimoMs;
static unsigned revisao;

static uint64_t assinatura(const char *texto) {
  uint64_t h = UINT64_C(14695981039346656037);
  for (const unsigned char *p = (const unsigned char *)texto; *p; p++)
    h = (h ^ *p) * UINT64_C(1099511628211);
  return h;
}

static int identificar(const Stream *s, Rota *r) {
  char origem[128];
  if (!s || !s->addonIdentidade || s->altura <= 0 || s->filtro.naoVod ||
      !s->tamanhoBytes || s->tamanhoBytes > STREAMFIT_BYTES_MAX || stream_nzb_pendente(s) ||
      s->urlP2P || s->usenet || s->infoHash[0] || s->naoVideo || s->foraCache ||
      s->appResolvido || s->debridServico || s->tsContinuo || s->notWebReady ||
      !strncmp(s->bingeGroup, "plex|", 5) || !strncmp(s->bingeGroup, "emby|", 5) ||
      !strncmp(s->bingeGroup, "jellyfin|", 9) || !strncmp(s->bingeGroup, "nuvio-plugin|", 13) ||
      !aquecer_origem(s->url, origem, sizeof origem) || vazao_url_aviso(s->url)) return 0;
  *r = (Rota){ assinatura(origem), s->addonIdentidade, assinatura(s->container),
               s->filtro.valores[FONTEFILTRO_QUALIDADE], s->filtro.valores[FONTEFILTRO_VISUAL],
               s->filtro.valores[FONTEFILTRO_ENCODE], s->filtro.valores[FONTEFILTRO_AUDIO],
               s->altura, (!!s->mp4) | (!!s->dolbyVision << 1) |
                           (!!s->dolbyAtmos << 2) | (!!s->av1 << 3) };
  return 1;
}

static int mesmaRota(const Rota *a, const Rota *b) {
  return a->origem == b->origem && a->addon == b->addon && a->altura == b->altura &&
         a->container == b->container && a->qualidade == b->qualidade &&
         a->visual == b->visual && a->encode == b->encode &&
         a->audio == b->audio && a->formato == b->formato;
}

// Com trava. Os mais recentes ficam no começo e a expiração é individual.
static int atualizar(void) {
  uint64_t r = redemarca_atual(), p = nv_perfil_sessao_ler(), agora = streamfit_agora_ms();
  if (rede != r || perfil != p || agora < ultimoMs) {
    rede = r; perfil = p;
    historico = (Foto){0}; aberta = (Observacao){0};
    revisao++;
  }
  ultimoMs = agora;
  while (historico.n && agora - historico.amostras[historico.n - 1].quando >= VALIDADE_MS) {
    historico.amostras[--historico.n] = (Observacao){0};
    revisao++;
  }
  return r && p && agora;
}

unsigned playhistorico_revisao(void) {
  pthread_mutex_lock(&trava);
  atualizar();
  unsigned r = revisao;
  pthread_mutex_unlock(&trava);
  return r;
}

void playhistorico_abrir(const Stream *s, const char *url) {
  pthread_mutex_lock(&trava);
  aberta = (Observacao){0};
  if (atualizar() && s && url && !strcmp(s->url, url) && identificar(s, &aberta.rota))
    aberta.quando = ultimoMs;
  pthread_mutex_unlock(&trava);
}

void playhistorico_quadro(unsigned ms) {
  pthread_mutex_lock(&trava);
  if (aberta.quando && !aberta.ms) {
    if (!ms || ms > 60000) aberta.quando = 0;
    else aberta.ms = ms;
  }
  pthread_mutex_unlock(&trava);
}

void playhistorico_resultado(int estavel) {
  pthread_mutex_lock(&trava);
  if (atualizar() && aberta.quando && ultimoMs - aberta.quando < VALIDADE_MS &&
      ((estavel == 1 && aberta.ms) || estavel == 0)) {
    if (historico.n < AMOSTRAS) historico.n++;
    memmove(historico.amostras + 1, historico.amostras,
            (size_t)(historico.n - 1) * sizeof(Observacao));
    aberta.quando = ultimoMs;
    if (!estavel) aberta.ms = 0;
    historico.amostras[0] = aberta;
    revisao++;
  }
  aberta = (Observacao){0};
  pthread_mutex_unlock(&trava);
}

// Um nome de release ou duração semelhante não prova equivalência. Exigir
// tamanho exato mais o mesmo videoHash ou nome real de arquivo. Metadados
// contraditórios, inclusive sobre idioma ou corte, mantêm a ordem original.
static int equivalentes(const Stream *a, const Stream *b) {
  if (!a->tamanhoBytes || a->tamanhoBytes != b->tamanhoBytes ||
      a->altura != b->altura || a->mp4 != b->mp4 || a->av1 != b->av1 ||
      a->dolbyVision != b->dolbyVision || a->dolbyAtmos != b->dolbyAtmos ||
      a->emCache != b->emCache || a->cacheNegado != b->cacheNegado ||
      a->cacheNativo != b->cacheNativo || a->conferencia != b->conferencia ||
      a->filtro.cache != b->filtro.cache || strcmp(a->filtro.grupo, b->filtro.grupo) ||
      a->badges != b->badges || a->filtro.ac3Explicito != b->filtro.ac3Explicito ||
      memcmp(a->filtro.valores, b->filtro.valores, sizeof a->filtro.valores) ||
      strcmp(a->container, b->container) || strcmp(a->audioIdiomas, b->audioIdiomas) ||
      strcmp(a->audioTexto, b->audioTexto) || strcmp(a->audioRotulos, b->audioRotulos) ||
      strcmp(a->legendaIdiomas, b->legendaIdiomas) || strcmp(a->videoHash, b->videoHash)) return 0;
  if (a->videoHash[0]) {
    if (strlen(a->videoHash) != 16 || strspn(a->videoHash, "0123456789abcdefABCDEF") != 16 ||
        !strcmp(a->videoHash, "0000000000000000") ||
        (a->arquivoReal && b->arquivoReal && strcmp(a->arquivo, b->arquivo))) return 0;
  } else if (!a->arquivoReal || !b->arquivoReal || !a->arquivo[0] ||
             strcmp(a->arquivo, b->arquivo)) return 0;
  return 1;
}

typedef struct { int n, falhas; unsigned mediana; } Desempenho;
static Desempenho desempenho(const Foto *f, const Rota *r) {
  Desempenho d = {0};
  unsigned ms[POR_ROTA];
  int ok = 0;
  for (int i = 0; i < f->n && d.n < POR_ROTA; i++) {
    const Observacao *o = &f->amostras[i];
    if (!mesmaRota(&o->rota, r)) continue;
    d.n++;
    if (!o->ms) { d.falhas++; continue; }
    int j = ok++;
    while (j > 0 && ms[j - 1] > o->ms) { ms[j] = ms[j - 1]; j--; }
    ms[j] = o->ms;
  }
  if (ok) d.mediana = (ms[ok / 2] + ms[(ok - 1) / 2]) / 2;
  return d;
}

static int vantagem(Desempenho x, Desempenho y) {
  // Não experimentar para obter amostras. Só promover uma rota conhecida,
  // estável e com vantagem clara. Uma falha isolada não decide a escolha.
  if (x.n < MINIMO || y.n < MINIMO || y.falhas) return 0;
  int maisRapida = x.n - x.falhas >= MINIMO &&
      y.mediana + 500 <= x.mediana && 4 * y.mediana <= 3 * x.mediana;
  return x.falhas >= 2 || maisRapida;
}

static int maisConfiavel(const Foto *f, const Stream *atual, const Stream *outra) {
  Rota a, b;
  if (!equivalentes(atual, outra) || !identificar(atual, &a) || !identificar(outra, &b) ||
      mesmaRota(&a, &b) || !vantagem(desempenho(f, &a), desempenho(f, &b))) return 0;
  // A edição exige varrer a descrição. Só fazer isso se a troca seria útil.
  const char *ea = stream_edicao(atual), *eb = stream_edicao(outra);
  return ea && eb ? !strcmp(ea, eb) : !ea && !eb;
}

static int tirarFoto(Foto *f) {
  pthread_mutex_lock(&trava);
  int tem = atualizar() && historico.n >= 2 * MINIMO;
  if (tem) *f = historico;
  pthread_mutex_unlock(&trava);
  return tem;
}

void playhistorico_restringir(const Stream *lista, const int *fila, int n, uint32_t *pares) {
  Foto f;
  Desempenho d[32] = {0};
  if (!lista || !fila || !pares || n < 2 || n > 32 || !tirarFoto(&f)) return;
  // A IA só oferece pares da mesma edição e qualidade. Uma foto, uma
  // classificação por fonte, sem expor ao worker nenhuma medida individual.
  for (int i = 0; i < n; i++) {
    Rota r;
    if (!pares[i] || !identificar(&lista[fila[i]], &r)) continue;
    d[i] = desempenho(&f, &r);
    for (int j = 0; j < i; j++) {
      if (!(pares[i] & (UINT32_C(1) << j)) ||
          !(vantagem(d[i], d[j]) || vantagem(d[j], d[i])) ||
          !equivalentes(&lista[fila[i]], &lista[fila[j]])) continue;
      pares[i] &= ~(UINT32_C(1) << j);
      pares[j] &= ~(UINT32_C(1) << i);
    }
  }
}

void playhistorico_ordenar(const Stream *lista, int *ordem, int n, int preferida,
                          const long *pontos, const signed char *grupo,
                          const unsigned char *acima, const unsigned char *excluida) {
  if (n < 2 || !lista || !ordem || !pontos || !grupo || !acima || !excluida) return;
  Foto f;
  if (!tirarFoto(&f)) return;
  // Uma passagem linear aproxima a melhor rota sem cruzar uma preferência,
  // uma candidata desconhecida ou um desempate já resolvido pela política.
  for (int i = n - 1; i > 0; i--) {
    int j = i - 1;
    if (j == preferida || i == preferida || grupo[j] < 0 || grupo[i] != grupo[j] ||
        excluida[i] || excluida[j] || acima[i] != acima[j] || pontos[i] != pontos[j]) continue;
    if (maisConfiavel(&f, &lista[ordem[j]], &lista[ordem[i]])) {
      int tmp = ordem[j]; ordem[j] = ordem[i]; ordem[i] = tmp;
    }
  }
}
#endif
