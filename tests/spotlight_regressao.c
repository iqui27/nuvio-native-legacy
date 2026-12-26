// Executa o Spotlight real; so a rede e a saida grafica sao controladas.
// Acesso aos estaticos evita acrescentar API de teste ao produto.
#include <stdlib.h>
static void *teste_sp_malloc(size_t bytes);
static void teste_sp_free(void *ptr);
#define malloc teste_sp_malloc
#define free teste_sp_free
#define desc_buscar teste_buscar
#define desc_busca_n_alvos teste_alvos
#define desc_busca_alvo_n teste_n
#define desc_busca_alvo_item teste_item
#define desc_busca_n teste_total
#define desc_buscando teste_buscando
#define desc_busca_geracao teste_geracao
#define spotpessoa_pedir teste_pessoas_pedir
#define spotpessoa_atualizar teste_pessoas_atualizar
#define spotpessoa_n teste_pessoas_n
#define spotpessoa_geracao teste_pessoas_geracao
#define guia_preparar_busca teste_guia
#define desc_ficha_curta teste_ficha
#define guia_logo_desenhar teste_logo
#define gfx_recorte teste_recorte
#define tex_obter_larg teste_tex
#define tex_falhou teste_tex_falhou
#define gfx_esqueleto teste_esqueleto
#define gfx_cor teste_cor
#define gfx_sem_recorte teste_sem_recorte
#define txt_linha teste_linha
#define txt_linha_corta teste_linha_corta
#define txt_desenhar_alpha teste_texto
#define txt_tracking teste_tracking
#define companion_pegar_busca teste_companion
#define celb_pegar teste_celb
#ifndef SPOTLIGHT_SOURCE
#define SPOTLIGHT_SOURCE "../src/spotlight.c"
#endif
#include SPOTLIGHT_SOURCE
#undef malloc
#undef free
#include "dados.h"
#include <assert.h>

