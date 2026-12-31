#include "pontofalas.h"
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PF_ESTAVEL_MS 20000u
#define PF_FOLGA_MIN 8.0                /* s; o mesmo do legsync */
#define PF_PAUSA_MAX_MS 30000u          /* pausado mais que isto: cancela */
#define PF_PEDIDOS 8
#define PF_BYTES (4LL * 1024 * 1024)
#define PF_PONTO_MIN 120.0              /* = PLAYER_RETOMAR_MIN_SEG */
#define PF_DUR_IGUAL 2.0
#define PF_MUDOU 3.0
#define PF_PRAZO_CABE_MS 4000u
#define PF_PRAZO_FORA_MS 8000u
#define PF_NAO_APLICA (PF_CANAL | PF_PARTES | PF_JUNTOS | PF_CONEXAO_UNICA | PF_P2P | PF_DO_INICIO | PF_RENOVACAO)
#define PF_NAO_LE (PF_CANAL | PF_PARTES | PF_JUNTOS | PF_CONEXAO_UNICA | PF_P2P)

typedef struct {
  LegendaDocumento *doc;             /* do indice */
  LegendaDocumento *externa; double pontoExterna;
  /* o ponto desta fonte veio de um casamento: linha, instante antigo e o novo */
  LegendaDocumento *herdada; double hPonto, hAqui, hDur;
  double duracao;
  int lida, tentativas;              /* lida: 0 nao, 1 lendo, 2 acabou */
  unsigned leituraMs;
} Linha;

typedef struct {
  uint64_t ger;
  LegendaDocumento *antiga, *nova;
  double ponto, durAntiga, durNova;
  int orcamentoMs;
} Conta;

struct PontoFalas {
  PontoFalasCfg cfg;
  LegRef *leitor;
  uint64_t pedido;
  unsigned long long pedidoEm, estavelDesde, pausaDesde;
  int estavelLigado, pausaLigada, abrindo;
  char titulo[256], episodio[64];
  int perfil, temContexto;
  uint64_t sessao;
  Linha atual, anterior;
  /* a troca em curso */
  int trocando, deslocou, esperando, postada;
  unsigned condicoes;
  double ponto, durNova;
  unsigned long long limite, resolvidoEm;
  PontoFalasSaida saida;             /* decidida e ainda nao entregue */
  /* registro */
  const char *origem;
  double linhaPonto, linhaDur;
  LegendaDocumento *linha;           /* retida: a antiga desta troca */
  PontoLegResultado res;
  /* fio da conta: `m` guarda so o que vem abaixo */
  pthread_mutex_t m;
  pthread_cond_t c;
  pthread_t fio;
  int sair, temConta, temResposta, ocupado;
  uint64_t ger, gerResposta;
  Conta conta;
  PontoLegResultado resposta;
};

const char *pontofalas_motivo(PontoFalasMotivo m) {
  static const char *const nomes[] = { "ok", "not_applicable", "point_too_early", "same_duration",
    "no_duration", "no_line", "no_new_line", "no_match", "deadline", "cancelled" };
  return m >= 0 && m < (int)(sizeof nomes / sizeof *nomes) ? nomes[m] : "cancelled";
}

static unsigned long long agora(PontoFalas *pf) {
  if (pf->cfg.agoraMs) return pf->cfg.agoraMs(pf->cfg.u);
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (unsigned long long)t.tv_sec * 1000u + (unsigned long long)t.tv_nsec / 1000000u;
}

