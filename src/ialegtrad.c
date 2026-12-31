// IALEGTRAD — segunda faixa em pt-BR, a partir da faixa inglesa JA aberta.
// A autorizacao se refere a esta selecao. A legenda principal nunca muda.
// A segunda mostra apenas falas traduzidas, nos tempos e estilos originais.

#include "ialegtrad.h"
#include "idbase.h"
#include "ialegtrad_arquivos.h"
#include "ialegtrad_base.h"

#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "ialegenda.h"
#include "farolconsent.h"
#include "legenda.h"
#ifndef NV_TESTE_IALEGENDA
#include "ajustes.h"
#endif

#ifndef NV_TESTE_IALEGENDA
#include "farolsinal.h"
#include "legenda2.h"
// Na bancada sem player prevalece a posicao passada ao quadro.
__attribute__((weak)) double player_posicao_legenda_efetiva(void) { return NAN; }
#endif

#define TRAD_JANELA IALEG_MAX_FALAS
#define TRAD_ANTES 8.0
// Ao iniciar, esperar que a primeira fala esteja perto. Depois, completar
// o lote pela densidade das falas, sem adiantar mais de cinco minutos.
#define TRAD_INICIAL 180.0
#define TRAD_ADIANTE 300.0
#define TRAD_REPOR 40.0

typedef enum { TRAD_PARADO = 0, TRAD_ARMADO, TRAD_FALHOU, TRAD_COTA, TRAD_DESLIGADA } TradEstado;
static pthread_mutex_t travaTrad = PTHREAD_MUTEX_INITIALIZER;
static TradEstado estado;
static unsigned primaria, secundaria, sessao;
static IaLegTradLote ativo;
static int traduzidoN;
static int faltaPublicar;
static int publicar(void);
static int pendentes[TRAD_JANELA], pendN;
static int publicacoes, pedidos;
static double proximaBusca, ultimaPos;
static int fluxoTeste;

static int tradAutorizada(void) {
  return ialegenda_consentimento() && farolconsent_llm_ativo();
}

#ifdef TRAD_CACHE
#include "ialegtrad_cache.inc"
#endif

// Somente a UI troca o contexto. O cancelamento do worker e a revogacao
// do Farol nao equivalem a desligar a preferencia no menu.
static struct {
  char nome[80], id[64];
  unsigned long long conta;
  int perfil, ligada, pendente;
} serieTrad;

#if defined(TRAD_CACHE) && !defined(NV_TESTE_IALEGENDA)
static int mesmaContaSerie(void) {
  return serieTrad.nome[0] && serieTrad.perfil == perfis_ativo() &&
         serieTrad.conta == farolconsent_identidade(NULL, NULL);
}

static int animeEpisodioAbsoluto(const char *id) {
  return !strncmp(id, "kitsu:", 6) || !strncmp(id, "mal:", 4) ||
         !strncmp(id, "anilist:", 8);
}

static size_t serieBaseLen(const char *id) {
  size_t n = idbase_len(id), resto;
  const char *sufixo = id + n;
  if (!*sufixo) return n;
  // ":T:E" e sempre sufixo. O absoluto de UM campo so e episodio nos
  // provedores de anime que o usam; em "g5:xtream:100" ele faz parte do id,
  // e cortar em "g5:xtream" fundiria series diferentes na mesma preferencia.
  if (idbase_sufixo_ep(sufixo, 0) ||
      (animeEpisodioAbsoluto(id) && idbase_sufixo_ep(sufixo, 1))) return n;
  resto = strlen(sufixo);
  if (resto && n + resto < sizeof serieTrad.id) return n + resto;
  return 0;
}

