// Fluxo 05 Lote 6 R3 (PR #1101): identidade e ciclo de vida do VOD do Guia
// pela entrada do app (guiaVodEntrada -> g5ui_play -> guiaTocarVod), com o
// Guia real ligado por tests/app_guia_vod_r3_guia.c. Sem HTTP: a busca de
// fontes e local e a lista "chega" por stream_definir_lista.
//   P1-1 filme e serie com o mesmo id Xtream: o checkpoint vai para a serie
//   P1-2 episodio de addon sem URL: o player recebe T/E e a V-19 abre (VOD=1)
//   P2-4 ponto salvo no disco com o item fora do catalogo em memoria
//   P2-5 a copia da sessao segue o episodio pedido (T1 e T0)
//   P2-6 a folha VOD compoe o fundo do Guia na rota do player
//   P2-7 cancelar no Guia e abrir pela Home: sem VOD=1, sem herdar o alvo
// -DR3_BASE compila contra a ponta anterior (fab37fee1) para a prova RED.
//   R4 show x movie de mesmo id, id de addon "<base>:T:E" (tmdb, kitsu, T0),
//   titulo da sessao do episodio, «Assistir mesmo assim» no Guia com a V-19
//   R5 desbloqueio do Guia nao sequestra o Play seguinte do detalhe de outro
//   titulo (Devin r4910818623), episodio absoluto "kitsu:41371:5" com a V-19
//   e V-19 que sobrevive ao remapeamento do indice vivo do player
#define addons_buscar r3Buscar
#define g5ui_fontes_vod_fundo r3Fundo
#define addons_estado r3Estado
#define sessao_logada r3Login
#define desc_sessao_aberta r3Desc
#define addons_buscar_legendas r3Leg
#define travaui_abrir_espera r3Trava
#define travarede_passo r3TravaRede
#include "trava.h"
#include "../src/app.c"
#undef addons_buscar
#undef g5ui_fontes_vod_fundo
#undef travaui_abrir_espera
extern int travaui_abrir_espera(int, int, int);
#ifdef R3_BASE
static void guiaVodEntrada(void) {
  CatItem item; char url[4096];
  if (aguardandoFonte != 2 && g5ui_play(&item, url, sizeof url)) guiaTocarVod(&item, url);
}
static void desenharFundoFolhaVod(void) {}
#endif
#include <assert.h>
#include "../src/intro.h"

void r3g_ok_addon(const char *id, const char *nome, int kind, int t, int e);
const char *r3g_fv_linha(void);
void r3g_ok_xtream_ep(const char *id, int t, int e);
void r3g_cw_recomecar_movie(const char *id, const char *nome);
void r3g_cw_recomecar_series(const char *id, const char *nome, int t, int e);
void r3g_cw_episodio_pronto(const char *id, const char *nome, int t, int e);
int r3g_recomecar_pendente(void);
void r3g_limpar_serie(void);

static char pedido[96];
static int pedidos, fundos, falhas, casos, tridx, trt, tre;
void r3TravaRede(Uint32 agora) { (void)agora; }
static int r3Ocupado;
AddEstado r3Estado(void) { return r3Ocupado ? ADD_BUSCANDO : ADD_PRONTO; }
int r3Login(void) { return 1; }
int r3Desc(void) { return 1; }
void r3Leg(const char *i, const char *t) { (void)i; (void)t; }
int r3Trava(int i, int t, int e) { tridx = i; trt = t; tre = e; return travaui_abrir_espera(i, t, e); }
void r3Buscar(const char *id, const char *tipo) { (void)tipo; snprintf(pedido, sizeof pedido, "%s", id); pedidos++; }
void r3Fundo(void) { fundos++; }
static int r3Intro(const char *url, char **body, int *status) { (void)url; *body = NULL; *status = 204; return 204; }
#define CHECK(c, m) do { casos++; if (c) printf("PASS: %s\n", m); else { falhas++; printf("FAIL: %s (linha %d)\n", m, __LINE__); } } while (0)