// --- O FIO DA CONTA ----------------------------------------------------------
typedef struct { PontoFalas *pf; uint64_t ger; } Vale;
static int cancelar(void *u) {
  Vale *v = u; int x;
  pthread_mutex_lock(&v->pf->m); x = v->pf->sair || v->pf->ger != v->ger; pthread_mutex_unlock(&v->pf->m);
  return x;
}
static void soltarConta(Conta *c) {
  legenda_documento_liberar(c->antiga); legenda_documento_liberar(c->nova);
  c->antiga = c->nova = NULL;
}
static void *calcular(void *u) {
  PontoFalas *pf = u;
  pthread_mutex_lock(&pf->m);
  for (;;) {
    while (!pf->sair && !pf->temConta) pthread_cond_wait(&pf->c, &pf->m);
    if (pf->sair) break;
    Conta c = pf->conta;
    pf->conta.antiga = pf->conta.nova = NULL; pf->temConta = 0; pf->ocupado = 1;
    pthread_mutex_unlock(&pf->m);
    /* A externa vem da sessao do legsync; o motor exige uma so. */
    const LegendaDocumentoInfo *a = legenda_documento_info(c.antiga), *b = legenda_documento_info(c.nova);
    if (a && b && a->sessao != b->sessao) {
      int n = 0;
      const LegendaCue *v = legenda_documento_dados(c.antiga, &n);
      LegendaDocumentoInfo info = *a;
      info.sessao = b->sessao;
      LegendaDocumento *d = legenda_documento_de_cues(v, n, &info);
      legenda_documento_liberar(c.antiga); c.antiga = d;
    }
    Vale vale = { pf, c.ger };
    PontoLegPedido p = { .antiga = c.antiga, .nova = c.nova, .ponto = c.ponto, .durAntiga = c.durAntiga,
                         .durNova = c.durNova, .orcamentoMs = c.orcamentoMs, .cancelar = cancelar, .usuario = &vale };
    PontoLegResultado r = pontoleg_achar(&p);
    soltarConta(&c);
    pthread_mutex_lock(&pf->m);
    pf->resposta = r; pf->gerResposta = c.ger; pf->temResposta = 1; pf->ocupado = 0;
  }
  pthread_mutex_unlock(&pf->m);
  return NULL;
}
/* Tudo que o fio estiver fazendo passa a nao valer. */
static void invalidar(PontoFalas *pf) {
  Conta velha;
  pthread_mutex_lock(&pf->m);
  pf->ger++; velha = pf->conta; pf->conta.antiga = pf->conta.nova = NULL;
  pf->temConta = 0; pf->temResposta = 0;
  pthread_mutex_unlock(&pf->m);
  soltarConta(&velha);
}

// --- LINHAS ------------------------------------------------------------------
static void soltarLinha(Linha *l) {
  legenda_documento_liberar(l->doc); legenda_documento_liberar(l->externa);
  legenda_documento_liberar(l->herdada);
  memset(l, 0, sizeof *l);
}
/* Toma o que a leitura terminou. */
static void colher(PontoFalas *pf) {
  if (pf->atual.lida != 1) return;
  LegRefStatus st = legref_status(pf->leitor);
  if (st.pedido != pf->pedido || st.fase == LEGREF_LENDO) return;
  if (st.fase == LEGREF_PRONTO) pf->atual.doc = legref_tomar(pf->leitor, pf->pedido);
  pf->atual.lida = 2;
  pf->atual.leituraMs = (unsigned)(agora(pf) - pf->pedidoEm);
}
static void pararLeitura(PontoFalas *pf) {
  colher(pf);
  if (pf->atual.lida != 1) return;
  legref_cancelar(pf->leitor);
  pf->atual.lida = pf->atual.tentativas < 2 ? 0 : 2;   /* mais uma vez no maximo */
}
static int pedirLeitura(PontoFalas *pf, const char *url, const char *idioma) {
  LegRefOrcamento o = { PF_BYTES, PF_PEDIDOS, 4 };
  legref_pausar(pf->leitor, 0);
  pf->pausaLigada = 0;
  pf->pedido = legref_pedir_indice(pf->leitor, url, pf->sessao, idioma, NULL, 0, &o);
  pf->pedidoEm = agora(pf);
  pf->atual.tentativas++;
  pf->atual.lida = pf->pedido ? 1 : 2;
  return pf->pedido != 0;
}

