// Salvos do Explorar da TV: filme e serie, do mais recente ao mais antigo, com o
// que veio da conta (sem data) no fim. paraagora.c de producao; so o catalogo e
// a lista local sao dubles (gc-sections descarta o desenho).
//
//   bash tests/paraagora_salvos.sh
#include "../src/paraagora.c"
#include <assert.h>

static CatItem itens[5];
static SalvoItem locais[2];
int cat_n(void) { return 5; }
unsigned cat_revisao(void) { return 1; }
const CatItem *cat_item(int i) { return i >= 0 && i < 5 ? &itens[i] : NULL; }
int ajustes_fonte_biblioteca(void) { return 0; }
int farolacha_minutos_meta(const char *m) { (void)m; return 90; }
int mapa_ano_meta(const char *m) { (void)m; return 0; }
int mapa_obra_do_catalogo(int i, MapaObra *o) { (void)i; (void)o; return 0; }
int salvos_mesmo_titulo(const char *a, const char *b) { return !strncmp(a, b, 9); }
const SalvoItem *salvos_item(int i) { return i >= 0 && i < 2 ? &locais[i] : NULL; }
int salvos_uniao(SalvosEntrada *e, int cap) {
  (void)cap;
  e[0] = (SalvosEntrada){ -1, 0 };    // da conta: sem data
  e[1] = (SalvosEntrada){ 0, 1 };     // a serie, salva antes
  e[2] = (SalvosEntrada){ 1, -1 };    // fora do catalogo, salvo por ultimo
  return 3;
}

static void por(int i, const char *id, const char *tipo, int salvo) {
  snprintf(itens[i].imdb, sizeof itens[i].imdb, "%s", id);
  snprintf(itens[i].tipo, sizeof itens[i].tipo, "%s", tipo);
  snprintf(itens[i].titulo, sizeof itens[i].titulo, "Titulo %d", i);
  itens[i].naLista = salvo;
  itens[i].listaFontes = salvo ? 1u : 0u;
}

int main(void) {
  por(0, "tt0000001", "movie", 1);
  por(1, "tt0000002:1:2", "series", 1);
  por(2, "tt0000003", "series", 0);
  por(3, "tt0000002", "series", 1);   // a mesma serie em outro catalogo
  por(4, "cs:canal", "channel", 1);
  snprintf(locais[0].id, sizeof locais[0].id, "tt0000002"); locais[0].quandoS = 100;
  snprintf(locais[1].id, sizeof locais[1].id, "tt0000009"); locais[1].quandoS = 200;
  snprintf(locais[1].titulo, sizeof locais[1].titulo, "Fora do catalogo");
  salvosLer();
  assert(ehSalvo("tt0000002") && ehSalvo("tt0000001") && !ehSalvo("tt0000003"));
  montarSalvos();
  assert(nGrade == 3);
  assert(!strcmp(grade[0].o.imdb, "tt0000009") && grade[0].o.catIndice < 0);
  assert(!strcmp(grade[1].o.imdb, "tt0000002") && !strcmp(grade[1].o.tipo, "series"));   // sem o episodio de Continuar
  assert(!strcmp(grade[2].o.imdb, "tt0000001"));
  puts("paraagora_salvos: ok");
  return 0;
}
