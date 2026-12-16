// A MAQUINA DA TELA DO DOLBY VISION EM MKV (dvtela.h). Sem GL, sem rede: os
// sinais do quadro entram a mao, como o player os montaria de video_dv_fase.
//
// O que protege (pedido do dono, 08/10, C9):
//   * a tela fica ate o pipeline CONFIRMAR o DV e tocar — nao sai no
//     loadCompleted, nem com DV sem `playing`, nem com `playing` sem DV;
//   * sai na recusa (perfil 7, audio, sonda) com o motivo, para a nota da ilha;
//   * Voltar cancela; OK no botao escolhe HDR10;
//   * os passos so andam com sinal real e a dica calma so vem com 60 s parado.
#include "dvtela.h"
#include "video.h"
#include "anim.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static SDL_Event tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  return e;
}

// O caminho feliz, sinal por sinal, com a tela de pe ate o fim.
static void ficaAteConfirmar(void) {
  DvtelaEstado e;
  DvtelaSinais s;
  Uint32 t = 1000;
  memset(&e, 0, sizeof e); memset(&s, 0, sizeof s);
  dvt_entrar(&e, t);
  assert(e.ativa && e.passo == DVT_PASSO_LER);
  assert(dvt_passo(&e, &s, t += 500) == 0 && e.passo == DVT_PASSO_LER);
  s.sondado = 1; s.perfil = 8;
  assert(dvt_passo(&e, &s, t += 500) == 0 && e.passo == DVT_PASSO_ACHOU && e.perfil == 8);
  s.caminho = 1;
  assert(dvt_passo(&e, &s, t += 500) == 0 && e.passo == DVT_PASSO_ABRIR);
  s.fonteAberta = 1;
  assert(dvt_passo(&e, &s, t += 9000) == 0 && e.passo == DVT_PASSO_ABRIR);
  s.carregado = 1;
  assert(dvt_passo(&e, &s, t += 500) == 0 && e.passo == DVT_PASSO_IMAGEM);
  // loadCompleted nao e DV: a tela fica (era aqui que o painel de pausa subia).
  assert(dvt_passo(&e, &s, t += 9000) == 0 && e.ativa);
  // DV sem playing: fica.
  s.dvConfirmado = 1;
  assert(dvt_passo(&e, &s, t += 100) == 0 && e.ativa);
  // playing sem DV (o HDR10 do player da TV, por exemplo): fica.
  s.dvConfirmado = 0; s.tocando = 1;
  assert(dvt_passo(&e, &s, t += 100) == 0 && e.ativa);
  // Os dois: sai, e diz por que.
  s.dvConfirmado = 1;
  assert(dvt_passo(&e, &s, t += 100) == DVT_SAIDA_DV);
  assert(!e.ativa && e.saida == DVT_SAIDA_DV && e.saiuEm == t);
  // Depois de sair, nada a faz voltar sozinha.
  assert(dvt_passo(&e, &s, t += 100) == 0 && !e.ativa);
}

// O HDR10 do player da TV tambem diz "playing" com hdr: so o caminho conta.
static void tocandoAntesDoCaminhoNaoSai(void) {
  DvtelaEstado e;
  DvtelaSinais s;
  memset(&e, 0, sizeof e); memset(&s, 0, sizeof s);
  dvt_entrar(&e, 0);
  s.tocando = 1; s.dvConfirmado = 1;   // sem caminho: nao pode ser o nosso DV
  assert(dvt_passo(&e, &s, 100) == 0 && e.ativa);
}

static void audioTrocadoViraPasso(void) {
  DvtelaEstado e;
  DvtelaSinais s;
  memset(&e, 0, sizeof e); memset(&s, 0, sizeof s);
  dvt_entrar(&e, 0);
  s.sondado = 1; s.perfil = 8; s.audioTrocado = 1;
  snprintf(s.audioDe, sizeof s.audioDe, "A_TRUEHD");
  snprintf(s.audioPara, sizeof s.audioPara, "A_EAC3");
  assert(dvt_passo(&e, &s, 100) == 0);
  assert(e.passo == DVT_PASSO_AUDIO && e.audioTrocado);
  assert(!strcmp(e.audioDe, "A_TRUEHD") && !strcmp(e.audioPara, "A_EAC3"));
}