// --- TROCA -------------------------------------------------------------------
static void registrar(PontoFalas *pf, PontoFalasMotivo m) {
  char s[320];
  int falas = 0;
  if (pf->linha) legenda_documento_dados(pf->linha, &falas);
  snprintf(s, sizeof s, "[pontofalas] switch source=%s lines=%d dur_old=%.1f dur_new=%.1f chunk=%d "
           "reason=%s engine=%s confidence=%.3f coverage=%.3f shift=%.1f read_ms=%u wait_ms=%u analysis_ms=%d",
           pf->origem ? pf->origem : "none", falas, pf->anterior.duracao, pf->durNova, pf->res.trecho,
           pontofalas_motivo(m), pf->res.aceito || pf->res.motivo ? pontoleg_motivo(pf->res.motivo) : "-", pf->res.confianca, pf->res.cobertura,
           pf->res.aceito ? pf->res.ponto - pf->linhaPonto : 0.0, pf->atual.leituraMs,
           pf->esperando ? (unsigned)(agora(pf) - pf->resolvidoEm) : 0u, pf->res.tempoMs);
  if (pf->cfg.registrar) pf->cfg.registrar(pf->cfg.u, s);
  else fprintf(stderr, "%s\n", s);
}
static void fecharTroca(PontoFalas *pf) {
  pf->trocando = pf->deslocou = pf->esperando = pf->postada = 0;
  legenda_documento_liberar(pf->linha); pf->linha = NULL;
}
/* Encerra a troca sem entregar resposta. */
static void abandonar(PontoFalas *pf) {
  if (pf->trocando) registrar(pf, PF_CANCELADO);
  invalidar(pf);
  fecharTroca(pf);
  pf->saida.estado = PF_NADA;
}
static void decidir(PontoFalas *pf, PontoFalasMotivo m) {
  pf->saida.estado = m == PF_OK ? PF_CASOU : PF_NAO_CASOU;
  pf->saida.motivo = m;
  pf->saida.motor = pf->res.motivo;
  registrar(pf, m);
  invalidar(pf);
  fecharTroca(pf);
}

void pontofalas_limpar(PontoFalas *pf) {
  if (!pf) return;
  abandonar(pf);
  legref_cancelar(pf->leitor);
  soltarLinha(&pf->atual); soltarLinha(&pf->anterior);
  pf->estavelLigado = pf->pausaLigada = pf->abrindo = 0;
}

void pontofalas_contexto(PontoFalas *pf, const char *titulo, const char *episodio, int perfil) {
  if (!pf) return;
  if (!titulo) titulo = "";
  if (!episodio) episodio = "";
  if (pf->temContexto && pf->perfil == perfil && !strncmp(pf->titulo, titulo, sizeof pf->titulo - 1) &&
      !strncmp(pf->episodio, episodio, sizeof pf->episodio - 1)) return;
  pontofalas_limpar(pf);
  snprintf(pf->titulo, sizeof pf->titulo, "%s", titulo);
  snprintf(pf->episodio, sizeof pf->episodio, "%s", episodio);
  pf->perfil = perfil; pf->temContexto = 1; pf->sessao++;
}

void pontofalas_passo(PontoFalas *pf, const PontoFalasPasso *p) {
  if (!pf || !p) return;
  colher(pf);
  unsigned long long t = agora(pf);
  int curta = p->folga >= 0.0 && p->folga < PF_FOLGA_MIN;
  if (p->estavel && !curta) pf->abrindo = 0;
  /* A abertura da fonte nova nao pausa por buffer: ele ainda esta vazio. */
  int pausa = !pf->esperando && (p->buscando || (!pf->abrindo && curta));
  if (pf->atual.lida == 1) {
    if (pausa && !pf->pausaLigada) pf->pausaDesde = t;
    pf->pausaLigada = pausa;
    legref_pausar(pf->leitor, pausa);
    /* Virou conexao unica, Assistir Juntos etc. no meio da leitura: para. */
    if ((pausa && t - pf->pausaDesde >= PF_PAUSA_MAX_MS) || (p->condicoes & PF_NAO_LE)) { pararLeitura(pf); pf->estavelLigado = 0; }
  }
  if (!p->estavel || p->buscando || curta) { pf->estavelLigado = 0; return; }
  if (!pf->estavelLigado) { pf->estavelLigado = 1; pf->estavelDesde = t; }
  if (t - pf->estavelDesde < PF_ESTAVEL_MS || pf->esperando) return;
  pf->deslocou = 0;                 /* a fonte nova ja tocou: passa a ser a atual */
  if (pf->atual.lida || pf->atual.tentativas >= 2 ||
      (p->condicoes & PF_NAO_LE) || !p->url || !*p->url) return;
  pedirLeitura(pf, p->url, p->idioma);
}

void pontofalas_fechar_fonte(PontoFalas *pf) {
  if (!pf) return;
  pararLeitura(pf);
  pf->estavelLigado = 0;
}

