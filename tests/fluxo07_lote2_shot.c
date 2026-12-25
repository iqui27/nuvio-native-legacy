// Fluxo 07, lote 2. A vista, os eventos e os materiais sao os de producao.
// A outra unidade deste arquivo injeta listas ja resolvidas em caca.c, sem
// depender do fio de rede nem da duracao real de um carregamento (J-15).
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include "nvtmp.h"
#include "caca.h"
#include "catalogo.h"
#include "spotpessoa.h"

#define J_COUNT(v) ((int)(sizeof(v) / sizeof((v)[0])))
#define J_DENIS 137427L
#define J_GRETA 45400L
void j_preparar_cacas(int cena);

static void j_arte(char *dst, size_t tam, const char *slug, const char *sufixo) {
  const char *dir = getenv("NV_F07_ARTE");
  dst[0] = 0;
  if (!dir || !dir[0]) return;
  int n = snprintf(dst, tam, "%s/f01/%s%s.jpg", dir, slug, sufixo);
  assert(n > 0 && (size_t)n < tam);
  if (access(dst, R_OK)) dst[0] = 0;
}

#ifdef F07_CACA
#include "../src/caca.c"

static CacaFilme saga[] = {
    {.tmdb = 120, .imdb = "tt0120737", .titulo = "The Fellowship of the Ring", .data = 20011219},
    {.tmdb = 121, .imdb = "tt0167261", .titulo = "The Two Towers", .data = 20021218},
    {.tmdb = 122, .imdb = "tt0167260", .titulo = "The Return of the King", .data = 20031217}};
// Janela da filmografia em torno do proximo titulo. O resumo e da lista
// inteira (6/11), e continua disponivel enquanto a lista carrega em J-15.
static CacaFilme denis[] = {
    {.tmdb = 329865, .imdb = "tt2543164", .titulo = "Arrival", .data = 20161111, .visto = 1},
    {.tmdb = 335984, .imdb = "tt1856101", .titulo = "Blade Runner 2049", .data = 20171006},
    {.tmdb = 693134, .imdb = "tt15239678", .titulo = "Dune: Part Two", .data = 20240301}};
static const CacaTrilha opcoes[] = {
    {.tipo = CACA_TRILHA, .lista = "oscar-filme-internacional", .nome = "Best International Feature"},
    {.tipo = CACA_TOP_TMDB, .nome = "TMDB Top 250"},
    {.tipo = CACA_SAGA, .alvo = 10, .nome = "Star Wars"},
    {.tipo = CACA_DIRECAO, .alvo = J_DENIS, .nome = "Denis Villeneuve"},
    {.tipo = CACA_TRILHA, .lista = "horror-october", .nome = "Horror October"},
    {.tipo = CACA_TRILHA, .lista = "march-women-directors", .nome = "March of women directors"},
    {.tipo = CACA_TRILHA, .lista = "palma-de-ouro", .nome = "Palme d'Or"},
    {.tipo = CACA_TRILHA, .lista = "oscar-melhor-filme", .nome = "Academy Award for Best Picture"},
    {.tipo = CACA_SAGA, .alvo = 1241, .nome = "Harry Potter"},
    {.tipo = CACA_SAGA, .alvo = 10194, .nome = "Toy Story"},
    {.tipo = CACA_SAGA, .alvo = 2344, .nome = "The Matrix"},
    {.tipo = CACA_SAGA, .alvo = 264, .nome = "Back to the Future"},
    {.tipo = CACA_SAGA, .alvo = 230, .nome = "The Godfather"},
    {.tipo = CACA_SAGA, .alvo = 263, .nome = "The Dark Knight"}};

