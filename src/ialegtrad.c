// IALEGTRAD — traducao experimental na segunda faixa. Ver ialegtrad.h.
//
// Fluxo: o corpo da legenda principal (ingles) e alimentado na carga da
// faixa; a cada quadro o driver ve a posicao e pede ao worker a janela de
// falas seguinte (umas 90s a frente, em lotes de ate 32 cues). O documento
// publicado na segunda faixa tem TODOS os cues nos tempos originais: o que
// ja voltou traduzido vai em pt-BR, o resto no original — fala sem traducao
// a tempo nunca deixa buraco nem atrasa nada. Republica so quando uma
// janela nova completa, e so se a segunda faixa estiver livre ou for nossa.

#include "ialegtrad.h"

#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ialegenda.h"
#include "farolconsent.h"
#include "legenda.h"

#ifndef NV_TESTE_IALEGENDA
#include "legenda2.h"
#endif

#define TRAD_MAX_CUES    1500
#define TRAD_JANELA      32      // cues por pedido (teto do cliente/worker)
#define TRAD_ANTES_SEG   8.0     // comeca a traduzir um pouco antes da posicao

typedef enum { TRAD_PARADO = 0, TRAD_ARMADO, TRAD_SERVINDO } TradEstado;

static pthread_mutex_t travaTrad = PTHREAD_MUTEX_INITIALIZER;
static TradEstado estado;
static LegendaCue cues[TRAD_MAX_CUES];
static int nCues;
static char traduzido[TRAD_MAX_CUES][768];   // "" = ainda nao traduzido
static int  traduzidoN;
static unsigned sessao;
static int proxPedido;                        // indice do proximo cue a pedir
static int pendIni, pendN;                    // janela em voo [ini, ini+n)
static int publicacoes, pedidos;
static double ultimaPos = -1e9;

/* ---------------------- montagem do documento SRT ------------------------- */

static void fmtHoraSrt(double t, char *dst, size_t cap) {
  if (t < 0) t = 0;
  int ms = (int)(t * 1000.0 + 0.5);
  int h = ms / 3600000, m = (ms / 60000) % 60, s = (ms / 1000) % 60;
  snprintf(dst, cap, "%02d:%02d:%02d,%03d", h, m, s, ms % 1000);
}

// Documento completo nos tempos originais; traducao onde existe. Devolve
// malloc — quem chama libera. nTraduzidos sai com a cobertura atual.
static char *montarDocumento(int *nTraduzidos) {
  size_t cap = (size_t)nCues * 960 + 64, n = 0;
  char *doc = (char *)malloc(cap);
  int cobertos = 0;
  if (!doc) return NULL;
  doc[0] = 0;
  for (int i = 0; i < nCues; i++) {
    char h1[24], h2[24];
    fmtHoraSrt(cues[i].inicio, h1, sizeof h1);
    fmtHoraSrt(cues[i].fim, h2, sizeof h2);
    const char *txt = traduzido[i][0] ? traduzido[i] : cues[i].texto;
    if (traduzido[i][0]) cobertos++;
    n += (size_t)snprintf(doc + n, cap - n, "%d\n%s --> %s\n%s\n\n", i + 1, h1, h2, txt);
    if (n + 1024 >= cap) break;
  }
  if (nTraduzidos) *nTraduzidos = cobertos;
  return doc;
}

/* --------------------- segunda faixa (produto x teste) -------------------- */

// No produto publica na legenda2 de verdade; no teste o harness intercepta.
#ifndef NV_TESTE_IALEGENDA
static int baixadorTraducao(const char *url, long maxBytes, unsigned prazoMs,
                            int (*parar)(void *), void *u, char **corpo, long *n);
static char *docCorrente;
static long docCorrenteN;

static int baixadorTraducao(const char *url, long maxBytes, unsigned prazoMs,
                            int (*parar)(void *), void *u, char **corpo, long *n) {
  (void)maxBytes; (void)prazoMs; (void)parar; (void)u;
  if (!url || strncmp(url, "ialegenda://", 12)) return 0;
  pthread_mutex_lock(&travaTrad);
  if (docCorrente && corpo && n) {
    *corpo = strdup(docCorrente);
    *n = docCorrenteN;
    pthread_mutex_unlock(&travaTrad);
    return *corpo ? 1 : 0;
  }
  pthread_mutex_unlock(&travaTrad);
  return 0;
}
static Leg2Baixador baixadorAnterior;
#endif

