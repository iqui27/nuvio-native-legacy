// Controle real no intervalo entre descartar uma URL e aplicar o ponto
// na proxima. O backend de teste registra o seek, sem abrir rede ou janela.
#include "../src/player.c"
#include <assert.h>
void nav21_offline(void);

static void apertar(SDL_Keycode tecla, int repetir) {
  SDL_Event ev = { .key = { .type = SDL_KEYDOWN, .keysym.sym = tecla } };
  player_evento(&ev);
  if (repetir) {
    ev.key.repeat = 1;
    player_evento(&ev);
    player_evento(&ev);
  }
  ev.type = SDL_KEYUP;
  player_evento(&ev);
}

static void testarTransporte(double alvo) {
  SDL_Keycode teclas[] = { SDLK_RETURN, SDLK_KP_ENTER, SDLK_SPACE, SDLK_PAUSE,
                           SDLK_AUDIOPLAY, SDLK_LEFT, SDLK_RIGHT };
  assert(recuperacaoSemVideo());
  assert(ponteiroNoPlayer() && !ponteiroNoTransporte());
  for (int barra = 0; barra < 2; barra++) {
    visivel = barra; barraFoco = 1;
    for (unsigned i = 0; i < sizeof teclas / sizeof *teclas; i++) {
      apertar(teclas[i], 1);
      recuperacaoAtualizar(SDL_GetTicks(), 0, 0);
      assert(recuperacao.ativa && !pausaPessoa && tocando && !scrubbing);
      assert(posSeg == alvo && player_retomada_fonte_pendente() == alvo);
      assert(!pedFontes && !pedFaixas);
    }
  }
  player_pausar(1);
  assert(!pausaPessoa && tocando && !ativarAcaoInterna(PLR_REINICIAR, 0));
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  nav21_offline();
  dados_iniciar("");
  assert(ajustes_shot_valor("plrBotoesLadoLocal", 0));
  const double alvo = 612.25;
  VideoSimulacao v = { .aceita = 1, .ativaAoTocar = 1, .buscaMove = 1, .tocando = 1,
                       .pronto = 1, .duracao = 1800, .pos = alvo };
  video_simular(&v);
  aberto = tocando = retomadaAplicada = 1;
  player_shot_tocou("fixture://original.mp4", alvo, v.duracao);
  recuperacaoAtualizar(SDL_GetTicks(), 0, 0);
  SDL_Event movimento = { .motion = { .type = SDL_MOUSEMOTION, .x = 280, .y = 200 } };
  assert(ponteiro_evento(&movimento, player_evento) && ponteiroNoTransporte());
  player_definir_retomada_fonte(alvo);
  assert(player_recuperacao_automatica().ativa);
  player_voltar_a_esperar();
  assert(!comVideo && esperandoFonte);
  testarTransporte(alvo);

  // A fileira continua acessivel, inclusive OK em uma folha e Voltar.
  visivel = 0;
  apertar(SDLK_DOWN, 0);
  assert(visivel && !barraFoco && botao == PLR_CC);
  apertar(SDLK_RETURN, 1);
  assert(player_pediu_faixas() == 2);
  apertar(SDLK_RIGHT, 0);
  assert(botao == PLR_AUDIO);
  apertar(SDLK_RETURN, 0);
  assert(player_pediu_faixas() == 1);
  apertar(SDLK_PAUSE, 1);
  assert(botao == PLR_AUDIO && !barraFoco);
  for (int i = 0; i < PLR_NBTNS && botao != PLR_FONTES; i++) apertar(SDLK_LEFT, 0);
  assert(botao == PLR_FONTES);
  apertar(SDLK_RETURN, 1);
  assert(player_pediu_fontes());
  assert(recuperacao.ativa && !pausaPessoa && !scrubbing);

  v.pronto = 0; v.pos = 0; video_simular(&v);
  player_definir_fonte("fixture://renovada.mp4");
  assert(comVideo && !esperandoFonte && !video_pronto());
  testarTransporte(alvo);
  v.pronto = 1; video_simular(&v);
  testarTransporte(alvo); // o primeiro quadro nao aplicou o seek ainda
  assert(video_pos() == 0);
  player_atualizar(.016f, SDL_GetTicks());
  player_atualizar(.016f, SDL_GetTicks());
  assert(video_pos() == alvo && !recuperacao.ativa && !pausaPessoa);
  assert(ponteiroNoTransporte());
  apertar(SDLK_PAUSE, 1);
  assert(pausaPessoa && !tocando); // a tecla e aceita uma vez apos a retomada
  apertar(SDLK_PAUSE, 0);
  assert(!pausaPessoa && tocando);
  assert(player_recuperacao_automatica().ativa);
  player_voltar_a_esperar();
  apertar(SDLK_ESCAPE, 0);
  assert(saindo && pediuSair);
  SDL_Quit();
  puts("player_recuperacao: OK, pausa, seek, ponteiro, menus e Voltar durante a troca OK");
  return 0;
}
