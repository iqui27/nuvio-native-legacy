// O cartaz que vira (Mural) age no titulo que mostra, mesmo que a lista mude
// com o card aberto. Sem janela, GL nem rede.
#define desc_vertudo_n teste_n
#define desc_vertudo_item teste_item
#define desc_vertudo_revisao teste_revisao
#define desc_vertudo_fim teste_fim
#define cat_indice_por_imdb teste_cat_indice
#define cat_acrescentar teste_cat_acrescentar
#define cat_definir_na_lista_imdb teste_cat_na_lista
#define salvos_definir teste_salvos_definir
#define salvos_tem teste_salvos_tem
#include "../src/vertudo.c"

static int nomes[40], quantos;
static unsigned revisaoTeste = 1;
static char agiu[64], salvou[64];

int teste_n(void) { return quantos; }
unsigned teste_revisao(void) { return revisaoTeste; }
int teste_fim(void) { return 1; }
int teste_item(int i, CatItem *it) {
  if (i < 0 || i >= quantos) return 0;
  if (!it) return 1;
  memset(it, 0, sizeof *it);
  snprintf(it->imdb, sizeof it->imdb, "tt%07d", nomes[i]);
  snprintf(it->tipo, sizeof it->tipo, "movie");
  snprintf(it->meta, sizeof it->meta, "2020");
  return 1;
}
int teste_cat_indice(const char *id) { snprintf(agiu, sizeof agiu, "%s", id); return 7; }
int teste_cat_acrescentar(const CatItem *it) { snprintf(agiu, sizeof agiu, "%s", it->imdb); return 7; }
int teste_cat_na_lista(const char *id, int v) { (void)id; (void)v; return 1; }
int teste_salvos_tem(const char *id) { (void)id; return 0; }
int teste_salvos_definir(const CatItem *it, int v) { (void)v; snprintf(salvou, sizeof salvou, "%s", it->imdb); return 1; }

static int falhas;
#define CONFERE(c) do { if (!(c)) { fprintf(stderr, "linha %d: %s\n", __LINE__, #c); falhas++; } } while (0)

static void lista(int n, int fora) {   // 1..n, sem o titulo `fora`
  quantos = 0;
  for (int k = 1; k <= n; k++) if (k != fora) nomes[quantos++] = k;
  revisaoTeste++;
}
static void apertar(int acao) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN;
  agiu[0] = salvou[0] = 0;
  pedReproduzir = pedAbrir = pedTrailer = -1;
  panAcao = acao;
  cpEvento(&e, atualizarGrade());
}
static void virar(int i) {
  cpV.on = 0;
  atualizarGrade();
  foco = i; lembrarFoco();
  cpVirar();
}
static void confereAcoes(const char *id) {
  apertar(CP_PLAY);     CONFERE(pedReproduzir == 7 && !strcmp(agiu, id));
  apertar(CP_TRAILER);  CONFERE(pedTrailer == 7 && !strcmp(agiu, id));
  apertar(CP_DETALHES); CONFERE(pedAbrir == 7 && !strcmp(agiu, id));
  apertar(CP_SALVAR);   CONFERE(!strcmp(salvou, id));
}

int main(void) {
  static ColFolder pasta;
  collection = &pasta;
  aberta = 1; lay = VT_LAY_MURAL;

  lista(20, 0); virar(4);
  CONFERE(cpV.on && !strcmp(cpV.item.imdb, "tt0000005"));
  confereAcoes("tt0000005");

  // O filme foi visto e saiu da lista: o card continua nele.
  lista(20, 5);
  confereAcoes("tt0000005");
  CONFERE(cpV.i < cpNv(nItens()));

  // Ele volta, uma vaga antes: a peca e o foco vao atras do titulo.
  lista(20, 2);
  atualizarGrade();
  CONFERE(cpV.i == 3 && foco == 3 && cpV.n == 19);
  confereAcoes("tt0000005");

  // Idem com o primeiro da lista, que atualizarGrade nao segue sozinha.
  lista(20, 1); virar(0);
  lista(20, 0);
  atualizarGrade();
  CONFERE(cpV.i == 1 && foco == 1);
  confereAcoes("tt0000002");

  // O ultimo sai: a vaga de volta continua dentro da montagem.
  lista(16, 0); virar(15);
  lista(15, 0);
  atualizarGrade();
  CONFERE(cpV.i < cpNv(nItens()));
  confereAcoes("tt0000016");

  // Com o card ja voltando a pessoa move o foco: a lista nova nao o puxa.
  lista(20, 0); virar(4); cpDesvirar();
  foco = 9; lembrarFoco();
  lista(20, 2);
  atualizarGrade();
  CONFERE(cpV.i == 3 && foco == 8);

  if (falhas) return 1;
  puts("colecao virada: ok");
  return 0;
}