void ialegtrad_serie(const char *tipo, const char *id) {
  memset(&serieTrad, 0, sizeof serieTrad);
#ifdef NV_ANDROID
  if (!layout_tv_ativo()) return;
#endif
  if (!tipo || strcmp(tipo, "series") || !id || !*id) return;
  size_t n = serieBaseLen(id);
  if (!n || n >= sizeof serieTrad.id || id[n - 1] == ':') return;
  serieTrad.perfil = perfis_ativo();
  serieTrad.conta = farolconsent_identidade(NULL, NULL);
  if (serieTrad.perfil <= 0 || !serieTrad.conta) return;
  memcpy(serieTrad.id, id, n);
  serieTrad.id[n] = 0;
  // O id do addon nunca entra no caminho. Confirmar o id inteiro na leitura.
  uint64_t h = cacheTexto(UINT64_C(14695981039346656037), serieTrad.id);
  snprintf(serieTrad.nome, sizeof serieTrad.nome, "ialeg-serie-%016llx-p%d-%016llx.txt",
           serieTrad.conta, serieTrad.perfil, (unsigned long long)h);
  char *valor = dados_ler(serieTrad.nome);
  serieTrad.ligada = valor && !strcmp(valor, serieTrad.id);
  free(valor);
  serieTrad.pendente = serieTrad.ligada && tradAutorizada();
}

int ialegtrad_serie_ligada(void) {
  return serieTrad.ligada && mesmaContaSerie();
}

static int guardarSerie(int ligada) {
  if (!serieTrad.nome[0]) return 1;
  if (!mesmaContaSerie()) return 0;
  if (serieTrad.ligada == ligada) return 1;
  int ok = ligada ? dados_gravar(serieTrad.nome, serieTrad.id) : dados_apagar(serieTrad.nome);
  if (!ok) return 0;
  serieTrad.ligada = ligada;
  return 1;
}
#else
void ialegtrad_serie(const char *tipo, const char *id) { (void)tipo; (void)id; }
int ialegtrad_serie_ligada(void) { return 0; }
static int guardarSerie(int ligada) { (void)ligada; return 1; }
#endif

void ialegtrad_definir_fluxo(int fluxo) {
  fluxoTeste = fluxo == IALEGTRAD_FLUXO_EPISODIO;
}

int ialegtrad_fluxo(void) {
#ifdef NV_TESTE_IALEGENDA
  return fluxoTeste ? IALEGTRAD_FLUXO_EPISODIO : IALEGTRAD_FLUXO_POSICAO;
#else
  return ajustes_traducao_fluxo() ? IALEGTRAD_FLUXO_EPISODIO : IALEGTRAD_FLUXO_POSICAO;
#endif
}

// Chamadores internos seguram travaTrad. Os demais modulos nao entram no
// controlador com suas travas tomadas, inclusive na revogacao pelo Farol.
static void parar(TradEstado fim) {
  ialegenda_traducao_cancelar();
#ifndef NV_TESTE_IALEGENDA
  if (fim == TRAD_PARADO) legenda_observar_troca(NULL);
  legenda2_remover_traducao();
  secundaria = legenda2_selecao();
#endif
#ifdef TRAD_CACHE
  cacheFechar();
#endif
  ialegtrad_liberar_lote(&ativo);
  traduzidoN = pendN = faltaPublicar = 0;
  proximaBusca = ultimaPos = -1;
  if (fim == TRAD_PARADO) primaria = 0;
  estado = fim;
}

#ifndef NV_TESTE_IALEGENDA
static LegUiCand overlay;
static unsigned donoOverlay, revisaoCapturada;
static uint64_t sessaoOverlay;

void ialegtrad_overlay(const VideoFaixa *faixa) {
  pthread_mutex_lock(&travaTrad);
  sessaoOverlay = 0;
  if (legendasui_montar(&faixa, 1, NULL, 0, &overlay, 1) &&
      ialegtrad_base(&overlay, 1, overlay.id, "en")) {
    donoOverlay = legenda_geracao();
    sessaoOverlay = legenda2_sessao();
  }
  pthread_mutex_unlock(&travaTrad);
}