void pontofalas_trocar(PontoFalas *pf, unsigned condicoes, double ponto, double duracao,
                       LegendaDocumento *externa, double pontoExterna) {
  if (!pf) { legenda_documento_liberar(externa); return; }
  colher(pf);
  /* Renovar o link no meio de outra troca nao muda nada. */
  if ((condicoes & PF_RENOVACAO) && pf->trocando) { legenda_documento_liberar(externa); return; }
  /* A fonte que sai nunca chegou ao ponto: a linha anterior continua valendo. */
  int manter = ((pf->trocando && pf->deslocou) || (condicoes & PF_PONTO_DA_ANTERIOR)) && pf->anterior.duracao > 0;
  abandonar(pf);
  pf->trocando = 1;
  pf->condicoes = condicoes & PF_NAO_APLICA;
  pf->ponto = ponto; pf->durNova = 0; pf->origem = NULL;
  memset(&pf->res, 0, sizeof pf->res);
  pf->estavelLigado = 0;
  if (condicoes & PF_RENOVACAO) {
    legenda_documento_liberar(externa);
    return;
  }
  legref_cancelar(pf->leitor);
  pf->deslocou = 1;
  if (manter) {
    soltarLinha(&pf->atual);
    legenda_documento_liberar(externa);
    return;
  }
  soltarLinha(&pf->anterior);
  pf->anterior = pf->atual;
  memset(&pf->atual, 0, sizeof pf->atual);
  pf->anterior.duracao = duracao;
  legenda_documento_liberar(pf->anterior.externa);
  pf->anterior.externa = externa; pf->anterior.pontoExterna = pontoExterna;
}

int pontofalas_ler_nova(PontoFalas *pf, const char *url, const char *idioma, unsigned condicoes) {
  if (!pf || !pf->trocando || pf->atual.lida || !url || !*url) return 0;
  pf->condicoes |= condicoes & PF_NAO_APLICA;
  if (pf->condicoes & PF_NAO_LE) return 0;
  pf->abrindo = 1;
  return pedirLeitura(pf, url, idioma);
}

void pontofalas_resolver(PontoFalas *pf, double durNova) {
  if (!pf || !pf->trocando || pf->esperando) return;
  colher(pf);
  const Linha *a = &pf->anterior;
  pf->durNova = durNova;
  memset(&pf->saida, 0, sizeof pf->saida);
  pf->saida.condicoes = pf->condicoes;
  /* A mesma folga com que o player recusa o ponto da fonte anterior. */
  pf->saida.cabe = durNova > 0 && pf->ponto <= durNova + 5.0;
  if (pf->condicoes) { decidir(pf, PF_NAO_SE_APLICA); return; }
  if (!(pf->ponto > PF_PONTO_MIN)) { decidir(pf, PF_PONTO_CEDO); return; }
  if (!(durNova > 0) || !(a->duracao > 0)) { decidir(pf, PF_SEM_DURACAO); return; }
  if (fabs(durNova - a->duracao) <= PF_DUR_IGUAL) { decidir(pf, PF_MESMA_DURACAO); return; }
  LegendaDocumento *d = NULL;
  pf->linhaPonto = pf->ponto; pf->linhaDur = a->duracao;
  if (a->doc) { d = a->doc; pf->origem = "index"; }
  else if (a->herdada) {
    pf->linhaPonto = a->hPonto + (pf->ponto - a->hAqui); pf->linhaDur = a->hDur;
    if (pf->linhaPonto >= 0 && pf->linhaPonto <= pf->linhaDur) { d = a->herdada; pf->origem = "inherited"; }
  }
  if (!d && a->externa) {
    d = a->externa; pf->origem = "external";
    pf->linhaPonto = a->pontoExterna; pf->linhaDur = a->duracao;
  }
  if (!d) { decidir(pf, PF_SEM_LINHA); return; }
  if (!pf->atual.doc && pf->atual.lida != 1) { decidir(pf, PF_SEM_LINHA_NOVA); return; }
  pf->linha = legenda_documento_reter(d);
  /* Na espera a leitura nao fica pausada, mesmo sem passo. */
  legref_pausar(pf->leitor, 0); pf->pausaLigada = 0;
  pf->esperando = 1;
  pf->resolvidoEm = agora(pf);
  pf->limite = pf->resolvidoEm + (pf->saida.cabe ? PF_PRAZO_CABE_MS : PF_PRAZO_FORA_MS);
}

