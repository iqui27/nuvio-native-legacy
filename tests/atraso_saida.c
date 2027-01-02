// src/atrasosaida.c: o que vale para cada saída e o que sobrevive no arquivo.
#include "../src/atrasosaida.c"
#include <assert.h>

static char disco[ARQ_BYTES];
static int gravacoes, erroLeitura;

char *dados_ler_bytes_ate(const char *nome, size_t max, size_t *tam, DadosLerEstado *estado) {
  assert(!strcmp(nome, "atraso-saida.txt") && max == ARQ_BYTES && !tam);   // por TV, sem perfil
  *estado = erroLeitura ? DADOS_LER_ERRO : disco[0] ? DADOS_LER_OK : DADOS_LER_AUSENTE;
  return *estado == DADOS_LER_OK ? strdup(disco) : NULL;
}
int dados_gravar(const char *nome, const char *buf) {
  assert(!strcmp(nome, "atraso-saida.txt"));
  snprintf(disco, sizeof disco, "%s", buf);
  gravacoes++;
  return 1;
}
static void reabrir(void) { carregado = 0; memset(guardado, 0, sizeof guardado); }

static void lista_(int a, int b, int rota) {
  int t[2] = { a, b };
  const char *n[2] = { "um", "dois" };
  som_lista_definir(t, n, b ? 2 : 1, rota);
}

int main(void) {
  // Tipos do Android nos três grupos; o incerto fica fora.
  assert(som_grupo_tipo(2) == SOM_TV && som_grupo_tipo(9) == SOM_TV);
  int fone[] = { 3, 4, 8, 22, 26, 27 };
  for (unsigned i = 0; i < sizeof fone / sizeof *fone; i++) assert(som_grupo_tipo(fone[i]) == SOM_FONE);
  assert(som_grupo_tipo(6) == SOM_SOUNDBAR && som_grupo_tipo(10) == SOM_SOUNDBAR && som_grupo_tipo(29) == SOM_SOUNDBAR);
  assert(!som_grupo_tipo(0) && !som_grupo_tipo(11) && !som_grupo_tipo(5) && !som_grupo_tipo(99));

  // Soma e limite.
  assert(som_somar(100, 50) == 150 && som_somar(-100, 50) == -50);
  assert(som_somar(4000, 3000) == 5000 && som_somar(-4000, -3000) == -5000);

  // Sem arquivo: tudo zero; desconhecida nunca grava.
  assert(!som_atraso(SOM_TV) && !som_atraso(SOM_SOUNDBAR));
  som_atraso_definir(SOM_DESCONHECIDA, 200);
  assert(!gravacoes && !som_atraso(SOM_DESCONHECIDA) && !som_atraso(SOM_N));

  // Persistência por grupo e zerar.
  som_atraso_definir(SOM_SOUNDBAR, 100);
  som_atraso_definir(SOM_FONE, 150);
  som_atraso_definir(SOM_TV, 9000);
  reabrir();
  assert(som_atraso(SOM_SOUNDBAR) == 100 && som_atraso(SOM_FONE) == 150 && som_atraso(SOM_TV) == 5000);
  som_atraso_definir(SOM_SOUNDBAR, 0);
  reabrir();
  assert(!som_atraso(SOM_SOUNDBAR) && som_atraso(SOM_FONE) == 150);

  // Corrompido: linhas ruins são ignoradas, as boas valem.
  strcpy(disco, "lixo\n3 70\n3 999999\n9 100\n0 50\n2 100x\n1 -50\n");
  reabrir();
  assert(!som_atraso(SOM_SOUNDBAR) && !som_atraso(SOM_FONE) && som_atraso(SOM_TV) == -50);

  // Erro de leitura: não sobrescrever o que não deu para ler.
  erroLeitura = 1; reabrir(); gravacoes = 0;
  som_atraso_definir(SOM_FONE, 100);
  assert(!gravacoes && som_atraso(SOM_FONE) == 100);

  // Rota: o que o sistema diz vale; sem ele, só quando a lista não deixa dúvida.
  assert(!som_grupo_atual());
  lista_(2, 0, 0);   assert(som_grupo_atual() == SOM_TV);
  lista_(2, 9, 0);   assert(som_grupo_atual() == SOM_TV);   // mesmo grupo
  som_rota_definir(0);
  lista_(2, 10, 0);  assert(!som_grupo_atual());            // TV ou soundbar: não informada
  lista_(2, 10, 10); assert(som_grupo_atual() == SOM_SOUNDBAR);
  lista_(2, 10, 0);  assert(som_grupo_atual() == SOM_SOUNDBAR);   // continua na lista
  unsigned g = som_geracao();
  som_rota_definir(8);
  assert(som_grupo_atual() == SOM_FONE && som_geracao() != g);
  lista_(2, 10, 0);  assert(!som_grupo_atual());            // o fone saiu
  // Entrou aparelho de outro grupo e o sistema não disse a rota: não se sabe.
  som_rota_definir(0);
  lista_(2, 0, 0);   assert(som_grupo_atual() == SOM_TV);
  lista_(2, 8, 0);   assert(!som_grupo_atual());
  lista_(2, 8, 0);   assert(!som_grupo_atual());
  lista_(2, 0, 0);   lista_(2, 9, 0);   assert(som_grupo_atual() == SOM_TV);
  lista_(2, 10, 10);
  int tipo; char nome[96];
  assert(som_lista(1, &tipo, nome, sizeof nome) == 2 && tipo == 10 && !strcmp(nome, "dois"));
  puts("atraso_saida: ok");
  return 0;
}
