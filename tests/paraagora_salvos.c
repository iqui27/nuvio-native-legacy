// Seus salvos do Para agora: a ficha salva filme E serie, entao os dois entram
// na aba e na contagem "Salvos · N". paraagora.c de producao; so o catalogo e o
// destino dos salvos sao dubles (gc-sections descarta o desenho).
//
//   bash tests/paraagora_salvos.sh
#include "../src/paraagora.c"
#include <assert.h>

static CatItem itens[5];
int cat_n(void) { return 5; }
const CatItem *cat_item(int i) { return i >= 0 && i < 5 ? &itens[i] : NULL; }
int ajustes_fonte_biblioteca(void) { return 0; }

static void por(int i, const char *id, const char *tipo, int salvo) {
  snprintf(itens[i].imdb, sizeof itens[i].imdb, "%s", id);
  snprintf(itens[i].tipo, sizeof itens[i].tipo, "%s", tipo);
  snprintf(itens[i].poster, sizeof itens[i].poster, "https://fixture.example/%s.jpg", id);
  itens[i].naLista = salvo;
  itens[i].listaFontes = salvo ? 1u : 0u;
}

int main(void) {
  PaNivel s;
  por(0, "tt0000001", "movie", 1);
  por(1, "tt0000002", "series", 1);
  por(2, "tt0000003", "series", 0);
  por(3, "tt0000002", "series", 1);   // a mesma serie em outro catalogo
  por(4, "cs:canal", "channel", 1);
  salvosLer();
  assert(ehSalvo(&itens[1]) && !ehSalvo(&itens[2]));
  assert(nSalvos == 2);
  assert(montarSalvos(&s) == 2);
  assert(!strcmp(s.ids[0], "tt0000001") && !strcmp(s.ids[1], "tt0000002"));

  itens[0].naLista = 0;               // so a serie salva: a aba nao fica vazia
  salvosLer();
  assert(nSalvos == 1 && montarSalvos(&s) == 1 && !strcmp(s.ids[0], "tt0000002"));
  puts("paraagora_salvos: ok");
  return 0;
}
