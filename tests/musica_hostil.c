// Fuzz hostil do mus_interpretar + mus_previa_iniciar/passo — regressao TASK-257.
// Red provado antes do fix: `{"dur": 999999999999999999}` abortava sob UBSan na
// conversao double->int de musica.c ("outside the range of representable values").
// O caso-ponta abaixo eterniza exatamente esse input; o fuzz embaralha pedacos
// hostis em cima.
#include "../src/musica.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
int perfis_ativo(void) { return 1; }
void sync_proteger_ajustes_locais(void) {}
char *rede_baixar(const char *u, int s) { (void)u; (void)s; return NULL; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
static unsigned long long rng = 0x9e3779b97f4a7c15ull;
static unsigned long long nx(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }
static const char *pedacos[] = {
  "{\"album\":{\"titulo\":\"X\",\"artista\":\"Y\",\"capa\":\"https://c\",\"ano\":2024},\"faixas\":[",
  "{\"n\":1,\"titulo\":\"T\",\"artista\":\"A\",\"dur\":180,\"previa\":\"https://p\",\"arte\":\"https://a\"}",
  "{\"n\":-2147483648,\"titulo\":\"\",\"dur\":999999999999999999,\"previa\":\"javascript:x\"}",
  "{\"n\":,\"titulo\":", "\"faixas\":[", "]]]]", "{{{{", "null", "true", "\"\"",
  "{\"album\":null,\"faixas\":\"nao-array\"}", "\"vazio\":true", "[{\"titulo\":\"Q\"},",
  "{\"n\":1e999,\"dur\":-0,\"previa\":\"https://","aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
  "\xf0\x9f\x8e\xb5\xc3\xa9\xe4\xb8\xad", "\\u0000\\ud800\\uffff", "\x01\x02\x1f",
};
int main(void) {
  MusAlbum a; int parseados = 0, rejeitados = 0;
  // Caso-ponta determinístico: numeros fora da faixa do int em dur/ano/n.
  {
    const char *hostil = "{\"album\":{\"titulo\":\"X\",\"ano\":999999999999999999},"
      "\"faixas\":[{\"n\":1e18,\"titulo\":\"T\",\"dur\":999999999999999999,"
      "\"previa\":\"https://p\"},{\"n\":2,\"titulo\":\"T2\",\"dur\":-1e18}]}";
    memset(&a, 0, sizeof a);
    if (mus_interpretar(hostil, &a)) {
      if (a.ano != 0 || a.faixa[0].dur != 0) { printf("HOSTIL dur/ano nao saneado\n"); return 1; }
    }
  }
  long long passos = 0;
  for (int caso = 0; caso < 30000; caso++) {
    char buf[4096]; size_t k = 0;
    int partes = 3 + (int)(nx() % 12);
    for (int i = 0; i < partes && k < sizeof buf - 60; i++) {
      const char *pc = pedacos[nx() % (sizeof pedacos / sizeof *pedacos)];
      size_t l = strlen(pc);
      memcpy(buf + k, pc, l); k += l;
    }
    buf[k] = 0;
    memset(&a, 0xAA, sizeof a);   // veneno: campos nao escritos nao podem vazar lixo para fora do contrato
    int r = mus_interpretar(buf, &a);
    if (r) {
      parseados++;
      if (a.n < 1 || a.n > MUS_FAIXAS_MAX) { printf("CONTRATO n=%d caso %d\n", a.n, caso); return 1; }
      for (int i = 0; i < a.n; i++) {
        if (a.faixa[i].titulo[sizeof a.faixa[i].titulo - 1] != 0 &&
            strlen(a.faixa[i].titulo) >= sizeof a.faixa[i].titulo) { printf("TRUNC titulo %d\n", caso); return 1; }
        // previa/arte: ou vazio ou https — o interpretador filtra esquemas hostis
        if (a.faixa[i].previa[0] && strncmp(a.faixa[i].previa, "https://", 8)) { printf("ESQUEMA previa caso %d\n", caso); return 1; }
        if (a.faixa[i].arte[0] && strncmp(a.faixa[i].arte, "https://", 8)) { printf("ESQUEMA arte caso %d\n", caso); return 1; }
      }
      // playlist dirigida pelo album fuzzado: shuffle + passos extremos
      for (int rep = 0; rep < 4; rep++) {
        MusPrevia p = {0};
        mus_previa_iniciar(&p, &a, -1, (int)(nx() % 2), (unsigned)nx(), (unsigned)nx(), 0);
        for (int s = 0; s < 200; s++) {
          passos++;
          double seg = (nx() % 3) ? (double)(nx() % 40000) / 1000.0 : 1e300;
          int ev = (int)(nx() % 7);
          unsigned agora = (unsigned)nx();
          int f = mus_previa_passo(&p, agora, seg, (int)(nx() % 2), ev);
          if (f < -1 || f >= MUS_FAIXAS_MAX) { printf("OOB faixa=%d caso %d\n", f, caso); return 1; }
          if (!p.ativa) break;
        }
      }
    } else rejeitados++;
  }
  // paginacao hostil
  for (int caso = 0; caso < 200000; caso++) {
    int faixas = (int)(nx() % 200) - 50, dir = (int)(nx() % 21) - 10, at = (int)(nx() % 40) - 10;
    int pg = mus_pagina(at, faixas, dir);
    int ultima = faixas > 0 ? (faixas - 1) / MUS_POR_PAGINA : 0;
    if (pg < 0 || pg > ultima) { printf("PAGINA fora pg=%d ultima=%d\n", pg, ultima); return 1; }
  }
  printf("fuzz257 OK: %d parseados, %d rejeitados, %lld passos de playlist, 200k paginas\n", parseados, rejeitados, passos);
  return 0;
}