static const char *dir;
static void manual(int sim) {
  char path[512], txt[64];
  snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  snprintf(txt, sizeof txt, "escolherFonteManual %d\n", sim);
  FILE *f = fopen(path, "w"); if (!f) abort(); fputs(txt, f); fclose(f);
  ajustes_dir(dir);
}
static void chegaLista(void) {
  Stream s; memset(&s, 0, sizeof s);
  snprintf(s.rotulo, sizeof s.rotulo, "%s", "Fonte R3 1080p");
  snprintf(s.url, sizeof s.url, "%s", "http://fonte.invalid/r3.mkv");
  stream_definir_lista(&s, 1);
}
static void reiniciar(void) {
  stream_folha_vod(0, NULL); stream_invalidar("r3");
  limparFonteVOD(); novaGeracaoFonte(); limparFontePendente();
  if (player_aberto() || player_retido()) player_encerrar();
  aguardandoFonte = 0; pedidos = 0; pedido[0] = 0; fundos = 0;
}
static double posicao(const char *imdb, int t, int e) {
  char cid[64], k[96]; ProgRegistro r;
  prog_content_id(cid, sizeof cid, imdb, NULL, NULL); prog_chave(k, sizeof k, cid, t, e);
  return prog_por_chave(k, &r) ? r.posSeg : -1.0;
}
static CatItem xtream(const char *id, const char *tipo, const char *titulo, int t, int e, const char *nomeEp) {
  CatItem c; memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", id); snprintf(c.tipo, sizeof c.tipo, "%s", tipo);
  snprintf(c.titulo, sizeof c.titulo, "%s", titulo); snprintf(c.origem, sizeof c.origem, "%s", "xtream");
  c.temporada = t; c.episodio = e; snprintf(c.nomeEpisodio, sizeof c.nomeEpisodio, "%s", nomeEp ? nomeEp : "");
  return c;
}

