// Regressao eterna das auditorias de fuzz hostil (TASK-218): os casos que o
// fuzz direcionado provou limpos ficam aqui, deterministicos e rapidos, para
// que nunca regridam. Tres frentes, cada uma com o contrato que o fuzz mediu:
//
//   1. bidi_visual_utf8 / busca_normalizar: UTF-8 hostil (overlong, surrogate,
//      continuacao solta, truncamento mid-multibyte) e buffer curto — nunca
//      escreve alem de tam, saida sempre terminada em NUL, retorno no dominio.
//   2. aiojson: HTML 502 no lugar de JSON, profundidade hostil alem do teto de
//      64, tipos trocados e paths hostis — falha limpa, nunca crash nem nocebo.
//   3. corviva_extrair: 1x1, preto/branco, alpha=0 e as quatro rejeicoes da
//      guarda de entrada (px NULL, w/h zero, pitch insuficiente) — nunca NaN,
//      nunca leitura fora.
//
// Sem SDL, sem GLES, sem rede: compila os quatro modulos puros e roda em
// menos de um segundo. O shell script liga ASan/UBSan (a regressao existe
// para UB/overflow; o sanitizador nao e opcional aqui).
#include "bidi.h"
#include "buscanorm.h"
#include "aiojson.h"
#include "corviva.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
static void ok(int c, const char *o) { printf("%s %s\n", c ? "ok   " : "FALHA", o); if (!c) falhas++; }

// Toda componente de cor da paleta e finita (nunca NaN/Inf) — o contrato que o
// fuzz mediu em 6.000 casos. Os campos sRGB sao os que alimentam tema/tokens.
static int corvivaPaletaSana(const CorvivaPaleta *p) {
  int i, j;
  for (i = 0; i < 3; i++) {
    if (!isfinite(p->acento[i]) || !isfinite(p->base[i])) return 0;
    for (j = 0; j < 3; j++) if (!isfinite(p->grad[j][i])) return 0;
    if (!isfinite(p->txMedia[i])) return 0;
  }
  for (j = 0; j < 4; j++)
    for (i = 0; i < 3; i++)
      if (!isfinite(p->regiao[j][i])) return 0;
  return 1;
}

// --- dados.c em memoria (corviva grava/le corviva.txt; cache re-obtivel)
static char *arquivo;
char *dados_ler(const char *nome) {
  (void)nome;
  if (!arquivo) return NULL;
  char *c = malloc(strlen(arquivo) + 1);
  strcpy(c, arquivo);
  return c;
}
int dados_gravar_leve(const char *nome, const char *conteudo) {
  (void)nome;
  free(arquivo);
  arquivo = malloc(strlen(conteudo) + 1);
  strcpy(arquivo, conteudo);
  return 1;
}

// ---------------------------------------------------------------- UTF-8 hostil
// Cada caso: bytes do vocabulario do fuzz — overlong, surrogate, continuacao
// solta, truncamento mid-multibyte. O contrato e de memoria, nao de conteudo:
// nada alem de tam, sempre NUL-terminado dentro do buffer, retorno no dominio.
static const char *utf8Hostil[] = {
  "\xC0\x80",             // overlong NUL
  "\xE0\x80\x80",         // overlong 3 bytes
  "\xED\xA0\x80",         // surrogate U+D800
  "\xED\xBF\xBF",         // surrogate U+DFFF
  "\x80",                 // continuacao solta
  "\xBF\xBF\xBF",         // continuacoes soltas
  "\xC3",                 // truncado mid-multibyte (1 de 2)
  "\xE2\x82",             // truncado (2 de 3)
  "\xF0\x9F\x98",         // truncado (3 de 4)
  "\xF4\x90\x80\x80",     // acima de U+10FFFF
  "a\xC3\xA9\xED\xA0\x80z\xE2\x82",  // mistura valida + hostil + truncado
  "\xFF\xFE",             // bytes invalidos absolutos
};
#define N_UTF8 (sizeof utf8Hostil / sizeof utf8Hostil[0])

static int nulDentro(const char *out, size_t tam) {
  if (!tam) return 1;
  return memchr(out, 0, tam) != NULL;
}