static unsigned embutidaAtiva(unsigned *revisao) {
  if (!sessaoOverlay || sessaoOverlay != legenda2_sessao()) return 0;
  return legenda_embutida_ativa(donoOverlay, revisao);
}

// tN identifica o indice na captura enviada. So mesclar entre pedidos.
// Ler a revisao antes de copiar: uma entrega concorrente sera revisitada.
static int atualizarEmbutida(unsigned origem) {
  unsigned revisao;
  if (embutidaAtiva(&revisao) != origem) return 0;
  if (ativo.original && revisao == revisaoCapturada) return 1;
  if (!ialegtrad_capturar_embutida(&ativo, sessaoOverlay, origem, &overlay, overlay.id, "en"))
    return 0;
  revisaoCapturada = revisao;
  proximaBusca = -1;
#ifdef TRAD_CACHE
  if (!cacheAplicar()) return 0;
#endif
  return 1;
}
#endif

static unsigned origemAtiva(void) {
  unsigned g = legenda_ingles_ativa();
#ifndef NV_TESTE_IALEGENDA
  if (!g) g = embutidaAtiva(NULL);
#endif
  return g;
}

static int selecaoAtual(void) {
#ifndef NV_TESTE_IALEGENDA
  if (primaria && primaria != origemAtiva()) return 0;
  if (secundaria != legenda2_selecao()) return 0;
#endif
  return 1;
}

#ifndef NV_TESTE_IALEGENDA
static void aoTrocar(void) {
  pthread_mutex_lock(&travaTrad);
  if (estado != TRAD_PARADO && !selecaoAtual()) parar(TRAD_PARADO);
  pthread_mutex_unlock(&travaTrad);
}
#endif

static void revalidar(void) {
  if (estado == TRAD_PARADO) return;
  if (!selecaoAtual() || !tradAutorizada() || !ialegenda_ativo()) {
    parar(TRAD_PARADO);
    return;
  }
#ifndef NV_TESTE_IALEGENDA
  if (estado == TRAD_ARMADO && traduzidoN) {
    int erro;
    legenda2_falas_traduzidas(&erro);
    if (erro) {
      faltaPublicar = 1;
      estado = TRAD_FALHOU;
    }
  }
#endif
}

int ialegtrad_disponibilidade(void) {
  pthread_mutex_lock(&travaTrad);
  revalidar();
  TradEstado atual = estado;
  unsigned origem = origemAtiva();
  pthread_mutex_unlock(&travaTrad);
  if (ialegenda_perfil_bloqueado()) return IALEGTRAD_BLOQUEADA;
#ifndef NV_TESTE_IALEGENDA
  if (atual == TRAD_PARADO && legenda2_estado() != LEG2_NENHUMA) return IALEGTRAD_OCUPADA;
  if (!farolsinal_recomendar()) return IALEGTRAD_INDISPONIVEL;
#endif
  if (!ialegenda_servico_disponivel()) return IALEGTRAD_INDISPONIVEL;
  if (atual == TRAD_ARMADO) return IALEGTRAD_ATIVA;
  if (atual == TRAD_FALHOU) return IALEGTRAD_FALHA;
  if (atual == TRAD_DESLIGADA) return IALEGTRAD_DESLIGADA;
  if (atual == TRAD_COTA || (origem && ialegenda_traducao_em_intervalo()))
    return IALEGTRAD_COTA;
  return origem ? IALEGTRAD_DISPONIVEL : IALEGTRAD_SEM_FAIXA;
}

static int publicadas(void) {
#ifndef NV_TESTE_IALEGENDA
  return legenda2_falas_traduzidas(NULL);
#else
  return traduzidoN;
#endif
}

