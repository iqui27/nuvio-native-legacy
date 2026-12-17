// Unit & ASan/UBSan tests for Fluxo 06 B5-03 (500 UTF-8 descriptions in BSS side table,
// listasescrita.c 4096/2048 B heap transport without silent truncation, and lst_ordem_aplicar).
#include "listas.h"
#include "listasescrita.h"
#include "js.h"
#include "dados.h"
#include "trakt.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(sizeof(((LstLista *)0)->descricao) == 192, "LstLista.descricao must stay 192 bytes");
_Static_assert(LST_DESC_CHARS_MAX == 500, "LST_DESC_CHARS_MAX must be 500");
_Static_assert(LST_DESC_BYTES_MAX == 2001, "LST_DESC_BYTES_MAX must be 2001");

static int envCalls;
static char envMetodo[16], envUrl[256], envCorpo[4096];
static int envStatus = 200;

static int mockEnvio(const char *metodo, const char *url, const char *corpo, char **resp) {
  envCalls++;
  snprintf(envMetodo, sizeof envMetodo, "%s", metodo ? metodo : "");
  snprintf(envUrl, sizeof envUrl, "%s", url ? url : "");
  snprintf(envCorpo, sizeof envCorpo, "%s", corpo ? corpo : "");
  if (resp) *resp = strdup("{}");
  return envStatus;
}

static int utf8Seq(unsigned char c) {
  if (c < 0x80u) return 1;
  if ((c & 0xE0u) == 0xC0u) return 2;
  if ((c & 0xF0u) == 0xE0u) return 3;
  if ((c & 0xF8u) == 0xF0u) return 4;
  return 0;
}

static int utf8ContarValido(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  int n = 0;
  while (*p) {
    int t = utf8Seq(p[0]);
    if (t < 1 || t > 4) return -1;
    for (int i = 1; i < t; i++)
      if ((p[i] & 0xC0u) != 0x80u) return -1;
    p += t;
    n++;
  }
  return n;
}

// Build a deterministic UTF-8 string of exact `codepoints` length with ASCII, accents,
// quotes, backslashes, newlines, and 4-byte emoji.
static void montarTextoMisto(char *dst, size_t cap, int codepoints) {
  static const char *const pecas[] = {
    "a", "\xC3\xA9", "\"", "\\", "\n", "\xC3\xA7", "\xF0\x9F\x8E\xAC", "Z"
  };
  size_t w = 0;
  for (int i = 0; i < codepoints; i++) {
    const char *p = pecas[i % 8];
    size_t l = strlen(p);
    assert(w + l < cap);
    memcpy(dst + w, p, l);
    w += l;
  }
  dst[w] = 0;
}

static void montarEmoji(char *dst, size_t cap, int codepoints) {
  size_t w = 0;
  for (int i = 0; i < codepoints; i++) {
    assert(w + 4 < cap);
    memcpy(dst + w, "\xF0\x9F\x8E\xAC", 4);
    w += 4;
  }
  dst[w] = 0;
}