static void j_catalogo(void) {
  static const struct {
    const char *slug, *imdb, *titulo, *direcao;
  } diario[] = {{"oppenheimer", "tt15398776", "Oppenheimer", "Christopher Nolan"},
                {"everything-everywhere-all-at-once", "tt6710474", "Everything Everywhere All at Once",
                 "Daniel Kwan, Daniel Scheinert"},
                {"pulp-fiction", "tt0110912", "Pulp Fiction", "Quentin Tarantino"},
                {"django-unchained", "tt1853728", "Django Unchained", "Quentin Tarantino"},
                {"kill-bill-vol-1", "tt0266697", "Kill Bill: Vol. 1", "Quentin Tarantino"}};
  static const char *const slugs[] = {"lotr-fellowship", "lotr-two-towers",   "lotr-return-of-the-king",
                                      "arrival",         "blade-runner-2049", "dune-part-two"};
  static CatItem itens[J_COUNT(slugs) + J_COUNT(diario)];
  int posters = 0;
  for (int i = 0; i < J_COUNT(slugs); i++) {
    CacaFilme *filme = i < 3 ? &saga[i] : &denis[i - 3];
    CatItem *item = &itens[i];
    j_arte(filme->poster, sizeof filme->poster, slugs[i], "-poster");
    posters += !!filme->poster[0];
    snprintf(item->imdb, sizeof item->imdb, "%s", filme->imdb);
    snprintf(item->titulo, sizeof item->titulo, "%s", filme->titulo);
    snprintf(item->tipo, sizeof item->tipo, "movie");
    snprintf(item->poster, sizeof item->poster, "%s", filme->poster);
    if (i >= 3) snprintf(item->direcao, sizeof item->direcao, "Denis Villeneuve");
    j_arte(item->backdrop, sizeof item->backdrop, slugs[i], "-hero");
    // As sagas do pacote f01 trazem somente o cartaz. A fixture e offline.
    if (!item->backdrop[0]) snprintf(item->backdrop, sizeof item->backdrop, "%s", filme->poster);
  }
  snprintf(itens[1].meta, sizeof itens[1].meta, "2002 · 2 h 59 min");
  snprintf(itens[1].sinopse, sizeof itens[1].sinopse,
           "Frodo and Sam head for Mordor while the broken Fellowship defends Rohan.");
  snprintf(
      itens[4].sinopse, sizeof itens[4].sinopse,
      "Thirty years later, a new blade runner uncovers a secret that could change what's left of society.");
  for (int i = 0; i < J_COUNT(diario); i++) {
    CatItem *item = &itens[i + J_COUNT(slugs)];
    snprintf(item->imdb, sizeof item->imdb, "%s", diario[i].imdb);
    snprintf(item->titulo, sizeof item->titulo, "%s", diario[i].titulo);
    snprintf(item->direcao, sizeof item->direcao, "%s", diario[i].direcao);
    snprintf(item->tipo, sizeof item->tipo, "movie");
    j_arte(item->poster, sizeof item->poster, diario[i].slug, "-poster");
    posters += !!item->poster[0];
  }
  itens[6].nElenco = 1;
  itens[6].elenco[0].tmdb = 525;
  snprintf(itens[6].elenco[0].nome, sizeof itens[6].elenco[0].nome, "Christopher Nolan");
  j_arte(itens[6].elenco[0].foto, sizeof itens[6].elenco[0].foto, "person-christopher-nolan", "");
  cat_definir(itens, J_COUNT(itens));
  printf("[J] cartazes locais %d/%d\n", posters, J_COUNT(itens));
}

void j_preparar_cacas(int cena) {
  int completa = cena == 13 || cena == 16;
  int carregando = cena == 15;
  if (!nTrilhas) {
    j_catalogo();
    assert(J_COUNT(opcoes) <= TRILHAS_MAX);
    memcpy(trilhas, opcoes, sizeof opcoes);
    nTrilhas = J_COUNT(opcoes);
    trilhasPedidas = 1;
  }
  for (int i = 0; i < J_COUNT(saga); i++)
    saga[i].visto = completa || i == 0;
  slots[0] = (Slot){.i = {.tipo = CACA_SAGA,
                          .alvo = 119,
                          .nome = "The Lord of the Rings",
                          .estado = CACA_PRONTA,
                          .vistos = completa ? 3 : 1,
                          .total = 3,
                          .flags = (cena == 5 || cena == 13) ? CACA_F_FILEIRA : 0},
                    .f = saga,
                    .nf = J_COUNT(saga)};
  slots[1] = (Slot){.i = {.tipo = CACA_DIRECAO,
                          .alvo = J_DENIS,
                          .nome = "Denis Villeneuve",
                          .estado = carregando ? CACA_CARREGANDO : CACA_PRONTA,
                          .flags = CACA_F_FILEIRA,
                          .escopo = CACA_ESC_CURTA,
                          .vistos = 6,
                          .total = 11},
                    .f = carregando ? NULL : denis,
                    .nf = carregando ? 0 : J_COUNT(denis)};
  j_arte(slots[1].i.foto, sizeof slots[1].i.foto, "person-denis-villeneuve", "");
  nSlots = cena == 2 ? 0 : 2;
  if (getenv("NV_F07_ERRO")) { slots[0].f = NULL; slots[0].nf = 0; slots[0].i.estado = CACA_ERRO; }
  if (completa) for (int i = 0; i < J_COUNT(saga); i++) saga[i].quando = 1795800000L - (2 - i) * 20 * 86400L;
  // NV_F07_FILMES=n: a primeira jornada com n filmes (as tres escalas).
  const char *quantos = getenv("NV_F07_FILMES");
  if (quantos && cena == 5 && !getenv("NV_F07_ERRO")) {
    static CacaFilme muitos[CACA_FILMES_MAX];
    int n = atoi(quantos), vistos = 0;
    assert(n > 0 && n <= CACA_FILMES_MAX);
    for (int i = 0; i < n; i++) {
      const CacaFilme *base = i % 6 < 3 ? &saga[i % 3] : &denis[i % 6 - 3];
      muitos[i] = *base;
      if (n > 3) snprintf(muitos[i].poster, sizeof muitos[i].poster, "%s/muitos/%03d.jpg", getenv("NV_F07_ARTE"), i % 200);
      snprintf(muitos[i].imdb, sizeof muitos[i].imdb, "tt9%06d", i);
      muitos[i].tmdb = 900000 + i;
      muitos[i].visto = i == 0 || (i * 7) % 5 == 1;
      vistos += muitos[i].visto;
    }
    if (n > 3) {   // o filme em foco com nota aprovada
      CacaFilme *f = &muitos[n / 3];
      snprintf(f->imdb, sizeof f->imdb, "tt0816692");
      snprintf(f->titulo, sizeof f->titulo, "Interstellar");
      snprintf(f->poster, sizeof f->poster, "%s/f01/interstellar-poster.jpg", getenv("NV_F07_ARTE"));
      f->data = 20141105;
    }
    slots[0].f = muitos;
    slots[0].nf = n;
    slots[0].i.total = n;
    slots[0].i.vistos = vistos;
    if (n > 14) { slots[0].i.tipo = CACA_MUSICA; slots[0].i.alvo = 947; snprintf(slots[0].i.nome, sizeof slots[0].i.nome, "Hans Zimmer"); }
  }
  for (int i = 0; i < nSlots; i++) {
    CacaInfo *info = &slots[i].i;
    info->degraus = info->ganhos = conq_degraus(info->vistos, info->total, 0);
    caca_chave(info->tipo, info->alvo, info->lista, slots[i].chave, sizeof slots[i].chave);
  }
  revisao++;
}