int ialegtrad_cobre(double posOriginal) {
  if (!isfinite(posOriginal)) return 0;
  pthread_mutex_lock(&travaTrad);
  int prontas = publicadas();
  int ini = 0, fim = ativo.n;
  while (ini < fim) {
    int m = ini + (fim - ini) / 2;
    if (ativo.cues[m].inicio <= posOriginal) ini = m + 1;
    else fim = m;
  }
  // Uma pausa ou um anuncio filtrado dentro da janela nao alterna o
  // indicador da TV. Um salto para um trecho ainda nao traduzido, sim.
  int antes = ini - 1, depois = ini;
  while (antes >= 0 && !ativo.traduzido[antes] && !ialegenda_fala_valida(ativo.cues[antes].texto)) antes--;
  while (depois < ativo.n && !ativo.traduzido[depois] && !ialegenda_fala_valida(ativo.cues[depois].texto)) depois++;
  int cobre = antes >= 0 && ativo.traduzido[antes] && ativo.traduzido[antes] <= prontas &&
      (posOriginal < ativo.cues[antes].fim ||
       (depois < ativo.n && ativo.traduzido[depois] && ativo.traduzido[depois] <= prontas));
  pthread_mutex_unlock(&travaTrad);
  return cobre;
}

// Recebe a posse da copia. Nunca guarda o arquivo bruto.
static int iniciar(LegendaCue *lidos, int n, unsigned origem, unsigned destino, const char *idioma) {
  primaria = origem;
  secundaria = destino;
#ifndef NV_TESTE_IALEGENDA
  legenda_observar_troca(aoTrocar);
#endif
  if (!tradAutorizada() || !selecaoAtual()) {
    free(lidos);
    parar(TRAD_PARADO);
    return 0;
  }
  if (lidos) {
    ativo.cues = lidos;
    ativo.n = n;
    if (n > 0) ativo.traduzido = calloc((size_t)n, sizeof *ativo.traduzido);
  }
  // Um arquivo so de anuncios/links nunca pode ficar em "Traduzindo...".
  int i = 0;
  while (i < ativo.n && !ialegenda_fala_valida(ativo.cues[i].texto)) i++;
  if (!ativo.traduzido || i == ativo.n) {
    parar(TRAD_FALHOU);
    return 0;
  }
  sessao++;
  estado = TRAD_ARMADO;
#ifdef TRAD_CACHE
  cacheAbrir(ativo.original ? legenda_documento_info(ativo.original)->idioma : idioma);
  if (!selecaoAtual() || !tradAutorizada()) {
    parar(TRAD_PARADO);
    return 0;
  }
  if (!cacheAplicar()) {
    estado = TRAD_FALHOU;
    return 0;
  }
#else
  (void)idioma;
#endif
  return 1;
}

static int ativarTraducao(int manual) {
  int disp = ialegtrad_disponibilidade();
  if (!manual && disp != IALEGTRAD_DISPONIVEL) return 0;
  if (disp == IALEGTRAD_ATIVA) return 1;
  if ((disp != IALEGTRAD_DISPONIVEL && disp != IALEGTRAD_FALHA && disp != IALEGTRAD_COTA) ||
      !farolconsent_llm_ativo() || ialegenda_traducao_em_intervalo()) return 0;

  pthread_mutex_lock(&travaTrad);
  if ((estado == TRAD_FALHOU || estado == TRAD_COTA) && traduzidoN &&
      selecaoAtual() && tradAutorizada()) {
    // A antecipacao falhou. Repetir retoma os buracos na posicao atual,
    // sem derrubar a faixa visivel nem reenviar o lote ja traduzido.
    if (faltaPublicar && !publicar()) {
      pthread_mutex_unlock(&travaTrad);
      return 0;
    }
    estado = TRAD_ARMADO;
    pthread_mutex_unlock(&travaTrad);
    return 1;
  }
  parar(TRAD_PARADO);
  unsigned origem = origemAtiva(), destino = 0;
#ifndef NV_TESTE_IALEGENDA
  destino = legenda2_selecao();
  if (legenda2_estado() != LEG2_NENHUMA) origem = 0;
#endif
  int ok = 0;
  if (origem) {
    if (manual) ialegenda_definir_consentimento(1);
    if (tradAutorizada()) {
      char idioma[24] = {0};
      LegendaCue *lidos = NULL;
      int n = 0;
#ifndef NV_TESTE_IALEGENDA
      if (origem == embutidaAtiva(NULL))
        atualizarEmbutida(origem);
      else
#endif
        n = legenda_ingles_copiar(origem, &lidos, idioma);
      ok = iniciar(lidos, n, origem, destino, idioma);
    }
  }
  pthread_mutex_unlock(&travaTrad);
  return ok;
}

