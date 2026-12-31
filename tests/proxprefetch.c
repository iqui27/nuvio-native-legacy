#define NV_TEST_FONTE_PROPRIA
// Posplay + cache + addons reais; transporte controlado, sem rede/video/debrid.
#define main teste_vod_existente
#define rede_baixar transporte_fixture
#define FONTECACHE_VOD_SEM_PEDIR 1
#include "fontecache_vod.c"
#undef rede_baixar
#undef main
#include "posplay.h"
#include "catalogo.h"
#include "intro.h"
#include "rede.h"
#include "idbase.h"
#include "proximopreparo.h"
#include "juntos.h"

// TV sem sala ou política de movimento. O transporte do teste já tem
// bloqueio próprio e não instala um cancelador global.
int layout_modo_mobile(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return 0; }
int juntos_no_player(void) { return 0; }
int juntos_pode_controlar(void) { return 1; }
int juntos_ao_proximo(const char *alvo) { (void)alvo; abort(); }
RedePararEstado rede_parar_trocar(int (*parar)(void *), void *usuario) {
  (void)parar; (void)usuario; return (RedePararEstado){0};
}

// Intro HTTP is outside this metadata-prefetch fixture.
int rede_pedir(const RedePedido *pedido, RedeResposta *resposta) {
  (void)pedido; (void)resposta; abort();
}
void rede_resposta_limpar(RedeResposta *resposta) {
  (void)resposta; abort();
}
// No watch-together hold in this fixture: the next episode is never held.
int travaui_proximo_segura(const char *imdb, int idxCat, int t, int e) {
  (void)imdb; (void)idxCat; (void)t; (void)e; return 0;
}

static CatItem titulo;
static CatEp episodios[2];
static int preparar = 1, atualT = 1, atualE = 1, velocidade = 100;
static double posicao, duracao = 1200, credito;
static _Atomic int bloquear, entrou;
char *rede_baixar(const char *url, int timeout) {
  atomic_store(&entrou, 1);
  while (atomic_load(&bloquear)) usleep(1000);
  return transporte_fixture(url, timeout);
}
// addons.c fetches streams through the measured call; route it via the wrapper.
char *rede_baixar_medido(const char *url, int seconds, const char *const *headers, RedeMedida *m) {
  char *r = rede_baixar(url, seconds); (void)headers;
  *m = (RedeMedida){ .status = r ? 200 : 0 };
  return r;
}
const CatItem *cat_item(int i) { (void)i; return &titulo; }
int cat_indice_vivo(int i, const char *id) { (void)id; return i; }
int cat_n_episodios(int i) { (void)i; return 2; }
const CatEp *cat_episodio(int i, int e) { (void)i; return e >= 0 && e < 2 ? &episodios[e] : NULL; }
const CatEp *cat_episodios(int i, int *n) { (void)i; *n = 2; return episodios; }
int cat_id_stream(int i, int t, int e, char *dst, unsigned tam) {
  char base[64]; (void)i;
  if (e == 2 && episodios[1].vid[0]) { snprintf(dst, tam, "%s", episodios[1].vid); return 1; }
  idbase_copiar(titulo.imdb, base, sizeof base);
  snprintf(dst, tam, "%s:%d:%d", base, t, e); return 1;
}
int cat_indice_por_imdb(const char *id) { (void)id; return -1; }
void player_episodio_atual(int *t, int *e) { *t = atualT; *e = atualE; }
int player_velocidade_efetiva(void) { return velocidade; }
void player_aprender_creditos(void) {}
int ajustes_fonte_preparar(void) { return preparar; }
// A janela de video usa um controlador simulado. O de metadados e real.
static int videoLigado, agendados, renovados;
int ajustes_fonte_precarregar(void) { return videoLigado; }
int ajustes_fonte_manual(void) { return 0; }
int proximopreparo_agendar(int c, int t, int e, const char *atual, const char *alvo,
                          const FontecacheEscopo *escopo) {
  (void)c; (void)t; (void)e; (void)atual; (void)alvo; (void)escopo;
  assert(videoLigado && !strcmp(atual, "tt42:1:1") && !strcmp(alvo, "tt42:1:2"));
  agendados++; return 1;
}
void proximopreparo_passo(const char *atual) { (void)atual; }
static int cancelamentos556;
static uint64_t baseTeste;
int perfis_fonte_atual(uint64_t g) { return g >= baseTeste && g <= sessaoCache; }
int perfis_fonte_travar(uint64_t g) { return perfis_fonte_atual(g); }
uint64_t perfis_fonte_base(void) { return baseTeste; }
void proximopreparo_cancelar(void) { cancelamentos556++; }
int proximopreparo_renovar(const char *atual, const char *alvo) {
  (void)atual; (void)alvo;
  assert(videoLigado && !strcmp(atual, "tt42:1:1") && !strcmp(alvo, "tt42:1:2"));
  renovados++; return 1;
}
int ajustes_proximo_auto(void) { return 1; }
static int contagem = 5;
int ajustes_proximo_contagem(void) { return contagem; }
double video_creditos(void) { return credito; }
// A regra temporal real e exercitada tambem em tests/posplay.sh.
int player_janela_proximo(double antecedencia) {
  return posicao + antecedencia * velocidade / 100.0 >= (credito > 1 ? credito : duracao - 50);
}
int extras_n_relacionados(void) { return 0; }
const char *extras_relacionado_imdb(int i) { (void)i; return ""; }
const char *extras_relacionado_titulo(int i) { (void)i; return ""; }
const char *extras_relacionado_ano(int i) { (void)i; return ""; }
const char *extras_relacionado_poster(int i) { (void)i; return ""; }
void desc_pedir_titulo(const char *id) { (void)id; }
void desc_pedir_titulo_semente(const char *id, long tmdb, const char *tipo,
                               const char *nome, const char *ano, const char *poster) {
  (void)id; (void)tmdb; (void)tipo; (void)nome; (void)ano; (void)poster;
  assert(!"no related titles in this fixture");
}