// Publica ou republica. Teste conta publicacoes; produto alimenta a legenda2.
static void publicar(void) {
  int cobertos = 0;
  char *doc;
  pthread_mutex_lock(&travaTrad);
  doc = montarDocumento(&cobertos);
  pthread_mutex_unlock(&travaTrad);
  if (!doc) return;
#ifndef NV_TESTE_IALEGENDA
  // Segunda faixa so se estiver livre ou ja for nossa — jamais derruba uma
  // escolha da pessoa.
  Leg2Estado e2 = legenda2_estado();
  const char *id2 = legenda2_identidade();
  int nossa = id2 && !strncmp(id2, "iatrad-", 7);
  if (e2 == LEG2_NENHUMA || (nossa && e2 == LEG2_ATIVA)) {
    pthread_mutex_lock(&travaTrad);
    free(docCorrente);
    docCorrente = doc;
    docCorrenteN = (long)strlen(doc);
    pthread_mutex_unlock(&travaTrad);
    if (!baixadorAnterior) {
      // Instala o servico do documento virtual UMA vez. Baixador anterior
      // nao e encadeado: a url ialegenda:// e nossa por convencao, e o
      // baixador padrao jamais a veria sem este gancho.
      legenda2_definir_baixador(baixadorTraducao);
      baixadorAnterior = (Leg2Baixador)1;
    }
    char ident[32];
    snprintf(ident, sizeof ident, "iatrad-%u", sessao);
    legenda2_escolher(ident, "ialegenda://traducao.srt", "por", "ia-traducao");
    publicacoes++;
  } else {
    free(doc);
  }
#else
  free(doc);
  publicacoes++;
  (void)cobertos;
#endif
}

/* ------------------------------ ciclo ------------------------------------ */

void ialegtrad_alimentar(const char *corpo, const char *idiomaFaixa, double duracaoSeg) {
  (void)duracaoSeg;
  // Duas autorizacoes, as duas desligadas por padrao: a de IA do perfil
  // (farolconsent, a mesma da escolha de fontes) e a especifica de traducao.
  // Sem qualquer uma, nada se alimenta — e nada sai.
  if (!ialegenda_ativo() || !ialegenda_consentimento() || !farolconsent_llm_ativo()) return;
  if (!corpo || !corpo[0] || legenda_eh_ass(corpo)) return;   // ASS fora do piloto
  if (!idiomaFaixa || strncmp(idiomaFaixa, "en", 2)) return;  // piloto: ingles

  LegendaCue *lidos = NULL;
  int n = legenda_extrair(corpo, &lidos);
  if (n < 4 || !lidos) { free(lidos); return; }
  if (n > TRAD_MAX_CUES) n = TRAD_MAX_CUES;

  pthread_mutex_lock(&travaTrad);
  memcpy(cues, lidos, sizeof(LegendaCue) * n);
  nCues = n;
  memset(traduzido, 0, sizeof traduzido);
  traduzidoN = 0;
  sessao++;
  proxPedido = 0;
  pendN = 0;
  estado = TRAD_ARMADO;
  ultimaPos = -1e9;
  pthread_mutex_unlock(&travaTrad);
  free(lidos);
}

void ialegtrad_invalidar(void) {
  pthread_mutex_lock(&travaTrad);
  if (estado != TRAD_PARADO) {
    // Salto/troca: a fila morre, mas o documento publicado continua valido —
    // os tempos sao do arquivo, nao da posicao. O proximo quadro rearma a
    // janela certa a partir da nova posicao.
    pendN = 0;
  }
  pthread_mutex_unlock(&travaTrad);
  ialegenda_traducao_cancelar();
}

void ialegtrad_encerrar(void) {
  pthread_mutex_lock(&travaTrad);
  estado = TRAD_PARADO;
  nCues = 0;
  pendN = 0;
  memset(traduzido, 0, sizeof traduzido);
  traduzidoN = 0;
  pthread_mutex_unlock(&travaTrad);
  ialegenda_traducao_cancelar();
}