int ialegtrad_permitir(int permitir) {
  serieTrad.pendente = 0;
  if (permitir) {
    if (!ativarTraducao(1)) return 0;
    // A gravacao so controla a retomada futura. Se o disco falhar, a sessao
    // autorizada continua; sem o arquivo ela apenas nao volta sozinha.
    guardarSerie(1);
    return 1;
  }
  pthread_mutex_lock(&travaTrad);
  ialegenda_definir_consentimento(0);
  parar(TRAD_PARADO);
  pthread_mutex_unlock(&travaTrad);
  return guardarSerie(0);
}

void ialegtrad_revogar_ia(void) {
  // Tambem chamado na exclusao de um perfil em segundo plano. Nao
  // aguardar a UI se ela estiver lendo opcoes protegidas por perfis.
  ialegenda_desempate_cancelar();
  ialegenda_definir_consentimento(0);
  if (pthread_mutex_trylock(&travaTrad) == 0) {
    parar(TRAD_PARADO);
    pthread_mutex_unlock(&travaTrad);
  }
#ifndef NV_TESTE_IALEGENDA
  else legenda2_remover_traducao(); // revalidar() libera o restante
#endif
}

void ialegtrad_alimentar(const char *corpo, const char *idiomaFaixa, double duracaoSeg) {
  (void)duracaoSeg;
  pthread_mutex_lock(&travaTrad);
  parar(TRAD_PARADO);
  unsigned destino = 0;
#ifndef NV_TESTE_IALEGENDA
  destino = legenda2_selecao();
  if (legenda2_estado() != LEG2_NENHUMA) corpo = NULL;
#endif
  size_t tam = idiomaFaixa ? strcspn(idiomaFaixa, "-_") : 0;
  int ingles = (tam == 2 && !strncasecmp(idiomaFaixa, "en", tam)) ||
               (tam == 3 && !strncasecmp(idiomaFaixa, "eng", tam));
  if (tradAutorizada() && ingles && corpo && *corpo && !legenda_eh_ass(corpo)) {
    LegendaCue *lidos = NULL;
    int n = legenda_extrair_srt(corpo, &lidos);
    iniciar(lidos, n, 0, destino, idiomaFaixa);
  }
  pthread_mutex_unlock(&travaTrad);
}

void ialegtrad_invalidar(void) {
  pthread_mutex_lock(&travaTrad);
  // Salto. Os tempos ja publicados continuam validos para o mesmo arquivo.
  // ultimaPos NAO zera: entre o salto e o primeiro quadro da posicao nova o
  // denominador mede pelo ultimo ponto conhecido — zerar aqui relargava a
  // conta inteira e o percentual caia e voltava a cada seek. No primeiro
  // quadro ela e reescrita de qualquer jeito, para cima ou para baixo.
  pendN = 0;
  proximaBusca = -1;
  ialegenda_traducao_cancelar();
  pthread_mutex_unlock(&travaTrad);
}

void ialegtrad_encerrar(void) {
  // A reproducao acabou, mas a preferencia e da serie. Manter o contexto
  // permite que "desligar" durante a troca de parte apague o arquivo certo;
  // a proxima abertura revalida e rearma o pendente por ialegtrad_serie.
  serieTrad.pendente = 0;
  pthread_mutex_lock(&travaTrad);
  parar(TRAD_PARADO);
  pthread_mutex_unlock(&travaTrad);
}

