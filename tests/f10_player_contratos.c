/* Fluxo 10 (Assistir Juntos) - Onda 1 Trilha B: Contratos do Player (P-01..P-23)
 * Compilado em 3 modos por tests/f10_player_contratos.sh (S0 e S1 ASan+UBSan):
 *  - F10_TEST_UI     : src/juntosui_player.inc + juntosmotor.c/juntosproto.c/juntossync.c/js.c
 *  - F10_TEST_PLAYER : src/player.c hooks (P-12, P-13 retorno de membro, P-17, P-18, foco)
 *  - F10_TEST_TRAVA  : src/travaui.c hook P-23 T41 (540,276 . 840x529, 3 acoes 66 px, licenca)
 */
#define _GNU_SOURCE
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* =========================================================================
 * MODO 1: src/juntosui_player.inc + motor real (P-01..P-23, M7..M11, 120 ms)
 * ========================================================================= */
#ifdef F10_TEST_UI

#include "../src/juntosui_player.inc"

/* ---- Globals & spies de renderizacao/engine ---- */
float gfx_opacidade_grupo = 1.0f;
float gfx_tex_aspect_atual = 0.0f;
float gfx_hdr_ui = 1.0f;
float gfx_card_forcar_cover_atual = 0.0f;
int gfx_vidro_sem_aro = 0;
int gfx_vidro_camada;
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }

static int s_vidro = 1;
static int s_reduzido = 0;
static int s_osdVisivel = 0;
static int s_noPlayer = 1;
static int s_infantil = 0;
static int s_souAnf = 1;
static int s_podeCtrl = 1;
static int s_caiu = 0;
static int s_reconectando = 0;
static int s_reconectado = 0;
static int s_reconEmVoo = 0;
static int s_tentarReconCalls = 0;
static int s_okCurtoCalls = 0;
static int s_passarCtrlCalls = 0;
static char s_passarCtrlId[64];
static int s_removerCalls = 0;
static char s_removerId[64];
static int s_sairCalls = 0;
static int s_encerrarCalls = 0;
static int s_aoAlternarCalls = 0;
static int s_aoAlternarUlt = -1;
static int s_pedirPausaCalls = 0;
static int s_convidarCalls = 0;
static int s_abrirFontesCalls = 0;
static int s_abrirTravaCalls = 0;
static int s_limparCelCalls = 0;
static int s_celConfirmado = 0;
static char s_celNome[64];
static int s_sucConfirmado = 0;
static char s_sucNome[64];
static int s_n05Ativo = 0;
static uint64_t s_n05Seg = 0;
static char s_n05Id[64], s_n05Nome[64];
static int s_n02Ativo = 0;
static uint64_t s_n02Seg = 0;
static char s_n02Host[64];
static int s_n02ParaMim = 0;
static int s_n02Posse = 0;
static int s_travaBloq = 0;
static int s_travaPode = 0;
static int s_travaPedirCalls = 0;
static int s_travaLimparCalls = 0;
static char s_travaDono[64] = "Bruno";
static int s_travaT = 1, s_travaE = 3;

static JsMotor s_motor;
static char s_sentJson[16][512];
static int s_nSent = 0;

static char s_texts[512][220];
static int s_nTexts = 0;
static int s_vidroFolhaDraws = 0;
static int s_relogioDraws = 0;
static int s_arcoDraws = 0;
static GfxRect s_lastArcoRect;
static float s_lastArcoFrac = 0.0f;
static int s_legacyBarDraws = 0;
static int s_veilDraws = 0;
static float s_lastVeilAlpha = 0.0f;

static void ui_reset_spies(void) {
  s_nSent = 0;
  s_nTexts = 0;
  s_vidroFolhaDraws = 0;
  s_relogioDraws = 0;
  s_arcoDraws = 0;
  memset(&s_lastArcoRect, 0, sizeof s_lastArcoRect);
  s_lastArcoFrac = 0.0f;
  s_legacyBarDraws = 0;
  s_veilDraws = 0;
  s_lastVeilAlpha = 0.0f;
}

static void ui_record_text(const char *s) {
  if (!s || !s[0]) return;
  if (s_nTexts < 512) snprintf(s_texts[s_nTexts++], sizeof s_texts[0], "%s", s);
}

static int ui_has_text(const char *needle) {
  for (int i = 0; i < s_nTexts; i++) {
    if (strstr(s_texts[i], needle)) return 1;
  }
  return 0;
}

static int ui_has_sent(const char *needle) {
  for (int i = 0; i < s_nSent; i++) {
    if (strstr(s_sentJson[i], needle)) return 1;
  }
  return 0;
}

static int spy_enviar(void *u, const char *json) {
  (void)u;
  if (json && s_nSent < 16) snprintf(s_sentJson[s_nSent++], sizeof s_sentJson[0], "%s", json);
  return 1;
}

/* ---- Stubs de subsistemas ---- */
const char *i18n(const char *s) { return s; }
int ajustes_vidro(void) { return s_vidro; }
int ajustes_relogio_negrito(void) { return 0; }
int ajustes_animacoes_reduzidas_usuario(void) { return s_reduzido; }
int player_controles_visiveis(void) { return s_osdVisivel; }
void player_evento(const SDL_Event *e) { (void)e; s_okCurtoCalls++; }
void juntosui_desenhar_relogio(float rightEdge, float y, float a) {
  (void)rightEdge; (void)y; (void)a;
  s_relogioDraws++;
}
void juntosui_abrir_convidar_player(void) { s_convidarCalls++; }

const JsMotor *juntos_motor(void) { return &s_motor; }
int juntos_no_player(void) { return s_noPlayer; }
int juntos_perfil_infantil(void) { return s_infantil; }
int juntos_sou_anfitriao(void) { return s_souAnf; }
int juntos_pode_controlar(void) { return s_podeCtrl; }
int juntos_conexao_caiu(void) { return s_caiu; }
int juntos_reconectando(void) { return s_reconectando; }
int juntos_consumir_reconectado(void) {
  int r = s_reconectado;
  s_reconectado = 0;
  return r;
}
int juntos_reconectar_em_voo(void) { return s_reconEmVoo; }
void juntos_tentar_reconectar(void) { s_tentarReconCalls++; }
int juntos_passar_controle(const char *quemId) {
  s_passarCtrlCalls++;
  snprintf(s_passarCtrlId, sizeof s_passarCtrlId, "%s", quemId ? quemId : "");
  return 1;
}
int juntos_remover_membro(const char *quemId) {
  s_removerCalls++;
  snprintf(s_removerId, sizeof s_removerId, "%s", quemId ? quemId : "");
  return 1;
}
int juntos_controle_anfitriao(int soAnfitriao) {
  s_motor.sala.controleAnf = soAnfitriao ? 1 : 0;
  return 1;
}
int juntos_definir_espera(int seg) {
  s_motor.sala.espera = seg;
  return 1;
}
int juntos_pedir_pausa(void) { s_pedirPausaCalls++; return 1; }
int juntos_encerrar(void) { s_encerrarCalls++; return 1; }
void juntos_sair(void) { s_sairCalls++; }
int juntos_ao_alternar(int querPausar) {
  s_aoAlternarCalls++;
  s_aoAlternarUlt = querPausar;
  return 1;
}
int juntos_sucessor_confirmado(char *nomeDst, size_t nomeCap) {
  if (nomeDst && nomeCap > 0u) nomeDst[0] = '\0';
  if (!s_sucConfirmado) return 0;
  if (nomeDst && nomeCap > 0u) snprintf(nomeDst, nomeCap, "%s", s_sucNome);
  return 1;
}
int juntos_n05_estado(uint64_t agoraMs, uint64_t *restanteSeg,
                      char *quemId, size_t idCap, char *nome, size_t nomeCap) {
  (void)agoraMs;
  if (restanteSeg) *restanteSeg = s_n05Ativo ? s_n05Seg : 0u;
  if (quemId && idCap > 0u) snprintf(quemId, idCap, "%s", s_n05Ativo ? s_n05Id : "");
  if (nome && nomeCap > 0u) snprintf(nome, nomeCap, "%s", s_n05Ativo ? s_n05Nome : "");
  return s_n05Ativo;
}
int juntos_n02_estado(uint64_t agoraMs, uint64_t *restanteSeg,
                      char *antigoHost, size_t hostCap, int *paraMim) {
  (void)agoraMs;
  if (restanteSeg) *restanteSeg = s_n02Ativo ? s_n02Seg : 0u;
  if (antigoHost && hostCap > 0u) snprintf(antigoHost, hostCap, "%s", s_n02Ativo ? s_n02Host : "");
  if (paraMim) *paraMim = s_n02ParaMim;
  return s_n02Ativo;
}
int juntos_n02_posse_confirmada(void) { return s_n02Posse; }
int juntos_celular_enviado_confirmado(char *nomeDispositivo, size_t cap) {
  if (nomeDispositivo && cap > 0u) snprintf(nomeDispositivo, cap, "%s", s_celNome);
  return s_celConfirmado;
}
void juntos_limpar_envio_celular(void) {
  s_limparCelCalls++;
  s_celConfirmado = 0;
  s_celNome[0] = '\0';
}
int juntos_trava_bloqueado(char *imdb, size_t imdbCap, int *t, int *e,
                           char *donoNome, size_t donoCap) {
  if (imdb && imdbCap > 0u) snprintf(imdb, imdbCap, "%s", s_travaBloq ? "tt11280740" : "");
  if (t) *t = s_travaBloq ? s_travaT : 0;
  if (e) *e = s_travaBloq ? s_travaE : 0;
  if (donoNome && donoCap > 0u) snprintf(donoNome, donoCap, "%s", s_travaBloq ? s_travaDono : "");
  return s_travaBloq;
}
void juntos_trava_pedir_licenca(void) { s_travaPedirCalls++; }
int juntos_trava_pode_reproduzir(void) { return s_travaPode; }
void juntos_trava_limpar(void) { s_travaLimparCalls++; s_travaBloq = 0; }

