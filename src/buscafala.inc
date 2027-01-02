#include "localizarfala.h"
#include "legenda2.h"
#include "legauto.h"
#include "legsync.h"
#include "seriefrases.h"
#include "rede.h"
#include <pthread.h>
#include <math.h>
#include "autosync.h"

// Só vive na sessão que abriu a partir da citação. Não liga nem troca legendas.
enum { FALA_TENTATIVAS = 3 };
static struct {
  char texto[320];
  const char *idioma;
  int idx, consultarAddons, tentativas;
  uint64_t tentadas[FALA_TENTATIVAS];
  Uint32 inicio, consulta, documentos, intervalo;
} buscaFala;

static double falaNoDocumento(const char *texto, LegendaDocumento *doc) {
  if (!doc) return -1;
  int n = 0;
  const LegendaCue *v = legenda_documento_dados(doc, &n);
  double seg = localizarFala(texto, v, n);
  legenda_documento_liberar(doc);
  return seg;
}

// O Media3 pode entregar só a cartela corrente. Leia uma cópia da externa
// em segundo plano, sem publicar no overlay nem alterar a última escolha.
typedef struct {
  Legenda faixa;
  char texto[320];
  unsigned geracao;
} FalaPedido;
static pthread_mutex_t falaTrava = PTHREAD_MUTEX_INITIALIZER;
static unsigned falaGeracao;
static int falaBaixando;
static double falaResultado = -1;

static void cancelarBuscaFala(void) {
  buscaFala.texto[0] = 0;
  pthread_mutex_lock(&falaTrava);
  falaGeracao++;
  falaBaixando = 0;
  falaResultado = -1;
  pthread_mutex_unlock(&falaTrava);
}

static int falaCancelada(void *u) {
  FalaPedido *p = u;
  pthread_mutex_lock(&falaTrava);
  int cancelada = p->geracao != falaGeracao;
  pthread_mutex_unlock(&falaTrava);
  return cancelada;
}

static void *baixarFala(void *u) {
  FalaPedido *p = u;
  RedePedido req = {.url = p->faixa.url, .seguir = 1, .prazo_ms = 3500,
                    .max_bytes = 4u * 1024u * 1024u, .parar = falaCancelada, .parar_usuario = p};
  RedeResposta r = {0};
  double seg = -1;
  if (rede_pedir(&req, &r) && r.erro == REDE_OK && r.status == 200 && !falaCancelada(p)) {
    LegendaDocumentoInfo info = {.flags = LEGENDA_DOC_COMPLETO};
    snprintf(info.idioma, sizeof info.idioma, "%s", p->faixa.idioma);
    LegendaDocumento *doc = legenda_documento_bytes(r.corpo, (long)r.n_corpo, &info);
    if (doc && (legenda_documento_info(doc)->flags & LEGENDA_DOC_COMPLETO))
      seg = falaNoDocumento(p->texto, doc);
    else legenda_documento_liberar(doc);
  }
  rede_resposta_limpar(&r);
  pthread_mutex_lock(&falaTrava);
  if (p->geracao == falaGeracao) {
    falaResultado = seg;
    falaBaixando = 0;
  }
  pthread_mutex_unlock(&falaTrava);
  free(p);
  return NULL;
}

static void tentarFalaExterna(Uint32 decorrido) {
  if (!buscaFala.consultarAddons || buscaFala.tentativas >= FALA_TENTATIVAS) return;
  // Um addon lento não deve impedir o uso das faixas já publicadas.
  int prontas, prazo = decorrido >= 3000u;
  int max = addons_legendas_para_auto(prazo, &prontas);
  if (max <= 0) return;
  Legenda *v = malloc((size_t)max * sizeof *v);
  if (!v) return;
  int n = addons_legendas_copiar(v, max, NULL, &prontas);
  int i = legauto_escolher(v, n, buscaFala.idioma, legauto_midia(video_url_atual()),
                           buscaFala.tentadas, buscaFala.tentativas, 0);
  // Também vale o texto de outra língua ou com etiqueta incorreta.
  if ((prontas || prazo) && i < 0) {
    for (i = 0; i < n; i++) {
      if (!v[i].url[0]) continue;
      uint64_t hash = legsync_hash_url(v[i].url);
      int j = 0;
      while (j < buscaFala.tentativas && buscaFala.tentadas[j] != hash) j++;
      if (j == buscaFala.tentativas) break;
    }
  }
  FalaPedido *p = i >= 0 && i < n ? malloc(sizeof *p) : NULL;
  if (p) p->faixa = v[i];
  free(v);
  if (!p) return;
  snprintf(p->texto, sizeof p->texto, "%s", buscaFala.texto);
  buscaFala.tentadas[buscaFala.tentativas++] = legsync_hash_url(p->faixa.url);
  pthread_t fio;
  pthread_mutex_lock(&falaTrava);
  p->geracao = falaGeracao;
  if (pthread_create(&fio, NULL, baixarFala, p) == 0) {
    falaBaixando = 1;
    pthread_detach(fio);
  } else free(p);
  pthread_mutex_unlock(&falaTrava);
}

static void falaAoAbrir(const char *texto, int consultarAddons) {
  cancelarBuscaFala();
  if (!texto || !texto[0]) return;
  // A busca pode expirar sem salto. Proteja o ponto anterior até ultrapassá-lo.
  player_recomecar();
  buscaFala.inicio = buscaFala.tentativas = 0;
  buscaFala.idx = player_indice();
  buscaFala.consultarAddons = consultarAddons;
  buscaFala.idioma = seriefrases_em_portugues() ? "pt" : "en";
  snprintf(buscaFala.texto, sizeof buscaFala.texto, "%s", texto);
}