static LegendaCue *copiarTraduzidas(int *n) {
  *n = 0;
  if (!traduzidoN) return NULL;
#ifdef NV_TESTE_PUBLICACAO_LEGENDA
  extern int falharCopiaTraduzida(void);
  if (falharCopiaTraduzida()) return NULL;
#endif
  LegendaCue *copia = malloc((size_t)traduzidoN * sizeof *copia);
  if (!copia) return NULL;
  for (int i = 0; i < ativo.n; i++)
    if (ativo.traduzido[i]) copia[(*n)++] = ativo.cues[i];
  return copia;
}

static int publicar(void) {
  int n;
  faltaPublicar = 1;
  LegendaCue *copia = copiarTraduzidas(&n);
  if (!copia) return 0;
#ifndef NV_TESTE_IALEGENDA
  char ident[32];
  snprintf(ident, sizeof ident, "iatrad-%u", sessao);
  unsigned nova = legenda2_publicar_traducao(secundaria, ident, copia, n);
  if (!nova) return 0;
  secundaria = nova;
#else
  free(copia);
#endif
  faltaPublicar = 0;
  publicacoes++;
  return 1;
}

static int colher(void) {
  unsigned gen;
  int st = ialegenda_traducao_estado(&gen);
  if (st == IALEG_PENDENTE) return 1;
  if (st == IALEG_COTA) return -1;
  if (st == IALEG_DESLIGADA) return -2;
  if (st != IALEG_PRONTO) return 0;
#ifdef TRAD_CACHE
  uint64_t ids[TRAD_JANELA];
  for (int q = 0; q < pendN; q++)
    ids[q] = cacheFala(cacheTrad.chave, &ativo.cues[pendentes[q]]);
#endif
  for (int q = 0; q < pendN; q++) {
    int i = pendentes[q];
    char id[24];
    snprintf(id, sizeof id, "t%d", i);
    if (!ialegenda_traducao_texto(gen, id, ativo.cues[i].texto, sizeof ativo.cues[i].texto)) return 0;
    ativo.traduzido[i] = (unsigned short)++traduzidoN;
  }
#ifdef TRAD_CACHE
  cacheGravar(ids);
#endif
  pendN = 0;
  ialegenda_traducao_cancelar(); // ja aplicado, liberar a copia da resposta
  return publicar();
}

// O Worker limita bytes por corpo e pedidos por dia. Repor quando faltar
// pouco texto perto da posicao. Nao varrer o filme enquanto estiver pausado.
static int planejarJanela(const LegendaCue *linhas, const unsigned short *ordem,
                          int total, int repor, double pos, IaLegFala *falas,
                          int *indices, double *proxima) {
  int nf = 0;
  size_t maxBytes = 1024;
  *proxima = INFINITY;
  for (int i = 0; i < total && nf < TRAD_JANELA; i++) {
    if (ordem[i] || linhas[i].fim < pos - TRAD_ANTES) continue;
    double limite = nf ? TRAD_ADIANTE : repor ? TRAD_REPOR : TRAD_INICIAL;
    if (linhas[i].inicio > pos + limite) {
      *proxima = linhas[i].inicio - limite;
      break;
    }
    if (!ialegenda_fala_valida(linhas[i].texto)) continue;
    maxBytes += strlen(linhas[i].texto) * 2 + 96;
    if (maxBytes > IALEG_MAX_CORPO_TRAD) break;
    indices[nf] = i;
    snprintf(falas[nf].id, sizeof falas[nf].id, "t%d", i);
    snprintf(falas[nf].texto, sizeof falas[nf].texto, "%s", linhas[i].texto);
    nf++;
  }
  return nf;
}

