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
int cat_definir_na_lista_lote(const char *const *ids, int qtd, int naLista, int *primeiros) {
  int achados = 0;
  for (int k = 0; k < qtd; k++) {
    int i = cat_indice_por_imdb(ids[k]);
    if (primeiros) primeiros[k] = i;
    if (i >= 0) { cat_definir_na_lista(i, naLista); achados++; }
  }
  return achados;
}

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

// ------------------------------------------------------------------ R4 ------
// Gestos que Salvos mandaria a conta (salvos_ao_definir).
static int gestosN, gestosRemocoes;
static char gestoUltimoTipo[16], gestoUltimoId[64];
static void aoGesto(const CatItem *ci, int salvo) {
  gestosN++;
  if (!salvo) {
    gestosRemocoes++;
    snprintf(gestoUltimoTipo, sizeof gestoUltimoTipo, "%s", ci->tipo);
    snprintf(gestoUltimoId, sizeof gestoUltimoId, "%s", ci->imdb);
  }
}

static void zerar(void) {
  salvos_esquecer();
  sorg_esquecer();
  salvos_perfil(1);
  sorg_recarregar();
  assert(salvos_n() == 0 && sorg_n_categorias() == 0);
  memset(mockCat, 0, sizeof mockCat);
  mockCatN = 0;
  gestosN = gestosRemocoes = 0;
  gestoUltimoTipo[0] = gestoUltimoId[0] = 0;
}

static void salvarTipo(const char *id, const char *tipo, int cat) {
  CatItem ci;
  memset(&ci, 0, sizeof ci);
  snprintf(ci.imdb, sizeof ci.imdb, "%s", id);
  snprintf(ci.tipo, sizeof ci.tipo, "%s", tipo);
  snprintf(ci.titulo, sizeof ci.titulo, "Salvo %s", tipo);
  assert(salvos_definir(&ci, 1) == 1);
  if (cat > 0) sorg_mover(id, cat);
}

static void esperarOverlay(SenseResposta *r) {
  for (int i = 0; i < 200 && senseacao_overlay_estado(r) != SENSE_EST_PRONTO; i++) usleep(5000);
  assert(senseacao_overlay_estado(r) == SENSE_EST_PRONTO);
}

static int categoriaNova(int anterior) {
  for (int i = 0; i < sorg_n_categorias(); i++)
    if (sorg_categoria_id(i) != anterior) return sorg_categoria_id(i);
  return 0;
}

// Previa com a obra `confirmado`; a copia do indice pode ser trocada por outra
// de mesmo id e `copiaTipo` (NULL = nao troca) antes de confirmar.
static void previaEConfirma(const char *id, const char *confirmado, const char *copiaTipo,
                            SenseResposta *r) {
  const SenseBloco *bl;
  idObra = id;
  memset(mockCat, 0, sizeof mockCat);
  item(0, confirmado, "Obra Confirmada");
  mockCatN = 1;
  assert(senseacao_pedir("Cria uma lista de ficção científica") > 0);
  esperarOverlay(r);
  bl = blocoLista(r);
  assert(bl && bl->nTitulos == 1 && !strcmp(bl->titulos[0].tipo, confirmado));
  if (copiaTipo) item(0, copiaTipo, "Obra Confirmada");
  assert(senseacao_overlay_lista(r->geracao, 1));
  esperarOverlay(r);
}

// P1-1: o item confirmado so entra com a linha ja salva se for a MESMA obra.
static void confirmaTipos(const char *id, const char *salvo, const char *confirmado,
                          const char *copiaTipo, int move) {
  SenseResposta r;
  int anterior, criada, disco = !strncmp(id, "tt", 2);
  zerar();
  salvos_ao_definir(aoGesto);
  idObra = id;
  anterior = sorg_criar_categoria("Anterior");
  salvarTipo(id, salvo, anterior);
  gestosN = 0;
  previaEConfirma(id, confirmado, copiaTipo, &r);
  criada = categoriaNova(anterior);
  assert(criada > 0);
  assert(salvos_n() == 1 && !strcmp(salvos_item(0)->tipo, salvo));
  if (move) {
    assert(sorg_categoria_de(id) == criada);
    assert(strstr(blocoLista(&r)->acaoResumo, "1 títulos"));
  } else {
    assert(sorg_categoria_de(id) == anterior);
    assert(!strstr(blocoLista(&r)->acaoResumo, "1 títulos"));
    assert(gestosN == 0);
  }
  if (disco) {
    salvos_perfil(2);
    salvos_perfil(1);
    sorg_recarregar();
    assert(salvos_n() == 1 && !strcmp(salvos_item(0)->tipo, salvo));
    assert(sorg_categoria_de(id) == (move ? criada : anterior));
  }
  assert(senseacao_desfazer() == 1);
  assert(salvos_n() == 1 && !strcmp(salvos_item(0)->tipo, salvo));
  assert(sorg_categoria_de(id) == anterior);
  assert(gestosRemocoes == 0);
  printf("  %s: salvo %s x confirmado %s%s%s: %s\n", id, salvo, confirmado,
         copiaTipo ? " copia " : "", copiaTipo ? (copiaTipo[0] ? copiaTipo : "(vazio)") : "",
         move ? "move e desfaz" : "preserva");
}

