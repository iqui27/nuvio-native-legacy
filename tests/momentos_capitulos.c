// Nomes de capítulos retidos durante o desenho de Cenas e O que eu perdi.
// A leitura do Matroska é a fronteira simulada. Ordem, seleção e texto são reais.
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "mkv.h"

static int disponivel, canal, chamadas, ligados = 1, duracaoReal = 1;
static float duracaoSeg = 480;
static MkvCap lista[MKV_MAX_CAPS];
static int capitulosLigadosAqui(void) { return ligados; }
static int ehCanal(void) { return canal; }
static const char *i18n(const char *s) { return s; }
static int capmkv_lista(MkvCap *out, int n) {
  ++chamadas;
  if (n > disponivel) n = disponivel;
  memcpy(out, lista, sizeof *out * n);
  return n;
}

#include "capitulos_reais.inc"

int main(void) {
  MtvCapitulos folha;
  char rotulo[64], tempo[96];
  lista[0] = (MkvCap){ 200, "Créditos" };
  lista[1] = (MkvCap){ 100, "" };
  lista[2] = (MkvCap){ 10, "A manhã" };
  lista[3] = (MkvCap){ 100, "Duplicado" };
  lista[4] = (MkvCap){ 800, "Após o fim" };
  disponivel = 5;
  folha.n = -1;
  assert(chamadas == 0);
  assert(!*mtvCapitulo(&folha, 9, rotulo, sizeof rotulo));
  const char *primeiro = mtvCapitulo(&folha, 10, rotulo, sizeof rotulo);
  assert(!strcmp(primeiro, "A manhã"));
  for (int i = 0; i < 24; ++i) {
    const char *s = mtvCapitulo(&folha, 100, rotulo, sizeof rotulo);
    assert(!strcmp(s, "Capítulo 2"));
    assert(!strcmp(mtvCapitulo(&folha, 200, rotulo, sizeof rotulo), "Créditos"));
  }
  assert(chamadas == 1 && folha.n == 3);
  assert(!strcmp(primeiro, "A manhã"));

  // Uma mudança no arquivo só vale para a próxima chamada de desenho.
  memset(lista[2].nome, 'a', 59);
  memcpy(lista[2].nome + 59, "雪z", 5);
  assert(!strcmp(mtvCapitulo(&folha, 10, rotulo, sizeof rotulo), "A manhã"));
  folha.n = -1;
  const char *novo = mtvCapitulo(&folha, 10, rotulo, sizeof rotulo);
  assert(strlen(novo) == 63 && !strcmp(novo, lista[2].nome));
  assert(chamadas == 2);
  mtvTempoCapitulo(tempo, sizeof tempo, "1:02:03", novo);
  assert(!strcmp(tempo + strlen("1:02:03 · "), novo));
  mtvTempoCapitulo(tempo, sizeof tempo, "1:02:03", "");
  assert(!strcmp(tempo, "1:02:03"));

  // Sem capítulos, canal ao vivo e recurso desligado conservam a linha vazia.
  for (int i = 0; i < 4; ++i) {
    disponivel = i < 2 ? i : 5;
    canal = i == 2;
    ligados = i != 3;
    folha.n = -1;
    for (int j = 0; j < 12; ++j)
      assert(!*mtvCapitulo(&folha, 100, rotulo, sizeof rotulo));
  }
  assert(chamadas == 4);
  puts("PASS momentos_capitulos");
  return 0;
}
