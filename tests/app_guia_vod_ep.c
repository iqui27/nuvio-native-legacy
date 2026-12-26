// Fluxo 05 Lote 6 R2 (PR #1101, P1-1): o Guia abre o episodio Xtream com a
// sua T/E antes da fonte. Antes, o player herdava a T/E do item do catalogo
// (o primeiro episodio aberto da serie) e o progresso de S1E2 caia em S1E1.
// Sem HTTP: a busca de fontes e os marcadores de intro ficam locais.
// -DR2_BASE: o bloco da ponta anterior (6ca536418), para a prova RED.
#define addons_buscar guiaBuscar
#include "../src/app.c"
#ifdef R2_BASE
static int guiaVodIdx = -1, guiaVodT, guiaVodE;
static void guiaTocarVod(const CatItem *origem, const char *url) {
  CatItem item = *origem;
      int index=cat_indice_por_imdb(item.imdb);if(index<0)index=cat_acrescentar(&item);
      if(index>=0&&!travaui_abrir_espera(index,0,0)){
        if(player_aberto()||player_retido())player_encerrar();
        novaGeracaoFonte();limparFontePendente();limparFonteVOD();
        player_abrir(index,NULL);
        if(url[0])player_definir_fonte(url);
        else{addons_definir_origem(guia_vod_origem(item.origem));addons_buscar(item.imdb,item.tipo);addons_definir_origem(NULL);aguardandoFonte=1;}
      }
}
#endif
#undef addons_buscar
#include <assert.h>
#include "../src/intro.h"

static char pedido[96];
static int pedidos;
void guiaBuscar(const char *id, const char *tipo) { (void)tipo; snprintf(pedido, sizeof pedido, "%s", id); pedidos++; }
static int guiaIntro(const char *url, char **body, int *status) { (void)url; *body = NULL; *status = 204; return 204; }
static int falhas;
#define CHECK(c, m) do { if (c) printf("PASS: %s\n", m); else { falhas++; printf("FAIL: %s (linha %d)\n", m, __LINE__); } } while (0)

// O que o player grava ao sair: a identidade da sessao com a T/E do player.
static void tocarEGravar(const CatItem *ep, double pos, int *t, int *e) {
  pedidos = 0;
  guiaTocarVod(ep, "");
  player_episodio_atual(t, e);
  const CatItem *c = cat_item(player_indice());
  assert(c && pedidos == 1);
  assert(cat_salvar_progresso_id(c->imdb, c->tipo, pos, 3000.0, *t, *e, 1));
}
static double posicao(const char *imdb, int t, int e) {
  char cid[64], k[96]; ProgRegistro r;
  prog_content_id(cid, sizeof cid, imdb, NULL, NULL); prog_chave(k, sizeof k, cid, t, e);
  return prog_por_chave(k, &r) ? r.posSeg : -1.0;
}

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  const char *dir = getenv("NUVIO_DADOS"); assert(dir && strstr(dir, "nuvio-"));
  dados_iniciar(dir); intro_definir_buscador(guiaIntro);
  char path[512]; snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  FILE *f = fopen(path, "w"); assert(f); fputs("escolherFonteManual 0\n", f); fclose(f);
  ajustes_dir(dir);
  CatItem e1 = {0}, e2;
  snprintf(e1.imdb, sizeof e1.imdb, "g5-xtream:77"); snprintf(e1.tipo, sizeof e1.tipo, "series");
  snprintf(e1.titulo, sizeof e1.titulo, "Serie R2"); snprintf(e1.origem, sizeof e1.origem, "xtream");
  e1.temporada = 1; e1.episodio = 1; snprintf(e1.nomeEpisodio, sizeof e1.nomeEpisodio, "Piloto");
  e2 = e1; e2.episodio = 2; snprintf(e2.nomeEpisodio, sizeof e2.nomeEpisodio, "Segundo");
  int t, e;
  tocarEGravar(&e1, 600.0, &t, &e);
  CHECK(t == 1 && e == 1, "S1E1 pelo Guia: o player fica em T1:E1");
  tocarEGravar(&e2, 1500.0, &t, &e);
  CHECK(t == 1 && e == 2, "S1E2 pelo Guia: o player troca para T1:E2 antes da fonte");
  CHECK(posicao(e1.imdb, 1, 2) == 1500.0, "o checkpoint de S1E2 e gravado em E2");
  CHECK(posicao(e1.imdb, 1, 1) == 600.0, "o checkpoint de S1E1 nao e sobrescrito por S1E2");
  tocarEGravar(&e1, 700.0, &t, &e);
  CHECK(t == 1 && e == 1 && posicao(e1.imdb, 1, 2) == 1500.0 && posicao(e1.imdb, 1, 1) == 700.0,
        "S1E1 de novo: cada episodio guarda a propria retomada");
  CHECK(guiaVodIdx == player_indice() && guiaVodT == 1 && guiaVodE == 1,
        "a escolha manual (V-19) sabe que titulo e T/E o Guia pediu");
  limparFonteVOD(); player_encerrar(); intro_desligar();
  printf("app_guia_vod_ep: %s\n", falhas ? "FAIL" : "PASS");
  return falhas ? 1 : 0;
}
