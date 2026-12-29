/* As notas da resposta do MDBList: "popcorn" e o Popcornmeter, e uma fonte
 * ligada em Ajustes com o titulo ja carregado aparece sem nova consulta. */
#include "../src/sdlcompat.h"
#include "../src/extras.h"
#include "../src/ajustes.h"
#include "../src/trakt.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static int ligada[EX_NFONTES];
static int notaTitulo(int f) { return f >= 0 && f < EX_NFONTES && ligada[f]; }
static int fonteLigada(int f) { return f >= 0 && f < EX_NFONTES; }
static int mdbLigado(void) { return 1; }
static int semTrakt(const char **cab, char *chave, size_t n) { (void)cab; (void)chave; (void)n; return 0; }
#define ajustes_nota_titulo notaTitulo
#define ajustes_mdblist_fonte fonteLigada
#define ajustes_mdblist_ligado mdbLigado
#define trakt_cabecalhos_publicos semTrakt
#define NUVIO_TRAILER_TEST 1
#include "../src/extras.c"

static const char *RESPOSTA =
  "{\"title\":\"Teste\",\"ratings\":["
  "{\"source\":\"imdb\",\"value\":8.1,\"score\":81},"
  "{\"source\":\"tomatoes\",\"value\":90,\"score\":90},"
  "{\"source\":\"popcorn\",\"value\":77,\"score\":77},"
  "{\"source\":\"myanimelist\",\"value\":8.5,\"score\":85},"
  "{\"source\":\"desconhecida\",\"value\":50,\"score\":50}]}";
static int consultas;
char *rede_baixar_teste(const char *u, int s) { (void)u; (void)s; return NULL; }
char *rede_baixar_com_teste(const char *u, int s, const char *const *c) { (void)u; (void)s; (void)c; return NULL; }
char *rede_postar_teste(const char *u, int s, const char *const *c, const char *b) {
  (void)u; (void)s; (void)c; (void)b; return NULL;
}
char *rede_baixar_st_teste(const char *u, int s, const char *const *c, int *st) {
  (void)s; (void)c;
  if (!strstr(u, "api.mdblist.com/imdb/")) return NULL;
  consultas++; if (st) *st = 200;
  return strdup(RESPOSTA);
}

static int falhas;
#define CONFERE(x) do { if (!(x)) { printf("FALHA linha %d: %s\n", __LINE__, #x); falhas++; } } while (0)

int main(void) {
  const char *id = "tt0000001";
  ExResumo r;
  int i;
  extras_definir_chave("teste");

  /* Pagina do titulo. */
  snprintf(idPedido, sizeof idPedido, "%s", id);
  definirSessaoDoFio(nv_perfil_sessao_ler());
  ligada[EX_IMDB] = ligada[EX_AUDIENCE] = 1;
  aplicarMdblist(id, RESPOSTA, 0, 0, NULL);
  CONFERE(extras_nota(EX_TOMATOES) > 0);
  CONFERE(extras_nota(EX_AUDIENCE) == nf_cru(EX_AUDIENCE, 77));
  CONFERE(extras_nota(EX_MAL) == 0);           /* desligada: nao aparece */
  ligada[EX_MAL] = 1;
  CONFERE(extras_nota(EX_MAL) == nf_cru(EX_MAL, 85));
  ligada[EX_MAL] = 0;
  CONFERE(extras_nota(EX_MAL) == 0);

  /* Resumo da home, pelo fio de verdade. */
  extras_resumo_pedir(id, 0, 0);
  for (i = 0; i < 300; i++) {
    if (extras_resumo_obter(id, &r) && r.pronto) break;
    usleep(10000);
  }
  CONFERE(r.pronto);
  CONFERE(r.cru[EX_IMDB] > 0);
  CONFERE(r.cru[EX_AUDIENCE] == nf_cru(EX_AUDIENCE, 77));
  CONFERE(r.cru[EX_TOMATOES] == 0 && r.cru[EX_MAL] == 0);
  ligada[EX_TOMATOES] = ligada[EX_MAL] = 1;
  extras_resumo_pedir(id, 0, 0);
  CONFERE(extras_resumo_obter(id, &r));
  CONFERE(r.cru[EX_TOMATOES] == nf_cru(EX_TOMATOES, 90));
  CONFERE(r.cru[EX_MAL] == nf_cru(EX_MAL, 85));
  ligada[EX_TOMATOES] = 0;
  CONFERE(extras_resumo_obter(id, &r) && r.cru[EX_TOMATOES] == 0);
  CONFERE(consultas == 1);                     /* nada disso custou outra consulta */
  if (falhas) return 1;
  puts("PASS: popcorn reconhecido; fonte ligada depois aparece sem nova consulta");
  return 0;
}