// A recusa sai com o motivo; cada um vira uma nota diferente na ilha.
static void saiNaRecusa(void) {
  static const int MOTIVOS[] = { VIDEO_DV_NAO_SEM_DV, VIDEO_DV_NAO_PERFIL, VIDEO_DV_NAO_AUDIO,
                                 VIDEO_DV_NAO_SONDA, VIDEO_DV_NAO_LENTO, VIDEO_DV_NAO_FALHOU };
  unsigned i;
  for (i = 0; i < sizeof MOTIVOS / sizeof *MOTIVOS; i++) {
    DvtelaEstado e;
    DvtelaSinais s;
    memset(&e, 0, sizeof e); memset(&s, 0, sizeof s);
    dvt_entrar(&e, 0);
    s.sondado = 1; s.perfil = 7; s.recusa = MOTIVOS[i];
    assert(dvt_passo(&e, &s, 2000) == DVT_SAIDA_RECUSA);
    assert(!e.ativa && e.recusa == MOTIVOS[i]);
  }
  // A fonte falhou de vez: sai para o erro de sempre do player.
  { DvtelaEstado e;
    DvtelaSinais s;
    memset(&e, 0, sizeof e); memset(&s, 0, sizeof s);
    dvt_entrar(&e, 0);
    s.falhou = 1;
    assert(dvt_passo(&e, &s, 100) == DVT_SAIDA_FONTE && !e.ativa); }
}

// Sem mudanca por 60 s: a dica. Um passo novo a apaga e o relogio recomeca.
static void dicaCalma(void) {
  DvtelaEstado e;
  DvtelaSinais s;
  memset(&e, 0, sizeof e); memset(&s, 0, sizeof s);
  dvt_entrar(&e, 1000);
  assert(dvt_passo(&e, &s, 1000 + DVT_DICA_MS - 1) == 0 && !e.dica);
  assert(dvt_passo(&e, &s, 1000 + DVT_DICA_MS) == 0 && e.dica && e.ativa);
  s.sondado = 1; s.perfil = 8;
  assert(dvt_passo(&e, &s, 1000 + DVT_DICA_MS + 10) == 0 && !e.dica);
  assert(dvt_passo(&e, &s, 1000 + 2 * DVT_DICA_MS) == 0 && !e.dica);
  assert(dvt_passo(&e, &s, 1000 + 2 * DVT_DICA_MS + 10) == 0 && e.dica);
}

// A instancia do app: Voltar cancela, OK no botao escolhe HDR10, o resto e da tela.
static void teclas(void) {
  DvtelaSinais s;
  SDL_Event ev;
  memset(&s, 0, sizeof s);
  dvtela_entrar(100);
  assert(dvtela_ativa() && dvtela_visivel());
  ev = tecla(SDLK_LEFT);   assert(dvtela_evento(&ev, 150) == DVT_EV_ENGOLIU && dvtela_ativa());
  ev = tecla(SDLK_UP);     assert(dvtela_evento(&ev, 160) == DVT_EV_ENGOLIU && dvtela_ativa());
  assert(dvtela_foco_botao());
  ev = tecla(SDLK_ESCAPE); assert(dvtela_evento(&ev, 200) == DVT_EV_VOLTAR);
  assert(!dvtela_ativa() && dvtela_estado()->saida == DVT_SAIDA_VOLTAR);

  dvtela_entrar(300);
  assert(dvtela_ativa());
  // O OK que sobra do Play (segurado, ou o segundo toque) nao escolhe nada:
  // baixar a qualidade e decisao da pessoa, nunca de um toque perdido.
  ev = tecla(SDLK_RETURN); assert(dvtela_evento(&ev, 350) == DVT_EV_ENGOLIU && dvtela_ativa());
  ev = tecla(SDLK_RETURN); ev.key.repeat = 1;
  assert(dvtela_evento(&ev, 2000) == DVT_EV_ENGOLIU && dvtela_ativa());
  ev = tecla(SDLK_RETURN); assert(dvtela_evento(&ev, 2000) == DVT_EV_HDR10);
  assert(!dvtela_ativa() && dvtela_estado()->saida == DVT_SAIDA_HDR10);
  // Com a tela fora a tecla nao e dela.
  ev = tecla(SDLK_RETURN); assert(dvtela_evento(&ev, 2100) == DVT_EV_NADA);
  (void)s;
}

// A mola de saida esvai sobre o filme; Animacoes reduzidas corta.
static void esvai(void) {
  DvtelaSinais s;
  int i;
  memset(&s, 0, sizeof s);
  dvtela_entrar(1000);
  for (i = 0; i < 30; i++) dvtela_atualizar(&s, 1.0f / 60, 1000 + (Uint32)i * 16);
  assert(dvtela_alfa() > 0.99f);
  s.sondado = 1; s.perfil = 8; s.caminho = 1; s.fonteAberta = 1; s.carregado = 1;
  s.dvConfirmado = 1; s.tocando = 1;
  assert(dvtela_atualizar(&s, 1.0f / 60, 2000) == DVT_SAIDA_DV);
  assert(!dvtela_ativa() && dvtela_visivel());
  for (i = 0; i < 120; i++) dvtela_atualizar(&s, 1.0f / 60, 2000 + (Uint32)i * 16);
  assert(!dvtela_visivel() && dvtela_alfa() < 0.01f);
}