/* ---- Stubs GFX / TXT / TEX / REC ---- */
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)raio; (void)cr; (void)cg; (void)cb;
  if (r.w >= 1900.0f && r.h >= 1060.0f && ca > 0.01f) {
    s_veilDraws++;
    s_lastVeilAlpha = ca;
  }
  if (fabsf(r.y - 1010.0f) < 4.0f && fabsf(r.w - 120.0f) < 10.0f && fabsf(r.h - 6.0f) < 3.0f) {
    s_legacyBarDraws++;
  }
}
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float p0, float p1, float p2, float p3,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)p0; (void)p1; (void)p2; (void)p3;
  (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_arco(GfxRect r, float esp, float ini, float frac, float cr, float cg, float cb, float ca) {
  (void)esp; (void)ini; (void)cr; (void)cg; (void)cb; (void)ca;
  s_arcoDraws++;
  s_lastArcoRect = r;
  s_lastArcoFrac = frac;
}
int layout_modo_mobile(void) { return 0; }
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; }
void gfx_sem_girar(void) {}
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {
  (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_sombra_caixa(GfxRect r, float raioPx, float dx, float dy, float blur, unsigned cor) {
  (void)r; (void)raioPx; (void)dx; (void)dy; (void)blur; (void)cor;
}
void gfx_vidro_folha(GfxRect r, float raio, float a) {
  (void)r; (void)raio; (void)a;
  s_vidroFolhaDraws++;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alc,
                   float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alc;
  (void)cr; (void)cg; (void)cb; (void)ca;
}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h;
  return (GfxRecorteAnt){ 0 };
}
void gfx_recorte_voltar(GfxRecorteAnt a) { (void)a; }
GLuint tex_obter_larg(const char *u, float w) { (void)u; (void)w; return 0; }
void rec_avatar(GfxRect r, const char *url, const char *nome, const char *chave, float a) {
  (void)r; (void)url; (void)nome; (void)chave; (void)a;
}
#undef ponteiro_alvo
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int p0, int p1) {
  (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)p0; (void)p1;
}
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  int w = s ? (int)strlen(s) * 10 : 0;
  (void)e; (void)r; (void)g; (void)b;
  assert(a == 255);
  ui_record_text(s);
  return (TxtLinha){ .tex = 0, .w = w, .h = 24, .pw = w, .ph = 24 };
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  (void)maxW;
  return txt_linha(e, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 10 : 0; }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b,
                      float x, float y, float w, float entrelinha, float a, int maxLinhas) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; (void)maxLinhas;
  ui_record_text(s);
  return entrelinha * 2.0f;
}

static SDL_Event make_key(Uint32 type, SDL_Keycode sym, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = type;
  e.key.keysym.sym = sym;
  e.key.repeat = (Uint8)(repeat ? 1 : 0);
  return e;
}

static void setup_room(int infantil, int souHost) {
  JsPlayer pl = { 0 };
  jsm_iniciar(&s_motor, "u-eu", "desktop", "2.1", 'A', &pl, spy_enviar, NULL);
  s_motor.conectado = 1;
  s_motor.temSala = 1;
  s_motor.infantil = infantil ? 1 : 0;
  s_motor.sala.max = 5;
  s_motor.sala.espera = 20;
  s_motor.sala.controleAnf = 0;
  s_motor.sala.n = 3;
  snprintf(s_motor.sala.m[0].id, sizeof s_motor.sala.m[0].id, "u-eu");
  snprintf(s_motor.sala.m[0].nome, sizeof s_motor.sala.m[0].nome, "Henrique");
  s_motor.sala.m[0].on = 1;
  s_motor.sala.m[0].anf = souHost ? 1 : 0;
  s_motor.sala.m[0].infantil = infantil ? 1 : 0;
  snprintf(s_motor.sala.m[0].st, sizeof s_motor.sala.m[0].st, "tocando");
  snprintf(s_motor.sala.m[0].fonte, sizeof s_motor.sala.m[0].fonte, "mesma");

  snprintf(s_motor.sala.m[1].id, sizeof s_motor.sala.m[1].id, "u-rafa");
  snprintf(s_motor.sala.m[1].nome, sizeof s_motor.sala.m[1].nome, "Rafa");
  s_motor.sala.m[1].on = 1;
  s_motor.sala.m[1].anf = souHost ? 0 : 1;
  s_motor.sala.m[1].cel = 1;
  snprintf(s_motor.sala.m[1].plat, sizeof s_motor.sala.m[1].plat, "celular");
  snprintf(s_motor.sala.m[1].st, sizeof s_motor.sala.m[1].st, "tocando");
  snprintf(s_motor.sala.m[1].fonte, sizeof s_motor.sala.m[1].fonte, "mesma");

  snprintf(s_motor.sala.m[2].id, sizeof s_motor.sala.m[2].id, "u-bia");
  snprintf(s_motor.sala.m[2].nome, sizeof s_motor.sala.m[2].nome, "Bia");
  s_motor.sala.m[2].on = 1;
  s_motor.sala.m[2].anf = 0;
  s_motor.sala.m[2].infantil = 1;
  snprintf(s_motor.sala.m[2].st, sizeof s_motor.sala.m[2].st, "tocando");
  snprintf(s_motor.sala.m[2].fonte, sizeof s_motor.sala.m[2].fonte, "diferente");

  s_infantil = infantil ? 1 : 0;
  s_souAnf = souHost ? 1 : 0;
  s_podeCtrl = 1;
  s_noPlayer = 1;
  s_osdVisivel = 0;
  s_caiu = 0;
  s_reconectando = 0;
  s_reconectado = 0;
  s_reconEmVoo = 0;
  s_n05Ativo = 0;
  s_n02Ativo = 0;
  s_n02Posse = 0;
  s_celConfirmado = 0;
  s_sucConfirmado = 0;
  s_travaBloq = 0;
  s_travaPode = 0;
  s_vidro = 1;
  s_reduzido = 0;
}

static void host_ok_curto(void *u, const SDL_Event *ev) {
  (void)u; (void)ev;
  s_okCurtoCalls++;
}
static void host_abrir_fontes(void *u) { (void)u; s_abrirFontesCalls++; }
static void host_abrir_trava(void *u, const char *imdb, int t, int e, const char *dono) {
  (void)u; (void)imdb; (void)t; (void)e; (void)dono;
  s_abrirTravaCalls++;
}

static void init_ctx(F10UiCtx *ctx) {
  memset(ctx, 0, sizeof *ctx);
  f10_player_init(ctx);
  ctx->host.encaminhar_ok_curto = host_ok_curto;
  ctx->host.abrir_fontes = host_abrir_fontes;
  ctx->host.abrir_trava = host_abrir_trava;
}