static void casoMesmoId(void) {
  reiniciar(); manual(0);
  CatItem filme = xtream("g5-xtream:77", "movie", "Filme 77", 0, 0, NULL);
  CatItem serie = xtream("g5-xtream:77", "series", "Serie 77", 1, 2, "Segundo");
  int fi = cat_acrescentar(&filme), t = -1, e = -1;
  guiaTocarVod(&serie, "");
  const CatItem *c = cat_item(player_indice());
  player_episodio_atual(&t, &e);
  CHECK(c && player_indice() != fi && !strcmp(c->tipo, "series") && t == 1 && e == 2,
        "P1-1 serie 77 T1E2 com o filme 77 no catalogo: o player abre a serie, nao o filme");
  if (c) cat_salvar_progresso_id(c->imdb, c->tipo, 400.0, 3000.0, t, e, 1);
  CHECK(posicao("g5-xtream:77", 1, 2) == 400.0 && posicao("g5-xtream:77", 0, 0) < 0,
        "P1-1 o checkpoint de 400 s vai para a serie T1E2 e o filme 77 fica limpo");
}
static void casoAddonEp(const char *id, int kind, int t0, int e0, const char *rotulo) {
  char m[160];
  int t = -1, e = -1;
  reiniciar(); manual(1);
  r3g_ok_addon(id, "Serie Addon", kind, t0, e0);
  guiaVodEntrada();
  player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "P1-2 %s: o player recebe T1:E2 e a busca pede o id do episodio", rotulo);
  CHECK(t == 1 && e == 2 && pedidos == 1 && aguardandoFonte == 1 && strstr(pedido, ":1:2"), m);
  fundos = 0; desenharFundoFolhaVod();
  CHECK(fundos == 0, "P2-6 sem a folha VOD o player nao compoe o fundo do Guia");
  chegaLista(); abrirFolhaManualNext();
  snprintf(m, sizeof m, "P1-2 %s: a lista assincrona abre a Folha Fontes do VOD (V-19, VOD=1) com T1:E2", rotulo);
  CHECK(stream_folha_aberta() && stream_folha_vod_ativa() && strstr(r3g_fv_linha(), "1") && strstr(r3g_fv_linha(), "2"), m);
  fundos = 0; desenharFundoFolhaVod();
  printf("info: player_visivel=%d folha_vod=%d fundos=%d\n", player_visivel(), stream_folha_vod_ativa(), fundos);
  CHECK(fundos == 1, "P2-6 com o player na frente a folha VOD compoe o fundo do Guia (rota desenharTelas)");
}
static void casoPontoDisco(void) {
  reiniciar(); manual(0);
  CatItem filme = xtream("g5-xtream:456", "movie", "Filme 456", 0, 0, NULL);
  CHECK(cat_indice_por_imdb("g5-xtream:456") < 0, "P2-4 o filme 456 nao esta no catalogo em memoria");
  CHECK(cat_salvar_progresso_id(filme.imdb, "movie", 1500.0, 3000.0, 0, 0, 1), "P2-4 ponto 1500/3000 s gravado no disco");
  guiaTocarVod(&filme, "");
  CatItem c; int t, e;
  CHECK(player_ultimo_titulo(&c, &t, &e) && c.progresso == 50 && !player_sem_retomada(),
        "P2-4 o ponto do disco (1.500/3.000 s) chega a sessao: Retomar a 50%");
}
// Recomecar e uma intencao da sessao, nunca uma exclusao imediata: cancelar a
// Folha Fontes antes de aplicar qualquer URL preserva o ponto salvo.
static void casoRecomecarCancelado(void) {
  const char *id = "tt999970";
  reiniciar(); manual(1);
  CHECK(cat_salvar_progresso_id(id, "movie", 900.0, 3000.0, 0, 0, 1),
        "R6 ponto 900/3000 s do filme de addon gravado antes de Recomecar");
  prog_invalidar();
  r3g_cw_recomecar_movie(id, "Filme Recomeco");
  guiaVodEntrada();
  CHECK(player_aberto() && player_sem_retomada() && player_recomeco_ativo(),
        "R6 Recomecar chega ao player como sessao sem retomada");
  CHECK(posicao(id, 0, 0) == 900.0,
        "R6 abrir o player por Recomecar nao apaga o ponto antes da fonte");
  chegaLista(); abrirFolhaManualNext();
  CHECK(stream_folha_aberta() && stream_folha_vod_ativa(),
        "R6 a escolha manual abre a Folha Fontes do VOD");
  SDL_Event key = {.type = SDL_KEYDOWN}; key.key.keysym.sym = SDLK_ESCAPE;
  stream_folha_evento(&key);
  CHECK(posicao(id, 0, 0) == 900.0,
        "R6 cancelar a Folha Fontes preserva o ponto salvo");
}
// A carga da temporada chama a entrada do Guia em varios quadros sem playback.
// Essas consultas nao podem consumir Recomecar antes do episodio existir.
static void casoRecomecarSerieCarga(void) {
  const char *id = "tt999971";
  reiniciar(); manual(1);
  CHECK(cat_salvar_progresso_id(id, "series", 600.0, 3000.0, 1, 2, 1),
        "R6 ponto S1E2 gravado antes de Recomecar na serie");
  prog_invalidar();
  r3g_cw_recomecar_series(id, "Serie Recomeco", 1, 2);
  guiaVodEntrada();
  CHECK(!player_aberto() && r3g_recomecar_pendente(),
        "R6 consulta sem playback durante a carga preserva a intencao de Recomecar");
  r3g_cw_episodio_pronto(id, "Episodio 2", 1, 2);
  guiaVodEntrada();
  CHECK(player_aberto() && player_sem_retomada() && player_recomeco_ativo() && !r3g_recomecar_pendente(),
        "R6 episodio carregado consome Recomecar na abertura real do player");
  CHECK(posicao(id, 1, 2) == 600.0,
        "R6 Recomecar da serie nao apaga o ponto antes da fonte");
}
static void casoNomeEp(int temporada) {
  char m[160], id[32];
  snprintf(id, sizeof id, "g5-xtream:%d", 880 + temporada);
  reiniciar(); manual(0);
  CatItem e1 = xtream(id, "series", "Serie R3", temporada, 1, "Piloto");
  CatItem e2 = xtream(id, "series", "Serie R3", temporada, 2, "Segundo");
  guiaTocarVod(&e1, ""); guiaTocarVod(&e2, "");
  CatItem c; int t = -1, e = -1;
  int ok = player_ultimo_titulo(&c, &t, &e);
  snprintf(m, sizeof m, "P2-5 T%d: E1 «Piloto» e depois E2 «Segundo»: a sessao fica com E2 «Segundo»", temporada);
  CHECK(ok && t == temporada && e == 2 && c.temporada == temporada && c.episodio == 2 && !strcmp(c.nomeEpisodio, "Segundo"), m);
}
static void casoHome(void) {
  reiniciar(); manual(1);
  stream_definir_alvo("tt111111");
  r3g_ok_addon("tt999997", "Filme Addon", G5_MOVIE, 0, 0);
  guiaVodEntrada();
  chegaLista();
  CHECK(pedidos == 1 && stream_lista_do_alvo("tt999997") && !stream_lista_do_alvo("tt111111"),
        "P2-7 a lista pedida pelo Guia e carimbada com o id dela (nao herda tt111111)");
  reiniciar(); manual(1);
  r3g_ok_addon("tt999997", "Filme Addon", G5_MOVIE, 0, 0);
  guiaVodEntrada();
  int idx = player_indice();
  // Voltar antes da resposta: fonte limpa, geracao nova, player e Guia fechados.
  limparFonteVOD(); novaGeracaoFonte(); player_encerrar(); aguardandoFonte = 0;
  // O mesmo filme pela Home.
  player_abrir(idx, NULL); buscarParaPlayerModo(0); chegaLista();
  stream_folha_vod(0, NULL); abrirFolhaManualNext();
  CHECK(stream_folha_aberta() && !stream_folha_vod_ativa(),
        "P2-7 cancelar no Guia e abrir pela Home: a folha do player abre, sem VOD=1");
}

