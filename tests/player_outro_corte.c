// "So resta outro corte" na ilha do player: teclas, toque, camadas e a captura
// quadro a quadro ao lado da pergunta de duracao, com o player de verdade.
//   bash tests/player_outro_corte.sh [dir]
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "central.h"
#include "playinfo.h"
#include "posplay.h"
#include "reacao.h"
static int capturarFolha(const char *nome);
#define NV_SHOT_MENUS
#include "player_osd_novo_shot.c"

static void apertar(SDL_Keycode k, int repetida) {
  SDL_Event e = { .key = { .type = SDL_KEYDOWN, .repeat = (Uint8)repetida, .keysym.sym = k } };
  player_evento(&e);
}
// Os mesmos instantes da entrada nas duas perguntas.
// Brilho medio longe da ilha: a arte nao pode sumir e voltar na entrada.
static float brilho(void) {
  static unsigned char p[1920 * 600 * 4];
  double s = 0;
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glReadPixels(0, 100, 1920, 600, GL_RGBA, GL_UNSIGNED_BYTE, p);
  for (size_t i = 0; i < sizeof p; i += 4) s += p[i] + p[i + 1] + p[i + 2];
  return (float)(s / (1920.0 * 600.0 * 3.0));
}
static void sequencia(const char *nome) {
  static const int em[] = { 1, 4, 8, 12, 16, 24, 40 };
  char id[64];
  int q = 0;
  for (unsigned i = 0; i < sizeof em / sizeof *em; i++) {
    quadros(em[i] - q); q = em[i];
    snprintf(id, sizeof id, "%s-q%02d", nome, q);
    salvar(id);
  }
}
static void perguntar(void) {
  player_shot_esconder();
  player_voltar_a_esperar();
  assert(player_outro_corte_perguntar() && player_outro_corte_aberta());
  assert(!visivel && outroCorteBotao == 1 && !player_outro_corte_resposta());
}
// `n` decimos de segundo nos creditos, sem desenhar.
static void noFimDoEpisodio(int n) {
  while (n-- > 0) {
    posSeg = duracaoSeg - 20.0f; relogio += 100;
    player_atualizar(.1f, relogio); stream_folha_atualizar(.1f, relogio);
  }
}
static int alvosDaPergunta(int *automatico) {
  const PonteiroAlvo *alvos;
  int n = ponteiro_teste_lista(&alvos), k = 0;
  for (int i = 0; i < n; i++) if (alvos[i].ativar == outroCortePonteiroAcao) {
    if (alvos[i].a == 0) *automatico = i;
    k++;
  }
  return k;
}

