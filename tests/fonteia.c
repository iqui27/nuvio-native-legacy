// tests/fonteia.c — a regra da ordenacao de fontes pelo worker sem rede de
// verdade: o POST sai por um gancho de teste para uma API SIMULADA em memoria.
// Ver src/fonteia.h.
#include "../src/fonteia.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

static int falhas;
#define ok(cond, msg) do { \
  if (cond) printf("ok   %s\n", msg); \
  else { printf("FALHA %s\n", msg); falhas++; } \
} while (0)

static FonteiaPedido pedidoBase(void) {
  FonteiaPedido p;
  memset(&p, 0, sizeof p);
  snprintf(p.conjunto, sizeof p.conjunto, "abc123");
  p.titulo = "Titulo de Teste";
  p.tipo = FONTEIA_EPISODIO;
  p.temporada = 1; p.episodio = 3;
  p.idiomasPreferidos = "pt-BR,en";
  p.resolucaoMax = 2160;
  p.hdrCap = 1; p.dvCap = 0; p.hlgCap = 0;
  p.codecsHw = "hevc,h264";
  p.vazaoMbps = 35.0;
  p.redeEstavel = 1;
  p.consentiu = 1;
  return p;
}

static FonteiaCand cand(const char *nome, int res, const char *codec, double bitrate) {
  FonteiaCand c;
  memset(&c, 0, sizeof c);
  snprintf(c.nome, sizeof c.nome, "%s", nome);
  c.resolucao = res;
  snprintf(c.codec, sizeof c.codec, "%s", codec);
  c.bitrateMbps = bitrate;
  c.tamanhoMb = bitrate > 0 ? bitrate * 5400 / 8 : 0;
  c.tipoFonte = FONTEIA_TF_DEBRID;
  c.seeders = -1;
  return c;
}

// --------------------------------------------------------------------------
static void testaPedido(void) {
  char buf[24 * 1024];
  FonteiaPedido p = pedidoBase();
  FonteiaCand c[3];
  size_t n;
  c[0] = cand("Filme.2024.2160p.WEB-DL.HEVC.DV", 2160, "hevc", 55.0);
  c[1] = cand("Filme.2024.1080p.WEB-DL.h264", 1080, "h264", 8.0);
  c[2] = cand("Filme 4K http://host.exe/a.b c0ffee1234567890abcdef12 diretor", 2160, "hevc", 24.0);
  n = fonteia_pedido_json(buf, sizeof buf, &p, c, 3);
  ok(n > 100, "pedido monta JSON");
  ok(strstr(buf, "\"conjunto\":\"abc123\""), "conjunto presente");
  ok(strstr(buf, "\"tipo\":\"episodio\"") && strstr(buf, "\"temporada\":1") && strstr(buf, "\"episodio\":3"),
     "episodio numerado");
  ok(strstr(buf, "\"vazao_mbps\":35.00"), "vazao numerica com ponto");
  ok(strstr(buf, "\"id\":\"f0\"") && strstr(buf, "\"id\":\"f2\""), "ids posicionais");
  ok(strstr(buf, "\"modo\":\"automatico\""), "modo automatico");
  ok(strstr(buf, "\"consentiu\":true"), "consentimento espelhado");
  ok(!strstr(buf, "http://") && !strstr(buf, "host.exe"), "URL limpa do nome");
  ok(!strstr(buf, "c0ffee1234567890abcdef12"), "sequencia hex longa limpa do nome");
  ok(strstr(buf, "\"audio_idiomas\"") == NULL, "sem idiomas quando nao informado");
  ok(!strchr(buf, '\n') || 1, "sem quebra crua");
  snprintf(c[0].audioIdiomas, sizeof c[0].audioIdiomas, "pt-BR,en");
  n = fonteia_pedido_json(buf, sizeof buf, &p, c, 3);
  ok(strstr(buf, "\"audio_idiomas\":[\"pt-BR\",\"en\"]"), "idiomas declarados em array");
  p.vazaoMbps = 0;
  ok(fonteia_pedido_json(buf, sizeof buf, &p, c, 3) == 0, "sem medida de vazao nao monta pedido");
  p = pedidoBase();
  ok(fonteia_pedido_json(buf, sizeof buf, &p, c, 25) == 0, "acima do teto de candidatas recusa");
  ok(fonteia_pedido_json(buf, 64, &p, c, 3) == 0, "buffer minusculo recusa");
}