// Episodio inteiro: o passado entra no mesmo pedido, mesmo com futuro pendente.
// A frente continua primeiro, no ritmo da janela; o que sobra do lote cobre
// o trecho que ficou para tras, para a volta no tempo ja achar traducao.
// O passado anda do MAIS PERTO para o mais longe: voltando no tempo e sempre
// para perto — o comeco do episodio so entra quando a vizinhanca ja cobriu,
// e o lote que estoura o corpo corta o longe, nao o perto.
static int planejarAtras(const LegendaCue *linhas, const unsigned short *ordem,
                         int total, double pos, IaLegFala *falas, int *indices,
                         int nf) {
  const int ini0 = nf;
  size_t maxBytes = 1024;
  for (int i = 0; i < nf; i++) maxBytes += strlen(falas[i].texto) * 2 + 96;
  for (int i = total - 1; i >= 0 && nf < TRAD_JANELA; i--) {
    if (ordem[i] || linhas[i].fim >= pos - TRAD_ANTES) continue;
    if (!ialegenda_fala_valida(linhas[i].texto)) continue;
    maxBytes += strlen(linhas[i].texto) * 2 + 96;
    if (maxBytes > IALEG_MAX_CORPO_TRAD) break;
    indices[nf] = i;
    snprintf(falas[nf].id, sizeof falas[nf].id, "t%d", i);
    snprintf(falas[nf].texto, sizeof falas[nf].texto, "%s", linhas[i].texto);
    nf++;
  }
  // A ESCOLHA foi do perto para o longe, mas o envio e cronologico: o worker
  // passa os blocos ao modelo na ordem recebida, e dialogo de tras para frente
  // piora o contexto da traducao. Inverte so o trecho acrescentado aqui — a
  // frente, antes dele, ja esta em ordem.
  for (int a = ini0, b = nf - 1; a < b; a++, b--) {
    int ti = indices[a]; indices[a] = indices[b]; indices[b] = ti;
    IaLegFala tf = falas[a]; falas[a] = falas[b]; falas[b] = tf;
  }
  return nf;
}

static int planejarFluxo(const LegendaCue *linhas, const unsigned short *ordem,
                         int total, int repor, double pos, IaLegFala *falas,
                         int *indices, double *proxima) {
  int nf = planejarJanela(linhas, ordem, total, repor, pos, falas, indices, proxima);
  if (ialegtrad_fluxo() != IALEGTRAD_FLUXO_EPISODIO) return nf;
  return planejarAtras(linhas, ordem, total, pos, falas, indices, nf);
}

int ialegtrad_planejar(const IaLegTradLote *lote, double pos,
                       IaLegFala falas[IALEG_MAX_FALAS], int indices[IALEG_MAX_FALAS]) {
  if (!lote || !falas || !indices || !isfinite(pos) || pos < 0) return 0;
  int traduzidas = 0;
  for (int i = 0; i < lote->n; i++) if (lote->traduzido[i]) { traduzidas = 1; break; }
  double proxima;
  return planejarFluxo(lote->cues, lote->traduzido, lote->n, traduzidas,
                       pos, falas, indices, &proxima);
}

static int pedir(double pos) {
  IaLegFala falas[TRAD_JANELA];
  int nf = planejarFluxo(ativo.cues, ativo.traduzido, ativo.n, traduzidoN, pos,
                         falas, pendentes, &proximaBusca);
  if (!nf) return 1;
  // Conjunto opaco. Nenhum instante, titulo, URL ou perfil no corpo.
  if (!ialegenda_traducao_pedir("tv-srt-v1", falas, nf)) return 0;
  pedidos++;
  pendN = nf;
  proximaBusca = -1;
  return 1;
}