// Resposta sincrona de spotpessoa.h. A consulta vem de SDL_TEXTINPUT.
static const SpotPessoa pessoasJ[] = {{.tmdb = J_GRETA,
                                       .nome = "Greta Gerwig",
                                       .conhecido = "Barbie · Lady Bird",
                                       .tituloTmdb = 346698,
                                       .tituloTipo = "movie"},
                                      {.tmdb = 1896368,
                                       .nome = "Celine Song",
                                       .conhecido = "Past Lives",
                                       .tituloTmdb = 666277,
                                       .tituloTipo = "movie"},
                                      {.tmdb = J_DENIS,
                                       .nome = "Denis Villeneuve",
                                       .conhecido = "Arrival · Dune",
                                       .tituloTmdb = 329865,
                                       .tituloTipo = "movie"},
                                      {.tmdb = 291263,
                                       .nome = "Jordan Peele",
                                       .conhecido = "Nope · Get Out",
                                       .tituloTmdb = 762504,
                                       .tituloTipo = "movie"}};
static char consultaJ[128];
static unsigned geracaoJ;
void spotpessoa_pedir(const char *termo, unsigned agora) {
  (void)agora;
  if (!termo) termo = "";
  if (strcmp(consultaJ, termo)) {
    snprintf(consultaJ, sizeof consultaJ, "%s", termo);
    geracaoJ++;
  }
}
void spotpessoa_atualizar(unsigned agora) {
  (void)agora;
}
unsigned spotpessoa_geracao(void) {
  return geracaoJ;
}
int spotpessoa_n(const char *termo) {
  return termo && !strcmp(termo, "gre") && !strcmp(termo, consultaJ) ? J_COUNT(pessoasJ) : 0;
}
int spotpessoa_item(const char *termo, int i, SpotPessoa *out) {
  static const char *const fotos[] = {"person-greta-gerwig", "person-celine-song", "person-denis-villeneuve",
                                      "person-jordan-peele"};
  if (!out || i < 0 || i >= spotpessoa_n(termo)) return 0;
  *out = pessoasJ[i];
  j_arte(out->foto, sizeof out->foto, fotos[i], "");
  return 1;
}
#else
#include "ajustes.h"
#include "dados.h"
#include "conquistasdados.h"
#include "fluxo00_shot_common.h"

// A fixture ja traz o resultado do historico e do Diario. Recontar o Oscar
// no perfil descartavel acrescentaria premios justamente ao filtro vazio J-08.
static int cenaJ;
static int j_sugestoes(CqSugestao *dst, int max) {
  static const CqSugestao sugestoes[] = {{.tipo = CACA_TRILHA,
                                          .lista = "oscar-melhor-filme",
                                          .chave = "trilha:oscar-melhor-filme",
                                          .nome = "Academy Award for Best Picture",
                                          .vistos = 12,
                                          .total = 98,
                                          .familia = CQ_FAM_PREMIO},
                                         {.tipo = CACA_DIRECAO,
                                          .alvo = 525,
                                          .chave = "dir:525",
                                          .nome = "Christopher Nolan",
                                          .vistos = 5,
                                          .total = 12,
                                          .familia = CQ_FAM_DIRETOR},
                                         {.tipo = CACA_SAGA,
                                          .alvo = 1241,
                                          .chave = "saga:1241",
                                          .nome = "Harry Potter",
                                          .total = 8,
                                          .familia = CQ_FAM_TRILHA},
                                         {.tipo = CACA_DIRECAO,
                                          .alvo = 138,
                                          .chave = "dir:138",
                                          .nome = "Quentin Tarantino",
                                          .vistos = 4,
                                          .total = 10,
                                          .familia = CQ_FAM_DIRETOR},
                                         {.tipo = CACA_DIRECAO,
                                          .alvo = J_DENIS,
                                          .chave = "dir:137427",
                                          .nome = "Denis Villeneuve",
                                          .vistos = 6,
                                          .total = 11,
                                          .familia = CQ_FAM_DIRETOR}};
  if (cenaJ == 3) return 0;
  int n = max < 3 ? max : 3;
  for (int i = 0; i < n; i++)
    dst[i] = sugestoes[cenaJ == 2 && i ? i + 2 : i];
  return n;
}
#include "perfis.h"
static const ContaPerfil *j_perfil(void) {
  static const ContaPerfil perfil = {.nome = "Ana"};
  return &perfil;
}
#define perfis_item_ativo j_perfil
#define cqd_sugestoes_diario j_sugestoes
#define cqd_sincronizar_servidor() ((void)0)
#define cqd_atualizar_local() ((void)0)
#include "../src/conquistas.c"
#undef perfis_item_ativo
#undef cqd_atualizar_local
#undef cqd_sincronizar_servidor
#undef cqd_sugestoes_diario