// R4: o app por inteiro (app_atualizar) sobre a mesma entrada do Guia.
// -DR4_BASE compila contra a ponta anterior (72d43bff7), sem o contexto da trava.
#ifdef R4_BASE
#define GUIA_TRAVA_ATIVA 0
#else
#define GUIA_TRAVA_ATIVA (guiaTrava.ativa)
#endif
static void fechar(void) {
  if (stream_folha_aberta()) { SDL_Event key = {.type = SDL_KEYDOWN}; key.key.keysym.sym = SDLK_ESCAPE; stream_folha_evento(&key); }
  reiniciar(); manual(0); tela = TELA_HOME; homePronta = 1; perfilSessaoAplicada = perfis_sessao_geracao();
}
static void runTick(void) { app_atualizar(.016f, SDL_GetTicks()); }
// Filme e "show" (Trakt) ou "series" de mesmo id: tipos distintos nos dois sentidos.
static void colisao(int inv, const char *tipo, const char *id) {
  char m[160];
  fechar();
  CatItem f = xtream(id, "movie", "Filme", 0, 0, NULL), s = xtream(id, tipo, "Série", 1, 2, "Segundo");
  int first = cat_acrescentar(inv ? &s : &f);
  cat_salvar_progresso_id(id, inv ? tipo : "movie", 900, 3000, inv, inv * 2, 1); prog_invalidar();
  guiaTocarVod(inv ? &f : &s, "");
  int t, e; CatItem c; player_ultimo_titulo(&c, &t, &e); int ix = player_indice();
  cat_salvar_progresso_id(c.imdb, c.tipo, 400, 3000, t, e, 1); prog_invalidar();
  snprintf(m, sizeof m, "R4 %s x movie (%s primeiro): outro indice, tipo certo e copia original intacta", tipo, inv ? tipo : "movie");
  CHECK(ix != first && !strcmp(c.tipo, inv ? "movie" : "series") && cat_item(first)->progresso == 30, m);
  snprintf(m, sizeof m, "R4 %s x movie (%s primeiro): os dois checkpoints no disco", tipo, inv ? tipo : "movie");
  CHECK(posicao(id, 0, 0) == (inv ? 400 : 900) && posicao(id, 1, 2) == (inv ? 900 : 400), m);
}
// O id do episodio do addon vai inteiro ao pedido e ao carimbo da lista.
static void addonId(const char *id, int a, int b, int t, int e, const char *want) {
  char m[160];
  int x = -1, y = -1;
  fechar(); manual(0);
  r3g_ok_addon(id, "Teste", G5_EPISODE, a, b); guiaVodEntrada(); player_episodio_atual(&x, &y);
  snprintf(m, sizeof m, "R4 %s: T/E %d,%d na trava e no player", id, t, e);
  CHECK(trt == t && tre == e && x == t && y == e && pedidos == 1, m);
  chegaLista(); runTick();
  snprintf(m, sizeof m, "R4 %s: pedido e carimbo %s com a V-19 (VOD=1)", id, want);
  CHECK(!strcmp(pedido, want) && stream_lista_do_alvo(want) && stream_folha_vod_ativa(), m);
}
static void nomes(int t) {
  char m[160], id[32], url[512];
  CatItem x, c; int a, b;
  fechar(); snprintf(id, sizeof id, "%d", t ? 881 : 880);
  for (int ep = 1; ep <= 2; ep++) {
    r3g_ok_xtream_ep(id, t, ep);
    g5ui_play(&x, url, sizeof url); guiaTocarVod(&x, "");
  }
  player_ultimo_titulo(&c, &a, &b);
  r3g_limpar_serie();
  snprintf(m, sizeof m, "R4 T%d: E1 «Piloto» e depois E2 «Segundo»: o titulo da sessao acompanha o episodio", t);
  CHECK(a == t && b == 2 && !strcmp(c.titulo, x.titulo) && !strcmp(c.nomeEpisodio, "Segundo"), m);
}
// «Assistir mesmo assim»: a trava reteve o par do Guia; liberar volta pela V-19.
static void travaGuia(const char *serie, int arte, int cancelar, int com_player) {
  char m[160], ep[48];
  int t = -1, e = -1;
  fechar(); manual(0);
  TravaPerfil tp[2] = {{.indice = 1, .nome = "A"}, {.indice = 2, .nome = "B"}}; int members[2] = {1, 2};
  trava_esquecer(); trava_definir_conta("r4"); trava_definir_perfis(tp, 2, 1);
  assert(trava_criar(serie, "Serie", "", TRAVA_SEPARADOS, 0, members, 2) >= 0); trava_passo(serie, 1, 1, 1, 0);
  CatItem c = xtream(serie, "series", "Serie", 1, 1, "Pilot");
  if (arte) strcpy(c.poster, "local-poster.png");
  c.nTemporadas = 1; c.temporadas[0] = 1; int id = cat_acrescentar(&c);
  CatEp eps[2] = {{.temporada = 1, .episodio = 1}, {.temporada = 1, .episodio = 2}}; cat_definir_episodios(id, eps, 2);
  if (com_player) { CatItem outro = xtream("tt999990", "movie", "Outro", 0, 0, NULL); player_abrir(cat_acrescentar(&outro), NULL); }
  snprintf(ep, sizeof ep, "%s:1:2", serie);
  r3g_ok_addon(ep, "Serie", G5_EPISODE, 0, 0); guiaVodEntrada();
  snprintf(m, sizeof m, "R4 trava %s: reteve o par T1E2 do Guia sem tocar", serie);
  CHECK(!pedidos && trt == 1 && tre == 2 && travaui_aberta(), m);
  snprintf(m, sizeof m, "R4 trava %s: o contexto do Guia fica pendente enquanto a trava esta aberta", serie);
  CHECK(GUIA_TRAVA_ATIVA != 0, m);
  SDL_Event k = {.type = SDL_KEYDOWN}; k.key.keysym.sym = cancelar ? SDLK_ESCAPE : SDLK_RETURN; r3Ocupado = 1; travaui_evento(&k);
  for (int i = 0; i < 40; i++) { if (aguardandoFonte == 1) { chegaLista(); r3Ocupado = 0; } runTick(); if (stream_folha_aberta()) break; }
  r3Ocupado = 0;
  player_episodio_atual(&t, &e);
  if (cancelar) {
    snprintf(m, sizeof m, "R4 trava %s cancelada: nada toca, sem contexto VOD pendente", serie);
    CHECK(!travaui_aberta() && !player_aberto() && !stream_folha_aberta() && guiaVodIdx < 0 && !GUIA_TRAVA_ATIVA, m);
    int idx = cat_indice_por_imdb_tipo(serie, "series");
    player_abrir(idx, NULL); buscarParaPlayerModo(0); aguardandoFonte = 1; chegaLista(); runTick();
    snprintf(m, sizeof m, "R4 trava %s cancelada e Home depois: a folha do player abre, sem VOD=1", serie);
    CHECK(stream_folha_aberta() && !stream_folha_vod_ativa(), m);
  } else {
    snprintf(m, sizeof m, "R4 trava %s%s%s: «Assistir mesmo assim» abre a V-19 (VOD=1) com T1:E2", serie, arte ? " com arte" : "", com_player ? " com o player aberto" : "");
    CHECK(t == 1 && e == 2 && stream_folha_aberta() && stream_folha_vod_ativa() && !GUIA_TRAVA_ATIVA, m);
  }
}

