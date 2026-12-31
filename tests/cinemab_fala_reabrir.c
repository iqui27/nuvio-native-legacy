// Ver a cena: depois do salto, a reabertura por Sense/Farol e a troca manual
// de fonte precisam manter o guarda do ponto salvo e a posicao da cena.
//
//   bash tests/cinemab_fala_reabrir.sh
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *falaPendenteTeste;
static const char *testeFalaPendente(void) { return falaPendenteTeste; }
#define detail_fala_pendente testeFalaPendente
#include "../src/app.c"
#undef detail_fala_pendente

#define ID "tt0001569"
#define DUR 7200.0
#define SALVO 5400.0
#define CENA 600.0
#define DEPOIS 1500.0
#define FONTE0 "https://nvteste.invalid/filme-0.mkv"
#define FONTE1 "https://nvteste.invalid/filme-1.mkv"

static CatItem filme;
static Stream fontes[2];

static double pontoSalvo(void) {
  ProgRegistro r;
  char chave[48];
  prog_chave(chave, sizeof chave, ID, 0, 0);
  return prog_por_chave(chave, &r) ? r.posSeg : -1.0;
}

static void gravarAjustes(void) {
  const char *dados = getenv("NUVIO_DADOS");
  char arq[1024];
  FILE *f;
  assert(dados && dados[0]);
  snprintf(arq, sizeof arq, "%s/ajustes.txt", dados);
  f = fopen(arq, "w");
  assert(f);
  fputs("idioma 1\nblurUnwatchedEpisodes 0\npaginaEstilo2Local 0\n", f);
  fclose(f);
}

static void abrirPagina(void) {
  HomeItem hi;
  if (player_aberto()) player_encerrar();
  if (detail_aberto()) detail_fechar_seco();
  aguardandoFonte = 0;
  memset(&hi, 0, sizeof hi);
  detail_abrir(&hi);
  assert(detail_aberto() && detail_indice() == 0);
}

static void prepararFontes(void) {
  memset(fontes, 0, sizeof fontes);
  snprintf(fontes[0].rotulo, sizeof fontes[0].rotulo, "Fonte 1");
  snprintf(fontes[0].url, sizeof fontes[0].url, FONTE0);
  snprintf(fontes[1].rotulo, sizeof fontes[1].rotulo, "Fonte 2");
  snprintf(fontes[1].url, sizeof fontes[1].url, FONTE1);
  stream_definir_alvo(ID);
  stream_definir_lista(fontes, 2);
  stream_definir_atual(0);
  assert(stream_item(0) && stream_item(1));
}

static void tocarAte(double pos) {
  static VideoSimulacao v;
  memset(&v, 0, sizeof v);
  v.pronto = 1; v.aceita = 1; v.tocando = 1; v.pos = pos; v.duracao = DUR;
  video_simular(&v);
  player_shot_tocou(FONTE0, pos, DUR);
}

static void abrirPelaFala(void) {
  abrirPagina();
  prepararFontes();
  falaPendenteTeste = "The clock is still running";
  detail_pedir_reproduzir();
  rotearDetalhe();
  falaPendenteTeste = NULL;
  assert(player_aberto());
  assert(player_recomeco_ativo());
  prepararFontes();
  player_definir_fonte(FONTE0);
  stream_definir_atual(0);
}

// A busca ja saltou e terminou: falaAoReabrirFonte nao rearma mais nada.
static void encerrarBuscaComoSalto(void) {
  cancelarBuscaFala();
  assert(!buscaFala.texto[0]);
}

static void farolDepoisDoSalto(void) {
  double gravado;
  abrirPelaFala();
  tocarAte(CENA);
  encerrarBuscaComoSalto();
  assert(stream_item(0));
  farolReabrirFonte(0, 0, CENA);
  fprintf(stderr, "Farol: aberto=%d guarda=%d ponto=%.0f fonte=%.0f\n",
          player_aberto(), player_recomeco_ativo(), pontoSalvo(), player_shot_retomada_fonte());
  assert(player_aberto());
  assert(player_recomeco_ativo());
  tocarAte(CENA);
  player_shot_checkpoint();
  gravado = pontoSalvo();
  fprintf(stderr, "Farol checkpoint: %.0f s (salvo %.0f)\n", gravado, SALVO);
  assert(gravado == SALVO);
  player_encerrar();
  video_simular(NULL);
}