// CAPTURE-MAP.lote-2-jornadas-conquistas.json: os slugs do atlas sao
// equivalentes apenas aos IDs destas fixtures. Registre tambem a chave real.
static const struct {
  const char *spec, *esperada, *id;
} planosJ[] = {
    {"FKcvM", "jornada:saga-senhor-dos-aneis/proximo", "jornada:saga:119/proximo"},
    {"tPIbM", "sugestao:oscar-melhor-filme", "sugestao:trilha:oscar-melhor-filme"},
    {"uvtR4", "jornada:saga-senhor-dos-aneis/proximo", "jornada:saga:119/proximo"},
    {"riW9a", "trilha:oscar-internacional", "trilha:oscar-filme-internacional"},
    {"hCY5z", "jornada:saga-senhor-dos-aneis/filme:as-duas-torres", "jornada:saga:119/filme:121"},
    {"p27KGC", "pessoa:greta-gerwig", "pessoa:45400"},
    {"Z0ywW", "conq:emblema:diretores/de-ponta-a-ponta", "conq:emblema:diretores/dir:137427"},
    {"C0tge", "conq:filtro:premios", NULL},
    {"X2slr", "conq:familias", NULL},
    {"SsKqS", "conq:familia:diretores", NULL},
    {"L9lpTE", "conq:emblema:diretores/de-ponta-a-ponta/ir", "conq:emblema:diretores/dir:137427/ir"},
    {"KTDnS", NULL, NULL},
    {"kaWO0", "jornada:saga-senhor-dos-aneis/filme:o-retorno-do-rei", "jornada:saga:119/filme:122"},
    {"bwAWN", "jornada:pessoa:denis-villeneuve/filme:blade-runner-2049", "jornada:dir:137427/filme:335984"},
    {"tqdUB", "jornada:pessoa:denis-villeneuve/interruptor:fixar", "jornada:dir:137427"},
    {"IyWRg", "jornada:saga-senhor-dos-aneis/detalhes", "jornada:saga:119/detalhes"},
    {"Q92GVg", NULL, NULL},
    {"mWbFZ", "busca:tecla:a", NULL}};

static int j_aviso(void) {
  return cenaJ == 12 || cenaJ == 17;
}
static char fundoJ[512];

time_t time(time_t *destino) {
  time_t agora = 1795824000L + (j_aviso() ? 22 * 60 + 41 : 20 * 60 + 14) * 60;
  if (destino) *destino = agora;
  return agora;
}

static void j_ajustes(int vidro) {
  char config[512];
  snprintf(config, sizeof config,
           "idioma 1\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\n"
           "tamanhoUiLocal 0\nescalaTextoLocal 2\nescalaTextoVersaoLocal 2\n"
           "conquistasLocal %d\nconquistasAvisoLocal 0\nvidroLocal %d\n",
           cenaJ == 9, vidro ? 0 : 1);
  assert(dados_gravar("ajustes.txt", config));
  ajustes_dir(dados_dir());
  ajustes_acento_entrada(1);
}

static void j_validar_ajustes(int vidro, const char *copia) {
  char caminho[768], linha[512], chave[96], extra;
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dados_dir());
  FILE *f = fopen(caminho, "r");
  assert(f);
  FILE *destino = copia ? fopen(copia, "w") : NULL;
  assert(!copia || destino);
  int ui = 0, texto = 0, versao = 0, material = 0;
  while (fgets(linha, sizeof linha, f)) {
    if (destino) assert(fputs(linha, destino) >= 0);
    if (sscanf(linha, "%95s", chave) != 1) continue;
    int valor;
    int campos = sscanf(linha, "%*s %d %c", &valor, &extra);
    if (!strcmp(chave, "vidroLocal")) {
      assert(campos == 1 && valor == !vidro);
      material++;
    } else if (!strcmp(chave, "tamanhoUiLocal")) {
      assert(campos == 1 && valor == 0);
      ui++;
    } else if (!strcmp(chave, "escalaTextoLocal")) {
      assert(campos == 1 && valor == 2);
      texto++;
    } else if (!strcmp(chave, "escalaTextoVersaoLocal")) {
      assert(campos == 1 && valor == 2);
      versao++;
    }
  }
  assert(!ferror(f));
  fclose(f);
  if (destino) assert(fclose(destino) == 0);
  assert(material == 1);
  assert(ui == 1 && ajustes_tamanho_ui() == 1.f && gfx_escala_ui_base() == 1.f);
  assert(texto == 1 && versao == 1 && ajustes_escala_texto() == 1.f && gfx_escala_txt() == 1.f);
  assert(ajustes_idioma_ingles() && ajustes_vidro() == vidro);
  assert(ajustes_conquistas() == (cenaJ != 9));
}