static void testTabelaLateralBss(void) {
  const int casos[] = { 0, 190, 191, 499, 500, 501 };
  char raw[2400], esc[4200], json[4600], out[LST_DESC_BYTES_MAX];

  for (size_t c = 0; c < sizeof casos / sizeof casos[0]; c++) {
    int nCp = casos[c];
    long tid = 1000L + (long)c;
    montarTextoMisto(raw, sizeof raw, nCp);
    assert(utf8ContarValido(raw) == nCp);

    // JSON-escape raw into esc for lst_ler_trakt
    size_t ke = lstesc_json_texto(esc, sizeof esc, raw);
    assert(ke < sizeof esc);
    assert(nCp == 0 ? ke == 0u : ke > 0u);
    int nw = snprintf(json, sizeof json,
                      "[{\"name\":\"Lista %zu\",\"description\":\"%s\","
                      "\"privacy\":\"private\",\"item_count\":3,"
                      "\"user\":{\"username\":\"ana\",\"ids\":{\"slug\":\"ana\"}},"
                      "\"ids\":{\"trakt\":%ld,\"slug\":\"lista-%zu\"}}]",
                      c, esc, tid, c);
    assert(nw > 0 && (size_t)nw < sizeof json);
    assert(lst_ler_trakt(json, 0) == 1);

    const LstLista *l = lst_lista(0);
    assert(l != NULL && l->traktId == tid);
    // Preview in LstLista.descricao[192] is ALWAYS valid UTF-8 and fits < 192 bytes
    assert(strlen(l->descricao) < 192u);
    assert(utf8ContarValido(l->descricao) >= 0);

    int ok = lst_descricao_completa(tid, out, sizeof out);
    assert(ok == 1);
    int esperadoCp = nCp > 500 ? 500 : nCp;
    assert(utf8ContarValido(out) == esperadoCp);
    if (nCp <= 500) {
      assert(strcmp(out, raw) == 0);
    } else {
      // 501st codepoint cleanly truncated at 500 codepoints
      assert(strncmp(out, raw, strlen(out)) == 0);
    }
  }

  // 500 x 4-byte emoji = 2000 bytes + '\0' stored intact in BSS side table
  montarEmoji(raw, sizeof raw, 500);
  assert(strlen(raw) == 2000u && utf8ContarValido(raw) == 500);
  lst_descricao_atualizar(1005L, raw);
  assert(lst_descricao_completa(1005L, out, sizeof out) == 1);
  assert(strlen(out) == 2000u && strcmp(out, raw) == 0);
  // Preview in LstLista.descricao[192] keeps 47 full 4-byte emoji (188 bytes <= 191), never cut mid-emoji!
  const LstLista *l5 = lst_lista(0);
  assert(l5 && l5->traktId == 1005L);
  assert(strlen(l5->descricao) == 188u);
  assert(utf8ContarValido(l5->descricao) == 47);

  // Removal and session reset clear side table entries cleanly
  lst_remover_local(1005L);
  assert(lst_descricao_completa(1005L, out, sizeof out) == 0);
  assert(out[0] == 0);

  // Invalid args safety
  assert(lst_descricao_completa(0, out, sizeof out) == 0);
  assert(lst_descricao_completa(1000L, NULL, 10) == 0);
  assert(lst_descricao_completa(1000L, out, 0) == 0);

  lst_esquecer();
  assert(lst_descricao_completa(1004L, out, sizeof out) == 0);
  puts("  [ok] BSS side table (0/190/191/499/500/501 UTF-8, quotes/slashes/emoji, preview UTF-8 safe)");
}