static void testaUtf8(void) {
  size_t i;
  int certo = 1;
  for (i = 0; i < N_UTF8; i++) {
    char out[128];
    int r;
    memset(out, 'X', sizeof out);
    r = bidi_visual_utf8(utf8Hostil[i], out, sizeof out);
    if (r < -1 || r > 1) certo = 0;
    if (!nulDentro(out, sizeof out)) certo = 0;
    // Buffer curto: 1 byte e 3 bytes — o truncamento respeita fronteira.
    memset(out, 'Y', sizeof out);
    r = bidi_visual_utf8(utf8Hostil[i], out, 1);
    if (out[0] != 0) certo = 0;
    memset(out, 'Y', sizeof out);
    r = bidi_visual_utf8(utf8Hostil[i], out, 3);
    if (!nulDentro(out, 3)) certo = 0;
    // tam == 0: nao escreve nada, nao quebra.
    r = bidi_visual_utf8(utf8Hostil[i], out, 0);
    (void)r;
    // busca_normalizar no mesmo vocabulario.
    memset(out, 'Z', sizeof out);
    busca_normalizar(utf8Hostil[i], out, sizeof out);
    if (!nulDentro(out, sizeof out)) certo = 0;
    memset(out, 'Z', sizeof out);
    busca_normalizar(utf8Hostil[i], out, 2);
    if (!nulDentro(out, 2)) certo = 0;
  }
  ok(certo, "utf-8 hostil: bidi/busca nunca saem do buffer nem do dominio");
}

// ------------------------------------------------------------------ aiojson
static void testaAiojson(void) {
  static AioJsonArena arena;
  AioJsonDoc doc;
  aiojson_arena_init(&arena, 4u * 1024u * 1024u);

  // HTML 502 no lugar de JSON (Cloudflare/gateway hostil): falha limpa.
  {
    static const char html[] =
      "<html><head><title>502 Bad Gateway</title></head>"
      "<body><h1>502 Bad Gateway</h1><hr>cloudflare</body></html>";
    AioJsonErr e = aiojson_parse(&arena, html, sizeof html - 1, &doc);
    ok(e != AIOJSON_OK, "aiojson: HTML 502 falha como erro de parse, nunca documento");
  }

  // Profundidade hostil: 4000 '[' — o teto e 64, tem de recusar sem recursao
  // infinita nem estouro de pilha.
  {
    size_t n = 4000, i;
    char *deep = malloc(n + 1);
    for (i = 0; i < n; i++) deep[i] = '[';
    deep[n] = 0;
    AioJsonErr e = aiojson_parse(&arena, deep, n, &doc);
    ok(e != AIOJSON_OK, "aiojson: profundidade 4000 recusada pelo teto");
    free(deep);
  }

  // Tipos trocados sobre um documento valido: obj_get em array, arr_get em
  // objeto, int64 em string, bool em numero, path hostil e vazio.
  {
    static const char doc_ok[] =
      "{\"streams\":[{\"url\":\"u\",\"behaviorHints\":{\"notWebReady\":true}}],\"n\":null}";
    AioJsonErr e = aiojson_parse(&arena, doc_ok, sizeof doc_ok - 1, &doc);
    int certo = e == AIOJSON_OK;
    if (certo) {
      const AioJsonNode *streams = aiojson_obj_get(doc.root, "streams");
      const AioJsonNode *arrComoObj = streams ? aiojson_obj_get(streams, "url") : NULL;
      const AioJsonNode *raiz = aiojson_obj_get(doc.root, "n");
      int64_t i64 = 777;
      int b = 7;
      char buf[32];
      if (arrComoObj) certo = 0;                          // array nao e objeto
      if (aiojson_arr_get(doc.root, 0)) certo = 0;       // objeto nao e array
      if (raiz && aiojson_node_int64(&doc, raiz, &i64)) certo = 0;   // null nao e numero
      if (streams && aiojson_node_bool(streams, &b)) certo = 0;      // array nao e bool
      if (streams && aiojson_node_str(streams, buf, sizeof buf)) certo = 0;
      if (aiojson_path(doc.root, "...")) certo = 0;      // path hostil
      // "" vazio devolve a raiz (caminho identidade): semantica do modulo,
      // nao trava nem inventa no — so nao pode quebrar o que vem depois.
      // E o caminho legitimo continua funcionando (nao quebrou o parser).
      if (!aiojson_path(doc.root, "streams.0.behaviorHints")) certo = 0;
    }
    ok(certo, "aiojson: tipos trocados e paths hostis falham limpo, caminho valido intacto");
  }
  aiojson_arena_free(&arena);
}