// Colhe a janela em voo quando pronta. Devolve 1 se aplicou traducao nova.
static int tradAutorizada(void) {
  return ialegenda_ativo() && ialegenda_consentimento() && farolconsent_llm_ativo();
}

static int colher(void) {
  // Revogou (ou trocou de perfil) no meio? Cancela e nao colhe nada —
  // traducao pendente nunca se aplica sem a permissao vigente.
  if (!tradAutorizada()) { ialegenda_traducao_cancelar(); return 0; }
  unsigned gen;
  int st = ialegenda_traducao_estado(&gen);
  if (st == IALEG_PENDENTE) return 0;
  int aplicou = 0;
  pthread_mutex_lock(&travaTrad);
  if (st == IALEG_PRONTO && pendN > 0) {
    for (int i = pendIni; i < pendIni + pendN && i < nCues; i++) {
      char id[24], dst[768];
      snprintf(id, sizeof id, "t%d", i);
      if (ialegenda_traducao_texto(gen, id, dst, sizeof dst)) {
        snprintf(traduzido[i], sizeof traduzido[i], "%s", dst);
        aplicou = 1;
      }
    }
  }
  pendN = 0;   // pronto ou falhou: a janela em voo acabou
  pthread_mutex_unlock(&travaTrad);
  return aplicou;
}

void ialegtrad_quadro(double posSeg) {
  pthread_mutex_lock(&travaTrad);
  TradEstado e = estado;
  pthread_mutex_unlock(&travaTrad);
  if (e == TRAD_PARADO) return;

  int novidade = colher();
  if (novidade) publicar();

  // Sem janela em voo: escolhe a proxima a partir da POSICAO — salto para
  // tras ou para frente rearma sozinho, porque a janela e a do trecho atual.
  pthread_mutex_lock(&travaTrad);
  int emVoo = pendN > 0;
  int ini = -1;
  if (!emVoo && nCues > 0) {
    double alvo = posSeg - TRAD_ANTES_SEG;
    for (int i = 0; i < nCues; i++) {
      if (cues[i].fim >= alvo && !traduzido[i][0]) { ini = i; break; }
      if (cues[i].inicio > posSeg + 120.0 && ini < 0) break;   // longe demais ainda
    }
    // Proximo pedido sempre cobre da posicao em diante; se o cue imediato ja
    // esta traduzido, anda ate achar buraco na cobertura.
    if (ini < 0) {
      for (int i = 0; i < nCues; i++)
        if (!traduzido[i][0] && cues[i].fim >= alvo) { ini = i; break; }
    }
  }
  pthread_mutex_unlock(&travaTrad);
  if (ini < 0) return;

  // Monta a janela [ini, ini+TRAD_JANELA) limitada a cues nao traduzidos.
  IaLegFala falas[TRAD_JANELA];
  int nf = 0;
  pthread_mutex_lock(&travaTrad);
  for (int i = ini; i < nCues && nf < TRAD_JANELA; i++) {
    if (traduzido[i][0]) continue;
    snprintf(falas[nf].id, sizeof falas[nf].id, "t%d", i);
    snprintf(falas[nf].texto, sizeof falas[nf].texto, "%s", cues[i].texto);
    nf++;
  }
  pthread_mutex_unlock(&travaTrad);
  if (!nf) return;

  char conj[40];
  pthread_mutex_lock(&travaTrad);
  snprintf(conj, sizeof conj, "trad-%u-pos%ld", sessao, (long)posSeg);
  pthread_mutex_unlock(&travaTrad);
  if (ialegenda_traducao_pedir(conj, falas, nf)) {
    pthread_mutex_lock(&travaTrad);
    pendIni = ini;
    pendN = nf;
    pedidos++;
    pthread_mutex_unlock(&travaTrad);
  }
}

void ialegtrad_stats(IaLegTradStats *s) {
  if (!s) return;
  pthread_mutex_lock(&travaTrad);
  s->cuesTotal = nCues;
  int cobertos = 0;
  for (int i = 0; i < nCues; i++) if (traduzido[i][0]) cobertos++;
  s->cuesTraduzidos = cobertos;
  s->publicacoes = publicacoes;
  s->pedidos = pedidos;
  pthread_mutex_unlock(&travaTrad);
}