static CatItem rem[7][DESC_BUSCA_POR_ALVO + 1];
static int quant[7], nAlvosTeste = 2, falhas, cortadas, artes, montagens;
static float fimRecorte;
static char termo[96];
static char generoDesenhado[160];
static CatItem publicacao;
static CatFileira fileiraPublicacao;
static int publicarNaMontagem, focoDesenhado;
static int pedidosRede;                       // termos diferentes pedidos aos addons
static const char *doCompanion, *doQR;        // o que o celular mandou
static const char *nomeFoco;
// Intercept only Spotlight's new temporary buffer, not catalogue allocations.
static int bufferFalhar, bufferPedidos, bufferLiberacoes, bufferVivos;
static void *bufferAtual;
static int ultimoItemLido;
static void *teste_sp_malloc(size_t bytes) {
  assert(bytes == sizeof(CatItem) * DESC_BUSCA_POR_ALVO);
  bufferPedidos++;
  if (bufferFalhar) return NULL;
  assert(!bufferAtual && !bufferVivos);
  bufferAtual = malloc(bytes);
  if (bufferAtual) bufferVivos++;
  return bufferAtual;
}
static void teste_sp_free(void *ptr) {
  if (!ptr) return;
  assert(ptr == bufferAtual && bufferVivos == 1);
  free(ptr); bufferAtual = NULL; bufferVivos--; bufferLiberacoes++;
}
static void bufferZerar(void) {
  assert(!bufferAtual && !bufferVivos);
  bufferFalhar = bufferPedidos = bufferLiberacoes = 0;
  ultimoItemLido = -1;
}
void teste_buscar(const char *t) {
  montagens++; pedidosRede += strcmp(t, termo) != 0;
  snprintf(termo, sizeof termo, "%s", t);
}
static int entregarTexto(const char **de, char *dst, size_t n) {
  if (!*de) return 0;
  snprintf(dst, n, "%s", *de); *de = NULL;
  return 1;
}
int teste_companion(char *dst, size_t n) { return entregarTexto(&doCompanion, dst, n); }
int teste_celb(int dono, char *dst, size_t n) { return dono == CELB_SPOT && entregarTexto(&doQR, dst, n); }
int teste_alvos(void) { return nAlvosTeste; }
int teste_n(int a, const char *t) { return !strcmp(t, termo) ? quant[a] : 0; }
int teste_item(int a, int i, CatItem *it) {
  assert(a >= 0 && a < 7 && i >= 0 && i <= DESC_BUSCA_POR_ALVO);
  if (i >= quant[a]) return 0;
  if (i > ultimoItemLido) ultimoItemLido = i;
  *it = rem[a][i]; return 1;
}
int teste_total(const char *t) {
  int n = 0;
  for (int a = 0; a < nAlvosTeste; a++) n += teste_n(a, t);
  return n;
}
int teste_buscando(void) {
  // Intercala uma publicacao real depois de montar os grupos, antes de
  // remontar registrar as versoes. Determinista, sem corrida de threads.
  if (publicarNaMontagem) {
    publicarNaMontagem = 0;
    cat_definir_tudo(&publicacao, 1, &fileiraPublicacao, 1);
  }
  return 0;
}
int teste_geracao(void) { return 1; }
void teste_pessoas_pedir(const char *t, unsigned a) { (void)t; (void)a; }
void teste_pessoas_atualizar(unsigned a) { (void)a; }
int teste_pessoas_n(const char *t) { (void)t; return 0; }
unsigned teste_pessoas_geracao(void) { return 0; }
void teste_guia(void) {}
static int fichas, fichaIdx = -1;
void teste_ficha(const int *idx, int n) { fichas += n; fichaIdx = idx[0]; }
void teste_logo(const char *url, const char *nome, GfxRect r, float w, float h, float c, float a) {
  (void)url; (void)nome; (void)r; (void)w; (void)h; (void)c; (void)a;
}
void teste_sem_recorte(void) {}
void teste_cor(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)a;
}
TxtLinha teste_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  if (nomeFoco && !strcmp(s, nomeFoco)) focoDesenhado++;
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)a;
  return (TxtLinha){0, 100, 20, 0, 0};
}
TxtLinha teste_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  if (e == TXT_ILHA_GENERO) snprintf(generoDesenhado, sizeof generoDesenhado, "%s", s);
  (void)w; return teste_linha(e, s, r, g, b, a);
}
void teste_texto(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
float teste_tracking(TxtEstilo e, const char *s, int r, int g, int b,
                     float x, float y, float a, float tracking) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a; (void)tracking;
  return 100;
}
void teste_recorte(float x, float y, float w, float h) {
  (void)x; (void)w; fimRecorte = y + h;
}
GLuint teste_tex(const char *url, float w) { (void)url; (void)w; return 0; }
int teste_tex_falhou(const char *url) { (void)url; return 0; }
void teste_esqueleto(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  (void)raio; (void)cr; (void)cg; (void)cb; (void)a;
  artes++;
  if (r.y + r.h > fimRecorte + 0.1f) cortadas++;
}
void perfilCarregadoTeste(void);
static void check(int ok, const char *msg) {
  printf("%s %s\n", ok ? "PASS" : "FAIL", msg);
  if (!ok) falhas++;
}
static CatItem item(const char *id, const char *tipo, const char *ano, int nota) {
  CatItem c = {0};
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  snprintf(c.titulo, sizeof c.titulo, "Silo");
  snprintf(c.meta, sizeof c.meta, "%s", ano);
  snprintf(c.poster, sizeof c.poster, "poster-%s", id);
  snprintf(c.backdrop, sizeof c.backdrop, "fundo-%s", id);
  c.nota = nota;
  return c;
}
static void montar(void) {
  spot_abrir(0);
  snprintf(consulta, sizeof consulta, "silo"); nConsulta = 4;
  remontar();
}
static void assentar(void) {
  for (int i = 0; i < 180; i++) spot_atualizar(1.0f / 60, (unsigned)i);
}
static const char *topoId(void) { return cat_item(lin[1].ref)->imdb; }
static void focoImediato(int tipo, const char *msg) {
  int ultimo = nLin - 1;
  Linha antes = lin[ultimo];
  painel = P_LISTA; focoL = ultimo - 1;
  scrollY = scrollAlvo = velY = 0;
  assentar();
  lin[ultimo].tipo = tipo;
  strcpy(lin[ultimo].t1, "Alvo do foco");
  nomeFoco = lin[ultimo].t1; focoDesenhado = 0;
  // A lista da TV mostra mais linhas desde o lote 2: a ultima vai para fora da janela.
  lin[ultimo].y = fmaxf(lin[ultimo].y, tvAlto() + 10.0f);
  assert(lin[ultimo].y + lin[ultimo].h - scrollY > listaVisivel());
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_DOWN;
  spot_evento(&e);
  spot_atualizar(1.0f / 60, 200);
  desenhaLista(0, 1);
  float y = SP_CORPO_Y + SP_CPAD_T + lin[ultimo].y - scrollY + (1 - entraLin[ultimo]) * 10;
  check(focoL == ultimo && focoDesenhado && y + lin[ultimo].h <= fimRecorte + .1f, msg);
  nomeFoco = NULL; lin[ultimo] = antes;
}

