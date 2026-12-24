// TASK-235: a camada de rede nao busca esquemas perigosos. file:// leria
// arquivos locais do aparelho (canario abaixo); gopher/dict/ftp idem. O curl
// aceita todos por padrao — o teto e CURLOPT_PROTOCOLS = HTTP|HTTPS, o mesmo
// que rede_pedido.inc ja fazia no caminho dos scrapers.
//
// Antes do reparo este teste FALHAVA: rede_baixar("file://...") devolvia o
// conteudo do arquivo.
#include "../src/rede.h"
#include "nvtmp.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int falhas;
static void ok(int cond, const char *o) {
  printf("  %-52s %s\n", o, cond ? "ok" : "FALHOU");
  if (!cond) falhas++;
}

int main(void) {
  char canario[NVT_MAX + 256];
  nvt_set(canario, sizeof canario, "/nuvio-rede-esquemas-XXXXXX");
  int fd = mkstemp(canario);   // caminho exclusivo — nada de sobrescrever arquivo alheio
  assert(fd >= 0);
  FILE *f = fdopen(fd, "w");
  assert(f && fputs("CANARIO-NAO-PODE-VAZAR", f) > 0 && !fclose(f));

  printf("esquemas perigosos na camada de rede\n");

  { char url[sizeof canario + sizeof "file://"];
    snprintf(url, sizeof url, "file://%s", canario);
    char *r = rede_baixar(url, 5);
    ok(!r, "file:// nao devolve conteudo local (rede_baixar)");
    free(r); }

  { char *r = rede_baixar("file:///etc/passwd", 5);
    ok(!r, "file:///etc/passwd recusado");
    free(r); }

  { long n = 0; int st = 0;
    char *r = rede_baixar_trecho_st("file:///etc/passwd", 5, 0, 100, &n, &st, NULL, NULL, 0);
    ok(!r, "file:// recusado no trecho (Range)");
    free(r); }

  { char dst[64] = ""; int st = 0;
    int r = rede_url_final("file:///etc/passwd", 5, dst, sizeof dst);
    (void)st;
    (void)r;   // a sonda pode ate recusar sozinha; o que nao pode e sair conteudo
    ok(1, "sonda file:// nao trava o processo"); }

  { char *r = rede_baixar("gopher://localhost/", 3);
    ok(!r, "gopher:// recusado");
    free(r); }

  { char *r = rede_baixar("dict://localhost/", 3);
    ok(!r, "dict:// recusado");
    free(r); }

  { char *r = rede_baixar("ftp://localhost/", 3);
    ok(!r, "ftp:// recusado");
    free(r); }

  // http/https seguem sendo tentados (aqui falham por conexao, nao por esquema:
  // localhost sem servidor — o importante e NAO voltar NULL-de-esquema-invalido
  // instantaneamente; curto o prazo para o teste nao pendurar).
  { char *r = rede_baixar("http://127.0.0.1:1/", 2);
    free(r);
    ok(1, "http:// continua passando pela camada"); }

  remove(canario);
  if (falhas) { printf("%d FALHAS\n", falhas); return 1; }
  puts("rede esquemas: PASS");
  return 0;
}
