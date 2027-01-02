#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/psparede.c"

static int snapshotConfirmado;
static int leituras, gravacoes;
static char disco[4096] = "1\tfixture://cartaz-privado\n";
static ContaPerfil perfil = {.indice = 1};
static CatItem item;

char *dados_ler(const char *nome) {
  size_t n;
  char *copia;
  assert(!strcmp(nome, "perfilparede.txt"));
  leituras++;
  n = strlen(disco) + 1;
  copia = malloc(n);
  assert(copia);
  memcpy(copia, disco, n);
  return copia;
}
int dados_gravar(const char *nome, const char *conteudo) {
  assert(!strcmp(nome, "perfilparede.txt"));
  gravacoes++;
  snprintf(disco, sizeof disco, "%s", conteudo);
  return 1;
}
int dados_apagar(const char *nome) {
  assert(!strcmp(nome, "perfilparede.txt"));
  disco[0] = 0;
  return 1;
}
int perfis_pin_snapshot_confirmado(void) { return snapshotConfirmado; }
int perfis_acesso_protegido(const ContaPerfil *p) {
  return !p || !snapshotConfirmado || p->temPin;
}
int perfis_n(void) { return 1; }
const ContaPerfil *perfis_item(int i) { return i == 0 ? &perfil : NULL; }
const ContaPerfil *perfis_item_ativo(void) { return &perfil; }
int perfis_ativo(void) { return 1; }
int cat_n(void) { return 1; }
const CatItem *cat_item(int i) { return i == 0 ? &item : NULL; }
int cat_copiar_por_id(const char *id, const char *tipo, CatItem *saida) {
  (void)id; (void)tipo; (void)saida;
  return 0;
}
int prog_ler(ProgRegistro *saida, int max) {
  (void)saida; (void)max;
  return 0;
}

int main(void) {
  snprintf(item.poster, sizeof item.poster, "fixture://cartaz-atualizado");

  psparede_registrar();
  assert(psparede_n(1) == 0 && psparede_url(1, 0) == NULL);
  assert(leituras == 0 && gravacoes == 0);
  assert(strstr(disco, "fixture://cartaz-privado"));

  snapshotConfirmado = 1;
  psparede_registrar();
  assert(leituras == 1 && gravacoes == 1);
  assert(psparede_n(1) == 1);
  assert(!strcmp(psparede_url(1, 0), "fixture://cartaz-atualizado"));

  snapshotConfirmado = 0;
  assert(psparede_n(1) == 0 && psparede_url(1, 0) == NULL);
  snapshotConfirmado = 1;

  perfil.temPin = 1;
  psparede_registrar();
  assert(psparede_n(1) == 0 && !disco[0]);
  assert(gravacoes == 2);
  puts("psparede: estado desconhecido preserva e oculta; snapshot confirmado atualiza com acesso permitido");
  return 0;
}