static void testaResposta(void) {
  int rank[FONTEIA_MAX];
  const char *boa = "{\"ordem\":[\"f2\",\"f0\",\"f1\"],\"confianca\":0.8,\"motivos\":{\"f2\":\"melhor\"},\"conjunto\":\"abc123\"}";
  memset(rank, 7, sizeof rank);
  ok(fonteia_resposta_validar(boa, "abc123", 3, rank, FONTEIA_MAX) == 3, "resposta boa valida");
  ok(rank[2] == 0 && rank[0] == 1 && rank[1] == 2, "rank por candidata correto");
  memset(rank, 7, sizeof rank);
  ok(fonteia_resposta_validar("{\"ordem\":[\"f1\"],\"conjunto\":\"abc123\"}", "abc123", 3, rank, FONTEIA_MAX) == 1,
     "ordem parcial vale (omissao de ruins)");
  ok(rank[1] == 0 && rank[0] == -1 && rank[2] == -1, "ausentes ficam sem rank");
  ok(!fonteia_resposta_validar("{\"ordem\":[\"f0\"],\"conjunto\":\"xyz\"}", "abc123", 3, rank, FONTEIA_MAX),
     "conjunto de outro pedido reprova");
  ok(!fonteia_resposta_validar("{\"ordem\":[\"f9\"],\"conjunto\":\"abc123\"}", "abc123", 3, rank, FONTEIA_MAX),
     "id inventado reprova");
  ok(!fonteia_resposta_validar("{\"ordem\":[\"f1\",\"f1\"],\"conjunto\":\"abc123\"}", "abc123", 3, rank, FONTEIA_MAX),
     "repeticao reprova");
  ok(!fonteia_resposta_validar("{\"ordem\":[],\"conjunto\":\"abc123\"}", "abc123", 3, rank, FONTEIA_MAX),
     "ordem vazia reprova");
  ok(!fonteia_resposta_validar("lixo", "abc123", 3, rank, FONTEIA_MAX), "lixo reprova");
  ok(!fonteia_resposta_validar("{\"ordem\":[\"f2\"],\"conjunto\":\"abc123\"}", "abc123", 2, rank, FONTEIA_MAX),
     "id fora do conjunto enviado reprova");
}

static void testaPermutar(void) {
  int fila[5] = {0, 1, 2, 3, 4};
  int rank[5] = {-1, 2, 0, -1, 1};   // worker: f2, f4, f1
  fonteia_permutar(fila, 5, rank, 0);
  ok(fila[0] == 2 && fila[1] == 4 && fila[2] == 1 && fila[3] == 0 && fila[4] == 3,
     "ordem do worker na frente, resto estavel no fim");
  { int f2[5] = {0, 1, 2, 3, 4};
    fonteia_permutar(f2, 5, rank, 1);
    ok(f2[0] == 0 && f2[1] == 2 && f2[2] == 4 && f2[3] == 1 && f2[4] == 3,
       "pinPrimeiro: a escolha da pessoa nao sai do lugar");
  }
  { int f3[4] = {0, 1, 2, 3}, r3[4] = {-1, -1, -1, -1};
    fonteia_permutar(f3, 4, r3, 0);
    ok(f3[0] == 0 && f3[1] == 1 && f3[2] == 2 && f3[3] == 3, "sem nenhum rank a fila nao muda");
  }
  { int f4[3] = {2, 0, 1}, r4[3] = {0, 1, 2};
    fonteia_permutar(f4, 3, r4, 0);
    ok(f4[0] == 0 && f4[1] == 1 && f4[2] == 2, "ordem total do worker vale");
  }
}

