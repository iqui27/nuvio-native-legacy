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
#define addons_buscar r3Buscar
#define g5ui_fontes_vod_fundo r3Fundo
#include "../src/app.c"
#undef addons_buscar
#undef g5ui_fontes_vod_fundo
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

static char pedido[96];
static int pedidos, fundos, falhas, casos;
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

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  dir = getenv("NUVIO_DADOS"); assert(dir && strstr(dir, "nuvio-"));
  dados_iniciar(dir); intro_definir_buscador(r3Intro);
  manual(0);
  casoMesmoId();
  casoAddonEp("tt999999:1:2", G5_EPISODE, 0, 0, "par so no id");
  casoAddonEp("tt999998", G5_EPISODE, 1, 2, "par no item");
  casoPontoDisco();
  casoNomeEp(1);
  casoNomeEp(0);
  casoHome();
  reiniciar(); intro_desligar();
  printf("app_guia_vod_r3: %d/%d %s\n", casos - falhas, casos, falhas ? "FAIL" : "PASS");
  return falhas ? 1 : 0;
}
