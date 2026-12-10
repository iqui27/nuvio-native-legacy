#include "catalogo.h"
#include "dados.h"
#include "salvos.h"
#include "salvosorg.h"
#include "farolilha.h"
#include "nv_tokens.h"
#include "senseui.h"
#include "sensemix.h"
#include "explorar.h"
#include "video.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifdef NV_SHOT_HOOKS
void senseacao_shot_definir_estado(SenseEstado estado, const SenseResposta *resp);
int senseui_shot_n_alvos(void);
int senseui_shot_cancelar_focado(void);
int senseui_shot_foco_tipo(void);
float senseui_shot_dot_alpha(void);
float senseui_shot_alpha(void);
int senseui_shot_wash_passes(void);
void senseui_shot_set_ouvindo(int on);
uint64_t senseui_shot_resposta_geracao(void);
void senseui_shot_frase(char *dst, size_t cap);
void explorar_shot_focar_dock(int idx);
int explorar_shot_dock_foco(void);
#endif
extern const char *i18n(const char *s);

static void teclaSenseOverlay(SDL_Keycode codigo) {
  SDL_Event e = { .key = { .type = SDL_KEYDOWN, .keysym.sym = codigo } };
  senseui_evento(&e);
}

void fluxo04_testar_sense_overlay(void) {
#ifdef NV_SHOT_HOOKS
  SenseResposta resposta = {0}, atual = {0};
  char frase[64];

  senseacao_shot_definir_estado(SENSE_EST_PENSANDO, NULL);
  senseui_abrir(0);
  assert(senseui_shot_n_alvos() == 1);
  assert(senseui_shot_cancelar_focado());
  teclaSenseOverlay(SDLK_ESCAPE);
  for (int i = 0; i < 80; ++i) senseui_atualizar(0.03f, (Uint32)(i * 30));
  assert(!senseui_aberto());
  assert(senseacao_estado(&atual) == SENSE_EST_PENSANDO);

  senseui_abrir(0);
  assert(senseui_shot_n_alvos() == 1);
  assert(senseui_shot_cancelar_focado());
  teclaSenseOverlay(SDLK_RETURN);
  assert(senseacao_estado(&atual) == SENSE_EST_LIVRE);
  assert(senseui_aberto());

  senseui_fechar();
  for (int i = 0; i < 80; ++i) senseui_atualizar(0.03f, (Uint32)(i * 30));

  resposta.geracao = 41;
  resposta.nBlocos = 1;
  resposta.blocos[0].tipo = SENSE_B_TEXTO;
  snprintf(resposta.blocos[0].corpo, sizeof resposta.blocos[0].corpo, "Resposta preservada");
  senseacao_shot_definir_estado(SENSE_EST_PRONTO, &resposta);
  senseui_abrir(0);
  SDL_Event texto = { .text = { .type = SDL_TEXTINPUT } };
  snprintf(texto.text.text, sizeof texto.text.text, "Pedido preservado");
  senseui_evento(&texto);
  teclaSenseOverlay(SDLK_ESCAPE);
  for (int i = 0; i < 80; ++i) senseui_atualizar(0.03f, (Uint32)(3000 + i * 30));
  assert(!senseui_aberto());

  senseui_abrir(0);
  senseui_atualizar(0.016f, 6000);
  assert(senseui_shot_resposta_geracao() == 41);
  senseui_shot_frase(frase, sizeof frase);
  assert(strcmp(frase, "Pedido preservado") == 0);
  senseui_fechar();
  for (int i = 0; i < 80; ++i) senseui_atualizar(0.03f, (Uint32)(6100 + i * 30));
#endif
}