// #205: Cinema + DV desenha a cara cinematografica; Detalhada + DV, a antiga.
// Para cima / Para baixo na Cinema mostram a antiga; Voltar segue o mesmo.
static void variantes(void) {
  DvtelaSinais s;
  SDL_Event e;
  memset(&s, 0, sizeof s);
  assert(dvt_variante(0, 0) == DVT_VAR_CINEMA);
  assert(dvt_variante(1, 0) == DVT_VAR_DETALHADA);
  assert(dvt_variante(0, 1) == DVT_VAR_DETALHADA);
  dvtela_apresentacao(0);
  dvtela_entrar(1000);
  assert(dvtela_variante() == DVT_VAR_CINEMA);
  // Mesmo depois dos 800 ms, OK nao ativa o botao oculto da Cinema.
  { const SDL_Keycode oks[] = { SDLK_RETURN, SDLK_KP_ENTER, SDLK_SPACE };
    unsigned i;
    for (i = 0; i < sizeof oks / sizeof *oks; i++) {
      e = tecla(oks[i]);
      assert(dvtela_evento(&e, 5000) == DVT_EV_ENGOLIU && dvtela_ativa());
      assert(dvtela_variante() == DVT_VAR_CINEMA);
      assert(dvtela_estado()->saida == DVT_SAIDA_NADA);
    }
  }
  e = tecla(SDLK_DOWN);
  assert(dvtela_evento(&e, 5000) == DVT_EV_ENGOLIU && dvtela_ativa());
  assert(dvtela_variante() == DVT_VAR_DETALHADA);
  e = tecla(SDLK_ESCAPE);
  assert(dvtela_evento(&e, 5100) == DVT_EV_VOLTAR && !dvtela_ativa());
  // Tela nova volta a Cinema; com Detalhada as setas nao mudam nada.
  dvtela_entrar(9000);
  assert(dvtela_variante() == DVT_VAR_CINEMA);
  e = tecla(SDLK_UP);
  assert(dvtela_evento(&e, 10000) == DVT_EV_ENGOLIU && dvtela_ativa());
  e = tecla(SDLK_RETURN);
  assert(dvtela_evento(&e, 10000) == DVT_EV_HDR10 && !dvtela_ativa());
  dvtela_apresentacao(1);
  dvtela_entrar(10000);
  assert(dvtela_variante() == DVT_VAR_DETALHADA);
  dvtela_sair(DVT_SAIDA_FONTE, 10100);
}

// F11-22 (P9b) + M10 reduzido: 720 px, botao 60 px liberado aos 800 ms,
// fade linear 120 ms no reduzido e anel estacionario em 110 deg.
static void p9bEReduzido(void) {
  DvtelaSinais s;
  memset(&s, 0, sizeof s);
  assert(DVT_CARTAO_W == 720.0f);
  assert(DVT_BOTAO_H == 60.0f);
  assert(DVT_OK_ESPERA_MS == 800u);
  assert(fabsf(dvtela_anel_inicio(600u, 0) - 0.5f) < 0.01f);
  assert(fabsf(dvtela_anel_inicio(600u, 1) - (110.0f / 360.0f)) < 0.001f);
  assert(fabsf(dvtela_anel_inicio(987u, 1) - (110.0f / 360.0f)) < 0.001f);

  // Trava 800 ms do botao "Tocar em HDR10"
  dvtela_apresentacao(1);
  dvtela_entrar(2000u);
  assert(!dvtela_ok_pronto(2799u));
  assert(dvtela_ok_pronto(2800u));
  dvtela_apresentacao(0);
  dvtela_entrar(3000u);
  assert(!dvtela_ok_pronto(5000u)); // Cinema nao tem botao
  dvtela_sair(DVT_SAIDA_FONTE, 3100u);

  // Reduzido: fade linear 120 ms entrada e saida (nunca corte seco)
  anim_politica_reduzida = 1;
  for (int i = 0; i < 4; i++) dvtela_atualizar(&s, 0.060f, 3200u + (Uint32)i * 60u);
  assert(dvtela_alfa() == 0.0f);
  dvtela_apresentacao(1);
  dvtela_entrar(4000u);
  dvtela_atualizar(&s, 0.060f, 4060u);
  assert(fabsf(dvtela_alfa() - 0.5f) < 0.02f);
  dvtela_atualizar(&s, 0.060f, 4120u);
  assert(fabsf(dvtela_alfa() - 1.0f) < 0.01f);
  dvtela_sair(DVT_SAIDA_DV, 4200u);
  dvtela_atualizar(&s, 0.060f, 4260u);
  assert(fabsf(dvtela_alfa() - 0.5f) < 0.02f);
  dvtela_atualizar(&s, 0.060f, 4320u);
  assert(dvtela_alfa() == 0.0f && !dvtela_visivel());
  anim_politica_reduzida = 0;
}

int main(void) {
  variantes();
  ficaAteConfirmar();
  tocandoAntesDoCaminhoNaoSai();
  audioTrocadoViraPasso();
  saiNaRecusa();
  dicaCalma();
  teclas();
  esvai();
  p9bEReduzido();
  puts("dvtela: ok");
  return 0;
}