static void confirmaTodas(const char *id) {
  confirmaTipos(id, "movie", "series", "", 0);
  confirmaTipos(id, "series", "movie", "", 0);
  confirmaTipos(id, "movie", "series", NULL, 0);
  confirmaTipos(id, "movie", "anime", NULL, 0);
  confirmaTipos(id, "anime", "movie", NULL, 0);
  confirmaTipos(id, "anime", "series", NULL, 0);
  confirmaTipos(id, "movie", "anime", "", 0);
  confirmaTipos(id, "anime", "movie", "", 0);
  confirmaTipos(id, "anime", "anime", NULL, 1);
  confirmaTipos(id, "movie", "movie", NULL, 1);
  confirmaTipos(id, "show", "series", NULL, 1);
  confirmaTipos(id, "series", "show", NULL, 1);
}

// P1-2: o Desfazer so mexe na linha que ainda e a alteracao do Sense.
static void desfazSubstituido(const char *id, const char *primeiro, const char *depois,
                              int relerDisco) {
  SenseResposta r;
  int outra, criada;
  zerar();
  salvos_ao_definir(aoGesto);
  idObra = id;
  previaEConfirma(id, primeiro, NULL, &r);
  criada = categoriaNova(0);
  assert(criada > 0 && r.undoDisponivel);
  assert(salvos_n() == 1 && !strcmp(salvos_item(0)->tipo, primeiro));
  assert(sorg_categoria_de(id) == criada);
  salvos_remover_remoto(id);
  assert(salvos_n() == 0);
  salvarTipo(id, depois, 0);
  outra = sorg_criar_categoria("Outra");
  assert(outra > 0 && outra != criada);
  sorg_mover(id, outra);
  if (relerDisco) {
    salvos_perfil(2);
    salvos_perfil(1);
    sorg_recarregar();
  }
  gestosN = gestosRemocoes = 0;
  assert(senseacao_desfazer() == 1);
  assert(salvos_n() == 1 && !strcmp(salvos_item(0)->tipo, depois));
  assert(sorg_categoria_de(id) == outra);
  assert(gestosRemocoes == 0);
  printf("  %s: %s -> %s em Outra%s: Desfazer preserva a substituta\n", id, primeiro, depois,
         relerDisco ? " (relido)" : "");
}

static void desfazLegitimo(const char *id, const char *tipo, int jaSalvo) {
  SenseResposta r;
  int anterior = 0, criada;
  zerar();
  salvos_ao_definir(aoGesto);
  idObra = id;
  if (jaSalvo) {
    anterior = sorg_criar_categoria("Anterior");
    salvarTipo(id, tipo, anterior);
  }
  previaEConfirma(id, tipo, NULL, &r);
  criada = categoriaNova(anterior);
  assert(r.undoDisponivel && sorg_categoria_de(id) == criada && salvos_n() == 1);
  gestosN = gestosRemocoes = 0;
  assert(senseacao_desfazer() == 1);
  if (jaSalvo) {
    assert(salvos_n() == 1 && sorg_categoria_de(id) == anterior && gestosRemocoes == 0);
  } else {
    assert(salvos_n() == 0 && sorg_categoria_de(id) == 0);
    assert(gestosRemocoes == 1 && !strcmp(gestoUltimoTipo, tipo) && !strcmp(gestoUltimoId, id));
  }
  printf("  %s: Desfazer legitimo de %s (%s)\n", id, tipo, jaSalvo ? "ja salvo" : "novo");
}

static void desfazEditado(const char *id) {
  SenseResposta r;
  int outra;
  zerar();
  idObra = id;
  previaEConfirma(id, "movie", NULL, &r);
  outra = sorg_criar_categoria("Outra");
  sorg_mover(id, outra);
  assert(senseacao_desfazer() == 1);
  assert(salvos_n() == 1 && sorg_categoria_de(id) == outra);
  printf("  %s: edicao posterior para Outra e preservada\n", id);
}

static void r4(const char *id) {
  const char *fase = getenv("SENSE_R4_FASE");
  if (!fase || !strcmp(fase, "conf")) confirmaTodas(id);
  if (fase && !strcmp(fase, "conf")) return;
  desfazSubstituido(id, "movie", "series", 0);
  desfazSubstituido(id, "series", "movie", 0);
  desfazSubstituido(id, "movie", "anime", 0);
  if (!strncmp(id, "tt", 2)) {
    desfazSubstituido(id, "movie", "series", 1);
    desfazSubstituido(id, "series", "movie", 1);
  }
  desfazLegitimo(id, "movie", 0);
  desfazLegitimo(id, "series", 0);
  desfazLegitimo(id, "movie", 1);
  desfazEditado(id);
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
  r4("tmdb:4321");
  r4("tt0004321");
  senseacao_encerrar();
#ifdef SENSE_ACAO_SEM_COPIAR_POR_ID
  puts("sense_acao_salvos: fallback sem cat_copiar_por_id ok");
#else
  puts("sense_acao_salvos: cat_copiar_por_id ok");
#endif
  return 0;
}