static void j_emblemas(void) {
  // Sete ganhos entre trinta, incluindo o diretor que pode ser retomado.
  typedef struct {
    const char *chave, *nome;
    int familia, nivel, vistos, total;
  } EmblemaJ;
  static const EmblemaJ emblemas[] = {
      {"dir:137427", "End to end", CQ_FAM_DIRETOR, 2, 6, 11},
      {"trilha:oscar-melhor-filme", "Best Picture, in order", CQ_FAM_PREMIO, 1, 12, 98},
      {"trilha:mundo", "Around the world", CQ_FAM_EXPLORADOR, 3, 30, 40},
      {"trilha:first-step", "First step", CQ_FAM_TRILHA, 4, 3, 3},
      {"dir:retrospective", "Retrospective", CQ_FAM_DIRETOR, 0, 0, 0},
      {"trilha:decadas", "Decades", CQ_FAM_EXPLORADOR, 0, 0, 11},
      {"trilha:friends", "Friends on the trail", CQ_FAM_COMUNIDADE, 1, 1, 1},
      {"trilha:horror-october", "Horror October", CQ_FAM_TEMPORADA, 0, 0, 8},
      {"trilha:oscar-filme-internacional", "Best International Feature", CQ_FAM_PREMIO, 0, 0, 71},
      {"top:tmdb", "TMDB Top 250", CQ_FAM_PREMIO, 0, 0, 250},
      {"trilha:palma-de-ouro", "Palme d'Or", CQ_FAM_PREMIO, 0, 0, 77},
      {"trilha:bafta", "BAFTA", CQ_FAM_PREMIO, 0, 0, 0},
      {"trilha:globe", "Golden Globe", CQ_FAM_PREMIO, 0, 0, 0},
      {"trilha:complete", "Trail complete", CQ_FAM_TRILHA, 4, 8, 8},
      {"trilha:lista", "List completed", CQ_FAM_TRILHA, 4, 10, 10},
      {"trilha:silent", "From the silent era", CQ_FAM_EXPLORADOR, 0, 0, 0},
      {"trilha:idiomas", "Languages", CQ_FAM_EXPLORADOR, 0, 0, 0},
      {"trilha:noir", "Film noir", CQ_FAM_TRILHA, 0, 0, 12},
      {"dir:same-eye", "Same eye", CQ_FAM_DIRETOR, 0, 0, 0},
      {"dir:debut", "Director debuts", CQ_FAM_DIRETOR, 0, 0, 0},
      {"ator:ensemble", "Ensemble cast", CQ_FAM_DIRETOR, 0, 0, 0},
      {"trilha:public", "Public profile", CQ_FAM_COMUNIDADE, 0, 0, 0},
      {"trilha:adopted", "Adopted list", CQ_FAM_COMUNIDADE, 0, 0, 0},
      {"trilha:recommend", "Recommended", CQ_FAM_COMUNIDADE, 0, 0, 0},
      {"trilha:club", "Film club", CQ_FAM_COMUNIDADE, 0, 0, 0},
      {"trilha:vote", "Group vote", CQ_FAM_COMUNIDADE, 0, 0, 0},
      {"trilha:march-women-directors", "March of women directors", CQ_FAM_TEMPORADA, 0, 0, 0},
      {"trilha:may", "Palme in May", CQ_FAM_TEMPORADA, 0, 0, 0},
      {"trilha:summer", "Summer season", CQ_FAM_TEMPORADA, 0, 0, 0},
      {"trilha:winter", "Winter season", CQ_FAM_TEMPORADA, 0, 0, 0}};
  static const EmblemaJ semPremios[] = {{"trilha:clube", "Cinema club", CQ_FAM_COMUNIDADE, 1, 1, 10},
                                        {"trilha:fall", "Fall season", CQ_FAM_TEMPORADA, 0, 0, 10},
                                        {"trilha:spooky", "Spooky season", CQ_FAM_TEMPORADA, 0, 0, 12},
                                        {"trilha:spring", "Spring season", CQ_FAM_TEMPORADA, 0, 0, 14},
                                        {"trilha:friends-list", "Friends' picks", CQ_FAM_COMUNIDADE, 0, 0, 0},
                                        {"trilha:watch-party", "Watch party", CQ_FAM_COMUNIDADE, 0, 0, 0}};
  // O modal parte do progresso especifico de J-04, tambem com 7 ganhos em 30.
  static const EmblemaJ folha[] = {
      [2] = {"trilha:mundo", "Around the world", CQ_FAM_EXPLORADOR, 0, 0, 40},
      [3] = {"trilha:first-step", "First step", CQ_FAM_TRILHA, 0, 0, 3},
      [8] = {"trilha:oscar-filme-internacional", "Best International Feature", CQ_FAM_PREMIO, 1, 4, 71},
      [9] = {"top:tmdb", "TMDB Top 250", CQ_FAM_TRILHA, 1, 61, 250},
      [10] = {"trilha:palma-de-ouro", "Palme d'Or", CQ_FAM_PREMIO, 1, 2, 77},
      [13] = {"trilha:complete", "Trail complete", CQ_FAM_TRILHA, 0, 0, 8},
      [14] = {"saga:10", "Star Wars", CQ_FAM_TRILHA, 1, 3, 9},
      [26] = {"trilha:march-women-directors", "March of women directors", CQ_FAM_TEMPORADA, 0, 0, 10}};
  CqEstado dados = {0};
  int substituto = 0;
  for (int i = 0; i < J_COUNT(emblemas); i++) {
    const EmblemaJ *e = &emblemas[i];
    if (cenaJ == 4 && i < J_COUNT(folha) && folha[i].chave) e = &folha[i];
    if (cenaJ == 8 && e->familia == CQ_FAM_PREMIO) {
      assert(substituto < J_COUNT(semPremios));
      e = &semPremios[substituto++];
    }
    assert(cqregra_registrar(&dados, e->chave, e->familia, e->nome, e->nivel, e->vistos, e->total,
                             1795800000L - i) >= 0);
  }
  assert(dados.n == 30 && cqregra_pendentes(&dados) == 7);
  cqregra_marcar_avisados(&dados);
  if (j_aviso()) dados.e[0].avisado = 1;
  if (cenaJ == 17) {
    dados.e[5].vistos = 6;
    dados.e[5].nivel = 2;
    dados.e[5].ganho = dados.e[0].ganho - 1;
    dados.e[3].avisado = 0;
    dados.e[3].nivel = dados.e[3].vistos = 1;
    assert(cqregra_pendentes(&dados) == 3);
  }
  assert(cqd_gravar(&dados));
}

