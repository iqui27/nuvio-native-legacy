#include "catalogo.h"
#include "dados.h"
#include "salvos.h"
#include "salvosorg.h"
#include "farolilha.h"
#include "nv_tokens.h"
#include "senseui.h"
#include "sensemix.h"
#include "explorar.h"
#include "ajustes.h"
#include "layout.h"
#include "perfis.h"
#include "text.h"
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
int senseui_shot_dot_draw_calls(void);
int senseui_shot_mini_alocado(void);
unsigned senseui_shot_diag_no_tok(int n);
int senseui_shot_targ_row(int tipo, int idx);
int senseui_shot_primaria_estilo(void);
void senseui_shot_sync_targets(void);
void senseui_shot_definir_frase(const char *txt);
void senseui_shot_limpar_frase(void);
int senseui_shot_definir_foco(int tipo, int idx);
int senseui_shot_foco_idx(void);
int explorar_shot_inline_ativo(void);
void explorar_shot_chip_foco_rgb(int *r, int *g, int *b);
void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo_);
int senseui_shot_targ_bloco(int tipo, int idx);
int senseui_shot_sofa_pills_visiveis(void);
int senseui_shot_wash_modo(void);
int senseui_shot_targ_rect(int tipo, int idx, float *x, float *y, float *w, float *h);
void stream_definir_tela(int hdr, int dv);
void stream_definir_decoder4k(int hevc, int avc, int vp9, int av1);
void stream_definir_audio_capacidades(int truehd, int dts, int dtshd, int eac3, int ac3);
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
  /* I1-04 (TlIUr): reaberto pela pilula e cancelado, volta ao relogio neutro */
  for (int i = 0; i < 80; ++i) senseui_atualizar(0.03f, (Uint32)(i * 30));
  assert(!senseui_aberto());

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

  // O1-M1 reduzido: dissolver em 200 ms (SENSE.md 18, O1 <-> I1)
  assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 1\n"));
  ajustes_dir(dados);
  assert(ajustes_animacoes_reduzidas());
  senseacao_shot_definir_estado(SENSE_EST_PENSANDO, NULL);
  senseui_abrir(0);
  senseui_atualizar(0.10f, 4000);
  assert(senseui_shot_alpha() > 0.45f && senseui_shot_alpha() < 0.55f);
  senseui_atualizar(0.11f, 4110);
  assert(senseui_shot_alpha() > 0.99f && senseui_shot_dot_alpha() > 0.99f);
  senseacao_shot_definir_estado(SENSE_EST_PRONTO, &pronto);
  senseui_atualizar(0.13f, 4200);
  assert(senseui_shot_dot_alpha() < 0.01f);
  senseui_fechar();
  senseui_atualizar(0.21f, 4410);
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

static float srgbCanal(int c) {
  float v = (float)c / 255.0f;
  return (v <= 0.03928f) ? (v / 12.92f) : powf((v + 0.055f) / 1.055f, 2.4f);
}

static float relLuma(int r, int g, int b) {
  return 0.2126f * srgbCanal(r) + 0.7152f * srgbCanal(g) + 0.0722f * srgbCanal(b);
}