// A escolha manual reabriu o mesmo filme e zerou semRetomada.
static void falaAoReabrirFonte(int alvo, int titulo) {
  if (buscaFala.texto[0] && buscaFala.idx == alvo) {
    buscaFala.idx = titulo;
    // O prazo de 12 s conta da fonte nova: sem zerar o inicio, a demora da
    // abertura desconta da busca e ela expira no primeiro quadro da fonte.
    buscaFala.inicio = buscaFala.tentativas = 0;
    player_recomecar();
  }
}

static int saltarParaFala(double seg) {
  if (seg < 0 || (player_duracao_seg() > 0 && seg >= player_duracao_seg())) return 0;
  cancelarBuscaFala();
  player_toast_apagar_se(i18n("Procurando a fala nas legendas"));
  player_buscar_para(seg > 2 ? seg - 2 : 0.01);
  return 1;
}

// O desenho procura a cartela em mapa(video) + offset. Inverta o relógio
// antes de descontar os dois segundos de contexto. As correções de FPS são
// próximas da identidade. Só aceite um instante confirmado pelo próprio mapa.
static double falaNoTrecho(double alvo, double video, double (*mapa)(double), double *lacuna) {
  for (int i = 0; i < 12; i++) {
    double t = mapa(video);
    if (!isfinite(t)) return -1;
    if (t == AUTOSYNC_SEM_LEGENDA) {
      if (lacuna) *lacuna = video;
      return -1;
    }
    double erro = alvo - t;
    if (fabs(erro) < 0.0001) return video;
    video += erro;
  }
  return -1;
}

static double falaNoVideo(double cue, int offsetMs, double (*mapa)(double)) {
  double alvo = cue - offsetMs / 1000.0;
  if (!mapa) return alvo;
  double lacuna = NAN;
  double video = falaNoTrecho(alvo, alvo, mapa, &lacuna);
  if (!isfinite(lacuna)) return video;

  // O chute pode cair numa cena exclusiva do vídeo. Procure nos dois
  // sentidos, com passos crescentes para limitar o trabalho por quadro.
  double duracao = player_duracao_seg();
  double seguinte = lacuna, anterior = lacuna;
  for (double passo = 0.25; passo <= 32768; passo *= 2) {
    if (duracao <= 0 || seguinte < duracao) {
      seguinte = duracao > 0 ? fmin(lacuna + passo, duracao) : lacuna + passo;
      video = falaNoTrecho(alvo, seguinte, mapa, NULL);
      if (video >= 0) return video;
    }
    if (anterior > 0) {
      anterior = fmax(0, lacuna - passo);
      video = falaNoTrecho(alvo, anterior, mapa, NULL);
      if (video >= 0) return video;
    }
  }
  return -1;
}

static double falaNaFaixa(double cue, int segunda) {
  // Como no desenho, a tradução herda o relógio da faixa original.
  if (segunda && !legenda2_traduzida()) {
    Leg2Relogio relogio = legenda2_relogio();
    return falaNoVideo(cue, relogio.offsetMs, relogio.mapa);
  }
  int offset = legsync_offset_ms(player_leg_estilo_efetivo()->atrasoMs);
  return falaNoVideo(cue, offset, legsync_posicao);
}

static void atualizarBuscaFala(void) {
  if (!buscaFala.texto[0]) return;
  if (!player_aberto() || player_indice() != buscaFala.idx || player_eh_canal()) {
    cancelarBuscaFala(); return;
  }
  if (!player_com_video()) return;
  Uint32 agora = SDL_GetTicks();
  if (!buscaFala.inicio) {
    buscaFala.inicio = buscaFala.consulta = buscaFala.documentos = agora;
    buscaFala.intervalo = 250u;
    player_toast_ex(i18n("Procurando a fala nas legendas"), 3000, "aj_search", PLR_TOM_INFO);
  }
  if (agora - buscaFala.inicio < 12000u) {
    if (agora - buscaFala.consulta < 250u || player_buscando()) return;
    buscaFala.consulta = agora;
    // Limite as cópias das faixas ativas sem atrasar os resultados da rede.
    if (agora - buscaFala.documentos >= buscaFala.intervalo) {
      buscaFala.documentos = agora;
      LegendaDocumentoInfo info = {0};
      LegendaDocumento *doc = legenda_documento_ativo(legenda_geracao(), &info);
      buscaFala.intervalo = doc ? 2000u : 250u;
      double cue = falaNoDocumento(buscaFala.texto, doc);
      if (cue >= 0 && saltarParaFala(falaNaFaixa(cue, 0))) return;
      LegendaDocumento *segunda = legenda2_documento();
      if (segunda) {
        buscaFala.intervalo = 2000u;
        cue = falaNoDocumento(buscaFala.texto, segunda);
        if (cue >= 0 && saltarParaFala(falaNaFaixa(cue, 1))) return;
      }
    }
    pthread_mutex_lock(&falaTrava);
    double seg = falaResultado;
    int baixando = falaBaixando;
    falaResultado = -1;
    pthread_mutex_unlock(&falaTrava);
    if (!saltarParaFala(seg) && !baixando) tentarFalaExterna(agora - buscaFala.inicio);
    return;
  }
  cancelarBuscaFala();
  player_toast_ex(i18n("Não foi possível localizar a fala nas legendas"), 4500, "aj_triangle-alert", PLR_TOM_FALHA);
}
