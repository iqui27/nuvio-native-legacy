// Neste episodio: interpreta guest_stars do TMDB e o estado sem chave/rede.
#include "../src/neste.h"
#include <stdio.h>
#include <string.h>

#include <unistd.h>

static const char *chave = "";
static int pedidos;
char *rede_baixar(const char *u, int s) {
  (void)s;
  pedidos++;
  if (strstr(u, "/find/tt1234567?")) return strdup("{\"tv_results\":[{\"id\":42}]}");
  if (strstr(u, "/tv/42/season/1/episode/2/credits?") && strstr(u, "&language=en-US"))
    return strdup("{\"guest_stars\":[],\"cast\":[{\"name\":\"Zoe\"}]}");
  if (strstr(u, "/tv/42/season/0/episode/3/credits?"))
    return strdup("{\"guest_stars\":[],\"cast\":[]}");
  return NULL;
}
const char *desc_chave_tmdb(void) { return chave; }
const char *desc_tmdb_idioma(void) { return "en-US"; }
static int falhas;
#define CK(c) do { if (!(c)) { printf("FAIL %s\n", #c); falhas++; } } while (0)

static NesteEstado consultar(const char *id, int t, int e, NesteElenco *el) {
  neste_pedir(id, t, e);
  for (int i = 0; i < 1000; i++) {
    NesteEstado st = neste_estado(id, t, e, el);
    if (st != NESTE_CARREGANDO) return st;
    usleep(1000);
  }
  return NESTE_CARREGANDO;
}

int main(void) {
  NesteElenco el;
  const char *ok = "{\"cast\":[],\"guest_stars\":[{\"name\":\"Ana Souza\",\"character\":\"Dr. Lima\",\"order\":0},"
    "{\"name\":\"Bob Roe\",\"character\":\"\"},{\"character\":\"x\"}]}";
  CK(neste_interpretar(ok, &el) == 2);
  CK(!strcmp(el.p[0].nome, "Ana Souza") && !strcmp(el.p[0].personagem, "Dr. Lima"));
  CK(!strcmp(el.p[1].nome, "Bob Roe") && !el.p[1].personagem[0]);
  CK(el.nf == 0);
  CK(neste_interpretar("{\"cast\":[{\"name\":\"Zoe\",\"character\":\"Rita\",\"profile_path\":\"/z.jpg\"}],\"guest_stars\":[]}", &el) == 0);
  CK(el.nf == 1 && !strcmp(el.f[0].foto, "https://image.tmdb.org/t/p/w185/z.jpg"));
  CK(neste_interpretar("{\"guest_stars\":[]}", &el) == 0);
  CK(neste_interpretar("lixo", &el) == 0);
  CK(neste_interpretar(NULL, &el) == 0);
  CK(neste_estado("tt1", 1, 1, &el) == NESTE_NADA);
  neste_pedir("bad", 1, 1);
  CK(neste_estado("bad", 1, 1, &el) == NESTE_NADA);
  CK(consultar("tt1", 1, 1, &el) == NESTE_ERRO && pedidos == 0);
  chave = "fixture";
  CK(consultar("tt1234567:1:2", 1, 2, &el) == NESTE_PRONTO);
  CK(el.nf == 1 && !strcmp(el.f[0].nome, "Zoe"));
  CK(consultar("tt1234567", 1, 2, &el) == NESTE_PRONTO && pedidos == 2);
  CK(consultar("tmdb:t42", 1, 2, &el) == NESTE_PRONTO && pedidos == 3);
  CK(consultar("tmdb:t42:0:3", 0, 3, &el) == NESTE_VAZIO && pedidos == 4);
  CK(consultar("tmdb:m42", 1, 2, &el) == NESTE_NADA);
  CK(consultar("tmdb:t42x", 1, 2, &el) == NESTE_NADA);
  CK(consultar("tt1234567", 1, 4, &el) == NESTE_ERRO);
  CK(consultar("tt1234567", 1, 4, &el) == NESTE_ERRO && pedidos == 6);
  if (falhas) return 1;
  printf("neste ok\n");
  return 0;
}