static void test_ok_499_500_501_repeat_focus_p17(void) {
  F10UiCtx ctx;
  SDL_Event kd, ku, rep, win;
  double fill, alpha;

  setup_room(0, 1);
  init_ctx(&ctx);
  ui_reset_spies();
  s_okCurtoCalls = 0;

  /* 1. 499 ms hold + key-up -> toque curto, regua nao abre, recuo 120 ms */
  kd = make_key(SDL_KEYDOWN, SDLK_RETURN, 0);
  ku = make_key(SDL_KEYUP, SDLK_RETURN, 0);
  rep = make_key(SDL_KEYDOWN, SDLK_RETURN, 1);
  assert(f10_player_evento(&ctx, &s_motor, &kd, 1000u) == 1);
  /* P-17: 250 ms = 50% do anel */
  fill = f10_player_anel_carga(&ctx, 1250u, &alpha);
  assert(fabs(fill - 0.50) < 0.001 && fabs(alpha - 1.0) < 0.001);
  f10_player_desenhar(&ctx, &s_motor, 1250u);
  assert(s_arcoDraws == 1 && fabs(s_lastArcoFrac - 0.50f) < 0.01f);
  assert(s_legacyBarDraws == 0);

  /* Repeticao ignorada aos 400 ms */
  assert(f10_player_evento(&ctx, &s_motor, &rep, 1400u) == 1);
  assert(ctx.okPress.down == 1000u && ctx.okPress.active == 1);

  /* 499 ms tick nao abre regua */
  f10_player_atualizar(&ctx, &s_motor, 1499u, 0.016f);
  assert(ctx.camada == F10_CAM_NADA);

  /* 499 ms key-up -> toque curto encaminhado + recuo 120 ms */
  assert(f10_player_evento(&ctx, &s_motor, &ku, 1499u) == 1);
  assert(s_okCurtoCalls == 1 && ctx.camada == F10_CAM_NADA);
  assert(ctx.ringRecoiling == 1);
  fill = f10_player_anel_carga(&ctx, 1559u, &alpha);
  assert(fill > 0.45 && fill < 0.55);
  f10_player_atualizar(&ctx, &s_motor, 1620u, 0.016f);
  assert(ctx.ringRecoiling == 0);

  /* 2. 500 ms tick -> abre P-02 (foco 0) e consome soltura sem mandar coracao! */
  ui_reset_spies();
  assert(f10_player_evento(&ctx, &s_motor, &kd, 2000u) == 1);
  f10_player_atualizar(&ctx, &s_motor, 2500u, 0.016f);
  assert(ctx.camada == F10_CAM_REACOES && ctx.focoRegua == 0);
  /* Soltura consumida */
  assert(f10_player_evento(&ctx, &s_motor, &ku, 2540u) == 1);
  assert(ctx.camada == F10_CAM_REACOES);
  assert(s_okCurtoCalls == 1);
  assert(s_nSent == 0);
  /* P-02 sem veu sobre o video */
  f10_player_atualizar(&ctx, &s_motor, 2900u, 0.016f);
  f10_player_desenhar(&ctx, &s_motor, 2900u);
  assert(s_veilDraws == 0);
  assert(f10_player_suprime_plrilha(&ctx) == 1);
  /* Voltar fecha regua */
  {
    SDL_Event esc = make_key(SDL_KEYDOWN, SDLK_ESCAPE, 0);
    assert(f10_player_evento(&ctx, &s_motor, &esc, 2920u) == 1);
    assert(ctx.camada == F10_CAM_NADA);
    f10_player_atualizar(&ctx, &s_motor, 3200u, 0.016f);
  }

  /* 3. 501 ms direto no key-up (sem tick intermediario em 500) -> abre P-02 e consome soltura */
  assert(f10_player_evento(&ctx, &s_motor, &kd, 4000u) == 1);
  assert(f10_player_evento(&ctx, &s_motor, &ku, 4501u) == 1);
  assert(ctx.camada == F10_CAM_REACOES && ctx.focoRegua == 0);
  assert(s_okCurtoCalls == 1 && s_nSent == 0);
  f10_player_fechar(&ctx);

  /* 4. Perda de foco cancela pressao de OK (nem regua nem toque curto!) */
  assert(f10_player_evento(&ctx, &s_motor, &kd, 5000u) == 1);
  assert(ctx.okPress.active == 1);
  memset(&win, 0, sizeof win);
  win.type = SDL_WINDOWEVENT;
  win.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
  assert(f10_player_evento(&ctx, &s_motor, &win, 5300u) == 0);
  assert(ctx.okPress.active == 0);
  assert(f10_player_anel_carga(&ctx, 5300u, &alpha) == 0.0);
  f10_player_atualizar(&ctx, &s_motor, 5600u, 0.016f);
  assert(ctx.camada == F10_CAM_NADA);
  assert(f10_player_evento(&ctx, &s_motor, &ku, 5650u) == 0);
  assert(s_okCurtoCalls == 1 && ctx.camada == F10_CAM_NADA);

  /* 5. Movimento reduzido: anel P-17 continua enchendo linearmente (0.50 em 250 ms), recuo = 0 */
  s_reduzido = 1;
  f10_player_atualizar(&ctx, &s_motor, 6000u, 0.016f);
  assert(f10_player_evento(&ctx, &s_motor, &kd, 6000u) == 1);
  fill = f10_player_anel_carga(&ctx, 6250u, &alpha);
  assert(fabs(fill - 0.50) < 0.001 && fabs(alpha - 1.0) < 0.001);
  assert(f10_player_evento(&ctx, &s_motor, &ku, 6300u) == 1);
  assert(s_okCurtoCalls == 2 && ctx.ringRecoiling == 0);
  assert(f10_player_anel_carga(&ctx, 6300u, &alpha) == 0.0);

  puts("  [UI] 499/500/501ms + repeat + focus-loss + P-17 ring: ok");
}

static void test_kids_p20_p21_and_chat_m7(void) {
  F10UiCtx ctx;
  SDL_Event r = make_key(SDL_KEYDOWN, SDLK_RIGHT, 0);
  SDL_Event ok = make_key(SDL_KEYDOWN, SDLK_RETURN, 0);
  F10Rect rn = f10_rect_regua(0), rk = f10_rect_regua(1);

  /* Geometria P-02 vs P-21 */
  assert(rn.x == 672.0 && rn.y == 31.0 && rn.w == 1200.0 && rn.h == 80.0);
  assert(rk.x == 1200.0 && rk.y == 31.0 && rk.w == 672.0 && rk.h == 80.0);
  assert(f10_tray_item_count(0) == 8 && f10_tray_item_count(1) == 5);
  assert(f10_kids_allow_send(1, F10_MSG_REACTION) == 1);
  assert(f10_kids_allow_send(1, F10_MSG_PHRASE) == 0);
  assert(f10_kids_allow_send(1, F10_MSG_CHAT) == 0);
  assert(f10_kids_allow_display(1, F10_MSG_REACTION) == 1);
  assert(f10_kids_allow_display(1, F10_MSG_PHRASE) == 0);
  assert(f10_kids_allow_display(1, F10_MSG_CHAT) == 0);

  /* Perfil infantil ativo: P-21 so 5 reacoes + bloqueio no despacho */
  setup_room(1, 1);
  init_ctx(&ctx);
  ui_reset_spies();
  f10_player_abrir_regua(&ctx, 1000u);
  f10_player_atualizar(&ctx, &s_motor, 1400u, 0.016f);
  for (int i = 0; i < 10; i++) {
    assert(f10_player_evento(&ctx, &s_motor, &r, (uint64_t)(1410 + i * 20)) == 1);
  }
  assert(ctx.focoRegua == 4); /* nunca alcanca frases 5..7 */

  /* Forca foco em indice de frase (5) e confirma que despacho infantil bloqueia! */
  ctx.focoRegua = 5;
  assert(f10_player_evento(&ctx, &s_motor, &ok, 1700u) == 1);
  assert(!ui_has_sent("\"frase\""));
  assert(s_nSent == 0);

  /* Reacao (indice 0) e permitida e enviada pelo motor real */
  f10_player_abrir_regua(&ctx, 2000u);
  f10_player_atualizar(&ctx, &s_motor, 2400u, 0.016f);
  assert(f10_player_evento(&ctx, &s_motor, &ok, 2420u) == 1);
  assert(ui_has_sent("\"reacao\"") && ui_has_sent("coracao"));

  /* Eventos recebidos em modo infantil: frase e chat descartados, reacao aceita */
  JsEvento evFrase = { .tipo = JSV_FRASE, .k = "que_cena", .quem = "u-rafa" };
  JsEvento evChat = { .tipo = JSV_CHAT, .quem = "u-rafa", .txt = "Oi pessoal" };
  JsEvento evReact = { .tipo = JSV_REACAO, .k = "fogo", .quem = "u-rafa" };
  f10_player_on_evento(&ctx, &s_motor, &evFrase, 2500u);
  f10_player_on_evento(&ctx, &s_motor, &evChat, 2510u);
  assert(ctx.chat[0].ateMs == 0u);
  assert(ctx.ilhaAvisoAtual == F10_AVISO_NENHUM);
  f10_player_on_evento(&ctx, &s_motor, &evReact, 2520u);
  assert(ctx.chat[0].ateMs > 2520u && strcmp(ctx.chat[0].icone, "jt_fogo") == 0);

  /* Painel P-20 mostra aviso infantil */
  ui_reset_spies();
  f10_player_abrir_painel(&ctx, 2600u, 0);
  f10_player_atualizar(&ctx, &s_motor, 3000u, 0.016f);
  f10_player_desenhar(&ctx, &s_motor, 3000u);
  assert(ui_has_text("Chat desligado · perfil infantil"));

  /* P-04: a mesma mensagem não deve aparecer ao mesmo tempo na Ilha e no chat. */
  setup_room(0, 1);
  init_ctx(&ctx);
  f10_player_on_evento(&ctx, &s_motor, &evChat, 1000u);
  f10_player_atualizar(&ctx, &s_motor, 1400u, 0.016f);
  assert(ctx.ilhaAvisoAtual == F10_AVISO_MSG && ctx.chatHistN == 1);
  ui_reset_spies();
  f10_player_desenhar(&ctx, &s_motor, 1400u);
  assert(ui_has_text("Rafa · Oi pessoal"));
  for (int i = 0; i < s_nTexts; i++) assert(strcmp(s_texts[i], "Oi pessoal") != 0);

  /* Ao abrir a régua, a Ilha recolhe e M7 volta a exibir a mensagem. */
  f10_player_abrir_regua(&ctx, 1450u);
  f10_player_atualizar(&ctx, &s_motor, 1800u, 0.016f);
  ui_reset_spies();
  f10_player_desenhar(&ctx, &s_motor, 1800u);
  assert(ui_has_text("Oi pessoal") && ui_has_text("pelo celular"));
  assert(ctx.chatHistN == 1);

  /* Modo adulto: M7 chat (y=131 fechada, y=147 aberta, x+24, 52px, 4a linha expulsa mais antiga) */
  setup_room(0, 1);
  init_ctx(&ctx);
  ui_reset_spies();
  assert(fabs(f10_m7_base_y(0.0, 0) - 131.0) < 0.001);
  assert(fabs(f10_m7_base_y(1.0, 0) - 147.0) < 0.001);
  assert(fabs(f10_m7_line_eval(0.0, 2000.0, 0).dx - 24.0) < 0.001);
  for (int i = 1; i <= 4; i++) {
    JsEvento mc = { .tipo = JSV_CHAT, .quem = "u-rafa" };
    snprintf(mc.txt, sizeof mc.txt, "Linha %d", i);
    f10_player_on_evento(&ctx, &s_motor, &mc, (uint64_t)(1000 + i * 100));
  }
  /* 4a linha expulsou Linha 1; restam Linha 4, 3, 2 */
  assert(strcmp(ctx.chat[0].txt, "Linha 4") == 0);
  assert(strcmp(ctx.chat[1].txt, "Linha 3") == 0);
  assert(strcmp(ctx.chat[2].txt, "Linha 2") == 0);
  assert(ctx.chat[0].viaCelular == 1);
  /* P-04: aviso de mensagem na Ilha sem capturar foco */
  assert(ctx.camada == F10_CAM_NADA && ctx.ilhaAvisoAtual == F10_AVISO_MSG);
  f10_player_atualizar(&ctx, &s_motor, 1600u, 0.016f);
  f10_player_desenhar(&ctx, &s_motor, 1600u);
  /* P2-02: nome, mensagem em negrito e "· pelo celular" separados no chat */
  assert(ui_has_text("Rafa") && ui_has_text("pelo celular"));

  puts("  [UI] P-20/P-21 kids dispatch + P-01/P-04 M7 chat: ok");
}

