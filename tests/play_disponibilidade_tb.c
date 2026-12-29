// Usa o transporte isolado de debrid.c, com respostas específicas por bloco.
#define main main_debrid
#define rede_baixar_st rede_baixar_fixture
#include "debrid.c"
#undef rede_baixar_st
#undef main

static int chamadas;
char *rede_baixar_st(const char *url, int s, const char *const *cab, int *st) {
  const char *h = strstr(url, "torrents/checkcached?format=list&hash=");
  if (!h) return rede_baixar_fixture(url, s, cab, st);
  h = strstr(h, "hash=") + 5;
  assert(strlen(h) == 40); // um só hash, mesmo com 40 linhas repetidas
  chamadas++; *st = 200;
  if (h[0] == 'a') return strdup("{\"success\":true,\"data\":[{\"hash\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"}]}");
  // B recebe o canônico C, que só está no bloco seguinte. Não é um miss.
  if (h[0] == 'b' || h[0] == 'c')
    return strdup("{\"success\":true,\"data\":[{\"hash\":\"cccccccccccccccccccccccccccccccccccccccc\"}]}");
  if (h[0] == 'd') return strdup("{\"success\":true,\"data\":[]}");
  return strdup("{\"success\":true,\"data\":[");
}

int main(void) {
  char hs[81][48] = {{0}};
  signed char res[81];
  DebridContexto c;
  debrid_esquecer();
  debrid_definir_chave("torbox", K_TB);
  debrid_contexto_capturar(&c);
  debrid_contexto_entrar(&c);
  for (int i = 0; i < 80; i++) memset(hs[i], i % 2 ? 'a' : 'A', 40);
  assert(debrid_cache_lote(DEBRID_TB, (const char (*)[48])hs, 80, res, 2500) == 80);
  assert(chamadas == 1);
  for (int i = 0; i < 80; i++) assert(res[i] == 1);
  for (int i = 40; i < 81; i++) memset(hs[i], i == 80 ? 'c' : 'b', 40);
  chamadas = 0;
  assert(debrid_cache_lote(DEBRID_TB, (const char (*)[48])hs, 81, res, 2500) == 81);
  assert(chamadas == 3 && res[80] == 1);
  for (int i = 40; i < 80; i++) assert(res[i] == -1);
  memset(hs[0], 'd', 40);
  assert(debrid_cache_lote(DEBRID_TB, (const char (*)[48])hs, 1, res, 2500) == 1 && res[0] == 0);
  memset(hs[0], 'e', 40);
  assert(debrid_cache_lote(DEBRID_TB, (const char (*)[48])hs, 1, res, 2500) == 0 && res[0] == -1);
  debrid_contexto_sair();
  debrid_esquecer();
  puts("play TorBox: PASS (80 fontes, 1 requisição, aliases separados, resposta truncada desconhecida)");
  return 0;
}