void ialegtrad_quadro(double posSeg) {
  pthread_mutex_lock(&travaTrad);
  // Uma tentativa por abertura, quando a base assincrona estiver pronta.
  // Nunca repetir falha/cota nem conceder consentimento ao retomar.
  if (serieTrad.pendente && isfinite(posSeg) && origemAtiva()) {
    serieTrad.pendente = 0;
    pthread_mutex_unlock(&travaTrad);
    if (ialegtrad_serie_ligada() && tradAutorizada()) ativarTraducao(0);
    return;
  }
  revalidar();
  if (estado != TRAD_ARMADO || !isfinite(posSeg)) { pthread_mutex_unlock(&travaTrad); return; }
#ifndef NV_TESTE_IALEGENDA
  unsigned visita = sessao;
  pthread_mutex_unlock(&travaTrad);
  // O player consulta o AutoSync e o atraso da principal. Nao entrar
  // nesses modulos segurando a trava do tradutor.
  double efetiva = player_posicao_legenda_efetiva();
  if (isfinite(efetiva)) posSeg = efetiva;
  pthread_mutex_lock(&travaTrad);
  if (estado != TRAD_ARMADO || sessao != visita) { pthread_mutex_unlock(&travaTrad); return; }
#endif
  if (isfinite(posSeg) && posSeg >= 0) {
    if (posSeg < ultimaPos - 0.5) proximaBusca = -1;
    ultimaPos = posSeg;
    int ok = pendN ? colher() : 1;
#ifndef NV_TESTE_IALEGENDA
    if (ok > 0 && !pendN && ativo.original) ok = atualizarEmbutida(primaria);
#endif
    if (ok > 0 && !pendN && posSeg >= proximaBusca && publicadas() == traduzidoN)
      ok = pedir(posSeg);
    if (ok <= 0) {
      TradEstado fim = ok == -2 ? TRAD_DESLIGADA : ok == -1 ? TRAD_COTA : TRAD_FALHOU;
      if (!selecaoAtual() || !tradAutorizada()) parar(TRAD_PARADO);
      else if (!traduzidoN) parar(fim);
      else {
        // Sem reposicao, o documento anterior ainda e valido. Os trechos
        // seguintes continuam no idioma original ate nova escolha da pessoa.
        ialegenda_traducao_cancelar();
        pendN = 0;
        proximaBusca = ultimaPos = -1;
        estado = fim;
      }
    }
  }
  pthread_mutex_unlock(&travaTrad);
}

void ialegtrad_stats(IaLegTradStats *s) {
  if (!s) return;
  pthread_mutex_lock(&travaTrad);
  // O denominador cobre so o que a janela pode alcancar ou ja alcancou:
  // falas validas traduzidas ou ainda nao passadas. Cue invalido nunca entra
  // na janela, e o trecho pulado num salto para a frente tambem nao — contar
  // os dois impedia o progresso de chegar a 100%. A exclusao do passado so
  // vale no fluxo da posicao: no episodio inteiro o passado segue sendo
  // traduzido, e tira-lo da conta mostrava 100% com centenas de falas
  // faltando.
  int posicao = ialegtrad_fluxo() == IALEGTRAD_FLUXO_POSICAO;
  int total = 0;
  for (int i = 0; i < ativo.n; i++) {
    // Traduzida primeiro: o texto do cue ja e a TRADUCAO publicada, que pode
    // passar de 500 bytes onde a original cabia — validar o texto novo tirava
    // a fala do denominador com ela contada no numerador (100% falso). Quem
    // traduziu entrou na janela: a original era valida por construcao.
    if (ativo.traduzido[i]) { total++; continue; }
    if (!ialegenda_fala_valida(ativo.cues[i].texto)) continue;
    if (posicao && ultimaPos >= 0 && ativo.cues[i].fim < ultimaPos - TRAD_ANTES) continue;
    total++;
  }
  int traduzidas = publicadas();
  s->cuesTotal = total;
  s->cuesTraduzidosBruto = traduzidas;
  s->cuesTraduzidos = traduzidas > total ? total : traduzidas;
  s->publicacoes = publicacoes;
  s->pedidos = pedidos;
  pthread_mutex_unlock(&travaTrad);
}