void fluxo04_testar_diagnostico_sem_amostras(void) {
  SenseResposta resposta = {0};
  VideoStats vs;
  video_simular_estatisticas(NULL);
  senseacao_resolver_local("diagnostico", &resposta);
  assert(resposta.nBlocos == 2);
  assert(resposta.blocos[1].tipo == SENSE_B_TEXTO);
  assert(strcmp(resposta.blocos[1].corpo,
                i18n("Sem amostras da reserva nesta sessão.")) == 0);

  // TPK: amostra valida EV_BUFFER em % sem inventar segundos
  video_stats_vazio(&vs);
  vs.bufferPct = 38;
  video_simular_estatisticas(&vs);
  memset(&resposta, 0, sizeof resposta);
  senseacao_resolver_local("diagnostico", &resposta);
  assert(resposta.nBlocos == 2);
  assert(strstr(resposta.blocos[1].corpo, "EV_BUFFER") != NULL);
  assert(strstr(resposta.blocos[1].corpo, "38%") != NULL);

  // Plataforma com segundos medidos
  video_stats_vazio(&vs);
  vs.bufferSeg = 14.2;
  video_simular_estatisticas(&vs);
  memset(&resposta, 0, sizeof resposta);
  senseacao_resolver_local("diagnostico", &resposta);
  assert(resposta.nBlocos == 2);
  assert(strstr(resposta.blocos[1].corpo, "14") != NULL);
  video_simular_estatisticas(NULL);
}

void fluxo04_testar_lote5_blocos(void) {
  SenseResposta resposta = {0};

  // O4: Sofa
  senseacao_resolver_local("quem está no sofá?", &resposta);
  assert(resposta.nBlocos >= 1);
  assert(resposta.blocos[0].tipo == SENSE_B_SOFA);

  // O5: Avaliar TV
  memset(&resposta, 0, sizeof resposta);
  senseacao_resolver_local("avaliar minha tv", &resposta);
  assert(resposta.nBlocos >= 1);
  assert(resposta.blocos[0].tipo == SENSE_B_TV);

  // O6: Mix Comedia e Cabe na sua noite
  memset(&resposta, 0, sizeof resposta);
  senseacao_resolver_local("mostre um mix de comédia", &resposta);
  assert(resposta.nBlocos >= 1);
  assert(resposta.blocos[0].tipo == SENSE_B_MIX);

  memset(&resposta, 0, sizeof resposta);
  senseacao_resolver_local("o que cabe na sua noite?", &resposta);
  assert(resposta.nBlocos >= 1);
}

void fluxo04_testar_fileira_e_mix(void) {
  SenseResposta resposta = {0};

  senseacao_resolver_local("crie uma fileira de comédia", &resposta);
  assert(resposta.nBlocos >= 1);
  assert(resposta.blocos[0].tipo == SENSE_B_ACAO);
  assert(resposta.blocos[0].acaoTipo == SENSE_AC_CRIAR_FILEIRA);

  memset(&resposta, 0, sizeof resposta);
  senseacao_resolver_local("mostre um mix de comédia", &resposta);
  assert(resposta.nBlocos >= 1);
  assert(resposta.blocos[0].tipo == SENSE_B_MIX);
}