static void test_n05_n02_p16_recon_painel(void) {
  F10UiCtx ctx;
  SDL_Event ok = make_key(SDL_KEYDOWN, SDLK_RETURN, 0);
  SDL_Event dn = make_key(SDL_KEYDOWN, SDLK_DOWN, 0);
  SDL_Event rt = make_key(SDL_KEYDOWN, SDLK_RIGHT, 0);

  /* 1. N05 sobrevive ao timeout de 4000 ms do aviso comum! */
  setup_room(0, 1);
  init_ctx(&ctx);
  ui_reset_spies();
  {
    JsEvento evEsp = { .tipo = JSV_AVISO, .k = "esperando", .quem = "u-rafa", .nome = "Rafa", .n = 20 };
    f10_player_on_evento(&ctx, &s_motor, &evEsp, 1000u);
    f10_toast_start(&ctx.island, 1000u, 4000u, "toast_comum");
    /* Mantem n05 vivo no motor simulado */
    s_n05Ativo = 1; s_n05Seg = 16u;
    snprintf(s_n05Id, sizeof s_n05Id, "u-rafa");
    snprintf(s_n05Nome, sizeof s_n05Nome, "Rafa");
    f10_player_atualizar(&ctx, &s_motor, 5500u, 0.016f);
    assert(ctx.island.toast_active == 0);        /* toast 4000 ms expirou */
    assert(ctx.island.n05_active == 1);          /* N05 sobreviveu! */
    assert(f10_n05_seconds(&ctx.island, 5500u) == 16u);
    assert(ctx.ilhaAvisoAtual == F10_AVISO_N05_ESPERA);
    assert(fabs(ctx.ilhaLarguraAlvo - 453.0) < 0.01);
    f10_player_desenhar(&ctx, &s_motor, 5500u);
    assert(s_veilDraws == 0);
    assert(ui_has_text("Esperando Rafa") && ui_has_text("16 s"));
    /* Retorno do membro remove N05 */
    s_n05Ativo = 0;
    {
      JsEvento evVol = { .tipo = JSV_AVISO, .k = "voltou", .quem = "u-rafa", .nome = "Rafa" };
      f10_player_on_evento(&ctx, &s_motor, &evVol, 6000u);
    }
    assert(ctx.island.n05_active == 0);
  }

  /* 2. P-14 -> P-15 (N02): zerar contagem NAO exibe P-15 sem confirmacao de posse! */
  setup_room(0, 0); /* sou convidado; Rafa e anfitriao */
  init_ctx(&ctx);
  ui_reset_spies();
  {
    JsEvento evAus = { .tipo = JSV_AVISO, .k = "ausente", .quem = "u-rafa", .nome = "Rafa", .n = 5 };
    f10_player_on_evento(&ctx, &s_motor, &evAus, 1000u);
    assert(ctx.island.n02_active == 1);
    assert(ctx.ilhaAvisoAtual == F10_AVISO_N02_CONTROLE);
    /* Avanca alem do zero (t = 7000 ms) SEM posse confirmada */
    f10_player_atualizar(&ctx, &s_motor, 7000u, 0.016f);
    assert(ctx.island.n02_active == 0);
    assert(f10_n02_show_p15(&ctx.island) == 0);
    assert(ctx.ilhaAvisoAtual != F10_AVISO_N02_POSSE);
    f10_player_desenhar(&ctx, &s_motor, 7000u);
    assert(!ui_has_text("Você controla a sala"));
    /* Agora o servidor confirma a posse! */
    s_n02Posse = 1;
    f10_player_atualizar(&ctx, &s_motor, 7200u, 0.016f);
    assert(f10_n02_show_p15(&ctx.island) == 1);
    assert(ctx.ilhaAvisoAtual == F10_AVISO_N02_POSSE);
    f10_player_atualizar(&ctx, &s_motor, 7600u, 0.016f);
    f10_player_desenhar(&ctx, &s_motor, 7600u);
    assert(ui_has_text("Você controla a sala"));
  }

  /* 3. P-16 Companion: so apos envio confirmado + nome nao vazio */
  setup_room(0, 1);
  init_ctx(&ctx);
  ui_reset_spies();
  s_limparCelCalls = 0;
  s_celConfirmado = 0;
  snprintf(s_celNome, sizeof s_celNome, "iPhone de Bia");
  f10_player_atualizar(&ctx, &s_motor, 1000u, 0.016f);
  assert(ctx.ilhaAvisoAtual != F10_AVISO_COMPANION && s_limparCelCalls == 0);
  s_celConfirmado = 1;
  s_celNome[0] = '\0';
  f10_player_atualizar(&ctx, &s_motor, 1100u, 0.016f);
  assert(ctx.ilhaAvisoAtual != F10_AVISO_COMPANION && s_limparCelCalls == 0);
  snprintf(s_celNome, sizeof s_celNome, "iPhone de Bia");
  f10_player_atualizar(&ctx, &s_motor, 1200u, 0.016f);
  assert(ctx.ilhaAvisoAtual == F10_AVISO_COMPANION && s_limparCelCalls == 1);
  f10_player_atualizar(&ctx, &s_motor, 1600u, 0.016f);
  f10_player_desenhar(&ctx, &s_motor, 1600u);
  assert(ui_has_text("Enviado para o celular de iPhone de Bia"));

  /* 4. P-08 -> P-09 (sem capturar foco) & P-10 -> P-11 (bloqueia repeticao em voo) */
  setup_room(0, 1);
  init_ctx(&ctx);
  ui_reset_spies();
  s_reconectando = 1;
  f10_player_atualizar(&ctx, &s_motor, 1000u, 0.016f);
  assert(ctx.ilhaAvisoAtual == F10_AVISO_RECONECTANDO && ctx.camada == F10_CAM_NADA);
  s_reconectando = 0;
  s_reconectado = 1;
  f10_player_atualizar(&ctx, &s_motor, 1200u, 0.016f);
  assert(ctx.ilhaAvisoAtual == F10_AVISO_RECONECTADO && ctx.camada == F10_CAM_NADA);

  /* P-10 queda: OK abre P-11 com foco em "Tentar de novo"; bloqueia repeticao em voo */
  s_caiu = 1;
  s_tentarReconCalls = 0;
  f10_player_atualizar(&ctx, &s_motor, 2000u, 0.016f);
  assert(ctx.ilhaAvisoAtual == F10_AVISO_CAIU);
  assert(f10_player_evento(&ctx, &s_motor, &ok, 2100u) == 1);
  assert(ctx.camada == F10_CAM_PAINEL && ctx.painelModoQueda == 1);
  assert(ctx.focoPainel.action_id == F10_ACT_TENTAR_NOVO);
  f10_player_atualizar(&ctx, &s_motor, 2500u, 0.016f);
  s_reconEmVoo = 1;
  assert(f10_player_evento(&ctx, &s_motor, &ok, 2520u) == 1);
  assert(s_tentarReconCalls == 0); /* bloqueado durante reconectar_em_voo! */
  s_reconEmVoo = 0;
  /* Re-foca Tentar de novo apos ficar habilitado */
  f10_player_abrir_painel(&ctx, 2600u, 1);
  f10_player_atualizar(&ctx, &s_motor, 3000u, 0.016f);
  assert(f10_player_evento(&ctx, &s_motor, &ok, 3020u) == 1);
  assert(s_tentarReconCalls == 1);

  /* 5. P-03 moderacao por ID estavel (nunca reusar indice destrutivo) + P-19 reconectando + Solido sem blur */
  setup_room(0, 1);
  init_ctx(&ctx);
  ui_reset_spies();
  s_vidro = 0; /* Solido: veu 42% e ZERO gfx_vidro_folha */
  f10_player_abrir_painel(&ctx, 1000u, 0);
  f10_player_atualizar(&ctx, &s_motor, 1400u, 0.016f);
  f10_player_desenhar(&ctx, &s_motor, 1400u);
  assert(s_vidroFolhaDraws == 0);
  assert(s_veilDraws == 1 && fabs(s_lastVeilAlpha - 0.42f) < 0.01f);

  /* Desce para Rafa, avanca para Remover da sala (sub-acao 2 destrutiva) */
  assert(f10_player_evento(&ctx, &s_motor, &dn, 1450u) == 1);
  assert(strcmp(ctx.focoPainel.member_id, "u-rafa") == 0);
  assert(f10_player_evento(&ctx, &s_motor, &rt, 1470u) == 1);
  assert(ctx.painelAcaoMembroIdx == 1);
  assert(f10_player_evento(&ctx, &s_motor, &rt, 1490u) == 1);
  assert(ctx.painelAcaoMembroIdx == 2);

  /* Rafa sai da sala! Foco NUNCA pode herdar sub-acao destrutiva 2 em Bia! */
  s_motor.sala.m[1] = s_motor.sala.m[2];
  s_motor.sala.n = 2;
  f10_player_desenhar(&ctx, &s_motor, 1520u);
  assert(ctx.painelAcaoMembroIdx == 0);
  assert(ctx.focoPainel.kind == F10_FK_MEMBER && strcmp(ctx.focoPainel.member_id, "u-rafa") != 0);

  /* P-19: reconectando mantem selecao e bloqueia acoes de servidor */
  s_reconectando = 1;
  s_convidarCalls = 0;
  f10_player_atualizar(&ctx, &s_motor, 1600u, 0.016f);
  /* Tenta descer ate F10_ACT_REAGIR (desabilitada) -> pula para Sair (unica habilitada) */
  assert(f10_player_evento(&ctx, &s_motor, &dn, 1620u) == 1);
  assert(ctx.focoPainel.action_id != F10_ACT_REAGIR);
  assert(ctx.focoPainel.action_id != F10_ACT_CHAMAR_ALGUEM);

  puts("  [UI] N05>4000ms + N02 pos-posse + P-16 + P-08..11 + P-03/P-19: ok");
}