void fluxo04_testar_revisao_p1(const char *dados) {
  (void)dados;
#ifdef NV_SHOT_HOOKS
  // P1-06 & P1-09: traduz "Why" e acento primario usa peso Bold (700)
  {
    int corpo = 0, peso = 0;
    assert(strcmp(i18n("Por quê"), "Why") == 0);
    txt_estilo_medidas((TxtEstilo)senseui_shot_primaria_estilo(), &corpo, &peso);
    assert(corpo == NV_TXT_BODY_L_STRONG_SIZE && peso >= 2);
  }

  // P1-01: abrir dock nao forca indice magico 2; usa alvo semantico da cena
  senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
  senseui_shot_limpar_frase();
  senseui_abrir(0);
  senseui_atualizar(0.016f, 100);
  assert(senseui_shot_n_alvos() > 3);
  /* O7-07 (rfEqe): sem rascunho o foco nasce no campo; Descer entra na grade */
  assert(senseui_shot_foco_tipo() == 1);
  senseui_fechar();
  senseui_encerrar();

  senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
  senseui_shot_limpar_frase();
  senseui_abrir(1);
  senseui_atualizar(0.016f, 110);
  assert(senseui_shot_foco_tipo() == 1);
  senseui_fechar();
  senseui_encerrar();

  {
    SenseResposta rTit = {0};
    rTit.geracao = 88;
    rTit.nBlocos = 1;
    rTit.blocos[0].tipo = SENSE_B_TITULOS;
    snprintf(rTit.blocos[0].cabecalho, sizeof rTit.blocos[0].cabecalho, "Resultados");
    rTit.blocos[0].nTitulos = 3;
    for (int i = 0; i < 3; i++) {
      snprintf(rTit.blocos[0].titulos[i].imdb, sizeof rTit.blocos[0].titulos[i].imdb, "tt000%d", i + 1);
      snprintf(rTit.blocos[0].titulos[i].titulo, sizeof rTit.blocos[0].titulos[i].titulo, "Filme %d", i + 1);
      rTit.blocos[0].titulos[i].catIndice = i;
    }
    senseacao_shot_definir_estado(SENSE_EST_PRONTO, &rTit);
    senseui_abrir(0);
    senseui_atualizar(0.016f, 120);
    assert(senseui_shot_n_alvos() > 3);
    assert(senseui_shot_foco_tipo() == 8 && senseui_shot_foco_idx() == 0);
    senseui_fechar();
    senseui_encerrar();
  }

  // P1-02: Mix registra TARG_MIX_TIPO em row menor que TARG_MIX_CARD e D-pad casa Y
  senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_MIX, .arg = 0 });
  senseui_atualizar(0.016f, 200);
  senseui_shot_sync_targets();
  assert(senseui_shot_targ_row(16, 0) >= 1); // TARG_MIX_TIPO
  assert(senseui_shot_targ_row(17, 0) > senseui_shot_targ_row(16, 0)); // TARG_MIX_CARD abaixo
  assert(senseui_shot_definir_foco(17, 0) == 1);
  assert(senseui_shot_foco_tipo() == 17);
  teclaSenseOverlay(SDLK_UP);
  assert(senseui_shot_foco_tipo() == 16);
  teclaSenseOverlay(SDLK_DOWN);
  assert(senseui_shot_foco_tipo() == 17);
  senseui_fechar();
  senseui_encerrar();

  // P1-03: troca de perfil zera S.frase/parcial/geracoes e impede vazar consulta para infantil
  {
    static const char *const NOMES[2] = { "Adulto", "Infantil" };
    static const int PINS[2] = { 0, 0 };
    char fbuf[128] = "";
    SenseResposta rPriv = {0};
    rPriv.geracao = 77;
    rPriv.nBlocos = 1;
    rPriv.blocos[0].tipo = SENSE_B_TEXTO;
    snprintf(rPriv.blocos[0].cabecalho, sizeof rPriv.blocos[0].cabecalho, "Adulto");
    snprintf(rPriv.blocos[0].corpo, sizeof rPriv.blocos[0].corpo, "Consulta perfil 1");
    perfis_teste_definir(NOMES, PINS, 2, 1);
    senseacao_shot_definir_estado(SENSE_EST_PRONTO, &rPriv);
    senseui_abrir(0);
    senseui_shot_definir_frase("consulta privada perfil 1");
    senseui_atualizar(0.016f, 250);
    senseui_frase_atual(fbuf, sizeof fbuf);
    assert(strcmp(fbuf, "consulta privada perfil 1") == 0);
    assert(senseui_shot_resposta_geracao() == 77);
    perfis_teste_definir(NOMES, PINS, 2, 2);
    senseui_atualizar(0.016f, 300);
    senseui_frase_atual(fbuf, sizeof fbuf);
    assert(fbuf[0] == 0);
    assert(!senseui_aberto());
    assert(senseui_shot_resposta_geracao() == 0);
    senseui_abrir(0);
    senseui_frase_atual(fbuf, sizeof fbuf);
    assert(fbuf[0] == 0);
    assert(senseui_shot_resposta_geracao() == 0);
    assert(senseui_shot_definir_foco(1, 0) == 1);
    teclaSenseOverlay(SDLK_RETURN);
    senseui_frase_atual(fbuf, sizeof fbuf);
    assert(fbuf[0] == 0 && senseui_shot_resposta_geracao() == 0);
    senseui_fechar();
    senseui_encerrar();
    perfis_teste_definir(NOMES, PINS, 2, 1);
    senseui_atualizar(0.016f, 310);
  }

  // P1-04 & P2-02: contraste legivel (>= 4.5:1) sobre NV_C_SOLID_CHIP e Back fecha inline
  {
    int cr = 0, cg = 0, cb = 0;
    int bgR = (int)((NV_C_SOLID_CHIP >> 24) & 255u);
    int bgG = (int)((NV_C_SOLID_CHIP >> 16) & 255u);
    int bgB = (int)((NV_C_SOLID_CHIP >> 8) & 255u);
    float lFg, lBg, ratio;
    explorar_shot_chip_foco_rgb(&cr, &cg, &cb);
    lFg = relLuma(cr, cg, cb);
    lBg = relLuma(bgR, bgG, bgB);
    ratio = (lFg > lBg) ? ((lFg + 0.05f) / (lBg + 0.05f)) : ((lBg + 0.05f) / (lFg + 0.05f));
    assert(ratio >= 4.5f);

    explorar_iniciar();
    explorar_abrir_sense(EX_SENSE_ACHAR, 1);
    assert(explorar_shot_inline_ativo() != 0);
    SDL_Event backEv = { .key = { .type = SDL_KEYDOWN, .keysym = { .scancode = NV_SCANCODE_BACK, .sym = 0 } } };
    explorar_evento(&backEv);
    assert(explorar_shot_inline_ativo() == 0);
    assert(!explorar_quer_sair());
    explorar_encerrar();
  }

  // P2-03: bloqueia edicao de S.frase em PENSANDO e prioriza sugestao focada no LIVRE
  {
    char fbuf[128] = "";
    senseacao_shot_definir_estado(SENSE_EST_PENSANDO, NULL);
    senseui_abrir(0);
    assert(senseui_shot_cancelar_focado());
    senseui_shot_definir_frase("manter pedido");
    teclaSenseOverlay(SDLK_BACKSPACE);
    teclaSenseOverlay(SDLK_a);
    senseui_frase_atual(fbuf, sizeof fbuf);
    assert(strcmp(fbuf, "manter pedido") == 0);
    senseui_fechar();

    senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
    senseui_abrir(0);
    senseui_shot_definir_frase("rascunho antigo");
    assert(senseui_shot_definir_foco(31, 0) == 1); // TARG_SUG_IDLE
    teclaSenseOverlay(SDLK_RETURN);
    senseui_frase_atual(fbuf, sizeof fbuf);
    assert(strcmp(fbuf, "rascunho antigo") != 0);
    senseui_fechar();
    senseui_encerrar();
    senseacao_limpar();
    senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
  }

  // P2-06: suavidade de farolilha_fm1_amostrar em tSpreadIni
  {
    int tSpread = FAROL_FM1_COLLAPSE_MS + FAROL_FM1_ROLL_MS + 470;
    FarolFm1Pose p0 = {0}, p1 = {0};
    farolilha_fm1_amostrar(tSpread, 0, 0, &p0);
    farolilha_fm1_amostrar(tSpread + 1, 0, 0, &p1);
    assert(fabsf(p0.novaCapaAlpha) < 0.01f);
    assert(fabsf(p1.novaCapaAlpha - p0.novaCapaAlpha) < 0.05f);
  }

  // R2-P1-01: pilulas da sessao do sofa em O4-04 e O4-06 recebem bloco == 0 e passam no filtro de desenho/hit-test
  for (int modo = 0; modo < 2; modo++) {
    SenseResposta rSofa = {0};
    rSofa.geracao = (uint64_t)(900 + modo);
    rSofa.nBlocos = 2;
    rSofa.blocos[0].tipo = SENSE_B_ACAO;
    rSofa.blocos[0].acaoTipo = SENSE_AC_SOFA;
    rSofa.blocos[0].acaoExecutada = 1;
    rSofa.blocos[0].acaoDesfeita = (modo == 1) ? 1 : 0;
    snprintf(rSofa.fala, sizeof rSofa.fala, "%s",
             modo ? "Undone: the session continues with You, Ana and Bruno"
                  : "4 titles all three will like");
    snprintf(rSofa.blocos[0].cabecalho, sizeof rSofa.blocos[0].cabecalho, "%s", rSofa.fala);
    snprintf(rSofa.blocos[0].acaoResumo, sizeof rSofa.blocos[0].acaoResumo,
             "You, Ana and Bruno · session since 20:40");
    snprintf(rSofa.blocos[0].fatos[0][0], sizeof rSofa.blocos[0].fatos[0][0], "part:Y");
    snprintf(rSofa.blocos[0].fatos[0][1], sizeof rSofa.blocos[0].fatos[0][1], "You");
    snprintf(rSofa.blocos[0].fatos[1][0], sizeof rSofa.blocos[0].fatos[1][0], "part:A");
    snprintf(rSofa.blocos[0].fatos[1][1], sizeof rSofa.blocos[0].fatos[1][1], "Ana");
    snprintf(rSofa.blocos[0].fatos[2][0], sizeof rSofa.blocos[0].fatos[2][0], "part:B");
    snprintf(rSofa.blocos[0].fatos[2][1], sizeof rSofa.blocos[0].fatos[2][1], "Bruno");
    snprintf(rSofa.blocos[0].fatos[3][0], sizeof rSofa.blocos[0].fatos[3][0], "pill:sec");
    snprintf(rSofa.blocos[0].fatos[3][1], sizeof rSofa.blocos[0].fatos[3][1], "Change who's on the couch");
    snprintf(rSofa.blocos[0].fatos[4][0], sizeof rSofa.blocos[0].fatos[4][0], "pill:encerrar");
    snprintf(rSofa.blocos[0].fatos[4][1], sizeof rSofa.blocos[0].fatos[4][1], "End session");
    rSofa.blocos[0].nFatos = 5;

    rSofa.blocos[1].tipo = SENSE_B_TITULOS;
    rSofa.blocos[1].nTitulos = 4;
    for (int ti = 0; ti < 4; ti++) {
      snprintf(rSofa.blocos[1].titulos[ti].imdb, sizeof rSofa.blocos[1].titulos[ti].imdb, "tt777000%d", ti);
      snprintf(rSofa.blocos[1].titulos[ti].titulo, sizeof rSofa.blocos[1].titulos[ti].titulo, "Filme %d", ti);
      rSofa.blocos[1].titulos[ti].catIndice = ti;
    }

    senseacao_shot_definir_estado(SENSE_EST_PRONTO, &rSofa);
    senseui_abrir(0);
    senseui_atualizar(0.016f, (Uint32)(500 + modo * 20));
    senseui_shot_sync_targets();
    assert(senseui_shot_sofa_pills_visiveis() == 2);
    assert(senseui_shot_targ_bloco(26, 3) == 0); // TARG_ACAO_SEC: Change who's on the couch
    assert(senseui_shot_targ_bloco(26, 4) == 0); // TARG_ACAO_SEC: End session
    float sx = 0.0f, sy = 0.0f, sw = 0.0f, sh = 0.0f;
    assert(senseui_shot_targ_rect(26, 3, &sx, &sy, &sw, &sh) == 1 && sw > 0.0f && sh > 0.0f);
    assert(senseui_shot_targ_rect(26, 4, &sx, &sy, &sw, &sh) == 1 && sw > 0.0f && sh > 0.0f);
    if (modo == 1) assert(senseui_shot_wash_modo() == 3); // O4-06 ambar desfeito
    senseui_fechar();
    senseui_encerrar();
  }

  // R2-P2-02: estado desfeito (O1-05 ZtwJg) ativa wash ambar (modo 3)
  {
    SenseResposta rDesf = {0};
    rDesf.geracao = 905;
    rDesf.nBlocos = 1;
    rDesf.blocos[0].tipo = SENSE_B_ACAO;
    rDesf.blocos[0].acaoTipo = SENSE_AC_CRIAR_LISTA;
    rDesf.blocos[0].acaoExecutada = 1;
    rDesf.blocos[0].acaoDesfeita = 1;
    snprintf(rDesf.fala, sizeof rDesf.fala, "Undone: Arrival left your list");
    snprintf(rDesf.blocos[0].cabecalho, sizeof rDesf.blocos[0].cabecalho, "%s", rDesf.fala);
    snprintf(rDesf.blocos[0].fatos[0][0], sizeof rDesf.blocos[0].fatos[0][0], "pill:desfazer-voltar");
    snprintf(rDesf.blocos[0].fatos[0][1], sizeof rDesf.blocos[0].fatos[0][1], "Back to the answer");
    rDesf.blocos[0].nFatos = 1;
    rDesf.temUndo = 1;
    rDesf.undoDisponivel = 0;
    rDesf.undoDesfeito = 1;
    senseacao_shot_definir_estado(SENSE_EST_PRONTO, &rDesf);
    senseui_abrir(0);
    senseui_atualizar(0.016f, 560);
    assert(senseui_shot_wash_modo() == 3);
    senseui_fechar();
    senseui_encerrar();
  }

  // R2-P2-03: TV Apply changes dentro da caixa (O5-01) e Undo all apos Previous/Next (O5-03)
  {
    assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n"));
    ajustes_dir(dados);
    stream_definir_decoder4k(1, -1, -1, 1);
    stream_definir_tela(0, 0);
    stream_definir_audio_capacidades(0, 0, 0, 1, 1);
    senseui_abrir_pedido((SensePedidoLocal){ .tipo = SENSE_PED_AVALIAR_TV, .arg = 0 });
    senseui_atualizar(0.016f, 600);
    senseui_shot_sync_targets();
    assert(senseacao_tv_proposta_n() > 0);
    assert(senseacao_pagina_total() > 1);
    float ax = 0, ay = 0, aw = 0, ah = 0, px0 = 0, py0 = 0, pw0 = 0, ph0 = 0, nx0 = 0, ny0 = 0, nw0 = 0, nh0 = 0;
    assert(senseui_shot_targ_rect(14, -1, &ax, &ay, &aw, &ah) == 1); // TARG_TV_APLICAR
    assert(senseui_shot_targ_rect(21, -1, &px0, &py0, &pw0, &ph0) == 1); // TARG_PAG_ANT
    assert(senseui_shot_targ_row(14, -1) < senseui_shot_targ_row(21, -1));
    assert(ay + ah < py0);
    assert(senseui_shot_foco_tipo() == 14);
    teclaSenseOverlay(SDLK_DOWN);
    assert(senseui_shot_foco_tipo() == 21 || senseui_shot_foco_tipo() == 22);
    teclaSenseOverlay(SDLK_UP);
    assert(senseui_shot_foco_tipo() == 14);

    assert(senseacao_tv_aplicar() == 1);
    senseui_atualizar(0.016f, 620);
    senseui_shot_sync_targets();
    float ux = 0, uy = 0, uw = 0, uh = 0;
    assert(senseui_shot_targ_rect(21, -1, &px0, &py0, &pw0, &ph0) == 1);
    assert(senseui_shot_targ_rect(22, -1, &nx0, &ny0, &nw0, &nh0) == 1);
    assert(senseui_shot_targ_rect(15, -1, &ux, &uy, &uw, &uh) == 1); // TARG_TV_DESFAZER
    assert(senseui_shot_targ_row(21, -1) == senseui_shot_targ_row(22, -1));
    assert(senseui_shot_targ_row(22, -1) == senseui_shot_targ_row(15, -1));
    assert(px0 < nx0 && nx0 < ux);
    assert(senseui_shot_foco_tipo() == 15);
    teclaSenseOverlay(SDLK_LEFT);
    assert(senseui_shot_foco_tipo() == 22);
    teclaSenseOverlay(SDLK_LEFT);
    assert(senseui_shot_foco_tipo() == 21);
    teclaSenseOverlay(SDLK_RIGHT);
    assert(senseui_shot_foco_tipo() == 22);
    teclaSenseOverlay(SDLK_RIGHT);
    assert(senseui_shot_foco_tipo() == 15);

    assert(senseacao_tv_desfazer_tudo() == 1);
    senseacao_tv_descartar();
    senseui_fechar();
    senseui_encerrar();
    senseacao_limpar();
    senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL);
    assert(dados_gravar("ajustes.txt", "performanceAutoVersaoLocal 1\nidioma 1\nvidroLocal 0\nanimacoes 0\n"));
    ajustes_dir(dados);
  }
#endif
}