// R5: «Assistir mesmo assim» no Guia sem player nem detalhe armava dois
// pendentes na trava (reproduzir-fora e ultimo-liberado) e so o primeiro era
// consumido: o Play do detalhe de OUTRO titulo reabria a serie desbloqueada.
static void desbloqueioNaoSequestra(const char *serie, const char *filme) {
  char m[160];
  travaGuia(serie, 1, 0, 0);
  int serieIdx = player_indice();
  fechar();
  CatItem f = xtream(filme, "movie", "Filme", 0, 0, NULL);
  strcpy(f.poster, "local-poster.png");
  int fi = cat_acrescentar(&f);
  CHECK(abrirPorIndice(fi) && detail_aberto() && detail_indice() == fi, "R5 detalhe do outro filme aberto");
  pedidos = 0; pedido[0] = 0; detail_pedir_reproduzir();
  for (int i = 0; i < 40 && !pedidos; i++) runTick();
  printf("info: filme=%d serie=%d player=%d pedidos=%d pedido=%s\n", fi, serieIdx, player_indice(), pedidos, pedido);
  snprintf(m, sizeof m, "R5 %s liberada no Guia e depois Play em %s: toca o filme, nao a serie", serie, filme);
  CHECK(pedidos >= 1 && player_indice() == fi && fi != serieIdx && !strncmp(pedido, filme, strlen(filme)) && !strstr(pedido, serie), m);
  fechar();
}
// Episodio absoluto de addon sem temporada: o player normaliza a serie para
// T1:E1, e a V-19 precisa casar com o par que o PLAYER tem, nao com o pedido.
static void episodioAbsoluto(const char *id) {
  char m[160];
  int t = -1, e = -1;
  fechar(); manual(0);
  r3g_ok_addon(id, "Teste", G5_EPISODE, 0, 0); guiaVodEntrada(); player_episodio_atual(&t, &e);
  snprintf(m, sizeof m, "R5 %s: o pedido sai com o id absoluto exato", id);
  CHECK(pedidos == 1 && !strcmp(pedido, id), m);
  chegaLista(); runTick();
  snprintf(m, sizeof m, "R5 %s (player T%dE%d): carimbo exato e V-19 (VOD=1)", id, t, e);
  CHECK(!strcmp(pedido, id) && stream_lista_do_alvo(id) && stream_folha_vod_ativa(), m);
}
// O catalogo remonta entre o pedido e a lista: o mesmo titulo muda de slot em
// player_indice() e a V-19 segue valendo (identidade do titulo, nao do slot).
static void remapeia(const char *id, int t, int e, const char *want) {
  char m[160];
  fechar(); manual(0);
  r3g_ok_addon(id, "Teste", G5_EPISODE, 0, 0); guiaVodEntrada();
  int antes = player_indice();
  CatItem copia = *cat_item(antes);
  int depois = cat_acrescentar(&copia);
  CatEp eps[1] = {{.temporada = t, .episodio = e}};
  cat_definir_episodios(depois, eps, 1);
  snprintf(m, sizeof m, "R5 %s: o indice vivo do player remapeou (%d -> %d)", id, antes, player_indice());
  CHECK(player_indice() != antes, m);
  chegaLista(); runTick();
  snprintf(m, sizeof m, "R5 %s: remapeado, pedido e carimbo %s com a V-19 (VOD=1)", id, want);
  CHECK(!strcmp(pedido, want) && stream_lista_do_alvo(want) && stream_folha_vod_ativa(), m);
}
// Cancelar e abrir pela Home o MESMO id com o outro tipo (filme x serie) nao
// herda o pedido do Guia, mesmo com a lista carimbada com o id dele.
static void tipoDiferenteNaoVaza(const char *id, int kind, const char *outroTipo) {
  char m[160];
  fechar(); manual(0);
  CatItem outro = xtream(id, outroTipo, "Outro", 0, 0, NULL);
  int oi = cat_acrescentar(&outro);
  r3g_ok_addon(id, "Guia", kind, kind == G5_EPISODE ? 1 : 0, kind == G5_EPISODE ? 2 : 0); guiaVodEntrada();
  int gi = player_indice();
  snprintf(m, sizeof m, "R5 %s: o Guia abre o titulo dele, nao o %s de mesmo id", id, outroTipo);
  CHECK(gi >= 0 && gi != oi && guiaVodIdx >= 0, m);
  player_encerrar(); player_abrir(oi, NULL);
  stream_definir_alvo(guiaVodAlvo); chegaLista();
  player_episodio_atual(&guiaVodT, &guiaVodE);
  snprintf(m, sizeof m, "R5 %s: o %s aberto no lugar do pedido do Guia nao abre a V-19", id, outroTipo);
  CHECK(!guiaFolhaVod(), m);
}

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  dir = getenv("NUVIO_DADOS"); assert(dir && strstr(dir, "nuvio-"));
  perfis_manter_ativo(); dados_iniciar(dir); intro_definir_buscador(r3Intro);
  manual(0);
  casoMesmoId();
  casoAddonEp("tt999999:1:2", G5_EPISODE, 0, 0, "par so no id");
  casoAddonEp("tt999998", G5_EPISODE, 1, 2, "par no item");
  casoPontoDisco();
  casoRecomecarCancelado();
  casoRecomecarSerieCarga();
  casoNomeEp(1);
  casoNomeEp(0);
  casoHome();
  colisao(1, "show", "g5-xtream:79"); colisao(0, "show", "g5-xtream:80"); colisao(1, "series", "g5-xtream:81");
  nomes(1); nomes(0);
  addonId("tt999999:1:2", 0, 0, 1, 2, "tt999999:1:2"); addonId("tt100001:12:34", 0, 0, 12, 34, "tt100001:12:34");
  addonId("tt100002:0:2", 0, 0, 0, 2, "tt100002:0:2"); addonId("tmdb:1399:12:34", 0, 0, 12, 34, "tmdb:1399:12:34");
  addonId("tmdb:1470:0:2", 0, 0, 0, 2, "tmdb:1470:0:2"); addonId("kitsu:41370:2:5", 0, 0, 2, 5, "kitsu:41370:2:5");
  travaGuia("tt999996", 0, 0, 0); travaGuia("tt999995", 1, 0, 0); travaGuia("tt999994", 0, 1, 0); travaGuia("tt999993", 0, 0, 1);
  desbloqueioNaoSequestra("tt999992", "tt555555");
  episodioAbsoluto("kitsu:41371:5");
  remapeia("tmdb:1399:12:34", 12, 34, "tmdb:1399:12:34");
  remapeia("kitsu:41370:2:5", 2, 5, "kitsu:41370:2:5");
  remapeia("tt999989:1:2", 1, 2, "tt999989:1:2");
  tipoDiferenteNaoVaza("tt999980", G5_MOVIE, "series");
  tipoDiferenteNaoVaza("tt999981", G5_EPISODE, "movie");
  reiniciar(); intro_desligar();
  printf("app_guia_vod_r3: %d/%d %s\n", casos - falhas, casos, falhas ? "FAIL" : "PASS");
  return falhas ? 1 : 0;
}