static void test_perguntas_trava_e_reduzido(void) {
  F10UiCtx ctx;
  SDL_Event rt = make_key(SDL_KEYDOWN, SDLK_RIGHT, 0);
  SDL_Event lt = make_key(SDL_KEYDOWN, SDLK_LEFT, 0);
  SDL_Event ok = make_key(SDL_KEYDOWN, SDLK_RETURN, 0);
  SDL_Event esc = make_key(SDL_KEYDOWN, SDLK_ESCAPE, 0);

  /* 1. P-05 convidado: "Ficar" em foco, Voltar mantem sessao */
  setup_room(0, 0);
  init_ctx(&ctx);
  ui_reset_spies();
  s_sairCalls = 0;
  assert(f10_player_evento(&ctx, &s_motor, &esc, 1000u) == 1);
  assert(ctx.camada == F10_CAM_SAIR && ctx.focoPergunta == 0);
  f10_player_atualizar(&ctx, &s_motor, 1400u, 0.016f);
  f10_player_desenhar(&ctx, &s_motor, 1400u);
  assert(ui_has_text("Os outros continuam assistindo sem você."));
  assert(s_veilDraws == 1 && fabs(s_lastVeilAlpha - 0.45f) < 0.01f); /* Vidro player 45% */
  assert(f10_player_evento(&ctx, &s_motor, &rt, 1420u) == 1 && ctx.focoPergunta == 1);
  assert(f10_player_evento(&ctx, &s_motor, &lt, 1440u) == 1 && ctx.focoPergunta == 0);
  assert(f10_player_evento(&ctx, &s_motor, &esc, 1460u) == 1);
  assert(ctx.camada == F10_CAM_NADA && s_sairCalls == 0);

  /* 2. P-07 anfitriao: sucessor SOMENTE se confirmado! */
  setup_room(0, 1);
  init_ctx(&ctx);
  ui_reset_spies();
  s_sucConfirmado = 0;
  f10_player_perguntar_sair(&ctx, &s_motor, 1000u);
  f10_player_atualizar(&ctx, &s_motor, 1400u, 0.016f);
  f10_player_desenhar(&ctx, &s_motor, 1400u);
  assert(ui_has_text("Outro membro assume o controle e a sessão continua sem você."));

  ui_reset_spies();
  s_sucConfirmado = 1;
  snprintf(s_sucNome, sizeof s_sucNome, "Bia");
  f10_player_desenhar(&ctx, &s_motor, 1420u);
  assert(ui_has_text("Bia assume o controle e a sessão continua sem você."));
  f10_player_fechar(&ctx);

  /* 3. P-06 T33: pedido de pausa, foco "Continuar", Voltar nao pausa */
  s_aoAlternarCalls = 0;
  {
    JsEvento evP = { .tipo = JSV_PEDIR_PAUSA, .quem = "u-rafa" };
    f10_player_on_evento(&ctx, &s_motor, &evP, 2000u);
  }
  assert(ctx.camada == F10_CAM_PAUSA_PEDIDA && ctx.focoPergunta == 0);
  f10_player_atualizar(&ctx, &s_motor, 2400u, 0.016f);
  assert(f10_player_evento(&ctx, &s_motor, &esc, 2420u) == 1);
  assert(ctx.camada == F10_CAM_NADA && s_aoAlternarCalls == 0);

  /* 4. P-22 (outros veem Ilha) & P-23 (bloqueado: pedido de licenca NUNCA libera antes da resposta!) */
  setup_room(0, 0);
  init_ctx(&ctx);
  ui_reset_spies();
  {
    JsEvento evTr = { .tipo = JSV_AVISO, .k = "trava", .quem = "u-rafa", .nome = "Rafa" };
    f10_player_on_evento(&ctx, &s_motor, &evTr, 1000u);
  }
  assert(ctx.ilhaAvisoAtual == F10_AVISO_TRAVA_SAIU && ctx.camada == F10_CAM_NADA);

  s_travaBloq = 1; s_travaPode = 0; s_travaPedirCalls = 0; s_travaLimparCalls = 0;
  f10_player_atualizar(&ctx, &s_motor, 2000u, 0.016f);
  assert(ctx.camada == F10_CAM_TRAVA && ctx.focoTrava == 0);
  f10_player_atualizar(&ctx, &s_motor, 2400u, 0.016f);
  f10_player_desenhar(&ctx, &s_motor, 2400u);
  assert(ui_has_text("Pedir licença a Bruno"));
  assert(f10_trava_license_allows_play(1, 0) == 0);
  /* OK em Pedir licenca envia pedido mas NAO fecha Trava nem libera reproducao! */
  assert(f10_player_evento(&ctx, &s_motor, &ok, 2420u) == 1);
  assert(s_travaPedirCalls == 1 && ctx.camada == F10_CAM_TRAVA && s_travaLimparCalls == 0);
  /* Somente apos resposta aprovada (s_travaPode = 1) libera! */
  s_travaPode = 1;
  assert(f10_trava_license_allows_play(1, 1) == 1);
  assert(f10_player_evento(&ctx, &s_motor, &ok, 2500u) == 1);
  assert(ctx.camada == F10_CAM_NADA && s_travaLimparCalls == 1);
  /* [Codex P1-5] Uma vez limpo (s_travaBloq == 0), proximo atualizar NAO reabre F10_CAM_TRAVA */
  f10_player_atualizar(&ctx, &s_motor, 2520u, 0.016f);
  assert(ctx.camada == F10_CAM_NADA);

  /* 5. Movimento reduzido 120 ms (q4 = 60 ms input, q8 = 120 ms fechamento, M7 dx = 0) */
  setup_room(0, 1);
  init_ctx(&ctx);
  s_reduzido = 1;
  f10_player_atualizar(&ctx, &s_motor, 1000u, 0.016f);
  f10_player_abrir_regua(&ctx, 1000u);
  /* Antes de 60 ms: enfileira <=1 direcao, descarta OK */
  assert(f10_player_evento(&ctx, &s_motor, &rt, 1020u) == 1);
  assert(ctx.focoRegua == 0);
  assert(f10_player_evento(&ctx, &s_motor, &ok, 1030u) == 1);
  assert(ctx.camada == F10_CAM_REACOES && s_nSent == 0);
  /* Aos 60 ms (q4 reduzido): entrega a direcao enfileirada */
  f10_player_atualizar(&ctx, &s_motor, 1060u, 0.016f);
  assert(ctx.focoRegua == 1);
  /* Aos 120 ms: aberto completo; Back fecha em 120 ms (q8) */
  f10_player_atualizar(&ctx, &s_motor, 1120u, 0.016f);
  assert(fabs(ctx.surfRegua.last.g - 1.0) < 0.001);
  assert(f10_player_evento(&ctx, &s_motor, &esc, 1130u) == 1);
  assert(ctx.camada == F10_CAM_NADA && ctx.surfRegua.active == 1);
  f10_player_atualizar(&ctx, &s_motor, 1250u, 0.016f);
  assert(ctx.surfRegua.active == 0);
  assert(f10_m7_line_eval(60.0, 2000.0, 1).dx == 0.0);
  assert(fabs(f10_m7_line_eval(60.0, 2000.0, 1).alpha - 0.5) < 0.001);

  puts("  [UI] P-05..07 + P-22/P-23 + reduced 120ms: ok");
}

int main(void) {
  test_ok_499_500_501_repeat_focus_p17();
  test_kids_p20_p21_and_chat_m7();
  test_n05_n02_p16_recon_painel();
  test_perguntas_trava_e_reduzido();
  puts("f10_player_contratos [UI]: PASS");
  return 0;
}

/* =========================================================================
 * MODO 2: src/player.c hooks reais (P-13 retorno de membro, P-18 Reagir, foco)
 * ========================================================================= */
#elif defined(F10_TEST_PLAYER)

#define NV_F10_PLAYER_HOOKS_WEAK
int juntosui_abrir_regua_player(void);
void juntosui_cancelar_pressao_foco(void);
double juntosui_anel_carga_player(uint64_t agoraMs, double *alphaOut);
int juntosui_suprime_plrilha_player(void);
#include "../src/player.c"

/* Spies F10 */
void pontofalas_cancelar(PontoFalas *pf) { (void)pf; }   // ponto pela legenda: desligado aqui
static int p_noPlayer = 1;
static int p_n05Ativo = 1;
static uint64_t p_n05Seg = 18u;
static char p_n05Id[64] = "u-rafa";
static char p_n05Nome[64] = "Rafa";
static int p_abrirReguaCalls = 0;
static int p_cancelarFocoCalls = 0;
static int p_comecarSemCalls = 0;
static JsMotor p_motor;
static char p_texts[256][160];
static int p_nTexts = 0;
static int p_focusRowBgDraws = 0;

static void p_reset_texts(void) { p_nTexts = 0; p_focusRowBgDraws = 0; }
static int p_has_text(const char *needle) {
  for (int i = 0; i < p_nTexts; i++) if (strstr(p_texts[i], needle)) return 1;
  return 0;
}