static void j_tecla(SDL_Keycode tecla) {
  SDL_Event ev = {.type = SDL_KEYDOWN};
  ev.key.keysym.sym = tecla;
  conquistas_evento(&ev);
  ev.type = SDL_KEYUP;
  conquistas_evento(&ev);
}

// T7 transfere foco e input no marco, nao no quadro do KEYDOWN.
static void j_esperar_busca(int origem, const char *chave) {
  assert(t7Dip.ativo && !t7Dip.passou && conquistas_vista() == origem);
  assert(!strcmp(conquistas_foco_chave(), chave));
  for (int i = 1; i <= 20 && t7Dip.ativo; i++)
    conquistas_atualizar(1.f / 60, (origem == V_HUB ? 600 : 2500) + i * 1000 / 60);
  assert(!t7Dip.ativo && t7Dip.passou && conquistas_vista() != origem);
}

static void j_busca(void) {
  foco = B_JOR_CACAR;
  j_tecla(SDLK_RETURN);
  j_esperar_busca(V_HUB, "acao:cacar");
  assert(conquistas_vista() == CONQUISTAS_VISTA_BUSCA);
  assert(!strcmp(conquistas_foco_chave(), "busca:tecla:a"));
  if (cenaJ == 18) return;
  SDL_Event ev = {.type = SDL_TEXTINPUT};
  snprintf(ev.text.text, sizeof ev.text.text, "gre");
  conquistas_evento(&ev);
  conquistas_atualizar(1.f / 60, 1000);
  assert(spotpessoa_n("gre") == 4);
  // Sai na borda da primeira linha, inclusive no teclado de seis colunas.
  for (int i = 0; i < 7; i++) {
    const char *chave = conquistas_foco_chave();
    if (chave && !strncmp(chave, "pessoa:", 7)) break;
    j_tecla(SDLK_RIGHT);
  }
}