static void quadro(double p, int serie) {
  posicao = p;
  posplay_atualizar(1, SDL_GetTicks(), p, duracao, serie, 0, player_janela_proximo(0));
}
static void iniciar(void) {
  posplay_fechar(); fontecache_vod_limpar();
  stream_definir_lista(NULL, 0); // cada cenario comeca no episodio anterior
  for (int i = 0; i < 10; i++) quadro(0, 1);
}
static void esperarPedido(int n) {
  for (int i = 0; i < 2000 && pedidos < n; i++) usleep(1000);
  assert(pedidos == n);
}
static void esperarFim(void) {
  int v = 1;
  for (int i = 0; i < 4000 && v; i++) {
    pthread_mutex_lock(&trava); v = vivo; pthread_mutex_unlock(&trava);
    if (v) usleep(1000);
  }
  assert(!v);
}
static int cacheProximo(void) {
  FontecacheEscopo e = escopo(); Stream *l = NULL; int n = 0; Uint32 idade;
  int r = fontecache_vod_pegar("tt42:1:2", "series", "", &e, &l, &n, &idade);
  free(l); return r == FC_ACERTO ? n : 0;
}
static void dispensar(int tecla) {
  SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = tecla;
  assert(posplay_evento(&e));
}
static void iniciarBloqueado(void) {
  iniciar(); atomic_store(&entrou, 0); atomic_store(&bloquear, 1);
  quadro(1140, 1);
  for (int i = 0; i < 2000 && !atomic_load(&entrou); i++) usleep(1000);
  assert(entrou);
}
static int extraModo;
static int extraSilenciosaModo, extraSilenciosaChamadas;
static int extraSilenciosaAtiva(void) { return extraSilenciosaModo != 0; }
static int extraSilenciosa(const char *id, const char *tipo, int (*c)(void *), void *ctx,
                          OrigemAviso aviso, void *u, void *saida) {
  Stream **l = saida;
  (void)id; (void)tipo; (void)c; (void)ctx;
  extraSilenciosaChamadas++;
  *l = NULL;
  if (extraSilenciosaModo == 1) return 0; // falha HTTP/TMDB, sem callbacks
  *l = calloc(1, sizeof **l); assert(*l);
  aviso(u, 2, "Recuperada", NULL, 1, NULL, 0);
  aviso(u, 2, "Recuperada", NULL, 2, *l, 1);
  return 1;
}
static int extraAtiva(void) { return extraModo != 0; }
static int extraFixture(const char *id, const char *tipo, int (*c)(void *), void *ctx,
                        OrigemAviso aviso, void *u, void *saida) {
  Stream **l = saida;
  (void)id; (void)tipo; (void)c; (void)ctx;
  *l = calloc(1, sizeof **l); assert(*l);
  aviso(u, 0, "Rapido", NULL, 1, NULL, 0);
  aviso(u, 1, "Lento", NULL, 1, NULL, 0);
  aviso(u, 0, "Rapido", NULL, 2, *l, 1);
  // Corte deixa Lento pendente (1), falha explicita (3), ou sucesso vazio (2).
  if (extraModo != 1) aviso(u, 1, "Lento", NULL, extraModo == 2 ? 3 : 2, NULL, 0);
  return 1;
}