// ------------------------------------------------------------------- corviva
static void testaCorviva(void) {
  CorvivaPaleta p;
  int certo = 1, i;

  // As quatro rejeicoes da guarda: nunca tocam memoria, retornam 0, paleta
  // sai com os defaults inicializados (memset + BRANCO_ACENTO), nunca NaN.
  unsigned char px4[4] = { 255, 0, 0, 255 };
  if (corviva_extrair(NULL, 16, 16, 64, &p) != 0) certo = 0;
  if (!corvivaPaletaSana(&p)) certo = 0;
  if (corviva_extrair(px4, 0, 16, 64, &p) != 0) certo = 0;
  if (corviva_extrair(px4, 16, 0, 64, &p) != 0) certo = 0;
  if (corviva_extrair(px4, 16, 16, 1, &p) != 0) certo = 0;   // pitch < w*4
  ok(certo, "corviva: px NULL, w/h zero e pitch insuficiente rejeitados sem NaN");

  // Imagens degeneradas reais: 1x1 preto opaco, 1x1 branco opaco, 1x1 alpha=0.
  // Contrato medido no fuzz: nunca NaN/Inf na paleta, alpha=0 e transparente.
  certo = 1;
  {
    unsigned char preto[4]  = { 0, 0, 0, 255 };
    unsigned char branco[4] = { 255, 255, 255, 255 };
    unsigned char invis[4]  = { 200, 30, 90, 0 };
    corviva_extrair(preto, 1, 1, 4, &p);
    if (!corvivaPaletaSana(&p)) certo = 0;
    corviva_extrair(branco, 1, 1, 4, &p);
    if (!corvivaPaletaSana(&p)) certo = 0;
    corviva_extrair(invis, 1, 1, 4, &p);
    if (!corvivaPaletaSana(&p)) certo = 0;
  }
  ok(certo, "corviva: 1x1 preto/branco/alpha-zero sem NaN na paleta");

  // Logo de verdade (maioria transparente, alguns opacos): a flag vem ligada.
  {
    unsigned char logo[16 * 16 * 4];
    int r;
    memset(logo, 0, sizeof logo);                  // alpha 0 em tudo
    for (r = 0; r < 16; r++) {                     // uma coluna opaca: 6% das amostras,
      int o = (r * 16 + 0) * 4;                    // mas com o resto transparente total
      logo[o] = 200; logo[o+1] = 40; logo[o+2] = 120; logo[o+3] = 255;
    }
    // A coluna da 16 opacos de 256 amostras potenciais — mas a grade de
    // amostragem e 32x18 em cima de 16x16, entao opacos reais >= 8.
    corviva_extrair(logo, 16, 16, 64, &p);
    ok(corvivaPaletaSana(&p) && p.transparente, "corviva: logo (maioria alpha-zero) liga transparente");
  }

  // Grade maior com pitch folgado: leitura nunca passa do pitch nem da linha.
  {
    unsigned char img[8 * 40];   // 8 px por linha, pitch 40 (folga de 8 bytes)
    memset(img, 0x80, sizeof img);
    for (i = 0; i < (int)sizeof img; i += 4) { img[i] = 90; img[i+1] = 30; img[i+2] = 160; img[i+3] = 255; }
    corviva_extrair(img, 8, 4, 40, &p);
    ok(corvivaPaletaSana(&p), "corviva: pitch folgado le so dentro da superficie");
  }
}

int main(void) {
  testaUtf8();
  testaAiojson();
  testaCorviva();
  free(arquivo);
  if (falhas) { printf("%d FALHA(S)\n", falhas); return 1; }
  printf("PASS: regressao eterna do fuzz hostil (utf-8, aiojson, corviva)\n");
  return 0;
}
