// BANCADA: o custo que a consulta ao worker adiciona ao fio do play, nos
// tres cenarios de API simulada — instantanea, lenta (5 s) e fora do ar
// (nunca responde). A propriedade medida: o caminho de decisao do play
// (consultar + ordem_pronta + permutar) custa o mesmo em qualquer cenario,
// porque nenhum deles toca na rede no fio chamador.
//
// Ao contrario das provas unitarias, aqui os numeros sao o produto: cada
// cenario imprime o custo por decisao e o comportamento resultante.
#include "../src/fonteia.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>

static int consentSim = 1;
int farolconsent_llm_ativo(void) { return consentSim; }
int nv_rec_url_copiar(char *dst, size_t cap) {
  if (cap < 20) return 0;
  snprintf(dst, cap, "https://worker.test");
  return 1;
}
int recomenda_cabecalhos(char *dst, size_t cap) {
  if (!dst || cap < 8) return 0;
  snprintf(dst, cap, "Authorization: Bearer t");
  return 1;
}

static long nowMs(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

static long postarMaxMs;
static int cenario;   // 0 instantanea, 1 lenta, 2 fora

// A API simulada responde com a ordem invertida do conjunto, extraindo o
// conjunto do proprio pedido para a validacao casar.
static char *postarSimulado(const char *url, int segs, const char *const *cab, const char *corpo, int *status) {
  char conj[24] = "";
  char resposta[256];
  const char *p = strstr(corpo, "\"conjunto\":\"");
  size_t i = 0;
  long ini;
  (void)url; (void)segs; (void)cab;
  if (p) {
    p += 12;
    while (p[i] && p[i] != '"' && i < sizeof conj - 1) { conj[i] = p[i]; i++; }
    conj[i] = 0;
  }
  ini = nowMs();
  if (cenario == 1) {
    struct timespec ts = { 5, 0 };
    nanosleep(&ts, NULL);
  } else if (cenario == 2) {
    for (;;) { struct timespec ts = { 60, 0 }; nanosleep(&ts, NULL); }
  }
  if (nowMs() - ini > postarMaxMs) postarMaxMs = nowMs() - ini;
  if (status) *status = 200;
  snprintf(resposta, sizeof resposta, "{\"ordem\":[\"f1\",\"f0\",\"f2\"],\"confianca\":0.9,\"motivos\":[],\"recusadas\":{},\"conjunto\":\"%s\"}", conj);
  return strdup(resposta);
}

static int falhas;
#define PROVA(cond, rotulo) do { \
  if (cond) printf("ok   %s\n", rotulo); \
  else { printf("FALHA %s\n", rotulo); falhas++; } \
} while (0)

// Uma decisao de play simulada: exatamente o que iaPasso faz no fio do play.
static long decisaoNs(FonteiaPedido *p, FonteiaCand *c, int n, int *fila, int nf) {
  struct timespec a, b;
  int rank[FONTEIA_MAX];
  clock_gettime(CLOCK_MONOTONIC, &a);
  fonteia_consultar(p, c, n);
  if (fonteia_ordem_pronta(p->conjunto, n, rank, FONTEIA_MAX)) {
    int rankLista[64];
    int i;
    for (i = 0; i < 64; i++) rankLista[i] = -1;
    for (i = 0; i < nf && i < 3; i++) rankLista[fila[i]] = rank[i];
    fonteia_permutar(fila, nf, rankLista, 0);
  }
  clock_gettime(CLOCK_MONOTONIC, &b);
  return (b.tv_sec - a.tv_sec) * 1000000000L + (b.tv_nsec - a.tv_nsec);
}

int main(void) {
  FonteiaCand c[3];
  FonteiaPedido p;
  long piorPrimeira = 0, piorMedia = 0;

  memset(c, 0, sizeof c);
  snprintf(c[0].nome, sizeof c[0].nome, "Release Um 1080p");
  snprintf(c[1].nome, sizeof c[1].nome, "Release Dois 2160p");
  snprintf(c[2].nome, sizeof c[2].nome, "Release Tres 720p");
  c[0].resolucao = 1080; c[1].resolucao = 2160; c[2].resolucao = 720;

  memset(&p, 0, sizeof p);
  p.titulo = "Titulo";
  p.tipo = FONTEIA_FILME;
  p.vazaoMbps = 25.0;
  p.consentiu = 1;

  fonteia_teste_postar(postarSimulado);

  for (cenario = 0; cenario < 3; cenario++) {
    const char *nome = cenario == 0 ? "instantanea" : cenario == 1 ? "lenta(5s)" : "fora-do-ar";
    fonteia_teste_zera();
    snprintf(p.conjunto, sizeof p.conjunto, "bench%d", cenario);

    { int fila[3] = { 0, 1, 2 };
      long t0 = nowMs();
      long custo1 = decisaoNs(&p, c, 3, fila, 3);
      long dtMs = nowMs() - t0;

      // 200 decisoes seguintes na mesma geracao — o caminho quente do play
      long soma = 0;
      int fila2[3] = { 0, 1, 2 };
      int i;
      for (i = 0; i < 200; i++) soma += decisaoNs(&p, c, 3, fila2, 3);
      long media = soma / 200;

      printf("cenario %-13s primeira: %ld us (%ld ms)   quente: %ld us\n",
             nome, custo1 / 1000, dtMs, media / 1000);
      if (custo1 > piorPrimeira) piorPrimeira = custo1;
      if (media > piorMedia) piorMedia = media;

      PROVA(dtMs < 50, "decisao abaixo de 50 ms no pior caso");
      if (cenario == 0) {
        struct timespec ts = { 0, 400000000L };
        int rank[FONTEIA_MAX];
        nanosleep(&ts, NULL);
        PROVA(fonteia_ordem_pronta(p.conjunto, 3, rank, FONTEIA_MAX) == 1,
              "instantanea: ordem passa a valer");
      } else if (cenario == 1) {
        int rank[FONTEIA_MAX];
        long espera;
        PROVA(fonteia_ordem_pronta(p.conjunto, 3, rank, FONTEIA_MAX) == 0,
              "lenta: decisao sai sem esperar a API");
        espera = nowMs();
        while (nowMs() - espera < 8000) {
          if (fonteia_estado(p.conjunto) == 2) break;
          { struct timespec ts = { 0, 100000000L }; nanosleep(&ts, NULL); }
        }
        PROVA(fonteia_estado(p.conjunto) == 2, "lenta: ordem passa a valer quando chega");
      } else {
        int rank[FONTEIA_MAX];
        PROVA(fonteia_ordem_pronta(p.conjunto, 3, rank, FONTEIA_MAX) == 0,
              "fora do ar: decisao sai sem esperar a API");
        PROVA(fonteia_estado(p.conjunto) == 1, "fora do ar: consulta segue pendente no fio proprio");
      }
    }
  }

  printf("pior primeira decisao: %ld us   pior caminho quente: %ld us   (um quadro de TV: 16666 us)\n",
         piorPrimeira / 1000, piorMedia / 1000);
  PROVA(piorPrimeira < 5000000L, "primeira decisao abaixo de 5 ms");
  PROVA(piorMedia < 1000000L, "caminho quente abaixo de 1 ms");

  fonteia_teste_zera();
  if (falhas) { printf("fonteia_bench: %d falhas\n", falhas); return 1; }
  printf("fonteia_bench: ok\n");
  return 0;
}