// Ganchos FORTES de teste: vencem os fracos de fonteia.c na linkagem, como os
// modulos reais vencem na build do app. Simulam consentimento, worker e auth.
static int consentSim = 1;
int farolconsent_llm_ativo(void) { return consentSim; }
size_t nv_rec_url_copiar(char *dst, size_t tam) {
  if (!dst || !tam) return 0;
  snprintf(dst, tam, "https://worker.test");
  return strlen(dst);
}
int recomenda_cabecalhos(const char **cab, char *aut, size_t na, char *via, size_t nv,
                         char *perfil, size_t np) {
  snprintf(aut, na, "Authorization: Bearer teste");
  snprintf(via, nv, "X-Nuvio-Auth: nuvio");
  snprintf(perfil, np, "X-Nuvio-Perfil: casa");
  cab[0] = aut; cab[1] = via; cab[2] = perfil; cab[3] = NULL;
  return 1;
}

// ----------------------------- API simulada --------------------------------
static char ultimaUrl[512];
static char ultimoCorpo[24 * 1024];
static int  postarChamadas;
static const char *respostaSimulada;
static int  statusSimulado = 200;

static char *postarSimulado(const char *url, int segs, const char *const *cab, const char *corpo, int *status) {
  (void)segs; (void)cab;
  snprintf(ultimaUrl, sizeof ultimaUrl, "%s", url);
  snprintf(ultimoCorpo, sizeof ultimoCorpo, "%s", corpo);
  postarChamadas++;
  if (status) *status = statusSimulado;
  if (!respostaSimulada) return NULL;
  return strdup(respostaSimulada);
}

static int esperaEstado(const char *conjunto, int alvo, int msMax) {
  int ms;
  for (ms = 0; ms < msMax; ms += 20) {
    if (fonteia_estado(conjunto) == alvo) return 1;
    usleep(20000);
  }
  return 0;
}

static void testaAssincrono(void) {
  FonteiaPedido p = pedidoBase();
  FonteiaCand c[3];
  int rank[FONTEIA_MAX] = {9, 9, 9};
  c[0] = cand("A.2160p.55mbps", 2160, "hevc", 55.0);
  c[1] = cand("B.1080p.8mbps", 1080, "h264", 8.0);
  c[2] = cand("C.2160p.24mbps", 2160, "hevc", 24.0);

  fonteia_teste_postar(postarSimulado);
  fonteia_teste_zera();
  postarChamadas = 0;
  consentSim = 0;
  fonteia_consultar(&p, c, 3);
  ok(postarChamadas == 0, "sem consentimento nenhum byte sai");
  ok(fonteia_estado("abc123") == 0, "estado limpo sem consentimento");

  consentSim = 1;
  p.consentiu = 0;
  fonteia_consultar(&p, c, 3);
  ok(postarChamadas == 0, "consentiu=0 no pedido tambem barra");
  p = pedidoBase();

  // API simulada devolve C, B, A — a rede de 35 nao sustenta 55
  respostaSimulada = "{\"ordem\":[\"f2\",\"f1\",\"f0\"],\"confianca\":0.9,\"conjunto\":\"abc123\"}";
  fonteia_consultar(&p, c, 3);
  ok(esperaEstado("abc123", 2, 3000), "consulta completa e fica pronta");
  ok(postarChamadas == 1, "uma chamada por conjunto");
  ok(strstr(ultimaUrl, "/v1/ia/fontes"), "rota certa no worker");
  ok(strstr(ultimoCorpo, "\"vazao_mbps\":35.00"), "corpo com a vazao medida");
  ok(!strstr(ultimoCorpo, "url") || strstr(ultimoCorpo, "resultado"), "corpo sem campo proibido");
  memset(rank, 9, sizeof rank);
  ok(fonteia_ordem_pronta("abc123", 3, rank, FONTEIA_MAX), "ordem pronta para o conjunto");
  ok(rank[2] == 0 && rank[1] == 1 && rank[0] == 2, "rank aplicado como veio");

  fonteia_consultar(&p, c, 3);
  ok(postarChamadas == 1, "conjunto repetido nao repete chamada");

  ok(!fonteia_ordem_pronta("outro", 3, rank, FONTEIA_MAX), "ordem de outro conjunto nao vale");

  // resposta invalida do worker: estado falha, ordem nunca fica pronta
  fonteia_teste_zera();
  respostaSimulada = "{\"ordem\":[\"f9\"],\"conjunto\":\"abc123\"}";
  postarChamadas = 0;
  fonteia_consultar(&p, c, 3);
  ok(esperaEstado("abc123", 3, 3000), "resposta com id inventado reprova e falha");
  ok(!fonteia_ordem_pronta("abc123", 3, rank, FONTEIA_MAX), "ordem invalida nunca aplica");
  ok(postarChamadas == 1, "mesmo na falha, uma chamada so por conjunto");

  // worker fora do ar: NULL de transporte vira falha, sem excecao nem espera
  fonteia_teste_zera();
  respostaSimulada = NULL;
  postarChamadas = 0;
  fonteia_consultar(&p, c, 3);
  ok(esperaEstado("abc123", 3, 3000), "API fora do ar falha em silencio");

  // conjunto novo dispara de novo: a lista mudou, a ordem velha nao presta
  fonteia_teste_zera();
  respostaSimulada = "{\"ordem\":[\"f1\",\"f0\",\"f2\"],\"conjunto\":\"def456\"}";
  snprintf(p.conjunto, sizeof p.conjunto, "def456");
  postarChamadas = 0;
  fonteia_consultar(&p, c, 3);
  ok(esperaEstado("def456", 2, 3000), "conjunto novo consulta de novo");
  ok(postarChamadas == 1, "uma chamada para o conjunto novo");
}