static void j_abrir(void) {
  conquistas_teste_esquecer();
  j_preparar_cacas(cenaJ);
  j_emblemas();
  if (j_aviso()) {
    assert(!conquistas_aviso_aberto());
    conquistas_aviso_armar();
    assert(conquistas_aviso_aberto() && !conquistas_aberto());
    return;
  }
  if (cenaJ >= 7 && cenaJ <= 11) {
    conquistas_abrir();
    if (hubSub != HUB_CONQUISTAS) {
      foco = T_HUB_CONQ;
      ok();
    }
    assert(hubSub == HUB_CONQUISTAS);
    if (cenaJ != 9) assert(conquistas_filtradas() == 30);
    if (cenaJ == 8) {
      foco = T_ABA0 + A_PREMIOS;
      ok();
      assert(conquistas_aba() == A_PREMIOS && !conquistas_filtradas());
    } else if (cenaJ == 9 || cenaJ == 10) {
      foco = B_FAMS;
      if (cenaJ == 10) {
        ok();
        assert(conquistas_vista() == CONQUISTAS_VISTA_FAMILIAS);
        foco = F_CARD0 + CQ_FAM_DIRETOR;
      }
    } else {
      int pos = 0;
      while (pos < nvis && strcmp(st.e[vis[pos]].chave, "dir:137427"))
        pos++;
      assert(pos < nvis);
      foco = C_CARD0 + pos;
      garantir_visivel();
      if (cenaJ == 7) {
        // A grade por nivel tem uma linha acima do emblema desta prancha.
        j_tecla(SDLK_DOWN);
        j_tecla(SDLK_UP);
        assert(foco == C_CARD0 + pos && pos == topo * colunas);
      } else {
        ok();
        assert(conquistas_vista() == CONQUISTAS_VISTA_DETALHE);
        foco = B_DET_TRILHA;
      }
    }
    return;
  }
  if (cenaJ == 5 || (cenaJ >= 13 && cenaJ <= 15)) {
    int idx = cenaJ >= 14 ? 1 : 0;
    conquistas_abrir_jornadas(idx);
    assert(conquistas_vista() == CONQUISTAS_VISTA_JORNADA_DETALHE);
    if (cenaJ == 15) {
      assert(!caca_n_filmes(idx));
      foco = B_JPIL0 + idx;
    } else if (getenv("NV_F07_ERRO")) {
      foco = B_JTENTAR;
    } else if (getenv("NV_F07_FILMES")) {
      foco = getenv("NV_F07_OPCOES") ? B_JOPC : B_FILME0 + (caca_n_filmes(0) > 3 ? caca_n_filmes(0) / 3 : 1);
      if (foco == B_JOPC) ok();
      if (getenv("NV_F07_NOTAS")) {
        // OK curto num filme com nota: o cartaz afunda e as Notas abrem.
        jorAtual = foco - B_FILME0;
        t3.bloqueioOK = 0;
        j_tecla(SDLK_RETURN);
        for (int i = 0; i < 20; i++) conquistas_atualizar(1.f / 60, 600 + i * 16);
        assert(jorNotas && foco == B_NTVER);
        j_tecla(SDLK_DOWN); assert(foco == B_NTMUS);
        j_tecla(SDLK_DOWN); assert(foco == B_NTFOT);
        j_tecla(SDLK_DOWN); assert(foco == B_NTFOT);
        j_tecla(SDLK_LEFT); assert(foco == B_NTVER);
        j_tecla(SDLK_RIGHT); assert(foco == B_NTMUS);
        j_tecla(SDLK_UP); assert(foco == B_NTVER);
        backVisto = 0;
        j_tecla(SDLK_ESCAPE); assert(!jorNotas && view == V_JDET && foco == B_FILME0 + jorAtual);
        notas_abrir();
      }
    } else {
      int slot = cenaJ == 13 ? 2 : 1;
      CacaFilme filme;
      assert(caca_filme(idx, slot, &filme));
      assert(caca_proximo_filme(idx, NULL) == (cenaJ == 13 ? -1 : slot));
      foco = B_FILME0 + slot;
    }
    return;
  }
  conquistas_abrir_jornadas(-1);
  assert(hubSub == HUB_JORNADAS && conquistas_vista() == CONQUISTAS_VISTA_HUB);
  assert(nSug == (cenaJ == 3 ? 0 : 3));
  if (cenaJ == 2) {
    assert(!caca_n());
    foco = B_SUG0;
  } else if (cenaJ == 4) {
    foco = B_JOR_NOVA;
    ok();
    assert(modalNova && caca_n_trilhas() == 14);
    assert(!modalOff && foco == B_MOD_ITEM0);
  } else if (cenaJ == 6 || cenaJ == 18) {
    j_busca();
  } else {
    assert(foco == (cenaJ == 16 ? B_JOR_DET : B_JOR_VER));
  }
}

static void j_validar_foco(void) {
  if (getenv("NV_F07_FILMES")) return;
  const char *real = conquistas_foco_chave();
  const char *esperada = planosJ[cenaJ - 1].esperada;
  const char *id = planosJ[cenaJ - 1].id;
  if (j_aviso()) {
    assert(!real || !real[0]);
    SDL_Keycode comandos[] = {SDLK_RIGHT, SDLK_RETURN, SDLK_ESCAPE};
    for (int i = 0; i < J_COUNT(comandos); i++) {
      SDL_Event ev = {.type = SDL_KEYDOWN};
      ev.key.keysym.sym = comandos[i];
      assert(!conquistas_aviso_evento(&ev));
      ev.type = SDL_KEYUP;
      assert(!conquistas_aviso_evento(&ev));
    }
    assert(conquistas_aviso_aberto());
    return;
  }
  if (!real || (strcmp(real, esperada) && (!id || strcmp(real, id)))) {
    fprintf(stderr, "J-%02d: foco observado '%s', esperado '%s' (ID '%s')\n", cenaJ, real ? real : "null",
            esperada, id ? id : esperada);
    exit(1);
  }
  int ids[MAX_ITENS];
  GfxRect alvos[MAX_ITENS];
  int n = conquistas_teste_itens(ids, alvos, MAX_ITENS);
  for (int i = 0; i < n; i++) {
    if (ids[i] != conquistas_foco()) continue;
    GfxRect r = alvos[i];
    assert(r.w > 0 && r.h > 0 && r.x >= -.5f && r.y >= -.5f);
    assert(r.x + r.w <= SHOT_W + .5f && r.y + r.h <= SHOT_H + .5f);
    return;
  }
  fprintf(stderr, "J-%02d: foco %s fora da lista de alvos da vista\n", cenaJ, real);
  exit(1);
}

static void j_quadro(Fluxo00Shot shot, Uint32 agora) {
  fluxo00_shot_quadro(shot, agora);
  if (j_aviso()) {
    // Quadro do filme atras da ilha. Sem pacote externo, use o still
    // de Prisoners (Denis Villeneuve) incluido no catalogo do app.
    GLuint textura = tex_obter_hero(fundoJ);
    if (textura) {
      GfxRect tela = {0, 0, SHOT_W, SHOT_H};
      gfx_rect(tela, textura, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 1);
      gfx_cor(tela, 0, 0, 0, 0, .48f);
    }
    conquistas_aviso_desenhar();
  } else {
    conquistas_desenhar(agora);
  }
}