void fluxo04_testar_motion_e_explorar(const char *dados) {
  // F-M1 normal: collapse 360ms, roll 420ms, shuffle 280ms, settle 240ms
  FarolFm1Pose pMid = {0}, pEnd = {0}, pRedMid = {0}, pRedEnd = {0};
  farolilha_fm1_amostrar(FAROL_FM1_COLLAPSE_MS + FAROL_FM1_ROLL_MS + 140, 0, 0, &pMid);
  assert(fabsf(pMid.rotDeg) > 0.5f);
  farolilha_fm1_amostrar(2400, 0, 0, &pEnd);
  assert(pEnd.focoVisivel == 1 && fabsf(pEnd.rotDeg) < 0.01f && fabsf(pEnd.scale - NV_FOCUS_SCALE) < 0.01f);

  // F-M1 reduzido: fade 200ms sem embaralhar nem giro
  farolilha_fm1_amostrar(FAROL_FM1_REDUCED_FADE_MS + 100, 1, 0, &pRedMid);
  assert(fabsf(pRedMid.rotDeg) < 0.001f && pRedMid.novaCapaAlpha > 0.4f && pRedMid.novaCapaAlpha < 0.6f);
  farolilha_fm1_amostrar(FAROL_FM1_REDUCED_FADE_MS * 2 + 10, 1, 0, &pRedEnd);
  assert(pRedEnd.focoVisivel == 1 && fabsf(pRedEnd.novaCapaAlpha - 1.0f) < 0.01f);

#ifdef NV_SHOT_HOOKS
  // O1-M1 normal: pontilhado elV7Z ativo em Ouvindo/Pensando e some em 320 ms no Pronto
  assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n"));
  ajustes_dir(dados);
  assert(!ajustes_animacoes_reduzidas());
  senseacao_shot_definir_estado(SENSE_EST_PENSANDO, NULL);
  senseui_abrir(0);
  for (int i = 0; i < 20; ++i) senseui_atualizar(0.016f, (Uint32)(100 + i * 16));
  assert(senseui_shot_dot_alpha() > 0.95f);

  SenseResposta pronto = {0};
  pronto.geracao = 60;
  pronto.nBlocos = 1;
  pronto.blocos[0].tipo = SENSE_B_TEXTO;
  snprintf(pronto.blocos[0].cabecalho, sizeof pronto.blocos[0].cabecalho, "Sense");
  snprintf(pronto.blocos[0].corpo, sizeof pronto.blocos[0].corpo, "OK");
  senseacao_shot_definir_estado(SENSE_EST_PRONTO, &pronto);
  // Apos 160 ms (metade de 320 ms), ainda esmaecendo; apos 350 ms, zerado
  for (int i = 0; i < 10; ++i) senseui_atualizar(0.016f, (Uint32)(500 + i * 16));
  assert(senseui_shot_dot_alpha() > 0.25f && senseui_shot_dot_alpha() < 0.75f);
  for (int i = 0; i < 14; ++i) senseui_atualizar(0.016f, (Uint32)(700 + i * 16));
  assert(senseui_shot_dot_alpha() < 0.01f);
  senseui_fechar();
  for (int i = 0; i < 80; ++i) senseui_atualizar(0.03f, (Uint32)(1200 + i * 30));

  // O1-M1 reduzido: fade em 120 ms (NV_MOTION_FADE_REDUCED_MS)
  assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 1\n"));
  ajustes_dir(dados);
  assert(ajustes_animacoes_reduzidas());
  senseacao_shot_definir_estado(SENSE_EST_PENSANDO, NULL);
  senseui_abrir(0);
  senseui_atualizar(0.06f, 4000);
  assert(senseui_shot_alpha() > 0.45f && senseui_shot_alpha() < 0.55f);
  senseui_atualizar(0.07f, 4070);
  assert(senseui_shot_alpha() > 0.99f && senseui_shot_dot_alpha() > 0.99f);
  senseacao_shot_definir_estado(SENSE_EST_PRONTO, &pronto);
  senseui_atualizar(0.13f, 4200);
  assert(senseui_shot_dot_alpha() < 0.01f);
  senseui_fechar();
  senseui_atualizar(0.13f, 4330);
  assert(!senseui_aberto());

  // Restaurar modo normal
  assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n"));
  ajustes_dir(dados);

  // Explorar: foco no dock do Sense (F-04 Ainda nao vi = 3, F-05 Mix = 5)
  explorar_iniciar();
  explorar_shot_focar_dock(3);
  assert(explorar_shot_dock_foco() == 3);
  explorar_shot_focar_dock(5);
  assert(explorar_shot_dock_foco() == 5);
  explorar_encerrar();
#else
  (void)dados;
#endif
}

void fluxo04_testar_dock(void) {
  assert(farolilha_sense_rgb(FAROLILHA_SENSE_OUVINDO) == (NV_C_SENSE_CYAN >> 8));
  assert(farolilha_sense_rgb(FAROLILHA_SENSE_PENSANDO) == (NV_C_SENSE_VIOLET >> 8));
  assert(farolilha_sense_rgb(FAROLILHA_SENSE_PRONTO) == (NV_C_SENSE_BLUE >> 8));
  assert(farolilha_sense_rgb(FAROLILHA_SENSE_FEITO) == (NV_C_SENSE_MAGENTA >> 8));

  // As assercoes de Dock L1-L2 aguardam o merge de #1026.
}