/* Hooks fortes que sobrescrevem os weak de src/player.c */
int juntosui_abrir_regua_player(void) { p_abrirReguaCalls++; return 1; }
void juntosui_cancelar_pressao_foco(void) { p_cancelarFocoCalls++; }
double juntosui_anel_carga_player(uint64_t agoraMs, double *alphaOut) {
  (void)agoraMs;
  if (alphaOut) *alphaOut = 1.0;
  return 0.5;
}
int juntosui_suprime_plrilha_player(void) { return 1; }
int juntos_n05_estado(uint64_t agoraMs, uint64_t *restanteSeg,
                      char *quemId, size_t idCap, char *nome, size_t nomeCap) {
  (void)agoraMs;
  if (restanteSeg) *restanteSeg = p_n05Ativo ? p_n05Seg : 0u;
  if (quemId && idCap > 0u) snprintf(quemId, idCap, "%s", p_n05Ativo ? p_n05Id : "");
  if (nome && nomeCap > 0u) snprintf(nome, nomeCap, "%s", p_n05Ativo ? p_n05Nome : "");
  return p_n05Ativo;
}
int juntos_comecar_sem_esperar(void) { p_comecarSemCalls++; return 1; }

/* Stubs minimos exigidos pelo recorte opcoes* de player.c */
const char *i18n(const char *s) { return s; }
int juntos_no_player(void) { return p_noPlayer; }
const JsMotor *juntos_motor(void) { return &p_motor; }
int juntos_ao_alternar(int q) { (void)q; return 1; }
int juntos_ao_buscar(double s) { (void)s; return 1; }
int ajustes_vidro(void) { return 1; }
int ajustes_relogio_negrito(void) { return 0; }
int ajustes_animacoes_reduzidas(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int ajustes_livetv_modo(void) { return 0; }
int ajustes_marcar_cena(void) { return 1; }
int ajustes_perdi(void) { return 1; }
const char *ajustes_perdi_chave(void) { return ""; }
int ajustes_timeshift_local(void) { return 0; }
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
int cat_n_episodios(int i) { (void)i; return 0; }
const CatEp *cat_episodio(int i, int e) { (void)i; (void)e; return NULL; }
const CatEp *cat_episodios(int i, int *n) { (void)i; *n = 0; return NULL; }
int cat_id_stream(int i, int t, int e, char *d, unsigned tam) { (void)i; (void)t; (void)e; if (d && tam) d[0] = 0; return 0; }
int cat_indice_titulo(const char *im, int p) { (void)im; (void)p; return -1; }
int cat_acrescentar(const CatItem *it) { (void)it; return -1; }
int cenas_listar_titulo(const char *im, int t, int e, MarcaCena *o, int m) { (void)im; (void)t; (void)e; (void)o; (void)m; return 0; }
int cenas_tem_perto(const char *im, int t, int e, int s) { (void)im; (void)t; (void)e; (void)s; return 0; }
void central_abrir(void) {}
void central_definir_origem_opcoes(int a) { (void)a; }
void dados_marcar_sujo(int l) { (void)l; }
void episodios_abrir(int t, int s, int e) { (void)t; (void)s; (void)e; }
int estatvivo_aberto(void) { return 0; }
void estatvivo_abrir(void) {}
void estatvivo_fechar(void) {}
int estatvivo_fixado(void) { return 0; }
int faixas_legenda_temporaria(int l, const char *id) { (void)l; (void)id; return 0; }
int guia_modo_do_canal(const char *id, int p) { (void)id; return p; }
void intro_auto_recuar(double a, double b) { (void)a; (void)b; }
unsigned legenda_geracao(void) { return 0u; }
LegendaDocumento *legenda_documento_ativo(unsigned g, const LegendaDocumentoInfo *i) { (void)g; (void)i; return NULL; }
void legenda_documento_liberar(LegendaDocumento *d) { (void)d; }
const LegendaCue *legenda_documento_dados(const LegendaDocumento *d, int *n) { (void)d; if (n) *n = 0; return NULL; }
int legsync_offset_ms(int m) { return m; }
double legsync_posicao(double p) { return p; }
void legtemp_zerar(LegTemp *t) { (void)t; }
void menu_avatar(float x, float y, float s, float a) { (void)x; (void)y; (void)s; (void)a; }
void menu_avatar_d21(float x, float y, float s, float a) { (void)x; (void)y; (void)s; (void)a; }
int layout_modo_mobile(void) { return 0; }
int modal21_p5_abrir(Modal21P5 *m, int f, GfxRect o, float ro, GfxRect d, float rd, int oc, int ok, int r) {
  (void)f; (void)o; (void)ro; (void)oc; (void)ok; (void)r;
  m->estado = M21_ABERTO;
  m->curRect = d;
  m->curRaio = rd;
  m->alfaConteudo = 1.0f;
  m->formaA = 1.0f;
  m->veuA = 0.45f;
  return 1;
}
int modal21_p5_fechar(Modal21P5 *m) { m->estado = M21_FECHADO; return 1; }
int modal21_p5_pode_ativar(const Modal21P5 *m) { return m && m->estado == M21_ABERTO; }
void modal21_p5_desenhar_fundo(const Modal21P5 *m, float a) { (void)m; (void)a; }
GfxRecorteAnt modal21_p5_recorte_iniciar(const Modal21P5 *m) { (void)m; return (GfxRecorteAnt){ 0 }; }
void modal21_p5_recorte_encerrar(GfxRecorteAnt a) { (void)a; }
void pausao_fechar(void) {}
int pausao_visivel(void) { return 0; }
int perdi_hist_anotar(PerdiHist *h, double p, const char *t) { (void)h; (void)p; (void)t; return 0; }
void perdi_hist_zerar(PerdiHist *h) { (void)h; }
PerdiModo perdi_modo(int a, int b, int c) { (void)a; (void)b; (void)c; return 0; }
char *perdi_pedido(const char *a, const char *b, double c, const char *d, const char *e) { (void)a; (void)b; (void)c; (void)d; (void)e; return NULL; }
char *perdi_trecho(const LegendaCue *v, int n, double p, int a, size_t m, int *f) { (void)v; (void)n; (void)p; (void)a; (void)m; if (f) *f = 0; return NULL; }
void perdifio_cancelar(void) {}
unsigned perdifio_pedir(const char *c, char *b) { (void)c; free(b); return 0u; }
void playinfo_open(void) {}
void plrilha_hora_atual(char *h, size_t n) { snprintf(h, n, "21:30"); }
int plrilha_rect(GfxRect *r) { if (r) *r = (GfxRect){ 1717.0f, 35.0f, 155.0f, 56.0f }; return 1; }
void plrilha_nascer_de(GfxRect r) { (void)r; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int ia, int ib) { (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)ia; (void)ib; }
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn f, PonteiroFn a, int ia, int ib) { (void)x; (void)y; (void)w; (void)h; (void)y0; (void)y1; (void)f; (void)a; (void)ia; (void)ib; }
int ponteiro_ativo(void) { return 0; }
void ponteiro_camada(void) {}
int posplay_abrir_relacionados(int i) { (void)i; return 0; }
void posplay_busca_usuario(void) {}
void posplay_recuar(void) {}
void posplay_troca_manual(void) {}
int posplay_visivel(void) { return 0; }
int prox_indice_seguinte(const CatEp *e, int n, int t, int ep) { (void)e; (void)n; (void)t; (void)ep; return -1; }
int proxyts_e_url(const char *u) { (void)u; return 0; }
int proxyts_timeshift_janela_s(void) { return 0; }
void proxyts_timeshift_segurar(int s) { (void)s; }
int proxyts_timeshift_url(int a, char *s, size_t n) { (void)a; if (s && n) s[0] = 0; return 0; }
int reacao_visivel(void) { return 0; }
double relogio_ler(Relogio *r, double a) { (void)r; (void)a; return 0.0; }
void relogio_zerar(Relogio *r) { (void)r; }
void seekprobe_iniciar(const char *u, const char *h) { (void)u; (void)h; }
void seekr_ocioso(void) {}
int trailer_aberto(void) { return 0; }
unsigned trailer_geracao(void) { return 0u; }
void velmed_zerar(VelMedidor *m) { (void)m; }
int video_altura(void) { return 1080; }
void video_buscar(double s) { (void)s; }
const char *video_cabecalhos(void) { return ""; }
int video_decoder_anunciou(void) { return 0; }
void video_definir_modo_live(int m) { (void)m; }
double video_duracao(void) { return 7200.0; }
int video_falhou(void) { return 0; }
void video_janela(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
void video_janela_fonte(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh) { (void)sx; (void)sy; (void)sw; (void)sh; (void)dx; (void)dy; (void)dw; (void)dh; }
int video_largura(void) { return 1920; }
int video_legenda_atual(void) { return -1; }
int video_legenda_nativa(char *d, int t) { if (d && t > 0) d[0] = 0; return 0; }
void video_pausar(int p) { (void)p; }
double video_pos(void) { return 120.0; }
int video_pronto(void) { return 1; }
int video_reconectando(void) { return 0; }
int video_recorte_fonte(void) { return 0; }
int video_tocar(const char *u) { (void)u; return 0; }
const char *video_url_atual(void) { return ""; }
int xtream_url_limitada(const char *u) { (void)u; return 0; }

float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float e) { (void)e; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
void gfx_cor(GfxRect r, float ra, float cr, float cg, float cb, float ca) {
  (void)r; (void)ra; (void)ca;
  if (fabsf(cr - GFX_TOK_R(NV_C_FOCUS_ROW_BG)) < 0.02f &&
      fabsf(cg - GFX_TOK_G(NV_C_FOCUS_ROW_BG)) < 0.02f &&
      fabsf(cb - GFX_TOK_B(NV_C_FOCUS_ROW_BG)) < 0.02f) {
    p_focusRowBgDraws++;
  }
}
void gfx_anel(GfxRect r, float ra, float esp, float cr, float cg, float cb, float ca) { (void)r; (void)ra; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){ 0 }; }
void gfx_recorte_voltar(GfxRecorteAnt a) { (void)a; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  int w = s ? (int)strlen(s) * 10 : 0;
  (void)e; (void)r; (void)g; (void)b;
  assert(a == 255);
  if (s && s[0] && p_nTexts < 256) snprintf(p_texts[p_nTexts++], sizeof p_texts[0], "%s", s);
  return (TxtLinha){ .tex = 0, .w = w, .h = 24, .pw = w, .ph = 24 };
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float mw) {
  (void)mw;
  return txt_linha(e, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; }
void txt_desenhar_rect(TxtLinha l, GfxRect q, float r, float g, float b, float a) { (void)l; (void)q; (void)r; (void)g; (void)b; (void)a; }

int main(void) {
  int itens[OP_N];
  int n;
  entrada = 1.0f;
  p_motor.temSala = 1;
  p_motor.sala.n = 2;

  /* 1. P-13: com N05 ativo (Rafa caiu), Opcoes mostra "Sua sala · Rafa caiu" e foca "Comecar sem Rafa" */
  p_noPlayer = 1;
  p_n05Ativo = 1;
  p_cancelarFocoCalls = 0;
  opcoesAbrir(1, OP_PROPORCAO);
  assert(p_cancelarFocoCalls == 1); /* abrir Opcoes cancela pressao de OK */
  assert(opcoesAberta() == 1);
  assert(opcoes.focoId == OP_JUNTOS_COMECAR_SEM);

  p_reset_texts();
  opcoesDesenhar(1000u);
  assert(p_has_text("Sua sala · Rafa caiu"));
  assert(p_has_text("Começar sem Rafa"));
  assert(p_has_text("Reagir"));
  assert(p_focusRowBgDraws > 0); /* foco canonico NV_C_FOCUS_ROW_BG */

  /* 2. P-13 dinamico: Rafa volta durante P-13 -> remove acao obsoleta e restaura selecao valida por ID! */
  p_n05Ativo = 0;
  n = opcoesSincronizarItens(itens);
  for (int i = 0; i < n; i++) assert(itens[i] != OP_JUNTOS_COMECAR_SEM);
  assert(opcoes.foco >= 0 && opcoes.foco < n);
  assert(opcoes.focoId == itens[opcoes.foco]);
  assert(opcoes.focoId == OP_JUNTOS_REAGIR || opcoes.focoId == OP_JUNTOS_CONVIDAR);
  p_reset_texts();
  opcoesDesenhar(1200u);
  assert(p_has_text("Sua sala · 2 TVs"));
  assert(!p_has_text("Começar sem Rafa"));

  /* 3. P-18: Opcoes -> Reagir abre regua e fecha Opcoes */
  p_abrirReguaCalls = 0;
  opcoesExecutarItem(OP_JUNTOS_REAGIR);
  assert(p_abrirReguaCalls == 1);
  assert(!opcoesAberta());

  /* 4. P-13 acao "Comecar sem Rafa" aciona juntos_comecar_sem_esperar */
  p_n05Ativo = 1;
  p_comecarSemCalls = 0;
  opcoesAbrir(1, OP_PROPORCAO);
  assert(opcoes.focoId == OP_JUNTOS_COMECAR_SEM);
  opcoesExecutarItem(OP_JUNTOS_COMECAR_SEM);
  assert(p_comecarSemCalls == 1);
  assert(!opcoesAberta());

  /* 5. Fora da sala (juntos_no_player == 0): nenhum item F10 aparece (compatibilidade F11) */
  p_noPlayer = 0;
  n = opcoesItensVisiveis(itens);
  for (int i = 0; i < n; i++) {
    assert(itens[i] != OP_JUNTOS_CONVIDAR &&
           itens[i] != OP_JUNTOS_COMECAR_SEM &&
           itens[i] != OP_JUNTOS_REAGIR);
  }

  puts("  [PLAYER] P-13 N05 retorno + foco por ID + P-18 Reagir + cancelar foco: ok");
  puts("f10_player_contratos [PLAYER]: PASS");
  return 0;
}

/* =========================================================================
 * MODO 3: src/travaui.c hook P-23 T41 (540,276 . 840x529, 3 acoes 66px, licenca)
 * ========================================================================= */
float plrui_apoio(float al) { return al; }
void plrui_sombra_texto(float x, float y, float w, float h, float a) { (void)x; (void)y; (void)w; (void)h; (void)a; }
void plrui_folha_leitura(GfxRect r, float ra, float a) { (void)r; (void)ra; (void)a; }
void abrecine_acordou(AbreCine *c, int carregando) { (void)c; (void)carregando; }
void glem_aviso_curto(const char *t) { (void)t; }

#elif defined(F10_TEST_TRAVA)

#include "travaui.h"
#include "trava.h"
#include "juntos_regras.h"
#include "juntos_mov.h"
#include "gfx.h"
#include "text.h"
#include "ponteiro.h"
#include "perfis.h"
#include "catalogo.h"
#include "ajustes.h"
#include "dados.h"
#include "vistoep.h"
#include "ilha.h"
#include "plrui.h"
#include "recomenda.h"
#include "tex_cache.h"
#include <SDL2/SDL.h>

float gfx_opacidade_grupo = 1.0f;
float gfx_tex_aspect_atual = 0.0f;
static int t_noPlayer = 1;
static int t_travaBloq = 1;
static int t_podeRepr = 0;
static int t_pedirLicCalls = 0;
static int t_limparCalls = 0;
static int t_sairTravaCalls = 0;
static int t_btn66Count = 0;
static int t_modalRectOk = 0;
static char t_texts[256][200];
static int t_nTexts = 0;
static CatItem t_cat[1];

static int t_has_text(const char *needle) {
  for (int i = 0; i < t_nTexts; i++) if (strstr(t_texts[i], needle)) return 1;
  return 0;
}

/* Hooks fortes sobrescrevendo os weak de src/travaui.c */
int juntos_no_player(void) { return t_noPlayer; }
void juntos_sair_por_trava(void) { t_sairTravaCalls++; }
int juntos_trava_bloqueado(char *imdb, size_t imdbCap, int *t, int *e,
                           char *donoNome, size_t donoCap) {
  if (!t_travaBloq) {
    if (imdb && imdbCap > 0u) imdb[0] = '\0';
    if (t) *t = 0;
    if (e) *e = 0;
    if (donoNome && donoCap > 0u) donoNome[0] = '\0';
    return 0;
  }
  if (imdb && imdbCap > 0u) snprintf(imdb, imdbCap, "tt0001");
  if (t) *t = 1;
  if (e) *e = 3;
  if (donoNome && donoCap > 0u) snprintf(donoNome, donoCap, "Bruno");
  return 1;
}
void juntos_trava_pedir_licenca(void) { t_pedirLicCalls++; }
int juntos_trava_pode_reproduzir(void) { return t_podeRepr || !t_travaBloq; }
void juntos_trava_limpar(void) { t_limparCalls++; t_travaBloq = 0; }

/* Stubs minimos de travaui.c (mesmo conjunto de tests/trava.c TESTE_TRAVAUI) */
const char *i18n(const char *s) { return s; }
int perfil_infantil_ativo(void) { return 0; }
int perfis_verificar_pin(int idx, const char *pin) { return idx == 2 && pin && !strcmp(pin, "2222"); }
int detail_aberto(void) { return 0; }
int detail_indice(void) { return 0; }
unsigned detail_ciclo(void) { return 1u; }
int detail_ep_foco(int *t, int *e) { if (t) *t = 1; if (e) *e = 3; return 0; }
void detail_pedir_reproduzir(void) {}
int player_aberto(void) { return 1; }
const CatItem *cat_item(int i) { return i == 0 ? &t_cat[0] : NULL; }
int cat_indice_por_imdb(const char *id) { (void)id; return 0; }
int cat_n_episodios(int i) { (void)i; return 0; }
const CatEp *cat_episodio(int i, int e) { (void)i; (void)e; return NULL; }
const CatEp *cat_episodios(int i, int *n) { (void)i; *n = 0; return NULL; }
int vistoep_estado(const char *id, int t, int e) { (void)id; (void)t; (void)e; return -1; }
int vistoep_ate_aqui(const char *id, int t, int e, VistoPar *o, int m) { (void)id; (void)t; (void)e; (void)o; (void)m; return 0; }
void travarede_atualizar_ja(void) {}
void travarede_posicao_local(const char *s) { (void)s; }
void ilha_avisar(const char *c, int t, const char *i, const char *x, unsigned m, int k) { (void)c; (void)t; (void)i; (void)x; (void)m; (void)k; }
const char *ilha_forte(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s ? s : ""); return d; }