static void testSerializacaoETransporte(void) {
  const int casos[] = { 0, 190, 191, 499, 500 };
  char raw[2400], buf[4096], parsed[LST_DESC_BYTES_MAX];

  // 1. Valid lengths 0/190/191/499/500 round-trip cleanly in lstesc_corpo_descricao & lstesc_corpo_criar
  for (size_t c = 0; c < sizeof casos / sizeof casos[0]; c++) {
    montarTextoMisto(raw, sizeof raw, casos[c]);
    assert(lstesc_corpo_descricao(buf, sizeof buf, raw) == 1);
    parsed[0] = 0;
    if (casos[c] == 0) {
      assert(strcmp(buf, "{\"description\":\"\"}") == 0);
    } else {
      assert(js_texto_linhas(buf, NULL, "description", parsed, sizeof parsed) == 1);
      assert(strcmp(parsed, raw) == 0);
    }

    assert(lstesc_corpo_criar(buf, sizeof buf, "Lista \"A\"\\B", raw, 1) == 1);
    parsed[0] = 0;
    if (casos[c] == 0) {
      assert(strstr(buf, "\"description\":\"\"") != NULL);
    } else {
      assert(js_texto_linhas(buf, NULL, "description", parsed, sizeof parsed) == 1);
      assert(strcmp(parsed, raw) == 0);
    }
  }

  // 2. 500 x 4-byte emoji (2000 bytes) via real pthread worker (0 stack overflow, exact round-trip)
  montarEmoji(raw, sizeof raw, 500);
  envCalls = 0;
  assert(lstesc_descricao(777L, raw) == 1);
  lstesc_teste_esperar();
  assert(envCalls == 1 && strcmp(envMetodo, "PUT") == 0);
  assert(strcmp(envUrl, "https://api.trakt.tv/users/me/lists/777") == 0);
  assert(lstesc_estado() == LSTESC_OK);
  parsed[0] = 0;
  assert(js_texto_linhas(envCorpo, NULL, "description", parsed, sizeof parsed) == 1);
  assert(strlen(parsed) == 2000u && strcmp(parsed, raw) == 0);

  // 3. 500 mixed chars with quotes/slashes/newlines/accents/emoji via lstesc_criar worker
  montarTextoMisto(raw, sizeof raw, 500);
  envCalls = 0;
  assert(lstesc_criar("Minha lista", raw, 1) == 1);
  lstesc_teste_esperar();
  assert(envCalls == 1 && strcmp(envMetodo, "POST") == 0);
  assert(lstesc_estado() == LSTESC_OK);
  parsed[0] = 0;
  assert(js_texto_linhas(envCorpo, NULL, "description", parsed, sizeof parsed) == 1);
  assert(strcmp(parsed, raw) == 0);

  // 4. 501 codepoints strictly rejected (0 silent truncation, 0 network requests)
  montarTextoMisto(raw, sizeof raw, 501);
  assert(lstesc_corpo_descricao(buf, sizeof buf, raw) == 0);
  assert(lstesc_corpo_criar(buf, sizeof buf, "Lista", raw, 1) == 0);
  assert(lstesc_corpo_nota(buf, sizeof buf, raw) == 0);
  envCalls = 0;
  assert(lstesc_descricao(777L, raw) == 0);
  assert(lstesc_criar("Lista", raw, 1) == 0);
  assert(lstesc_nota(777L, 55L, raw) == 0);
  assert(envCalls == 0);

  // 5. Invalid UTF-8 rejected cleanly (truncated, overlong, UTF-16 surrogates, > U+10FFFF)
  {
    const char badTrunc[]     = { 'o', 'k', (char)0xC3, '\0' };
    const char badOverlong2[] = { (char)0xC0, (char)0xAF, '\0' };
    const char badOverlong3[] = { (char)0xE0, (char)0x80, (char)0x80, '\0' };
    const char badOverlong4[] = { (char)0xF0, (char)0x80, (char)0x80, (char)0x80, '\0' };
    const char badSurrLo[]    = { (char)0xED, (char)0xA0, (char)0x80, '\0' };
    const char badSurrHi[]    = { (char)0xED, (char)0xBF, (char)0xBF, '\0' };
    const char badAboveMax[]  = { (char)0xF4, (char)0x90, (char)0x80, (char)0x80, '\0' };
    const char badLoneCont[]  = { (char)0x80, '\0' };
    const char badF5[]        = { (char)0xF5, (char)0x80, (char)0x80, (char)0x80, '\0' };
    const char *const invalidos[] = {
      badTrunc, badOverlong2, badOverlong3, badOverlong4,
      badSurrLo, badSurrHi, badAboveMax, badLoneCont, badF5
    };
    for (size_t k = 0; k < sizeof invalidos / sizeof invalidos[0]; k++) {
      assert(lstesc_corpo_descricao(buf, sizeof buf, invalidos[k]) == 0);
      assert(lstesc_corpo_nota(buf, sizeof buf, invalidos[k]) == 0);
      assert(lstesc_corpo_criar(buf, sizeof buf, "Lista", invalidos[k], 1) == 0);
      assert(lstesc_corpo_criar(buf, sizeof buf, invalidos[k], "", 1) == 0);
      assert(lstesc_corpo_renomear(buf, sizeof buf, invalidos[k]) == 0);
    }
    // Valid boundary codepoints U+D7FF (ED 9F BF), U+E000 (EE 80 80), U+10FFFF (F4 8F BF BF) MUST pass!
    const char validBounds[] = {
      (char)0xED, (char)0x9F, (char)0xBF,
      (char)0xEE, (char)0x80, (char)0x80,
      (char)0xF4, (char)0x8F, (char)0xBF, (char)0xBF, '\0'
    };
    assert(lstesc_corpo_descricao(buf, sizeof buf, validBounds) == 1);
    assert(lstesc_corpo_nota(buf, sizeof buf, validBounds) == 1);

    // listas.c BSS side table strips overlong/surrogate/>U+10FFFF while preserving valid ASCII around them
    const char mixedBad[] = {
      'A', (char)0xE0, (char)0x80, (char)0x80,
      'B', (char)0xED, (char)0xA0, (char)0x80,
      'C', (char)0xF4, (char)0x90, (char)0x80, (char)0x80, 'D', '\0'
    };
    lst_descricao_atualizar(1009L, mixedBad);
    assert(lst_descricao_completa(1009L, parsed, sizeof parsed) == 1);
    assert(strcmp(parsed, "ABCD") == 0);
  }

  // 6. Buffer overflow / excessive escape expansion rejected cleanly without silent truncation:
  //    a) 500 emoji into small 512-byte buffer -> must return 0
  montarEmoji(raw, sizeof raw, 500);
  assert(lstesc_corpo_descricao(buf, 512, raw) == 0);
  //    b) 500 control chars '\x01' -> each escapes to \u0001 (6 B * 500 = 3000 B):
  //       fits in 4096 B description buffer, EXCEEDS 2048 B note transport buffer -> rejected cleanly!
  memset(raw, 0x01, 500);
  raw[500] = 0;
  assert(lstesc_corpo_descricao(buf, sizeof buf, raw) == 1);
  assert(strlen(buf) > 3000u && strlen(buf) < sizeof buf);
  assert(lstesc_corpo_nota(buf, 2048, raw) == 0);
  envCalls = 0;
  assert(lstesc_nota(777L, 55L, raw) == 0);
  assert(envCalls == 0);

  // 7. Empty description and empty note clear field cleanly
  envCalls = 0;
  assert(lstesc_nota(777L, 55L, "") == 1);
  lstesc_teste_esperar();
  assert(envCalls == 1 && strcmp(envCorpo, "{\"notes\":\"\"}") == 0);
  puts("  [ok] listasescrita.c 500 UTF-8 serialization, heap worker transport, and overflow rejection");
}