// Troca manual com a busca ainda ativa: nao enfileirar o ponto antigo.
static void trocaManualDuranteBusca(void) {
  abrirPelaFala();
  assert(buscaFala.texto[0]);
  tocarAte(SALVO);
  assert(stream_item(1));
  app_shot_escolher_fonte(1);
  fprintf(stderr, "Troca na busca: texto=%d guarda=%d fonte=%.0f buscaIdx=%d\n",
          buscaFala.texto[0] != 0, player_recomeco_ativo(),
          player_shot_retomada_fonte(), buscaFala.idx);
  assert(player_aberto());
  assert(buscaFala.texto[0]);
  assert(player_recomeco_ativo());
  assert(player_shot_retomada_fonte() != SALVO);
  assert(player_shot_retomada_fonte() < 0.0);
  player_encerrar();
  video_simular(NULL);
}

// Troca manual com a busca ja correndo ha tempo na fonte anterior: o prazo
// de 12 s nao pode contar da abertura anterior, senao a fonte que demora a
// abrir (8,3 s na TCL) expira a busca no primeiro quadro dela.
static void trocaManualComPrazoCorridoe(void) {
  abrirPelaFala();
  assert(buscaFala.texto[0]);
  tocarAte(SALVO);
  // Simula a busca correndo ha 13 s desde a primeira fonte (alem do prazo).
  buscaFala.inicio = SDL_GetTicks() - 13000u;
  buscaFala.tentativas = 2;
  assert(stream_item(1));
  app_shot_escolher_fonte(1);
  fprintf(stderr, "Troca prazo: inicio=%u tentativas=%d texto=%d\n",
          buscaFala.inicio, buscaFala.tentativas, buscaFala.texto[0] != 0);
  assert(player_aberto());
  assert(buscaFala.texto[0]);
  // A reabertura reinicia o prazo: inicio rearma (0) e as tentativas externas
  // voltam a valer para a fonte nova.
  assert(buscaFala.inicio == 0);
  assert(buscaFala.tentativas == 0);
  player_encerrar();
  video_simular(NULL);
}

static void trocaManualDepoisDoSalto(void) {
  abrirPelaFala();
  tocarAte(DEPOIS);
  encerrarBuscaComoSalto();
  assert(stream_item(1));
  app_shot_escolher_fonte(1);
  fprintf(stderr, "Troca: guarda=%d semRetomada=%d pct=%d fonte=%.0f pergunta=%d\n",
          player_recomeco_ativo(), player_sem_retomada(), player_shot_retomada_pct(),
          player_shot_retomada_fonte(), player_retomar_pergunta_aberta());
  assert(player_aberto());
  assert(player_recomeco_ativo());
  assert(player_sem_retomada());
  assert(player_shot_retomada_pct() == 0);
  assert(player_shot_retomada_fonte() == DEPOIS);
  assert(!player_retomar_pergunta_aberta());
  player_encerrar();
  video_simular(NULL);
}

int main(void) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar(dados);
  gravarAjustes();
  ajustes_dir(dados);
  ajustes_iniciar();
  player_dir(dados);
  layout_modo_definir(0);
  layout_tela_definir(1920, 1080);
  memset(&filme, 0, sizeof filme);
  snprintf(filme.imdb, sizeof filme.imdb, ID);
  snprintf(filme.tipo, sizeof filme.tipo, "movie");
  snprintf(filme.titulo, sizeof filme.titulo, "Filme");
  filme.progresso = 75;
  cat_definir(&filme, 1);
  prog_gravar_local(ID, 0, 0, SALVO, DUR, 1);
  farolDepoisDoSalto();
  prog_gravar_local(ID, 0, 0, SALVO, DUR, 1);
  trocaManualDuranteBusca();
  prog_gravar_local(ID, 0, 0, SALVO, DUR, 1);
  trocaManualDepoisDoSalto();
  prog_gravar_local(ID, 0, 0, SALVO, DUR, 1);
  trocaManualComPrazoCorridoe();
  puts("cinemab_fala_reabrir: ok");
  SDL_Quit();
  return 0;
}