void ajustes_acento(float *r, float *g, float *b) { *r = 0.8f; *g = 0.3f; *b = 0.6f; }
int ajustes_animacoes_reduzidas(void) { return 1; }
int ajustes_vidro(void) { return 1; }
int ajustes_relogio_negrito(void) { return 0; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
void gfx_escala_sair(float e) { (void)e; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
  if (fabsf(r.x - 540.0f) < 1.0f && fabsf(r.y - 276.0f) < 1.0f &&
      fabsf(r.w - 840.0f) < 1.0f && fabsf(r.h - 529.0f) < 1.0f) {
    t_modalRectOk = 1;
  }
  if (fabsf(r.h - 66.0f) < 0.5f && r.w > 700.0f) {
    t_btn66Count++;
  }
}
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float px, float py, float ra, float cr, float cg, float cb, float ca) { (void)r; (void)t; (void)m; (void)f; (void)px; (void)py; (void)ra; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_anel(GfxRect r, float ra, float e, float cr, float cg, float cb, float ca) { (void)r; (void)ra; (void)e; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_anel_fora(GfxRect r, float ra, float f, float e, float cr, float cg, float cb, float ca) { (void)r; (void)ra; (void)f; (void)e; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_vidro_folha(GfxRect r, float ra, float a) {
  (void)ra; (void)a;
  if (fabsf(r.x - 540.0f) < 1.0f && fabsf(r.y - 276.0f) < 1.0f &&
      fabsf(r.w - 840.0f) < 1.0f && fabsf(r.h - 529.0f) < 1.0f) {
    t_modalRectOk = 1;
  }
}
void gfx_luz_canto(GfxRect r, float ra, float cx, float cy, float al, float cr, float cg, float cb, float ca) { (void)r; (void)ra; (void)cx; (void)cy; (void)al; (void)cr; (void)cg; (void)cb; (void)ca; }
GLuint gfx_desfocado(GLuint s, const char *c) { (void)s; (void)c; return 0; }
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
void gfx_sem_recorte(void) {}
GLuint tex_obter_larg(const char *c, float w) { (void)c; (void)w; return 0; }
float tex_aspecto(const char *u) { (void)u; return 1.77f; }
void rec_avatar_estilo(GfxRect r, const char *u, const char *n, const char *c, float a, int es) { (void)r; (void)u; (void)n; (void)c; (void)a; (void)es; }
void plrui_material(GfxRect r, float ra, int m, float a) { (void)r; (void)ra; (void)m; (void)a; }
void plrui_linha_foco(GfxRect r, float ra, float a) { (void)r; (void)ra; (void)a; }
float plrui_botao(float x, float y, const char *ro, const char *ic, float fo, float a) { (void)x; (void)y; (void)ro; (void)ic; (void)fo; (void)a; return 160.0f; }
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) { (void)s; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; return 20.0f; }
float plrui_dicas(const char *const *t, const char *const *r, int n, float x, float yc, int ad, float a) { (void)t; (void)r; (void)n; (void)x; (void)yc; (void)ad; (void)a; return 20.0f; }
void plrui_anel_solto(float cx, float cy, float d, Uint32 ag, float a) { (void)cx; (void)cy; (void)d; (void)ag; (void)a; }
int plrui_tinta(void) { return 0; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int ia, int ib) { (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)ia; (void)ib; }
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn f, PonteiroFn a, int ia, int ib) { (void)x; (void)y; (void)w; (void)h; (void)y0; (void)y1; (void)f; (void)a; (void)ia; (void)ib; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  int w = s ? (int)strlen(s) * 10 : 0;
  (void)e; (void)r; (void)g; (void)b; (void)a;
  if (s && s[0] && t_nTexts < 256) snprintf(t_texts[t_nTexts++], sizeof t_texts[0], "%s", s);
  return (TxtLinha){ .tex = 0, .w = w, .h = 24, .pw = w, .ph = 24 };
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float mw) {
  (void)mw;
  return txt_linha(e, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b,
                      float x, float y, float w, float el, float a, int ml) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; (void)ml;
  if (s && s[0] && t_nTexts < 256) snprintf(t_texts[t_nTexts++], sizeof t_texts[0], "%s", s);
  return el * 2.0f;
}
int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 10 : 0; }

