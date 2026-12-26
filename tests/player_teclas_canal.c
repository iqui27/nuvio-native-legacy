// Real player_evento with a live channel on air: tap, hold and Back.
#include "video.h"
static int testeAtraso;
#define NV_TESTE_ATRASO testeAtraso
#include "../src/player.c"
#include <assert.h>
static void tecla(Uint32 tipo, SDL_Keycode k, int rep) {
  SDL_Event e = {0}; e.type = tipo; e.key.keysym.sym = k; e.key.repeat = (Uint8)rep; player_evento(&e);
}
static void toque(SDL_Keycode k) { tecla(SDL_KEYDOWN, k, 0); tecla(SDL_KEYUP, k, 0); }
static void zerar(void) {
  aberto = canalSessao = tocando = 1; mini = saindo = pediuSair = visivel = erroFonte = esperandoFonte = 0;
  anim = 0.0f; pedGuia = pedGuiaCheio = pedUltimo = pedZap = 0; infoAV = 0;
  memset(&avGesto, 0, sizeof avGesto); memset(&zapEst, 0, sizeof zapEst);
  avVoltouEm = 0; pausao_fechar(); posplay_fechar(); reacao_fechar();
}
static void passar(Uint32 ms) { avGestoPasso(avGesto.desde + ms); }
int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  snprintf(itemCanal.imdb, sizeof itemCanal.imdb, "%s", "m3u:t:1");
  snprintf(itemCanal.titulo, sizeof itemCanal.titulo, "%s", "Canal");
  SDL_Delay(5);
  zerar(); assert(ehCanal() && avVideoLimpo());
  // OK shows the controls on Pause, never the guide; the video keeps playing.
  botaoAV = 4; avFocoPosAnt = 4; avFocoId = AV_B_AUDIO;
  tecla(SDL_KEYDOWN, SDLK_RETURN, 0); assert(!visivel);
  tecla(SDL_KEYUP, SDLK_RETURN, 0);
  assert(visivel && !pedGuia && tocando && botaoAV == 0 && avFocoId == AV_B_PAUSA);
  // UP closes them; UP again shows them.
  toque(SDLK_UP); assert(!visivel);
  toque(SDLK_UP); assert(visivel && !pedZap);
  // Holding UP over the controls only closes them: the repeats of that same press,
  // flagged or not, neither bring them back nor change the channel.
  for (int rep = 0; rep < 2; rep++) {
    zerar(); visivel = 1; tecla(SDL_KEYDOWN, SDLK_UP, 0); assert(!visivel);
    for (int i = 0; i < 8; i++) { tecla(SDL_KEYDOWN, SDLK_UP, rep); passar(500u + 100u * (Uint32)i); }
    assert(!pedZap && !visivel);
    tecla(SDL_KEYUP, SDLK_UP, 0); assert(!pedZap && !visivel && !avGesto.tecla);
    toque(SDLK_UP); assert(visivel); }
  // A flagged repeat after a long gap is still the same press.
  zerar(); visivel = 1; tecla(SDL_KEYDOWN, SDLK_UP, 0); avGesto.ultimo -= 5000u;
  tecla(SDL_KEYDOWN, SDLK_UP, 1); passar(500); assert(!pedZap && !visivel);
  // DOWN opens the quick guide, from clear video and from the controls.
  zerar(); toque(SDLK_DOWN); assert(pedGuia && !pedZap);
  zerar(); visivel = 1; tecla(SDL_KEYDOWN, SDLK_DOWN, 0); assert(pedGuia);
  // Holding OK goes to the last channel once; repeats never reach Pause.
  zerar(); tecla(SDL_KEYDOWN, SDLK_RETURN, 0); passar(499); assert(!pedUltimo);
  passar(500); assert(pedUltimo && !visivel);
  pedUltimo = 0; visivel = 1;             // the new channel opened with its controls up
  for (int i = 0; i < 6; i++) { tecla(SDL_KEYDOWN, SDLK_RETURN, 1); assert(tocando && !pedUltimo); }
  tecla(SDL_KEYUP, SDLK_RETURN, 0); assert(tocando);
  // Holding the arrows changes the channel once.
  zerar(); tecla(SDL_KEYDOWN, SDLK_UP, 0); tecla(SDL_KEYDOWN, SDLK_UP, 1); passar(500);
  assert(pedZap == -1 && !visivel);
  zerar(); tecla(SDL_KEYDOWN, SDLK_DOWN, 0); tecla(SDL_KEYDOWN, SDLK_DOWN, 1); passar(500);
  assert(pedZap == 1 && !pedGuia); tecla(SDL_KEYUP, SDLK_DOWN, 0); assert(!pedGuia);
  // A primeira repeticao pode chegar aos 600 ms, depois do limiar de hold.
  zerar(); tecla(SDL_KEYDOWN, SDLK_DOWN, 0); passar(500);
  assert(!pedZap && !pedGuia && !avGesto.feito);
  tecla(SDL_KEYDOWN, SDLK_DOWN, 1); passar(600);
  assert(pedZap == 1 && !pedGuia);
  // Controle sem repeticao e sem KEYUP: fallback apos a janela da primeira repeticao.
  zerar(); tecla(SDL_KEYDOWN, SDLK_DOWN, 0); passar(AV_GESTO_SEM_KEYUP_MS - 1);
  assert(!pedZap && !pedGuia);
  passar(AV_GESTO_SEM_KEYUP_MS); assert(pedGuia && !pedZap);
  // A lone CH+ is immediate, except on a one-connection account: there the first
  // press waits too, so a quick sequence opens only the final channel (issue 205).
  { int off = 0; zerar(); avZap(1);
    assert(aovivo_zap_pronto(&zapEst, zapEst.ultimo, &off) && off == 1);
    snprintf(itemCanal.imdb, sizeof itemCanal.imdb, "%s", "xtream:1");
    assert(xtream_e_id(player_id_canal()));
    xtream_definir_conexoes_modo(2); zerar(); avZap(1);
    assert(aovivo_zap_pronto(&zapEst, zapEst.ultimo, &off) && off == 1);
    xtream_definir_conexoes_modo(1); zerar(); avZap(1);
    assert(!aovivo_zap_pronto(&zapEst, zapEst.ultimo + 50u, &off)); avZap(1);
    assert(!aovivo_zap_pronto(&zapEst, zapEst.ultimo + AV_ZAP_MS - 1u, &off));
    assert(aovivo_zap_pronto(&zapEst, zapEst.ultimo + AV_ZAP_MS, &off) && off == 2);
    xtream_fonte_selecionar(11);
    xtream_definir_conexoes_modo(2);
    assert(!xtream_conexoes_limitadas());
    assert(xtream_canal_limitado("xtream:1"));
    assert(!xtream_canal_limitado("xtream:@0000000b:1"));
    zerar(); avZap(1);
    assert(!aovivo_zap_pronto(&zapEst, zapEst.ultimo + 50u, &off));
    assert(!xtream_conexoes_limitadas());
    xtream_fonte_selecionar(0);
    xtream_definir_conexoes_modo(0);
    snprintf(itemCanal.imdb, sizeof itemCanal.imdb, "%s", "m3u:t:1"); }
  // Asking for the last channel replaces a zap app.c has not read yet.
  zerar(); pedZap = 1; avZap(1); tecla(SDL_KEYDOWN, SDLK_0, 0);
  assert(!player_pediu_zap() && !zapEst.pend && player_pediu_ultimo());
  // A key held since another screen does nothing here.
  zerar(); tecla(SDL_KEYDOWN, SDLK_RETURN, 1); tecla(SDL_KEYUP, SDLK_RETURN, 0); assert(!visivel && !pedUltimo);
  // The error card keeps its keys.
  zerar(); erroFonte = 1; avErroFoco = 0; tecla(SDL_KEYDOWN, SDLK_RETURN, 0); assert(pedRecarregar);
  // Back: controls first, then out.
  zerar(); visivel = 1; tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0); assert(!visivel && !saindo);
  tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0); assert(saindo && pediuSair);
  // Behind live: the first Back catches up, the second leaves even if the TV refused.
  zerar(); testeAtraso = 90; tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0); assert(!saindo && avVoltouEm);
  tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0); assert(saindo && pediuSair);
  // Same millisecond on even and odd clocks, and a refusal much later asks again.
  for (int i = 0; i < 40; i++) { zerar(); testeAtraso = 90; SDL_Delay(1);
    tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0); tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0); assert(saindo); }
  zerar(); avVoltouEm = SDL_GetTicks() - AV_VOLTOU_MS - 5u; tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0); assert(!saindo);
  zerar(); testeAtraso = 9; tecla(SDL_KEYDOWN, SDLK_ESCAPE, 0); assert(saindo);
  testeAtraso = 0;
  // Random keys: never a film shortcut, never stuck.
  { static const SDL_Keycode K[] = { SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN };
    unsigned r = 7; zerar();
    for (int i = 0; i < 1000; i++) { r = r * 1103515245u + 12345u; SDL_Keycode k = K[(r >> 16) % 5];
      if ((r >> 24) & 1) toque(k);
      else { tecla(SDL_KEYDOWN, k, 0); tecla(SDL_KEYDOWN, k, 1); if (avGesto.tecla) passar(500); tecla(SDL_KEYUP, k, 0); }
      assert(aberto && !saindo && !avGesto.tecla && botaoAV >= 0); pedGuia = pedZap = pedUltimo = 0; } }
  SDL_Quit();
  puts("PASS: live channel keys: tap, hold, dead repeats, Back to live");
  return 0;
}