static int visivelId(const char *id) {
  int n = 0;
  for (int i = 0; i < nLin; i++) {
    if (lin[i].tipo != L_TOPO && lin[i].tipo != L_TITULO) continue;
    const CatItem *c = cat_item(lin[i].ref);
    if (c && !strcmp(c->imdb, id)) n++;
  }
  return n;
}
static void janelaCompartilhada(void) {
  CatItem base = item("ttJanelaBase", "movie", "2000", 0);
  strcpy(base.titulo, "Outro");
  memset(quant, 0, sizeof quant); nAlvosTeste = 1;
  // Both old overflow position14 and the new last admitted position24.
  for (int pos = 13; pos <= 23; pos += 10) {
    quant[0] = DESC_BUSCA_POR_ALVO + 1;
    for (int i = 0; i <= DESC_BUSCA_POR_ALVO; i++) {
      char id[32]; snprintf(id, sizeof id, "ttJanela%d", i);
      rem[0][i] = item(id, "movie", "2015", 0);
      snprintf(rem[0][i].titulo, sizeof rem[0][i].titulo, "Silo parcial %d", i);
    }
    rem[0][pos] = item("tmdb:11436", "series", "2006", 0);
    rem[0][DESC_BUSCA_POR_ALVO] = item("ttFora25", "series", "2025", 0);
    cat_definir_tudo(&base, 1, NULL, 0); bufferZerar(); montar();
    check(!strcmp(topoId(), "tmdb:11436") && visivelId("tmdb:11436") == 1,
          pos == 13 ? "#555: identidade nao IMDb na posicao14 entra no ranking"
                    : "#555: identidade nao IMDb na posicao24 entra no ranking");
    check(ultimoItemLido == 23 && cat_indice_por_imdb("ttFora25") < 0 && cat_n() == 25,
          "#555: posicao25 fica fora; janela admite exatamente24 resultados");
    check(bufferPedidos == 1 && bufferLiberacoes == 1 && !bufferVivos,
          "#555: lote remoto temporario e liberado depois da montagem");
  }
  // All seven targets participate before the unchanged global ranking cap.
  nAlvosTeste = 7;
  for (int a = 0; a < 7; a++) {
    quant[a] = DESC_BUSCA_POR_ALVO;
    for (int i = 0; i < DESC_BUSCA_POR_ALVO; i++) {
      char id[32]; snprintf(id, sizeof id, "ttLargo%d_%d", a, i);
      rem[a][i] = item(id, "movie", "2015", 0);
      snprintf(rem[a][i].titulo, sizeof rem[a][i].titulo, "Silo parcial %d-%d", a, i);
    }
  }
  rem[6][23] = item("tmdb:11436", "series", "2006", 0);
  cat_definir_tudo(&base, 1, NULL, 0); bufferZerar(); montar();
  check(!strcmp(topoId(), "tmdb:11436") && cat_n() == 169,
        "#555: exato no ultimo alvo/posicao24 vence depois de168 candidatos");
  check(bufferPedidos == 1 && bufferLiberacoes == 1 && !bufferVivos,
        "#555: um unico lote e reutilizado entre todos os alvos");
  // Existing alias policy: retain a regional remake with a different year;
  // collapse only the equal-name/type/year alternate ID into its IMDb item.
  memset(quant, 0, sizeof quant); nAlvosTeste = 2;
  quant[0] = 3; quant[1] = 1;
  rem[0][0] = item("tmdb:11436", "series", "2006", 0);
  rem[0][1] = item("ttRemake2015", "series", "2015", 0);
  rem[0][2] = item("tvdb:remake", "series", "2015", 0);
  rem[1][0] = rem[0][0];
  cat_definir_tudo(&base, 1, NULL, 0); bufferZerar(); montar();
  check(visivelId("tmdb:11436") == 1 && visivelId("ttRemake2015") == 1 &&
        !visivelId("tvdb:remake"),
        "#555: anos distintos preservam remake; alias equivalente e repeticao nao duplicam");
  rem[0][0].meta[0] = 0; quant[0] = 2; quant[1] = 0;
  cat_definir_tudo(&base, 1, NULL, 0); bufferZerar(); montar();
  check(!visivelId("tmdb:11436") && visivelId("ttRemake2015") == 1,
        "#555: alias sem ano conserva a politica existente de preferir IMDb");
  // No new remote items: cached and local results need no temporary buffer.
  CatItem conhecido = item("ttConhecido", "movie", "2015", 0);
  conhecido.naLista = 1;
  quant[0] = 0;
  cat_definir_tudo(&conhecido, 1, NULL, 0); bufferZerar(); montar();
  check(visivelId(conhecido.imdb) == 1 && !bufferPedidos && !bufferLiberacoes,
        "#555: consulta apenas local nao aloca lote remoto");
  quant[0] = 1; rem[0][0] = conhecido;
  cat_definir_tudo(&conhecido, 1, NULL, 0); bufferZerar(); montar();
  check(visivelId(conhecido.imdb) == 1 && !bufferPedidos && !bufferLiberacoes,
        "#555: resultado remoto ja indexado nao aloca lote");
  // A real failed buffer allocation omits only uncached remote candidates.
  quant[0] = 2;
  rem[0][0] = item("tmdb:novo", "series", "2023", 0);
  rem[0][1] = conhecido;
  cat_definir_tudo(&conhecido, 1, NULL, 0); bufferZerar(); bufferFalhar = 1; montar();
  check(visivelId(conhecido.imdb) == 1 && cat_indice_por_imdb("tmdb:novo") < 0 &&
        bufferPedidos == 1 && !bufferLiberacoes && !bufferVivos,
        "#555: falta de memoria preserva resultado indexado e nao publica indice invalido");
  bufferZerar(); montar();
  check(visivelId("tmdb:novo") == 1 && visivelId(conhecido.imdb) == 1 &&
        bufferPedidos == 1 && bufferLiberacoes == 1 && !bufferVivos,
        "#555: montagem seguinte recupera o remoto e libera o lote");
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER | SDL_INIT_EVENTS) == 0);
  dados_iniciar(getenv("NUVIO_DADOS")); ajustes_iniciar();
  cat_quadro();
  // The poster service applies to Spotlight cards like any portrait card
  // (#708, fd438a50b); the top row keeps the result's own background.
  PosterProvCfg pp = {0}; pp.prov = PP_MODELO;
  strcpy(pp.modelo, "https://posters.example/{imdb}.jpg");
  posterprov_configurar(&pp);
  CatItem arteItem = item("tt14688458", "series", "2023", 81);
  const char *prov = "https://posters.example/tt14688458.jpg";
  check(!strcmp(arteDe(&arteItem, 0), prov), "linha usa o servico de posteres com provedor ligado");
  check(!strcmp(arteDe(&arteItem, 1), arteItem.backdrop), "topo preserva background do resultado");
  arteItem.backdrop[0] = 0;
  check(!strcmp(arteDe(&arteItem, 1), prov), "topo sem fundo usa o servico de posteres");
  posterprov_configurar(&(PosterProvCfg){0});
  check(!strcmp(arteDe(&arteItem, 0), arteItem.poster), "sem provedor a linha usa o poster do resultado");
  strcpy(arteItem.backdrop, "fundo-do-resultado"); arteItem.poster[0] = 0;
  check(!strcmp(arteDe(&arteItem, 0), arteItem.backdrop), "linha sem poster nem provedor usa o fundo");
  posterprov_configurar(&pp);
  arteItem.backdrop[0] = 0;
  check(!strcmp(arteDe(&arteItem, 0), "https://posters.example/tt14688458.jpg"), "provedor por ID so quando resultado nao tem arte");
  arteItem = item("tt14688458", "series", "2023", 81);
  strcpy(arteItem.backdrop, arteItem.poster);
  cat_definir_tudo(&arteItem, 1, NULL, 0); nLin = 0; linhaTitulo(L_TOPO, 0);
  check(!lin[0].paisagem && !strcmp(lin[0].arte, arteItem.poster), "poster copiado para backdrop continua retrato");
  memset(&pp, 0, sizeof pp); posterprov_configurar(&pp);
  rem[0][0] = item("tt2015", "movie", "2015", 89);
  rem[0][1] = item("tt2021", "movie", "2021", 60);
  rem[0][2] = item("tt2014", "movie", "2014", 72);
  rem[1][0] = item("tt2023", "series", "2023", 81);
  quant[0] = 3; quant[1] = 1;
  CatItem serie = rem[1][0];
  CatFileira cw = {0};
  strcpy(cw.chave, "continue_watching"); cw.n = 1;
  cat_definir_tudo(&serie, 1, &cw, 1);
  montar();
  check(!strcmp(topoId(), serie.imdb), "Continuar assistindo vence homonimo do primeiro alvo");

  serie.naLista = 1;
  cat_definir_tudo(&serie, 1, NULL, 0); montar();
  check(!strcmp(topoId(), serie.imdb), "biblioteca fora das fileiras vence nota 8.9");
  // Ausente da resposta remota tambem precisa aparecer.
  quant[1] = 0; cat_definir_tudo(&serie, 1, NULL, 0); montar();
  check(!strcmp(topoId(), serie.imdb), "biblioteca local sem resposta remota");
  quant[1] = 1;

  // Live/channel catalog entries are their own Spotlight group, never title
  // results. Custom plural types used to enter here once CatItem preserved them.
  CatItem canalLongo = item("ttCanalLongo", "channels", "2024", 0);
  rem[0][0] = canalLongo;
  quant[0] = 1; quant[1] = 0;
  cat_definir_tudo(&serie, 1, NULL, 0);
  montar();
  check(!visivelId("ttCanalLongo"), "tipo channels nao entra nos resultados de titulos");
  rem[0][0] = item("tt2015", "movie", "2015", 89);
  quant[0] = 3; quant[1] = 1;

  strcpy(serie.titulo, "Silo extra");
  strcpy(rem[1][0].titulo, "Silo extra");
  cat_definir_tudo(&serie, 1, &cw, 1); montar();
  check(!strcmp(topoId(), "tt2015"), "titulo exato precede titulo pessoal parcial");
  strcpy(rem[1][0].titulo, "Silo");

  // O salvo parcial nao pode esgotar as vagas antes do exato na fileira.
  static CatItem cheios[65];
  for (int i = 0; i < 65; i++) {
    char id[32]; snprintf(id, sizeof id, "ttCheio%d", i);
    cheios[i] = item(id, "movie", "2020", 0);
    if (i < 64) {
      snprintf(cheios[i].titulo, sizeof cheios[i].titulo, "Silo parcial %d", i);
      cheios[i].naLista = 1;
    }
  }
  quant[0] = quant[1] = 0;
  CatFileira exato = {0}; exato.ini = 64; exato.n = 1;
  cat_definir_tudo(cheios, 65, &exato, 1); montar();
  check(!strcmp(topoId(), "ttCheio64"), "exato local sobrevive a 64 salvos parciais antes das fileiras");
  quant[0] = 3; quant[1] = 1;

  // Sem dado pessoal: ordem da fonte, sem usar nota como popularidade.
  CatItem base = item("ttBase", "movie", "2000", 0);
  strcpy(base.titulo, "Outro");
  cat_definir_tudo(&base, 1, NULL, 0); montar();
  check(!strcmp(topoId(), "tt2015"), "ordem da fonte preservada sem popularidade conhecida");
  for (int i = 0; i < nLin; i++) if (lin[i].tipo == L_TOPO || lin[i].tipo == L_TITULO) {
    const CatItem *c = cat_item(lin[i].ref);
    check(!strcmp(lin[i].arte, lin[i].tipo == L_TOPO ? c->backdrop : c->poster),
          "arte copiada do mesmo titulo depois de ordenar");
  }
  painel = P_LISTA; focoL = 1; assentar();
  cortadas = artes = 0; desenhaLista(0, 1);
  check(artes > 0 && cortadas == 0, "nenhum poster parcial invade o rodape a 130%");
  focoImediato(L_TITULO, "titulo focado desenhado inteiro no primeiro quadro apos Baixo");
  focoImediato(L_PESSOA, "pessoa focada desenhada inteira no primeiro quadro apos Baixo");
  focoImediato(L_CANAL, "canal focado desenhado inteiro no primeiro quadro apos Baixo");
  focoL = nLin - 1; assentar();
  cortadas = artes = 0; desenhaLista(0, 1);
  check(artes > 0 && cortadas == 0 &&
        lin[focoL].y + lin[focoL].h - scrollY <= listaVisivel() + .1f,
        "ultima linha inteira ao navegar para baixo");

  // Sem rede: publicacao do catalogo desloca o indice e muda a arte.
  quant[0] = quant[1] = 0;
  CatItem lote[2] = { item("ttA", "series", "2023", 81), item("ttB", "movie", "2015", 89) };
  strcpy(lote[0].genero, "Drama");
  cw.n = 1; cat_definir_tudo(lote, 1, &cw, 1); montar();
  lote[1] = lote[0]; lote[0] = rem[0][0]; cw.ini = 1;
  strcpy(lote[0].genero, "Documentary");
  strcpy(lote[1].backdrop, "fundo-novo-A");
  cat_definir_tudo(lote, 2, &cw, 1);
  kbAnim = 1;   // na TV o genero aparece no melhor resultado grande (teclado aberto)
  desenhaLinha(1, 0, 0, 1);
  kbAnim = 0;
  check(!strcmp(generoDesenhado, "Drama"), "publicacao entre update e desenho nao mistura titulo e genero");
  spot_atualizar(.016f, 1);
  spot_atualizar(.016f, 5000);   // passado o prazo do TMDB, que aqui nao responde
  check(lin[1].ref == 1 && !strcmp(lin[1].arte, "fundo-novo-A"),
        "revisao do catalogo atualiza indice e arte sem nova consulta");

  publicacao = lote[1]; fileiraPublicacao = cw; fileiraPublicacao.ini = 0;
  strcpy(publicacao.backdrop, "fundo-publicado-durante-montagem");
  publicarNaMontagem = 1;
  remontar();
  assert(!publicarNaMontagem && !strcmp(lin[1].arte, "fundo-novo-A"));
  spot_atualizar(.016f, 6000);
  check(lin[1].ref == 0 && !strcmp(lin[1].arte, publicacao.backdrop),
        "publicacao durante montagem e observada no quadro seguinte");
  // OK chega antes do proximo atualizar (ordem dos eventos no app).
  cw.ini = 0; cat_definir_tudo(&lote[1], 1, &cw, 1); montar();
  cw.ini = 1; cat_definir_tudo(lote, 2, &cw, 1);
  acionar(1);
  SpotPedido p;
  check(spot_pediu(&p) && p.indice == 1, "OK entre publicacao e quadro abre a identidade escolhida");

  // Resultado sem ID nao pode alimentar a revisao que dispara outra montagem.
  rem[0][0] = item("", "movie", "2024", 0);
  quant[0] = 1; quant[1] = 0;
  cat_definir_tudo(&base, 1, NULL, 0);
  spot_abrir(0);
  snprintf(consulta, sizeof consulta, "silo"); nConsulta = 4;
  int nAntes = cat_n();
  unsigned revAntes = cat_revisao_itens();
  montagens = 0;
  remontar();
  for (int i = 0; i < 120; i++) {
    cat_quadro();
    spot_atualizar(1.0f / 60, (unsigned)i);
  }
  check(montagens == 1, "remoto sem ID: uma montagem em 120 quadros");
  check(cat_n() == nAntes && cat_revisao_itens() == revAntes,
        "remoto sem ID: catalogo e revisao nao crescem");

  // #405: A BUSCA RAPIDA NAO LISTA TODOS OS RESULTADOS. O dono da issue tem
  // 7 alvos de busca; a tela de Busca aceita 12 itens por catalogo e a caixa
  // rapida aceitava so 8 — um resultado homonimo (uma "Silo" de 2015 e a de
  // 2023 vem nas mesmas respostas) atras do 8o lugar do addon nao aparecia.
  // O corte tem de ser o mesmo 12 por alvo (BU_MAX_POR_FIL) e o teto de 40
  // soma tem de acompanhar: 7 alvos x 12 sao 84, fora do 40 algum nao entra.
  quant[0] = 12; quant[1] = 0;
  for (int i = 0; i < 12; i++) {
    char id[24]; snprintf(id, sizeof id, "ttSiloPar%d", i);
    rem[0][i] = item(id, "movie", "2015", 0);
    if (i < 11) snprintf(rem[0][i].titulo, sizeof rem[0][i].titulo,
                       "Silo parcial %d", i);
  }
  // O exato no 12o lugar da resposta do addon (ultimo que a Busca guarda).
  rem[0][11] = item("tt14688458", "series", "2023", 81);
  strcpy(rem[0][11].titulo, "Silo");
  cat_definir_tudo(&base, 1, NULL, 0);
  montar();
  { int achou = 0;
    for (int i = 0; i < nLin; i++)
      if ((lin[i].tipo == L_TOPO || lin[i].tipo == L_TITULO) &&
          !strcmp(cat_item(lin[i].ref)->imdb, "tt14688458")) achou = 1;
    check(achou, "#405: o 13o resultado do alvo tambem aparece na busca rapida"); }
  quant[1] = 1;

  // #405: o teto global so vale depois de ranquear todos os alvos.
  nAlvosTeste = 7;
  for (int a = 0; a < 7; a++) {
    quant[a] = 12;
    for (int i = 0; i < 12; i++) {
      char id[32]; snprintf(id, sizeof id, "ttAlvo%dItem%d", a, i);
      rem[a][i] = item(id, "movie", "2015", 0);
      snprintf(rem[a][i].titulo, sizeof rem[a][i].titulo, "Silo parcial %d-%d", a, i);
    }
  }
  rem[6][11] = item("tt14688458", "series", "2023", 81);
  cat_definir_tudo(&base, 1, NULL, 0);
  montar();
  { int presente = 0;
    for (int i = 0; i < nLin; i++)
      if ((lin[i].tipo == L_TOPO || lin[i].tipo == L_TITULO) &&
          !strcmp(cat_item(lin[i].ref)->imdb, "tt14688458")) presente = 1;
    printf("#405: presente=%d, indexado=%d\n", presente, cat_indice_por_imdb("tt14688458"));
    check(presente, "#405: exato do 7o alvo presente entre 84 titulos distintos");
    check(!strcmp(topoId(), "tt14688458"), "#405: exato do 7o alvo ranqueado em primeiro"); }

  janelaCompartilhada();

  st_teste_ligar(1);
  spot_abrir(0);
  spot_texto_externo("silo");
  entrarLista();
  st_teste_evento("Dsilo");
  lerSistema();
  check(st_estado() == ST_PARADO && painel == P_LISTA && !kbAberto,
        "native submit hides both keyboards before browsing results");
  SDL_Event back = {0}; back.type = SDL_KEYDOWN; back.key.keysym.sym = SDLK_AC_BACK;
  spot_evento(&back);
  check(spot_aberto() && painel == P_CAMPO && st_estado() == ST_DIGITANDO,
        "Back from native results restores focused field and IME");
  spot_fechar(); st_teste_ligar(0);

  // TEXTO DE FORA DO TECLADO DO APP: letra a letra (celular pareado, teclado do
  // sistema) respeita a pausa; o texto pronto (Concluir, envio do QR) busca na hora.
  { static const char *const letras[] = { "si", "sil", "silo" }, *const sis[] = { "Tsi", "Tsil", "Tsilo" };
    nAlvosTeste = 1; quant[0] = 1; quant[1] = 0; rem[0][0] = item("ttPausa", "series", "2023", 81);
    for (int modo = 0; modo < 2; modo++) {   // 0 = celular pareado, 1 = teclado do sistema
      Uint32 t = 100000u + (Uint32)modo * 10000u;
      termo[0] = 0; aberto = 0; spot_abrir(0); spot_atualizar(1.0f / 60, t); pedidosRede = 0;
      if (modo) { st_teste_ligar(1); abrirTecladoSis(); }
      for (int i = 0; i < 3; i++) {
        if (modo) st_teste_evento(sis[i]); else doCompanion = letras[i];
        spot_atualizar(1.0f / 60, t += 100u);
      }
      check(!strcmp(consulta, "silo") && !pedidosRede, modo ? "teclado do sistema: sem pedido entre as letras" : "celular: sem pedido entre as letras");
      if (modo) {
        st_teste_evento("Dsilo"); spot_atualizar(1.0f / 60, t += 16u);
        check(pedidosRede == 1 && !strcmp(termo, "silo"), "Concluir dentro da pausa busca na hora");
        st_teste_ligar(0);
      } else {
        spot_atualizar(1.0f / 60, t += SP_PAUSA_MS);
        check(pedidosRede == 1 && !strcmp(termo, "silo"), "celular: um pedido com o texto parado");
      }
      for (int q = 0; q < 100; q++) spot_atualizar(1.0f / 60, t += 16u);
      check(pedidosRede == 1 && painel == P_LISTA && !strcmp(montada, "silo"), "o foco vai para os resultados");
    }
    termo[0] = 0; aberto = 0; spot_abrir(0); spot_atualizar(1.0f / 60, 130000u); pedidosRede = 0;
    quant[0] = 0; doQR = "zzqr"; spot_atualizar(1.0f / 60, 130016u);   // nada parecido no catalogo local
    check(pedidosRede == 1 && painel == P_CAMPO, "envio do QR busca na hora");
    quant[0] = 1;
    for (int q = 0; q < 100; q++) spot_atualizar(1.0f / 60, 130032u + (Uint32)q * 16u);
    check(painel == P_LISTA, "resposta que chega depois do envio leva o foco");
    nAlvosTeste = 2; spot_fechar(); }

  // TECLADO COMUM COM A BUSCA (lote 2): o campo nao anda, a ilha do teclado tem a
  // mesma altura em qualquer alfabeto e nenhuma tecla sai dela.
  { aberto = 0; spot_abrir(0);
    ESCALA_MIN_INI(SP_ESCALA_MIN);
    const float bx = SP_BX, bw = SP_BW, alt = alturaTeclado();
    int dentro = 1, juntas = 1, seis = 1;
    okCampo();
    for (int q = 0; q < 60; q++) spot_atualizar(1.0f / 60, (unsigned)q);
    check(kbAberto && SP_BX == bx && SP_BW == bw, "abrir o teclado nao move nem alarga o campo");
    check(SP_CORPO_Y + corpoAlvo() <= NV_TELA_H, "a ilha do teclado cabe na tela");
    for (int passo = 0; passo < 4; passo++) {   // latino, arabe, cirilico (ou o inverso), sinais
      if (passo == 3) { pagSim = 1; kbMontar(); }
      seis &= kbFil == 6 && alturaTeclado() == alt;
      for (int f = 0; f <= kbFil; f++) {
        float dir = 0;
        for (int c = 0; c < kbColunas(f); c++) {
          GfxRect t = teclaRect(f, c);
          dentro &= t.w > 0 && t.x >= SP_KB_X - .1f && t.x + t.w <= SP_KB_X + SP_KB_W + .1f;
          dir = fmaxf(dir, t.x + t.w);
        }
        if (f == 0 || f == kbFil) juntas &= fabsf(dir - (SP_KB_X + SP_KB_W)) < .2f;
      }
      if (passo < 2) { kbF = kbFil; kbC = 4; aplicarTecla(); }
      if (passo == 2) { kbF = kbFil; kbC = 4; aplicarTecla(); check(layoutKb == KB_LAYOUT_LATINO, "tres trocas voltam ao latino"); }
    }
    check(seis, "todo alfabeto usa seis fileiras e a mesma altura");
    check(dentro && juntas, "teclas dentro da ilha e fileiras ate a borda");
    kbF = kbFil; kbC = 3; aplicarTecla(); check(!pagSim, "abc sai da pagina de sinais");
    layoutKb = KB_LAYOUT_ARABE; kbMontar(); kbF = 0; kbC = 0;
    kbMover(-1, 0); check(kbC == 1, "arabe: Esquerda segue o desenho");
    aplicarTecla(); check(!strcmp(consulta, "\xd8\xa8"), "arabe digita a letra em foco");
    // PREVIA (prancha "resultado em foco"): toma o lugar do teclado, um de cada vez.
    layoutKb = KB_LAYOUT_LATINO; kbMontar();
    quant[0] = 2; quant[1] = 0;
    rem[0][0] = item("ttPrevA", "movie", "2021", 60); rem[0][1] = item("ttPrevB", "movie", "2015", 89);
    snprintf(consulta, sizeof consulta, "silo"); nConsulta = 4; remontar();
    { int junto = 0; float alto;
      for (int q = 0; q < 90; q++) spot_atualizar(1.0f / 60, 300u + (unsigned)q);
      alto = corpoH;
      check(kbAberto && prevA == 0, "com o teclado aberto nao ha previa");
      fichas = 0;
      entrarLista();
      for (int q = 0; q < 90; q++) { spot_atualizar(1.0f / 60, 400u + (unsigned)q); junto |= prevA > .3f && kbAnim > .3f; }
      check(!kbAberto && prevA == 1 && !strcmp(prevL.chave, lin[focoL].chave), "o resultado em foco vira a previa");
      check(!junto && corpoH > alto + SP_R(100) && fabsf(corpoH - tvAlto()) < 1.0f, "teclado e previa nao se sobrepoem e os resultados descem ate as dicas");
      check(SP_CORPO_Y + tvAlto() < NV_TELA_H - SP_R(71) - 14.0f - SP_R(8), "a ilha alta nao encosta nas dicas");
      { int nr = buscasrec_n(); const BuscaCapa *c;   // a capa segue o termo, sobrevive ao disco e sai com ele
        buscasrec_registrar("teste capa"); buscasrec_vestir("teste capa", "https://x/a.jpg", "Titulo", 0, 1);
        buscasrec_vestir("Teste Capa", "https://x/b.jpg", "Outro", 1, 0); c = buscasrec_capa(0);
        check(c && !strcmp(c->arte, "https://x/a.jpg") && !c->redonda, "capa: a primeira fica");
        perfilCarregadoTeste(); c = buscasrec_capa(0);
        check(c && !strcmp(c->sub, "Titulo"), "capa: relida do disco");
        buscasrec_vestir("nunca buscado", "https://x/c.jpg", "", 0, 1); buscasrec_remover(0);
        check(buscasrec_n() == nr || nr == BUSCASREC_MAX, "capa: remover o termo");
        buscasrec_registrar("teste capa"); check(!buscasrec_capa(0), "capa: saiu com o termo"); buscasrec_remover(0); }
      check(fabsf(lin[focoL].h - SP_R(80)) < .1f, "linha de 80 na tela");
      check(fichas == 1 && fichaIdx == lin[focoL].ref, "parar num titulo pede a ficha dele uma vez");
      { int f0 = fichas;   // correndo pela lista ninguem para: nenhum pedido
        for (int p = 0; p < 6; p++) { tvMover(0, p % 2 ? -1 : 1); for (int q = 0; q < 6; q++) spot_atualizar(1.0f / 60, 700u + (unsigned)(p * 6 + q)); }
        check(fichas == f0, "passar correndo nao pede ficha"); }
      { char quem[64]; float f0;   // resposta da rede com o foco na lista: nada pisca nem troca de lugar
        snprintf(quem, sizeof quem, "%s", lin[focoL].id); f0 = animLin[focoL];
        remontar();
        check(!strcmp(quem, lin[focoL].id) && animLin[focoL] == f0 && f0 > .5f, "remontar com o foco na lista nao apaga o foco");
        // e a mola segue dali ate assentar, sem recuar
        { float menor = f0; for (int q = 0; q < 30; q++) { spot_atualizar(1.0f / 60, 740u + (unsigned)q); if (animLin[focoL] < menor) menor = animLin[focoL]; }
          check(menor >= f0 && animLin[focoL] > .99f, "depois de remontar o foco assenta sem voltar atras"); } }
      { char antes[64]; int l0 = nLin;   // letra nova: a lista fica ate a proxima estar pronta
        snprintf(antes, sizeof antes, "%s", montada);
        snprintf(consulta, sizeof consulta, "silox"); nConsulta = 5; textoMudou();
        spot_atualizar(1.0f / 60, 20000u); spot_atualizar(1.0f / 60, 20100u);
        check(!strcmp(montada, antes) && nLin == l0, "entre uma letra e outra a lista nao some");
        snprintf(consulta, sizeof consulta, "silo"); nConsulta = 4;
        spot_atualizar(1.0f / 60, 20200u); }
      { int antes = focoL; tvMover(0, 1); check(focoL > antes, "Baixo desce uma linha"); }
      { int vaza = 0, parou = 1;   // desce a lista toda, quadro a quadro
        quant[0] = 12;
        for (int i = 0; i < 12; i++) { char id[24]; snprintf(id, sizeof id, "ttRola%d", i); rem[0][i] = item(id, "movie", "2015", 50); }
        remontar();
        for (int p = 0; p < 14; p++) {
          tvMover(0, 1);
          for (int q = 0; q < 40; q++) {
            float vis = corpoH - SP_CPAD_T - SP_CPAD_B;
            spot_atualizar(1.0f / 60, 900u + (unsigned)(p * 40 + q));
            for (int i = 0; i < nLin; i++) {
              float y = lin[i].y - scrollY, b = tvBorda(y, lin[i].h, 0, vis);
              if (b > .01f && (y < -SP_ILHA_PAD || y + lin[i].h > vis + SP_ILHA_PAD)) vaza = 1;
              if (q == 39 && b > .01f && b < .97f) parou = 0;
            }
          }
        }
        check(!vaza, "rolando, nenhuma linha visivel passa da borda da ilha");
        check(parou && scrollY > 0, "em repouso so ha linhas inteiras"); }
      tvMover(-1, 0);
      check(kbAberto && painel == P_TECLADO, "Esquerda na lista reabre o teclado"); }
    { // O melhor titulo vem do ultimo addon: sobe se ninguem andou, fica no fim se andou.
      for (int andou = 0; andou < 2; andou++) {
        int topo = -1, extra = -1;
        quant[0] = 2; quant[1] = 0;
        rem[0][0] = item("ttParcA", "movie", "2015", 0); rem[0][1] = item("ttParcB", "movie", "2014", 0);
        snprintf(rem[0][0].titulo, sizeof rem[0][0].titulo, "Silo Um"); snprintf(rem[0][1].titulo, sizeof rem[0][1].titulo, "Silo Dois");
        snprintf(consulta, sizeof consulta, "sil"); nConsulta = 3; remontar();
        snprintf(consulta, sizeof consulta, "silo"); nConsulta = 4; remontar();
        painel = P_LISTA; focoL = 1; pendDesde = relogio; pendPediu = 1;
        if (andou) tvMover(0, 1);
        quant[1] = 1; rem[1][0] = item(andou ? "ttTarde2" : "ttTarde1", "series", "2023", 81);
        remontar();
        for (int i = 0; i < nLin; i++) if (!strncmp(lin[i].id, "ttTarde", 7)) { extra = i; break; }
        for (int i = 0; i < nLin; i++) if (!strcmp(lin[i].id, "ttParcA")) topo = i;
        if (!andou) check(extra >= 0 && extra < topo && focoL == 1, "melhor titulo atrasado sobe e o foco fica no primeiro");
        else check(extra > topo && topo >= 0, "depois de andar na lista a novidade entra no fim");
      } }
    { int preso = 0;   // termo sem resultado: "Buscando" sai mesmo se a rede nao muda nada
      quant[0] = quant[1] = 0;
      snprintf(consulta, sizeof consulta, "zzqx"); nConsulta = 4; painel = P_CAMPO; textoMudou();
      for (int q = 0; q < 200; q++) spot_atualizar(1.0f / 60, 40000u + (unsigned)q * 16u);
      for (int i = 0; i < nLin; i++) preso |= lin[i].tipo == L_AVISO && !lin[i].t2[0];
      check(!strcmp(montada, "zzqx") && !preso, "sem resultado: o aviso de busca nao fica preso"); }
    gfx_escala_txt_definir(1.5f);   // texto no maximo: a grade encolhe para caber
    { float base = SP_KB_Y + SP_KB_PASSO * (kbFil + 1) - SP_TECLA_GAP;
      check(base < NV_TELA_H && SP_CORPO_Y + corpoAlvo() <= NV_TELA_H + .1f &&
            SP_BX >= 0 && SP_LISTA_XF - SP_LISTA_X1 > 300, "texto a 150%: teclado e lista cabem na tela"); }
    gfx_escala_txt_definir(1.0f);
    ESCALA_MIN_FIM();
    spot_fechar(); }

  // CH− da LG (481 cru) fecha o Spotlight, como a AMARELA.
  { aberto = 1;
    SDL_Event ch = {0}; ch.type = SDL_KEYDOWN;
    ch.key.keysym.scancode = (SDL_Scancode)NV_SCANCODE_CH_DOWN;
    spot_evento(&ch);
    check(!spot_aberto(), "CH− (481) fecha o Spotlight"); }

  printf("RESULTADO: %d falhas\n", falhas);
  return falhas ? 1 : 0;
}