PontoFalasSaida pontofalas_consultar(PontoFalas *pf) {
  PontoFalasSaida s = { 0 };
  if (!pf) return s;
  colher(pf);
  if (pf->esperando) {
    unsigned long long t = agora(pf);
    if (t >= pf->limite) decidir(pf, PF_PRAZO);     /* resposta tardia: fora */
    else if (!pf->postada) {
      if (pf->atual.doc) {
        pthread_mutex_lock(&pf->m);
        pf->conta = (Conta){ pf->ger, legenda_documento_reter(pf->linha), legenda_documento_reter(pf->atual.doc),
                             pf->linhaPonto, pf->linhaDur, pf->durNova, (int)(pf->limite - t) };
        pf->temConta = 1; pf->temResposta = 0; pf->postada = 1;
        pthread_cond_signal(&pf->c);
        pthread_mutex_unlock(&pf->m);
      } else if (pf->atual.lida != 1) decidir(pf, PF_SEM_LINHA_NOVA);
    } else {
      int veio;
      pthread_mutex_lock(&pf->m);
      veio = pf->temResposta && pf->gerResposta == pf->ger;
      if (veio) { pf->res = pf->resposta; pf->temResposta = 0; }
      pthread_mutex_unlock(&pf->m);
      if (veio && !pf->res.aceito)
        decidir(pf, pf->res.motivo == PONTOLEG_PRAZO ? PF_PRAZO : PF_SEM_CASAMENTO);
      else if (veio) {
        Linha *n = &pf->atual;
        legenda_documento_liberar(n->herdada);
        n->herdada = legenda_documento_reter(pf->linha);
        n->hPonto = pf->linhaPonto; n->hAqui = pf->res.ponto; n->hDur = pf->linhaDur;
        pf->saida.destino = pf->res.destino;
        pf->saida.mudou = fabs(pf->res.ponto - pf->ponto) > PF_MUDOU;
        decidir(pf, PF_OK);
      }
    }
  }
  if (pf->esperando) { s.estado = PF_ESPERANDO; s.cabe = pf->saida.cabe; return s; }
  s = pf->saida;
  memset(&pf->saida, 0, sizeof pf->saida);
  return s;
}

void pontofalas_cancelar(PontoFalas *pf) {
  if (!pf) return;
  if (pf->trocando) abandonar(pf);
  pf->saida.estado = PF_NADA;
}

int pontofalas_tem_linha(PontoFalas *pf, int anterior) {
  if (!pf) return 0;
  colher(pf);
  return (anterior ? pf->anterior.doc : pf->atual.doc) != NULL;
}
int pontofalas_calculando(PontoFalas *pf) {
  int x;
  if (!pf) return 0;
  pthread_mutex_lock(&pf->m); x = pf->temConta || pf->ocupado; pthread_mutex_unlock(&pf->m);
  return x;
}
void pontofalas_teste_sem_linha(PontoFalas *pf) {
  if (!pf) return;
  pararLeitura(pf);
  legenda_documento_liberar(pf->atual.doc); pf->atual.doc = NULL;
  pf->atual.lida = 2;
}

PontoFalas *pontofalas_criar(const PontoFalasCfg *cfg) {
  PontoFalas *pf = calloc(1, sizeof *pf);
  if (!pf) return NULL;
  if (cfg) pf->cfg = *cfg;
  pf->leitor = legref_criar(pf->cfg.ler, pf->cfg.lerU);
  if (!pf->leitor) { free(pf); return NULL; }
  if (pthread_mutex_init(&pf->m, NULL)) goto semMutex;
  if (pthread_cond_init(&pf->c, NULL)) goto semCond;
  if (pthread_create(&pf->fio, NULL, calcular, pf)) goto semFio;
  return pf;
semFio:
  pthread_cond_destroy(&pf->c);
semCond:
  pthread_mutex_destroy(&pf->m);
semMutex:
  legref_destruir(pf->leitor); free(pf);
  return NULL;
}

void pontofalas_destruir(PontoFalas *pf) {
  if (!pf) return;
  pontofalas_limpar(pf);
  pthread_mutex_lock(&pf->m); pf->sair = 1; pthread_cond_signal(&pf->c); pthread_mutex_unlock(&pf->m);
  pthread_join(pf->fio, NULL);
  legref_destruir(pf->leitor);
  pthread_cond_destroy(&pf->c); pthread_mutex_destroy(&pf->m);
  free(pf);
}