static void testOrdemAplicar(void) {
  CatItem items[4] = {0};
  DescItemLista extras[4] = {0};
  const char *titulos[4] = { "Alpha", "Beta", "Gamma", "Delta" };
  const char *imdbs[4] = { "tt0000001", "tt0000002", "tt0000003", "tt0000004" };
  for (int i = 0; i < 4; i++) {
    snprintf(items[i].titulo, sizeof items[i].titulo, "%s", titulos[i]);
    snprintf(items[i].imdb, sizeof items[i].imdb, "%s", imdbs[i]);
    snprintf(items[i].tipo, sizeof items[i].tipo, "movie");
    extras[i].itemId = 1001L + i;
    extras[i].rank = i + 1;
  }
  lst_teste_itens(items, 4);
  lst_teste_extras(extras, 4);
  assert(lst_itens_n() == 4);

  // Apply valid permutation: [1004, 1002, 1001, 1003] -> Delta, Beta, Alpha, Gamma
  const long perm[4] = { 1004, 1002, 1001, 1003 };
  lst_ordem_aplicar(perm, 4);

  const char *esperadoTit[4] = { "Delta", "Beta", "Alpha", "Gamma" };
  for (int i = 0; i < 4; i++) {
    CatItem got;
    DescItemLista ex;
    assert(lst_item(i, &got) == 1);
    assert(lst_item_extra(i, &ex) == 1);
    assert(strcmp(got.titulo, esperadoTit[i]) == 0);
    assert(ex.itemId == perm[i]);
  }

  // Invalid inputs must be rejected atomically without disturbing current order
  const long parcial[2] = { 1001, 1002 };
  const long dup[4] = { 1001, 1001, 1002, 1003 };
  const long desc[4] = { 1001, 1002, 1003, 9999 };
  const long zeroId[4] = { 1001, 0, 1003, 1004 };
  lst_ordem_aplicar(NULL, 4);
  lst_ordem_aplicar(parcial, 2);
  lst_ordem_aplicar(dup, 4);
  lst_ordem_aplicar(desc, 4);
  lst_ordem_aplicar(zeroId, 4);
  for (int i = 0; i < 4; i++) {
    CatItem got;
    DescItemLista ex;
    assert(lst_item(i, &got) == 1 && strcmp(got.titulo, esperadoTit[i]) == 0);
    assert(lst_item_extra(i, &ex) == 1 && ex.itemId == perm[i]);
  }

  // Rollback to base order
  const long base[4] = { 1001, 1002, 1003, 1004 };
  lst_ordem_aplicar(base, 4);
  for (int i = 0; i < 4; i++) {
    CatItem got;
    DescItemLista ex;
    assert(lst_item(i, &got) == 1 && strcmp(got.titulo, titulos[i]) == 0);
    assert(lst_item_extra(i, &ex) == 1 && ex.itemId == base[i]);
  }

  // Clearing test items resets permutation safely
  lst_teste_itens(NULL, 0);
  lst_teste_extras(NULL, 0);
  assert(lst_itens_n() == 0);
  puts("  [ok] lst_ordem_aplicar atomic permutation, invalid rejection, and rollback");
}

int main(void) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  trakt_definir("tok-teste", "cid-teste");
  lstesc_teste_envio(mockEnvio);
  lst_abrir_sessao();

  testTabelaLateralBss();
  testSerializacaoETransporte();
  testOrdemAplicar();

  lstesc_teste_envio(NULL);
  trakt_esquecer();
  lst_abrir_sessao();
  puts("f06_b503_desc: PASS");
  return 0;
}