static void testarContagem(void) {
  for (velocidade = 50; velocidade <= 200; velocidade *= 2) {
    for (int marcador = 0; marcador < 2; marcador++) {
      credito = marcador ? 1050 : 0;
      iniciar();
      int antes = pedidos, t, e;
      double inicio = (marcador ? 1050 : 1150) - 10 * velocidade / 100.0;
      quadro(inicio, 1); esperarFim(); assert(cacheProximo() == 2);
      // #470: a contagem comeca com o cartao e o pedido sai antes de qualquer
      // renovacao; a resposta do preparo ainda e valida nesse instante.
      int pediu = 0;
      for (double p = inicio + velocidade / 100.0; p <= 1200 && !pediu; p += velocidade / 100.0) {
        atomic_fetch_add(&relogio, 1000);
        quadro(p, 1); esperarFim();
        pediu = posplay_pediu_episodio(&t, &e);
      }
      assert(pediu && t == 1 && e == 2);
      assert(cacheProximo() == 2);
      int antesBusca = pedidos;
      posplay_fechar(); buscarTitulo("tt42:1:2", "series");
      assert(pedidos == antesBusca && nLista == 2);
      assert(pedidos == antes + 1); // so o preparo, nao polling
    }
  }
  velocidade = 100; credito = 0;
  // Seek direto ao fim: a primeira resposta ja cobre a transicao, sem renovar.
  iniciar();
  int antes = pedidos;
  for (int p = 1190; p <= 1200; p++) {
    atomic_fetch_add(&relogio, 1000);
    quadro(p, 1); esperarFim();
  }
  assert(cacheProximo() == 2 && pedidos == antes + 1);
  puts("PASS R2 TTL: contagem com/sem marcador, 0.5x/1x/2x e preparo tardio sem HTTP redundante");
}
static void testarExtras(void) {
  addons_definir_origem_extra(extraFixture, extraAtiva);
  addons_definir_origem_extra(extraSilenciosa, extraSilenciosaAtiva);
  for (int semAddon = 0; semAddon < 2; semAddon++) {
    if (semAddon) { addons_esquecer(); assert(addons_n() == 0); }
    for (extraModo = 1; extraModo <= 3; extraModo++) {
      iniciar(); quadro(1140, 1); esperarFim();
      if (extraModo == 3) assert(cacheProximo() == (semAddon ? 1 : 3));
      else assert(!cacheProximo()); // Rapido + Lento pendente nao e resposta completa
      if (extraModo != 3) {
        // A busca real ainda publica as fontes parciais, mas nunca as cacheia.
        buscarTitulo("tt42:1:2", "series");
        assert(nLista == (semAddon ? 1 : 3) && !cacheProximo());
      }
    }
    extraModo = 3; // outra origem conclui: nao pode encobrir a falha silenciosa
    extraSilenciosaModo = 1; extraSilenciosaChamadas = 0;
    iniciar(); quadro(1140, 1); esperarFim();
    if (cacheProximo()) {
      fputs("FAIL R3: origem extra retornou 0 sem callbacks e cache parcial foi aceito\n", stderr);
      abort();
    }
    assert(extraSilenciosaChamadas == 1);
    buscarTitulo("tt42:1:2", "series");
    assert(extraSilenciosaChamadas == 2 && nLista == (semAddon ? 1 : 3) && !cacheProximo());
    extraSilenciosaModo = 2; // recupera dentro do TTL, sem adiantar o relogio
    buscarTitulo("tt42:1:2", "series");
    assert(extraSilenciosaChamadas == 3 && nLista == (semAddon ? 2 : 4));
    assert(cacheProximo() == nLista);
    extraSilenciosaModo = 0;
  }
  extraModo = 0; listaAddon();
  puts("PASS R2 extras: corte/falha nao viram cache; resposta completa, inclusive vazia, permite cache");
  puts("PASS R3: retorno 0 sem callbacks nao cacheia; busca real recupera a origem dentro do TTL, com/sem addons");
}

