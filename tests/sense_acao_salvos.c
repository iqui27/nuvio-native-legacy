// r4905933702 (R3): Salvos guarda uma linha por id base. Com o FILME tmdb:4321
// salvo em "Anterior", confirmar a SERIE tmdb:4321 numa lista nova nao pode
// mover, contar nem registrar desfazer do filme. Usa src/salvos.c e
// src/salvosorg.c reais, gravando em arquivos de verdade e relendo do disco.
// SENSE_ACAO_SEM_COPIAR_POR_ID cobre o fallback sem cat_copiar_por_id.
#define SENSE_ACAO_SALVOS_REAIS
#define SENSE_ACAO_SEM_MAIN
#include "sense_acao.c"

#include "../src/salvos.h"
#include "../src/salvosorg.h"

static char dadosDir[512];

static void caminhoDados(char *out, size_t tam, const char *nome) {
  snprintf(out, tam, "%s/%s", dadosDir, nome);
}
int dados_gravar(const char *nome, const char *conteudo) {
  char p[640];
  FILE *f;
  caminhoDados(p, sizeof p, nome);
  f = fopen(p, "wb");
  if (!f) return 0;
  fputs(conteudo ? conteudo : "", f);
  return fclose(f) == 0;
}
char *dados_ler(const char *nome) {
  char p[640], *b;
  long n;
  FILE *f;
  caminhoDados(p, sizeof p, nome);
  f = fopen(p, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  n = ftell(f);
  fseek(f, 0, SEEK_SET);
  b = (char *)malloc((size_t)n + 1u);
  if (b && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); b = NULL; }
  if (b) b[n] = 0;
  fclose(f);
  return b;
}
int dados_apagar(const char *nome) {
  char p[640];
  caminhoDados(p, sizeof p, nome);
  return remove(p) == 0;
}
int ajustes_fonte_biblioteca(void) { return 0; }
void cat_definir_na_lista(int i, int naLista) { (void)i; (void)naLista; }

static const char *idObra = "tmdb:4321";

static void item(int i, const char *tipo, const char *titulo) {
  memset(&mockCat[i], 0, sizeof mockCat[i]);
  snprintf(mockCat[i].imdb, sizeof mockCat[i].imdb, "%s", idObra);
  snprintf(mockCat[i].tipo, sizeof mockCat[i].tipo, "%s", tipo);
  snprintf(mockCat[i].titulo, sizeof mockCat[i].titulo, "%s", titulo);
  snprintf(mockCat[i].genero, sizeof mockCat[i].genero, "Ficção científica · Drama");
  snprintf(mockCat[i].meta, sizeof mockCat[i].meta, "2020 · 110 min");
  mockCat[i].nota = 80;
}

static const SenseBloco *blocoLista(SenseResposta *r) {
  for (int b = 0; b < r->nBlocos; b++)
    if (r->blocos[b].tipo == SENSE_B_ACAO && r->blocos[b].acaoTipo == SENSE_AC_CRIAR_LISTA)
      return &r->blocos[b];
  return NULL;
}

// Macro: a linha do assert aponta o passo que falhou.
#define conferirFilmeEmAnterior(anterior) do { \
    const SalvoItem *s_ = salvos_item(0); \
    assert(salvos_n() == 1); \
    assert(s_ && !strcmp(s_->id, idObra) && !strcmp(s_->tipo, "movie")); \
    assert(sorg_categoria_de(idObra) == (anterior)); \
  } while (0)

// Salvos so persiste id IMDb ("tt..."): "tmdb:4321" fica na memoria e o
// "tt0004321" passa tambem pela releitura do disco.
static void cenario(const char *id) {
  SenseResposta r;
  const SenseBloco *bl;
  CatItem filme;
  int anterior, criada = 0, disco = !strncmp(id, "tt", 2);

  idObra = id;
  salvos_esquecer();
  sorg_esquecer();
  salvos_perfil(1);
  sorg_recarregar();
  assert(salvos_n() == 0 && sorg_n_categorias() == 0);

  // Filme salvo em "Anterior".
  memset(mockCat, 0, sizeof mockCat);
  item(0, "movie", "Obra Filme");
  mockCatN = 1;
  filme = mockCat[0];
  assert(salvos_definir(&filme, 1) == 1);
  anterior = sorg_criar_categoria("Anterior");
  assert(anterior > 0);
  sorg_mover(id, anterior);
  conferirFilmeEmAnterior(anterior);

  // Previa: o catalogo so tem a SERIE de mesmo id.
  memset(mockCat, 0, sizeof mockCat);
  item(0, "series", "Obra Serie");
  mockCatN = 1;
  assert(senseacao_pedir("Cria uma lista de ficção científica") > 0);
  for (int i = 0; i < 200 && senseacao_overlay_estado(&r) != SENSE_EST_PRONTO; i++) usleep(5000);
  assert(senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  bl = blocoLista(&r);
  assert(bl && bl->nTitulos == 1 && !bl->acaoExecutada);
  assert(!strcmp(bl->titulos[0].imdb, id) && !strcmp(bl->titulos[0].tipo, "series"));

  // Catalogo republicado: o filme antes da serie. Criar confirma a serie.
  item(0, "movie", "Obra Filme");
  item(1, "series", "Obra Serie");
  mockCatN = 2;
  assert(senseacao_overlay_lista(r.geracao, 1));
  for (int i = 0; i < sorg_n_categorias(); i++)
    if (sorg_categoria_id(i) != anterior) criada = sorg_categoria_id(i);
  assert(criada > 0);
  conferirFilmeEmAnterior(anterior);
  assert(senseacao_overlay_estado(&r) == SENSE_EST_PRONTO);
  bl = blocoLista(&r);
  assert(bl && bl->acaoExecutada);
  assert(!strstr(bl->acaoResumo, "1 títulos") && strstr(bl->acaoResumo, "criada em Salvos"));

  // Relido do disco: o filme segue em "Anterior" e so ele esta salvo.
  if (disco) {
    salvos_perfil(2);
    salvos_perfil(1);
    sorg_recarregar();
    conferirFilmeEmAnterior(anterior);
  }

  // Desfazer apaga so a lista criada; o filme nao estava no desfazer.
  assert(senseacao_desfazer() == 1);
  if (disco) {
    salvos_perfil(2);
    salvos_perfil(1);
    sorg_recarregar();
  }
  conferirFilmeEmAnterior(anterior);
  assert(sorg_categoria_indice(criada) < 0);
  printf("  %s: serie de mesmo id nao move, nao conta nem desfaz o filme%s: ok\n",
         id, disco ? " (relido do disco)" : "");
}

int main(void) {
  const char *base = getenv("SENSE_SALVOS_DIR");
  assert(base && base[0]);
  snprintf(dadosDir, sizeof dadosDir, "%s", base);
  senseacao_teste_relogio(relogioTeste);
  senseacao_iniciar();
  mockConsent = FAROL_CONSENT_SO_TV;
  mockOffline = 1;
  cenario("tmdb:4321");
  cenario("tt0004321");
  senseacao_encerrar();
#ifdef SENSE_ACAO_SEM_COPIAR_POR_ID
  puts("sense_acao_salvos: fallback sem cat_copiar_por_id ok");
#else
  puts("sense_acao_salvos: cat_copiar_por_id ok");
#endif
  return 0;
}