static void send_key(SDL_Keycode sym) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  travaui_evento(&e);
}

int main(void) {
  TravaPerfil tp[2] = { 0 };
  int p2[2] = { 1, 2 };
  int outIdx = -1, outT = 0, outE = 0;

  snprintf(t_cat[0].imdb, sizeof t_cat[0].imdb, "tt0001");
  snprintf(t_cat[0].titulo, sizeof t_cat[0].titulo, "Severance");
  snprintf(t_cat[0].tipo, sizeof t_cat[0].tipo, "series");

  trava_esquecer();
  trava_definir_conta("f10-p23-test");
  tp[0].indice = 1; snprintf(tp[0].nome, sizeof tp[0].nome, "Rafa");
  tp[1].indice = 2; snprintf(tp[1].nome, sizeof tp[1].nome, "Bruno"); tp[1].temPin = 1;
  trava_definir_perfis(tp, 2, 1);
  assert(trava_criar("tt0001", "Severance", "", TRAVA_SEPARADOS, 1, p2, 2) >= 0);
  trava_passo("tt0001", 1, 1, 1, 0);
  trava_passo("tt0001", 2, 1, 1, 0);

  /* Abre P-23 em sessao F10 (juntos_no_player() == 1) */
  t_noPlayer = 1;
  t_podeRepr = 0;
  t_pedirLicCalls = 0;
  t_limparCalls = 0;
  assert(travaui_abrir_espera_ep(0, 1, 3) && travaui_aberta());
  travaui_atualizar(0.5f, 500u);
  t_nTexts = 0; t_btn66Count = 0; t_modalRectOk = 0;
  travaui_desenhar(500u);

  /* Geometria 540, 276 . 840x529 + 3 acoes (2 pilulas 66 px + 1 ghost 66 px) + textos P-23 */
  assert(t_modalRectOk == 1);
  assert(t_btn66Count >= 2);
  assert(t_has_text("Severance travada com Bruno"));
  assert(t_has_text("Você chegou ao E2. O E3 está travado."));
  assert(t_has_text("Pedir licença a Bruno"));
  assert(t_has_text("Assistir mesmo assim"));
  assert(t_has_text("Sair desta trava"));
  assert(t_has_text("10 min"));

  /* 1a acao segura "Pedir licenca a Bruno" em foco: pedir licenca NUNCA libera antes da resposta! */
  send_key(SDLK_RETURN);
  assert(t_pedirLicCalls == 1);
  assert(travaui_aberta() == 1);
  assert(t_limparCalls == 0);
  assert(!travaui_pediu_reproduzir_fora(&outIdx, &outT, &outE));
  travaui_atualizar(0.1f, 600u);
  assert(travaui_aberta() == 1);

  /* Somente apos aprovacao (t_podeRepr = 1) libera reproducao! */
  t_podeRepr = 1;
  travaui_atualizar(0.1f, 700u);
  assert(!travaui_aberta());
  assert(t_limparCalls == 1);

  /* [Codex P1-5] Trava F10 com PIN habilitado -> Usar PIN -> PIN valido -> worker conclui ->
   * limpa bloqueio adicional F10 (juntos_trava_limpar), fecha modal e libera reproducao! */
  (void)travaui_pediu_reproduzir(&outIdx, &outT, &outE); /* consome liberacao anterior de T1E3 */
  t_travaBloq = 1;
  t_podeRepr = 0;
  t_limparCalls = 0;
  assert(travaui_abrir_espera_ep(0, 1, 4) && travaui_aberta());
  send_key(SDLK_DOWN);   /* foco em "Assistir mesmo assim" (com PIN) */
  send_key(SDLK_RETURN); /* abre PIN pad */
  assert(travaui_pin_ativo() == 1);
  send_key(SDLK_2); send_key(SDLK_2); send_key(SDLK_2); send_key(SDLK_2);
  {
    int guard;
    for (guard = 0; guard < 200 && travaui_aberta(); guard++) {
      SDL_Delay(5);
      travaui_atualizar(0.016f, 800u + (Uint32)guard * 16u);
    }
  }
  assert(!travaui_aberta());
  assert(t_limparCalls == 1);
  assert(juntos_trava_bloqueado(NULL, 0, NULL, NULL, NULL, 0) == 0);
  assert(travaui_pediu_reproduzir(&outIdx, &outT, &outE) && outIdx == 0 && outT == 1 && outE == 4);

  /* Voltar depois de pedir licenca NAO pode ser confundido com aprovacao:
   * limpar a trava local deixa pode_reproduzir verdadeiro (nao ha bloqueio),
   * mas o fecho animado nao libera o episodio. */
  (void)travaui_pediu_reproduzir(&outIdx, &outT, &outE); /* consome liberacao anterior de T1E4 */
  t_travaBloq = 1;
  t_podeRepr = 0;
  t_pedirLicCalls = 0;
  assert(travaui_abrir_espera_ep(0, 1, 5) && travaui_aberta());
  send_key(SDLK_RETURN); /* pede licenca */
  assert(t_pedirLicCalls == 1);
  send_key(SDLK_ESCAPE); /* desiste antes da resposta */
  {
    int guard;
    for (guard = 0; guard < 40; guard++)
      travaui_atualizar(0.016f, 1200u + (Uint32)guard * 16u);
  }
  assert(!travaui_aberta());
  assert(!travaui_pediu_reproduzir_fora(&outIdx, &outT, &outE));

  /* 3a acao em episodio ainda travado (T1E6) fecha sem liberar reproducao */
  t_travaBloq = 1;
  t_podeRepr = 0;
  assert(travaui_abrir_espera_ep(0, 1, 6) && travaui_aberta());
  send_key(SDLK_DOWN);
  send_key(SDLK_DOWN);
  send_key(SDLK_RETURN);
  assert(!travaui_aberta());
  assert(!travaui_pediu_reproduzir_fora(&outIdx, &outT, &outE));

  trava_esquecer();
  puts("  [TRAVA] P-23 T41 (540,276 840x529, 3x66px, licenca + Codex P1-5 PIN limpa F10): ok");
  puts("f10_player_contratos [TRAVA]: PASS");
  return 0;
}

#else
#error "Defina F10_TEST_UI, F10_TEST_PLAYER ou F10_TEST_TRAVA"
#endif