static int capturarFolha(const char *nome) {
  (void)nome;
  // Referencia: a pergunta de duracao, com o video parado.
  player_shot_esconder(); quadros(30);
  durDivReal = 5400; durDivEsp = 7200; durDivPct = -25; durDivBotao = 0; durDivDialogo = 1; tocando = 0;
  sequencia("duracao");
  durDivDialogo = 0; durDivAvaliada = 1; quadros(40);

  // O OK que ja vinha apertado nao responde, nem o repetido depois da entrada.
  perguntar();
  apertar(SDLK_RETURN, 0); assert(player_outro_corte_aberta());
  quadros(1);
  apertar(SDLK_RETURN, 0); assert(player_outro_corte_aberta());
  apertar(SDLK_ESCAPE, 0); assert(player_outro_corte_aberta() && !saindo);
  perguntar();
  outroCorteZerar(); quadros(40); perguntar();
  sequencia("outro-corte");
  { outroCorteZerar(); quadros(60); perguntar();
    float menor = 255.0f;
    for (int i = 0; i < 90; i++) { quadros(1); float b = brilho(); if (b < menor) menor = b; }
    fprintf(stderr, "brilho menor=%.1f final=%.1f\n", menor, brilho());
    assert(menor > brilho() * .85f); }
  assert(outroCorteAnim > .99f && plrilha_rect(&(GfxRect){0}) && !visivel && !erroFonte);
  apertar(SDLK_RETURN, 1); apertar(SDLK_ESCAPE, 1);
  assert(player_outro_corte_aberta() && !player_outro_corte_resposta());
  // Outras teclas nao chegam ao player.
  apertar(SDLK_PAUSE, 0); apertar(SDLK_AUDIOPLAY, 0); apertar(SDLK_TAB, 0);
  assert(player_outro_corte_aberta() && !visivel && !saindo && !pausaPessoa && !scrubbing);
  // Setas: sem dar a volta.
  apertar(SDLK_RIGHT, 0); assert(outroCorteBotao == 1);
  apertar(SDLK_LEFT, 0); assert(outroCorteBotao == 0);
  apertar(SDLK_UP, 0); assert(outroCorteBotao == 0);
  quadros(40); salvar("outro-corte-foco-automatico");
  apertar(SDLK_DOWN, 0); assert(outroCorteBotao == 1);
  // OK no foco inicial = Manual. A resposta sai uma vez.
  apertar(SDLK_RETURN, 0); apertar(SDLK_RETURN, 0);
  assert(!player_outro_corte_aberta());
  assert(player_outro_corte_resposta() == PLR_OUTRO_CORTE_MANUAL && !player_outro_corte_resposta());
  quadros(40); salvar("outro-corte-depois");
  assert(outroCorteAnim < .01f);

  perguntar(); quadros(40);
  apertar(SDLK_LEFT, 0); apertar(SDLK_KP_ENTER, 0);
  assert(player_outro_corte_resposta() == PLR_OUTRO_CORTE_AUTOMATICO);
  perguntar(); quadros(40);
  apertar(SDLK_ESCAPE, 0);
  assert(!saindo && !pediuSair && player_outro_corte_resposta() == PLR_OUTRO_CORTE_VOLTAR);

  // Toque: os mesmos dois alvos, e so eles; antes da metade da entrada nao vale.
  int auto_ = -1;
  const PonteiroAlvo *alvos;
  ponteiro_teste_toque(1);
  perguntar();
  outroCortePonteiroAcao(0, 0); assert(player_outro_corte_aberta());
  quadros(40); ponteiro_quadro(relogio); quadros(1); ponteiro_desenhar();
  assert(!ponteiroNoTransporte() && !ponteiroNoPlayer());
  assert(alvosDaPergunta(&auto_) == 2 && auto_ >= 0);
  ponteiro_teste_lista(&alvos);
  alvos[auto_].ativar(alvos[auto_].a, alvos[auto_].b);
  assert(player_outro_corte_resposta() == PLR_OUTRO_CORTE_AUTOMATICO);
  ponteiro_teste_toque(0);

  // Com o proximo episodio e a pergunta de duracao no ar, o OK responde a esta.
  posplay_shot(0, 1, 1, 5, relogio + 60000); durDivDialogo = 1;
  assert(posplay_visivel());
  perguntar();
  assert(!posplay_visivel() && !durDivDialogo);
  quadros(40); assert(!posplay_visivel());
  apertar(SDLK_LEFT, 0); assert(outroCorteBotao == 0);
  apertar(SDLK_RETURN, 0);
  assert(player_outro_corte_resposta() == PLR_OUTRO_CORTE_AUTOMATICO && !posplay_visivel());

  // A folha passa na frente e a pergunta volta quando ela fecha.
  perguntar(); quadros(40);
  Stream st = { .altura = 1080, .fileIdx = -1 };
  snprintf(st.url, sizeof st.url, "https://example.invalid/0.mkv");
  stream_definir_lista(&st, 1);
  stream_folha_abrir(); quadros(40);
  assert(player_outro_corte_aberta() && !outroCorteNaTela());
  teclaFolha(stream_folha_evento, SDLK_ESCAPE); quadros(60);
  assert(!stream_folha_aberta() && outroCorteNaTela() && outroCorteAnim > .99f);

  // Fonte nova, fila sem saida e saida descartam a pergunta sem resposta.
  player_definir_fonte("fixture://nova.mp4");
  assert(!player_outro_corte_aberta() && !player_outro_corte_resposta() && outroCorteAnim == 0);
  perguntar(); quadros(40); apertar(SDLK_RETURN, 0);
  player_voltar_a_esperar();
  assert(!player_outro_corte_resposta());

  // "O que achou?" no ar: sai, e o OK responde a esta.
  reacao_teste_abrir("tt11280740", "Titulo", "series", 0, "", 0); quadros(30);
  assert(reacao_visivel());
  perguntar(); quadros(40);
  assert(!reacao_visivel());
  apertar(SDLK_LEFT, 0); assert(outroCorteBotao == 0);
  apertar(SDLK_RETURN, 0);
  assert(player_outro_corte_resposta() == PLR_OUTRO_CORTE_AUTOMATICO);

  // Nos creditos, sem video: o cartao do proximo episodio.
  { int t, e;
    ajustes_shot_valor("proximoAutoLocal", 0);
    posplay_fechar();
    duracaoReal = 1;   // a fonte que caiu ja tinha dito a duracao
    noFimDoEpisodio(100);
    assert(esperandoFonte && posplay_visivel());
    // Dispensado antes, nao renasce com a pergunta, com a folha nem depois.
    apertar(SDLK_AC_BACK, 0); assert(!posplay_visivel() && !saindo);
    perguntar(); assert(!posplay_na_tela());
    quadros(40); apertar(SDLK_RETURN, 0);
    assert(player_outro_corte_resposta() == PLR_OUTRO_CORTE_MANUAL);
    noFimDoEpisodio(100);
    assert(!posplay_visivel());
    // Sem dispensa: com a folha na frente some, nao conta e nao troca de episodio.
    posplay_fechar(); noFimDoEpisodio(100);
    assert(posplay_visivel());
    stream_folha_abrir(); quadros(2);
    assert(!posplay_na_tela());
    for (int i = 0; i < 30; i++) { noFimDoEpisodio(10);
      assert(!posplay_na_tela() && !posplay_pediu_episodio(&t, &e)); }
    teclaFolha(stream_folha_evento, SDLK_ESCAPE); noFimDoEpisodio(20);
    assert(!stream_folha_aberta() && posplay_visivel());
    // A fonte caiu nos creditos e nao ha outra: erro na tela e a folha na frente.
    player_erro_fonte(); assert(erroFonte && !esperandoFonte);
    posplay_fechar(); noFimDoEpisodio(100);
    assert(posplay_visivel());
    stream_folha_abrir(); quadros(2);
    for (int i = 0; i < 30; i++) { noFimDoEpisodio(10);
      assert(!posplay_na_tela() && !posplay_pediu_episodio(&t, &e)); }
    teclaFolha(stream_folha_evento, SDLK_ESCAPE); quadros(40);
    player_voltar_a_esperar();
    posplay_fechar(); posSeg = 60.0f; quadros(4); }

  // Dono, 28/12: a interface maior nao corta o texto.
  assert(ajustes_shot_valor("tamanhoUiLocal", 7));
  txt_degrau_definir(ajustes_degrau_texto());
  assert(ajustes_degrau_texto() > 1.1f);
  perguntar(); quadros(60); salvar("outro-corte-ampliado");

  // Miniatura e canal nunca perguntam.
  outroCorteZerar();
  mini = 1; assert(!player_outro_corte_perguntar()); mini = 0;
  canalSessao = 1;
  assert(!player_outro_corte_perguntar() && !player_outro_corte_aberta());
  canalSessao = 0;
  perguntar();
  player_encerrar();
  assert(!player_outro_corte_aberta() && !player_outro_corte_resposta());
  puts("player_outro_corte: OK, teclas, toque, camadas e saida");
  return 0;
}