static void j_capturar(Fluxo00Shot shot, const char *saida, int vidro) {
  const char *material = vidro ? "glass" : "solid";
  char caminho[768];
  int n = snprintf(caminho, sizeof caminho, "%s/%s/after-j-%02d-%s.png", saida, material, cenaJ,
                   planosJ[cenaJ - 1].spec);
  assert(n > 0 && (size_t)n < sizeof caminho);
  j_ajustes(vidro);
  j_validar_ajustes(vidro, NULL);
  j_abrir();
  if (conquistas_aberto()) guardar_foco();
  // A espera do decoder nao avanca o relogio da UI. Em particular, a
  // duracao do aviso e independente da velocidade do host e do cache.
  int frames = j_aviso() ? 195 : 90;
  for (int i = 1; i <= frames; i++)
    conquistas_atualizar(1.f / 60, 1000 + i * 1000 / 60);
  int prontos = 0;
  for (int i = 0; i < (getenv("NV_F07_FILMES") ? 3000 : 150) && prontos < 2; i++) {
    int recusadas = txt_pendentes;
    j_quadro(shot, 2500);
    int pendentes;
    tex_estatisticas(NULL, &pendentes, NULL, NULL, NULL);
    prontos = pendentes || txt_pendentes != recusadas ? 0 : prontos + 1;
    if (pendentes) SDL_Delay(5);
  }
  assert(prontos == 2);
  // A luz do cartaz cruza depois que a arte chega: mais um segundo de relogio.
  for (int i = 1; conquistas_aberto() && i <= 60; i++) {
    conquistas_atualizar(1.f / 60, 2500 + i * 1000 / 60);
    if (i % 20 == 0) j_quadro(shot, 2500 + i * 1000 / 60);
  }
  if (j_aviso()) assert(tex_obter_hero(fundoJ));
  char config[768];
  n = snprintf(config, sizeof config, "%s/%s/j-%02d-ajustes.txt", saida, material, cenaJ);
  assert(n > 0 && (size_t)n < sizeof config);
  j_validar_ajustes(vidro, config);
  j_validar_foco();
  fluxo00_shot_png(shot, caminho);
  const char *observada = conquistas_foco_chave();
  printf("J-%02d %s %s %dx%d en UI=%.0f%% texto=%.0f%% vidro=%d efeitos=%s foco=%s atlas=%s\n", cenaJ,
         planosJ[cenaJ - 1].spec, material, SHOT_W, SHOT_H, 100 * gfx_escala_ui_base(),
         100 * gfx_escala_txt(), ajustes_vidro(),
         gfx_efeitos_minimos() ? "minimos"
         : gfx_efeitos_leves() ? "leves"
                               : "normais",
         observada && observada[0] ? observada : "null",
         planosJ[cenaJ - 1].esperada ? planosJ[cenaJ - 1].esperada : "null");
  if (j_aviso()) {
    // OK/Voltar iniciaram a saida em j_validar_foco. Termine a animacao
    // antes de rearmar o mesmo emblema no proximo material.
    for (int i = 1; i <= 30; i++)
      conquistas_atualizar(1.f / 60, 1000 + (frames + i) * 1000 / 60);
    assert(!conquistas_aviso_aberto());
  }
  if (cenaJ == 6 || cenaJ == 18) {
    j_tecla(SDLK_ESCAPE);
    j_esperar_busca(V_BUSCA, cenaJ == 6 ? "pessoa:45400" : "busca:tecla:a");
    assert(conquistas_aberto() && !strcmp(conquistas_foco_chave(), "acao:cacar"));
  }
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
  char esperado[512], arte[4096];
  const char *prefixo = nvt("/nuvio-f07-lote2.");
  if (argc != 2 || !dir || strncmp(argv[1], prefixo, strlen(prefixo)) || strlen(argv[1]) != strlen(prefixo) + 6)
    return 2;
  snprintf(esperado, sizeof esperado, "%s/dados", argv[1]);
  if (strcmp(dir, esperado) || !realpath(dir, arte) || strcmp(arte, dir) || access(dir, W_OK)) return 2;
  setvbuf(stdout, NULL, _IOLBF, 0);
  tzset();
  dados_iniciar(NULL);
  assert(dados_dir() && !strcmp(dados_dir(), dir));
  j_ajustes(1);
  Fluxo00Shot shot = fluxo00_shot_iniciar("fluxo07-lote2");
  assert(gfx_borrao_iniciar(480, 270));
  assert(realpath("deploy/app/art", arte));
  gfx_icones_dir(arte);
  conquistas_arte_dir(arte);
  j_arte(fundoJ, sizeof fundoJ, "dune-part-two", "-hero");
  if (!fundoJ[0]) snprintf(fundoJ, sizeof fundoJ, "deploy/app/art/09.jpg");
  printf("[J] fundo dos avisos: %s\n", fundoJ);
  ponteiro_teste_janela(SHOT_W, SHOT_H);
  glClearColor(.035f, .028f, .05f, 1.f);
  for (cenaJ = getenv("NV_F07_FILMES") ? 5 : 1; cenaJ <= (getenv("NV_F07_FILMES") ? 5 : J_COUNT(planosJ)); cenaJ++)
    for (int vidro = 1; vidro >= 0; vidro--)
      j_capturar(shot, argv[1], vidro);
  tex_encerrar();
  txt_encerrar();
  gfx_borrao_encerrar();
  gfx_encerrar();
  fluxo00_shot_fechar(shot);
  IMG_Quit();
  SDL_Quit();
  return 0;
}
#endif
