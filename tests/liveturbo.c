#include "../src/liveturbo.c"
#include <assert.h>
#include <stdio.h>
/* O teste e das regras puras: a rede fica de fora. */
#include "../src/rede.h"
int ajustes_livetv_resolucao(void) { return 0; }
int ajustes_livetv_turbo(void) { return 0; }
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; (void)r; return 0; }
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
int rede_baixar_fluxo(const char *u, int s, const char *const *c, int (*cb)(const char *, size_t, void *), void *x, long long m, int *st, long long *b) {
  (void)u; (void)s; (void)c; (void)cb; (void)x; (void)m; (void)st; (void)b; return 0; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
static void limites_playlist(void) {
  LtSessao s = {0};
  int alvo;
  char lista[8192] = "#EXTM3U\n";
  const char *base = "https://example.invalid/list.m3u8";
  for (int i = 0; i < LT_SEGS; i++)
    snprintf(lista + strlen(lista), sizeof lista - strlen(lista), "#EXTINF:4,\n%d.ts\n", i);
  assert(midia(&s, lista, base, &alvo) > 0);
  assert(s.nSegs == LT_SEGS && s.segs[0]->id == 1);
  strcat(lista, "#EXTINF:4,\nextra.ts\n");
  assert(midia(&s, lista, base, &alvo) == -1);
  assert(s.segs[0]->id == 1);

  // A janela encolhe e mantém os oito primeiros segmentos.
  strcpy(lista, "#EXTM3U\n");
  for (int i = 0; i < 8; i++)
    snprintf(lista + strlen(lista), sizeof lista - strlen(lista),
             "#EXT-X-MAP:URI=\"init%d.mp4\"\n#EXTINF:4,\n%d.ts\n", i, i);
  assert(midia(&s, lista, base, &alvo) == 0);
  assert(temSeg(&s, "https://example.invalid/0.ts") >= 0);
  assert(midia(&s, lista, base, &alvo) == 0);
  assert(s.nChaves == 8 && strstr(s.txt, "/k0-0\""));
  strcat(lista, "#EXT-X-MAP:URI=\"extra.mp4\"\n#EXTINF:4,\nextra.ts\n");
  assert(midia(&s, lista, base, &alvo) == -1);
  assert(!strcmp(s.chaves[0], "https://example.invalid/init0.mp4"));
  while (s.nSegs) segSoltar(s.segs[--s.nSegs]);
  free(s.txt);
}

int main(void) {
  limites_playlist();
  // O limite e da conta: canais dela dividem a chave, outra conta no mesmo servidor nao.
  assert(liveturbo_chave("http://a.b:80/live/u/s/1.m3u8") == liveturbo_chave("http://a.b:80/live/u/s/2.m3u8?x=1"));
  assert(liveturbo_chave("http://a.b:80/u/s/1.m3u8") != liveturbo_chave("http://a.b:80/v/s/1.m3u8"));
  assert(liveturbo_chave("http://a.b/globo/index.m3u8") == liveturbo_chave("http://a.b/sbt/index.m3u8"));
  assert(liveturbo_chave("http://a.b/x.m3u8") != liveturbo_chave("http://c.d/x.m3u8") && !liveturbo_chave(NULL));
  assert(!liveturbo_disponivel());                        // nas TVs, so com o ajuste ligado
  assert(liveturbo_paralelos_regra(3, 5, 90, 0) == 4);    // apertado: soma uma conexao
  assert(liveturbo_paralelos_regra(5, 5, 90, 0) == 5);    // nunca passa do teto
  assert(liveturbo_paralelos_regra(3, 5, 250, 0) == 3);   // com folga, nao pede mais
  assert(liveturbo_paralelos_regra(3, 5, 0, 3) == 2);     // tres recusas: menos uma
  assert(liveturbo_paralelos_regra(1, 5, 0, 9) == 1);     // nunca zero
  assert(liveturbo_esconder_regra(10, 2) == 2);
  assert(liveturbo_esconder_regra(4, 2) == 1);            // o player precisa de 3
  assert(liveturbo_esconder_regra(3, 2) == 0 && liveturbo_esconder_regra(1, 2) == 0);
  puts("liveturbo: ok");
  return 0;
}