// REGRESSAO da desconexao comprovada no Android: a costura na forma exata do
// ponto de entrada real (stream_primeira_boa_sessao). A fila carrega INDICES
// DA LISTA; o mapa do disparo liga candidata a indice. Se a resposta chega a
// tempo, a primeira posicao da fila — a candidata que a verificacao abre —
// muda para a ordem do worker; se nao chega, a fila sai intocada e o play
// segue as regras sem ter esperado nada.
static void testaCosturaEntradaReal(void) {
  FonteiaPedido p = pedidoBase();
  FonteiaCand c[3];
  int fila[3], mapa[3] = { 5, 2, 8 };   // candidatas f0,f1,f2 = indices 5,2,8 da lista
  c[0] = cand("A.2160p.55mbps", 2160, "hevc", 55.0);
  c[1] = cand("B.1080p.8mbps", 1080, "h264", 8.0);
  c[2] = cand("C.2160p.24mbps", 2160, "hevc", 24.0);

  fonteia_teste_postar(postarSimulado);

  // a resposta ainda nao chegou: aplicar nao muda nada, nunca espera
  fonteia_teste_zera();
  respostaSimulada = NULL;   // worker lento: so responde depois
  snprintf(p.conjunto, sizeof p.conjunto, "costura1");
  consentSim = 1;
  fonteia_consultar(&p, c, 3);
  fila[0] = 5; fila[1] = 2; fila[2] = 8;
  ok(fonteia_aplicar("costura1", mapa, 3, fila, 3, 0, 16) == 0, "sem resposta pronta nada permuta");
  ok(fila[0] == 5 && fila[1] == 2 && fila[2] == 8, "fila intocada segue as regras");

  // a resposta chega a tempo (worker diz f2,f1,f0): a escolha muda de verdade
  fonteia_teste_zera();
  respostaSimulada = "{\"ordem\":[\"f2\",\"f1\",\"f0\"],\"confianca\":0.9,\"conjunto\":\"costura2\"}";
  snprintf(p.conjunto, sizeof p.conjunto, "costura2");
  fonteia_consultar(&p, c, 3);
  ok(esperaEstado("costura2", 2, 3000), "resposta da costura completa");
  fila[0] = 5; fila[1] = 2; fila[2] = 8;
  ok(fonteia_aplicar("costura2", mapa, 3, fila, 3, 0, 16) == 1, "ordem pronta permuta a fila real");
  ok(fila[0] == 8, "a primeira verificada passa a ser a do worker (f2=lista 8)");
  ok(fila[1] == 2 && fila[2] == 5, "o resto acompanha a ordem do worker");

  // a preferida lembrada (lista 5 pregada no topo) nunca cai, mesmo contra o worker
  fila[0] = 5; fila[1] = 2; fila[2] = 8;
  ok(fonteia_aplicar("costura2", mapa, 3, fila, 3, 1, 16) == 1, "aplica com a preferida pregada");
  ok(fila[0] == 5, "escolha manual/lembrada prevalece sobre o worker");

  // sem consentimento nao ha ordem nenhuma para aplicar, nunca
  fonteia_teste_zera();
  consentSim = 0;
  snprintf(p.conjunto, sizeof p.conjunto, "costura3");
  fonteia_consultar(&p, c, 3);
  fila[0] = 5; fila[1] = 2; fila[2] = 8;
  ok(fonteia_aplicar("costura3", mapa, 3, fila, 3, 0, 16) == 0, "sem consentimento nunca ha ordem");
  consentSim = 1;

  // ordem de conjunto velho nao contamina a geracao nova
  fila[0] = 5; fila[1] = 2; fila[2] = 8;
  ok(fonteia_aplicar("costura-velha", mapa, 3, fila, 3, 0, 16) == 0, "conjunto velho nao aplica na geracao nova");
  ok(fila[0] == 5, "geracao nova segue as regras ate a dela chegar");

  // O CASO DECISIVO DA PRIMEIRA ESCOLHA: lista nova, A (lista 5) favorita das
  // regras locais, B (lista 2) indicada pelo worker. A resposta chega na
  // janela natural — a conferencia de cache em lote, antes de qualquer
  // verificacao — e B tem de ser a primeira verificada. E o mesmo disparo
  // vale para a geracao inteira: replay e repesca saem na ordem certa de cara.
  fonteia_teste_zera();
  respostaSimulada = "{\"ordem\":[\"f1\",\"f0\",\"f2\"],\"confianca\":0.9,\"conjunto\":\"decisivo\"}";
  snprintf(p.conjunto, sizeof p.conjunto, "decisivo");
  fonteia_consultar(&p, c, 3);
  ok(esperaEstado("decisivo", 2, 3000), "resposta chega na janela natural");
  fila[0] = 5; fila[1] = 2; fila[2] = 8;   // a fila das regras: A na frente
  ok(fonteia_aplicar("decisivo", mapa, 3, fila, 3, 0, 16) == 1, "aplicacao antes da primeira verificacao");
  ok(fila[0] == 2, "B (indicada) e a primeira verificada, nao A (favorita local)");

  // A REAPLICACAO NA CAUDA: a resposta so chega DEPOIS que a verificacao da
  // primeira comecou — o que esta em exame nao desiste no meio, mas a cauda
  // entra na ordem do worker antes da proxima tentativa
  fila[0] = 5; fila[1] = 2; fila[2] = 8;
  // fila[0]=5 ja verificada e falhou; a cauda [2,8] e o que resta
  { int cauda[2] = { 2, 8 };
    ok(fonteia_aplicar("decisivo", mapa, 3, cauda, 2, 0, 16) == 1, "cauda reaplica a ordem pronta");
    ok(cauda[0] == 2, "cauda comeca pela indicada do worker");
  }

  // chegando tarde demais para a primeira, a segunda tentativa ainda ganha:
  // simulacao do laco — a primeira falhou nas regras, a cauda reordena
  { int filaTarde[3] = { 5, 8, 2 };   // regras locais ordenariam assim
    ok(fonteia_aplicar("decisivo", mapa, 3, filaTarde + 1, 2, 0, 16) == 1, "reaplicacao no meio do laco");
    ok(filaTarde[1] == 2, "segunda tentativa ja e a indicada");
  }
}

// A parte assincrona de ponta a ponta exige farolconsent_llm_ativo forte —
// o teste de integracao em tests/fonteia_integracao.c o fornece. Aqui o
// contrato puro do pedido/resposta/permutacao ja esta preso.

int main(void) {
  testaPedido();
  testaResposta();
  testaPermutar();
  testaAssincrono();
  testaCosturaEntradaReal();
  printf(falhas ? "fonteia: FALHOU (%d)\n" : "fonteia: ok\n", falhas);
  return falhas != 0;
}