int main(void) {
  int antes;
  strcpy(titulo.imdb, "tt42:1:1"); strcpy(titulo.tipo, "series");
  titulo.temporada = titulo.episodio = 1;
  for (int i = 0; i < 2; i++) {
    episodios[i].temporada = 1; episodios[i].episodio = i + 1;
    strcpy(episodios[i].data, "2020-01-01");
  }
  listaAddon();
  const char *caso = getenv("R2_CASO");
  if (!caso) {
    videoLigado = 1; credito = 1050;
    for (velocidade = 50; velocidade <= 200; velocidade *= 2) {
      iniciar(); agendados = renovados = 0;
      quadro(credito - 60 * velocidade / 100.0, 1);
      quadro(credito - 11 * velocidade / 100.0, 1);
      assert(agendados == 1 && !renovados);
      quadro(credito - 10 * velocidade / 100.0, 1);
      quadro(credito - 1, 1);
      assert(agendados == 1 && renovados == 1);
    }
    videoLigado = 0; velocidade = 100;
    puts("PASS video: renovacao unica antes do cartao, inclusive creditos longos");
    iniciar(); contagem = 60; antes = pedidos;
    quadro(1040, 1); esperarFim(); assert(cacheProximo() == 2);
    atomic_fetch_add(&relogio, 10000); quadro(1050, 1);
    atomic_fetch_add(&relogio, 49000); quadro(1099, 1); esperarFim();
    assert(!cacheProximo() && pedidos == antes + 1);
    atomic_fetch_add(&relogio, 1000); quadro(1100, 1); esperarFim();
    assert(cacheProximo() == 2 && pedidos == antes + 2);
    atomic_fetch_add(&relogio, 10000); quadro(1110, 1);
    assert(posplay_pediu_episodio(NULL, NULL) && cacheProximo() == 2 && pedidos == antes + 2);
    contagem = 5; credito = 0;
    puts("PASS metadados: contagem de 60 s renova uma vez a 10 s de Next, longe do fim fisico");
  }
  if (!caso || !strcmp(caso, "ttl")) testarContagem();
  if (!caso || !strcmp(caso, "extras")) testarExtras();
  if (caso) { addons_encerrar(); free(listaAtiva); return 0; }
  pedidos = 0; stream_definir_lista(NULL, 0);
  iniciar();
  quadro(1139, 1); assert(pedidos == 0);
  quadro(1140, 1); esperarPedido(1); esperarFim();
  assert(cacheProximo() == 2 && nLista == 0); // nenhuma publicacao no player
  for (int i = 0; i < 30; i++) quadro(1145, 1);
  assert(pedidos == 1);
  // O fluxo real fecha/abre o player ANTES de addons_buscar do proximo.
  quadro(1150, 1); dispensar(SDLK_RETURN);
  { int t, e; assert(posplay_pediu_episodio(&t, &e) && t == 1 && e == 2); }
  posplay_fechar(); posplay_fechar();
  buscarTitulo("tt42:1:2", "series");
  assert(pedidos == 1 && nLista == 2 && !strcmp(listaAlvo, "tt42:1:2"));
  puts("PASS: 10 s antes, uma vez, cache completo e busca real sem HTTP");

  antes = pedidos; credito = 1050; iniciar();
  quadro(1039, 1); assert(pedidos == antes);
  quadro(1040, 1); esperarPedido(antes + 1); esperarFim();
  assert(cacheProximo() == 2);
  credito = 0;
  puts("PASS: 10 s antes do marcador de creditos");

  antes = pedidos; preparar = 0; iniciar(); quadro(1140, 1);
  assert(pedidos == antes); preparar = 1;
  iniciar(); quadro(1140, 0); assert(pedidos == antes);
  iniciar(); strcpy(episodios[1].data, "2999-01-01"); quadro(1140, 1);
  assert(pedidos == antes);
  episodios[1].data[0] = 0; quadro(1140, 1); assert(pedidos == antes);
  strcpy(episodios[1].data, "2020-01-01");
  atualE = 2; iniciar(); quadro(1140, 1); assert(pedidos == antes); atualE = 1;
  iniciar(); posplay_fechar(); quadro(1140, 1); assert(pedidos == antes);
  strcpy(titulo.imdb, "jf:server:item"); iniciar(); quadro(1140, 1);
  assert(pedidos == antes); strcpy(titulo.imdb, "tt42:1:1");
  puts("PASS: ajuste, filme, futuro, data ausente, ultimo episodio, duracao instavel e servidor privado");

  // Fecha/dispensa/troca com HTTP ainda no ar: resultado tardio descartado.
  for (int modo = 0; modo < 8; modo++) {
    iniciarBloqueado();
    if (modo == 0) posplay_fechar();
    if (modo == 1 || modo == 2) { quadro(1150, 1); dispensar(modo == 1 ? SDLK_BACKSPACE : SDLK_DOWN); }
    if (modo == 3) { atualE = 2; quadro(1140, 1); }
    if (modo == 4) { addons_alternar(0); quadro(1140, 1); }
    if (modo == 5) { perfil = 2; quadro(1140, 1); }
    if (modo == 6) { preparar = 0; quadro(1140, 1); }
    if (modo == 7) { conta = "conta-b"; quadro(1140, 1); }
    atomic_store(&bloquear, 0); esperarFim();
    assert(cacheProximo() == 0);
    if (modo == 1 || modo == 2 || modo == 4 || modo == 5) {
      antes = pedidos; quadro(1150, 1); assert(pedidos == antes);
    }
    atualE = 1; perfil = 1; preparar = 1; conta = "conta-a";
    if (modo == 4) addons_alternar(0);
  }
  puts("PASS: fechamento, Voltar, Baixo, episodio, addons, perfil e ajuste cancelam resposta tardia");
  // O token renova com o proximo ja preparado: nada e pedido nem perdido.
  iniciar(); quadro(1140, 1); esperarFim(); assert(cacheProximo() == 2);
  antes = pedidos;
  { int c = cancelamentos556;
    sessaoCache++; quadro(1141, 1);
    assert(cancelamentos556 == c && cacheProximo() == 2 && pedidos == antes);
    baseTeste = ++sessaoCache; quadro(1142, 1);   // outro dono
    assert(cancelamentos556 == c + 1 && !cacheProximo()); }
  puts("PASS: token renovado conserva o proximo preparado; outro dono descarta");

  iniciar(); quadro(1140, 1); esperarFim(); assert(cacheProximo() == 2);
  quadro(1150, 1); dispensar(SDLK_BACKSPACE); assert(cacheProximo() == 0);
  antes = pedidos; quadro(1100, 1); quadro(1140, 1); assert(pedidos == antes);
  puts("PASS: dispensa remove cache pronto e seek nao duplica o gatilho");

  // Busca real nova cede o prefetch, sem adotar/trocar o alvo da UI.
  iniciarBloqueado();
  stream_definir_alvo("tt99"); addons_buscar("tt99", "movie");
  atomic_store(&bloquear, 0); esperarFim();
  for (int i = 0; i < 4000 && addons_estado() == ADD_BUSCANDO; i++) usleep(1000);
  assert(addons_estado() == ADD_PRONTO && !strcmp(listaAlvo, "tt99"));
  assert(cacheProximo() == 0);
  puts("PASS: prefetch cede a busca real sem alterar seu alvo");

  iniciar(); atomic_store(&bloquear, 1); atomic_store(&entrou, 0);
  stream_definir_alvo("tt100"); addons_buscar("tt100", "movie");
  antes = pedidos; quadro(1140, 1);
  pthread_mutex_lock(&trava); assert(!vivo); pthread_mutex_unlock(&trava);
  atomic_store(&bloquear, 0);
  for (int i = 0; i < 4000 && addons_estado() == ADD_BUSCANDO; i++) usleep(1000);
  assert(pedidos == antes + 1 && !strcmp(listaAlvo, "tt100"));
  quadro(1140, 1); esperarFim(); assert(cacheProximo() == 2);
  atomic_fetch_add(&relogio, FONTECACHE_VOD_VALIDADE_MS);
  assert(cacheProximo() == 0);
  puts("PASS: aguarda busca real ocupada; TTL original preservado");

  // O ID fornecido pelo catalogo e opaco: nao compor IMDb/T/E aqui.
  strcpy(titulo.imdb, "kitsu:42"); strcpy(episodios[1].vid, "kitsu:42:99");
  iniciar(); antes = pedidos; quadro(1140, 1); esperarFim();
  buscarTitulo("kitsu:42:99", "series");
  assert(pedidos == antes + 1 && !strcmp(listaAlvo, "kitsu:42:99"));
  episodios[1].vid[0] = 0; strcpy(titulo.imdb, "tt42:1:1");
  puts("PASS: ID opaco do catalogo reutilizado pela busca real");

  // #556: preparar e abrir S00E02 conserva a temporada, sem cair em S01.
  strcpy(titulo.imdb, "tt42:0:1"); titulo.temporada = atualT = 0;
  episodios[0].temporada = episodios[1].temporada = 0;
  iniciar(); antes = pedidos; quadro(1140, 1); esperarFim();
  { FontecacheEscopo e = escopo(); Stream *l = NULL; int n = 0; Uint32 idade;
    assert(fontecache_vod_pegar("tt42:0:2", "series", "", &e, &l, &n, &idade) == FC_ACERTO && n == 2);
    free(l); }
  quadro(1150, 1);
  { int antesCancelar = cancelamentos556;
    dispensar(SDLK_RETURN);
    assert(cancelamentos556 == antesCancelar); }
  { int t, e; assert(posplay_pediu_episodio(&t, &e) && t == 0 && e == 2); }
  buscarTitulo("tt42:0:2", "series");
  assert(pedidos == antes + 1 && !strcmp(listaAlvo, "tt42:0:2"));
  strcpy(titulo.imdb, "tt42:1:1"); titulo.temporada = atualT = 1;
  episodios[0].temporada = episodios[1].temporada = 1;

  fontesRede = 0; iniciar(); quadro(1140, 1); esperarFim(); assert(!cacheProximo());
  fontesRede = FONTECACHE_VOD_BYTES / sizeof(Stream) + 1;
  iniciar(); quadro(1140, 1); esperarFim(); assert(!cacheProximo()); fontesRede = 2;
  { AddonRemoto lista[2] = {0};
    unsigned avisos = addons_fora_do_ar(NULL, 0);
    strcpy(lista[0].url, "https://addon.invalid/manifest.json"); lista[0].ativo = 1;
    strcpy(lista[1].url, "https://erro.invalid/manifest.json"); lista[1].ativo = 1;
    addons_definir_lista(lista, 2); iniciar(); quadro(1140, 1); esperarFim();
    assert(!cacheProximo() && addons_fora_do_ar(NULL, 0) == avisos);
  }
  puts("PASS: vazio, lista acima do teto e resposta parcial nao entram no cache");
  addons_encerrar(); free(listaAtiva);
  puts("proxprefetch: PASS");
  return 0;
}
