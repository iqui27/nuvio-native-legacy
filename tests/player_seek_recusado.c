// O backend simulado recusa o salto. A atualizacao e a saida sao as do player.
#define video_seek_desistiu recusaTeste
#define desc_refazer_continuar refazerTeste
#define desc_episodios_garantir episodiosTeste
#define desc_episodios_carregando carregandoTeste
#include "../src/player.c"
#include "dados.h"
#include <assert.h>

static int recusa;
int recusaTeste(void) { return recusa; }
void refazerTeste(void) {}
void episodiosTeste(int indice) { (void)indice; }
int carregandoTeste(int indice) { (void)indice; return 1; }

static void tocar(double pos, double dur, int recusou) {
  VideoSimulacao sim = { .pronto = 1, .aceita = 1, .tocando = 1, .pos = pos, .duracao = dur };
  video_simular(&sim);
  video_tocar("https://example.invalid/episodio.mkv");
  snprintf(fonteSessao, sizeof fonteSessao, "%s", video_url_atual());
  trailerSessao = trailer_geracao();
  comVideo = duracaoReal = 1;
  esperandoFonte = erroFonte = 0;
  posSeg = assistidoSeg = pos;
  duracaoSeg = dur;
  retomadaAplicada = 1; // escolha de retomar ja feita, sem dialogo pendente
  recusa = recusou;
  player_atualizar(.016f, SDL_GetTicks());
  assert(identidadeValida() && fontePrincipal() && posSeg == pos);
}

int main(void) {
  CatItem c = { .imdb = "tt9917201", .tipo = "series", .temporada = 1, .episodio = 2 };
  PartesPonto pt = { .item = 71, .arquivo = 2, .pos = 4800 };
  char alvo[64];
  int t, e, pct;
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  dados_iniciar("");
  perfis_definir_ativo(1);
  cat_definir(&c, 1);
  player_abrir(0, NULL);
  player_definir_episodio(1, 2);
  alvoStream(alvo, sizeof alvo);
  partes_arquivo_definir(alvo, pt.usenet, pt.item, pt.arquivo);
  partes_ponto_guardar(alvo, sessao_usuario(), perfis_ativo(), &pt);
  tocar(40, 8000, 1);
  assert(!player_sem_retomada());
  int guardaArquivo = player_recomeco_ativo();
  player_encerrar();
  assert(partes_ponto_pegar(alvo, sessao_usuario(), perfis_ativo(), &pt));
  fprintf(stderr, "seek recusado: arquivo %.0f s (esperado 4800)\n", pt.pos);
  partes_arquivo_limpar();

  rewatch_iniciar(c.imdb, RW_ORIGEM_TITULO);
  rewatch_parcial(c.imdb, 1, 2, 60);
  player_abrir(0, NULL);
  player_definir_episodio(1, 2);
  assert(sessaoRewatch);
  tocar(90, 3000, 1);
  int guardaParcial = recomecoSegura(90, 3000);
  player_encerrar();
  assert(rewatch_parcial_de(c.imdb, &t, &e, &pct) && t == 1 && e == 2);
  fprintf(stderr, "seek recusado: reassistida %d%% (esperado 60)\n", pct);
  assert(pt.pos == 4800 && guardaArquivo);
  assert(pct == 60 && guardaParcial);

  // Ultrapassado o parcial, a mesma recusa deixa gravar a posicao real.
  player_abrir(0, NULL);
  player_definir_episodio(1, 2);
  tocar(2100, 3000, 1);
  player_encerrar();
  assert(rewatch_parcial_de(c.imdb, &t, &e, &pct) && pct == 70);

  player_abrir(0, NULL);
  player_definir_episodio(1, 2);
  player_recomecar();
  tocar(90, 3000, 0);
  player_encerrar();
  assert(rewatch_parcial_de(c.imdb, &t, &e, &pct) && pct == 70);
  player_abrir(0, NULL);
  player_definir_episodio(1, 2);
  player_do_inicio();
  tocar(90, 3000, 0);
  player_encerrar();
  assert(rewatch_parcial_de(c.imdb, &t, &e, &pct) && pct == 3);

  // Passado o ponto do arquivo, a recusa tambem solta o guarda dele.
  rewatch_encerrar(c.imdb);
  player_abrir(0, NULL);
  player_definir_episodio(1, 2);
  partes_arquivo_definir(alvo, pt.usenet, pt.item, pt.arquivo);
  tocar(4900, 8000, 1);
  player_encerrar();
  assert(partes_ponto_pegar(alvo, sessao_usuario(), perfis_ativo(), &pt) && pt.pos == 4900);
  puts("player_seek_recusado: PASS");
  return 0;
}
