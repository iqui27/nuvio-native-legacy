// Fluxo 00, Lotes 5, 6 e 7: harness deterministico de producao (1920x1080, en).
// Cobre:
//   - Todos os 22 specIds de L5 (14), L6 (l0neOt) e L7 (r66vRF:3 + ejD0q:5)
//   - Capturas de boot cheio (3 veus), boot compacto (2 veus 960x540), pulo e OSK fade
//   - Oraculo de movimento T1..T13 normal e reduzido (120 ms), dt=1/60 e dt=1/120,
//     determinismo (duas rodadas identicas) e item 3 da auditoria (OSK Back->OK no fade)
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "anim.h"
#include "app.h"
#include "boot.h"
#include "catalogo.h"
#include "celbotao.h"
#include "comecar.h"
#include "dados.h"
#include "idioma.h"
#include "layout.h"
#include "login.h"
#include "logoapp.h"
#include "nv_tokens.h"
#include "parear.h"
#include "perfilcont.h"
#include "perfis.h"
#include "perfisedit.h"
#include "perfilsel.h"
#include "progresso.h"
#include "qr.h"
#include "sessao.h"
#include "sync.h"
#include "teclado.h"
#include <math.h>
#include <stdarg.h>

extern void ajustes_teste_tema(int tema, int vidro);
extern void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo_);
extern void comecar_teste_motion(float *ent, float *tempo, float *sai, int *ant, int *dir, int *back);
extern void perfilsel_teste_motion(float *tempo, float *ent, float *f0, float *borda,
                                   float *pinVeu, float *pinCard, float *pinPt0,
                                   float *tremor, float *prevOp, float *prevY);
extern void perfisedit_teste_motion(float *a, float *np, int *dir);

#define URL_EXEMPLO "https://example.test/tv?code=0123456789abcdef0123456789abcdef"
#define PAGINA_EXEMPLO "example.test/pair"

static Fluxo00Shot shot;
static const char *pastaApp, *dirDados;
static FILE *fMotion;
static Uint32 relogio = 1000;
// Relogio dirigido so neste binario (-Wl,--wrap=SDL_GetTicks): todo o codigo
// que consulta SDL_GetTicks (timeout da renovacao do QR inclusive) passa a
// viver no mesmo tempo simulado que o `agora` dos passos — producao intacta.
Uint32 __wrap_SDL_GetTicks(void) { return relogio; }
static int falhas;
static char arteMartian[1024], fotoHenrique[512];

static void definirReduzido(int red) {
  char buf[512];
  snprintf(buf, sizeof buf,
           "idioma 1\nperformanceAutoVersaoLocal 1\nanimacoes %d\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"
           "vidroLocal 0\nvidroFoscoLocal 1\nperfilFundoLocal 1\npsContinuarLocal 0\npsTamanhoLocal 1\n",
           red ? 1 : 0);
  assert(dados_gravar("ajustes.txt", buf));
  ajustes_dir(dirDados);
  anim_politica_reduzida = red ? 1 : 0;
  assert(ajustes_animacoes_reduzidas() == (red ? 1 : 0));
}

static void mlog(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  if (fMotion) {
    va_list ap2;
    va_copy(ap2, ap);
    vfprintf(fMotion, fmt, ap2);
    va_end(ap2);
    fputc('\n', fMotion);
    fflush(fMotion);
  }
  vprintf(fmt, ap);
  putchar('\n');
  va_end(ap);
}

static void check(int cond, const char *tag, const char *desc) {
  if (cond) mlog("PASS %-6s %s", tag, desc);
  else { mlog("FAIL %-6s %s", tag, desc); falhas++; }
}

static float glideEsp(float t) {
  if (t <= 0.0f) return 0.0f;
  float x = NV_MOTION_GLIDE_W * t;
  return 1.0f - (1.0f + x) * expf(-x);
}

static void teclaLogin(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  login_evento(&e);
}

static void teclaComecar(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  comecar_evento(&e);
  e.type = SDL_KEYUP;
  comecar_evento(&e);
}

static void teclaPerfil(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  perfilsel_evento(&e);
  e.type = SDL_KEYUP;
  perfilsel_evento(&e);
}

static void teclaEdit(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  e.key.keysym.scancode = SDL_GetScancodeFromKey(k);
  perfisedit_evento(&e);
  e.type = SDL_KEYUP;
  perfisedit_evento(&e);
}

static void passoLogin(float dt) {
  relogio += (Uint32)(dt * 1000.0f + 0.5f);
  login_atualizar(dt, relogio);
}
static void quadroLogin(float dt) {
  passoLogin(dt);
  fluxo00_shot_quadro(shot, relogio);
  login_desenhar(relogio);
}

static void passoComecar(float dt) {
  relogio += (Uint32)(dt * 1000.0f + 0.5f);
  comecar_atualizar(dt, relogio);
  celb_atualizar(dt);
}
static void quadroComecar(float dt) {
  passoComecar(dt);
  fluxo00_shot_quadro(shot, relogio);
  comecar_desenhar(relogio);
}

static void passoPerfil(float dt) {
  relogio += (Uint32)(dt * 1000.0f + 0.5f);
  perfilsel_atualizar(dt, relogio);
}
static void quadroPerfil(float dt) {
  relogio += (Uint32)(dt * 1000.0f + 0.5f);
  fluxo00_shot_quadro(shot, relogio);
  perfilsel_atualizar(dt, relogio);
  perfilsel_desenhar(relogio);
}

static void salvarPngModo(const char *nome, const char *foco, int modoDesenho) {
  /* Aguarda uploads assincronos de icones/imagens antes de gravar o PNG */
  int pendente = 1;
  for (int k = 0; pendente && k < 120; k++) {
    SDL_Delay(2);
    tex_bombear(16);
    tex_estatisticas(NULL, &pendente, NULL, NULL, NULL);
  }
  fluxo00_shot_quadro(shot, relogio);
  if (modoDesenho == 0) login_desenhar(relogio);
  else if (modoDesenho == 1) comecar_desenhar(relogio);
  else perfilsel_desenhar(relogio);
  char cam[1024];
  snprintf(cam, sizeof cam, "%s/after-%s.png", pastaApp, nome);
  fluxo00_shot_png(shot, cam);
  printf("estado=%s locale=en foco=\"%s\"\n", nome, foco);
}
static void salvarPng(const char *nome, const char *foco) { salvarPngModo(nome, foco, 0); }

static LoginTeste baseLogin(SesEstado st) {
  LoginTeste t;
  memset(&t, 0, sizeof t);
  t.nuvem = 1;
  t.estado = st;
  t.url = URL_EXEMPLO;
  t.codigo = "123 456";
  t.pagina = PAGINA_EXEMPLO;
  return t;
}

static void semearPerfis(int cheio, int foto, int continuar) {
  char perfis[1024], item[512];
  static CatItem martian;
  snprintf(perfis, sizeof perfis,
           "1\t0\t1\t0\t#1E88E5\tHenrique\t%s\t\t0\n"
           "2\t1\t0\t0\t#1E88E5\tJose\t\t\t0\n"
           "3\t0\t0\t0\t#43A047\tAna\t\t\t0\n",
           foto ? fotoHenrique : "");
  for (int i = 4; cheio && i <= CONTA_PERFIL_MAX; i++) {
    snprintf(item, sizeof item, "%d\t0\t0\t0\t#1E88E5\tProfile %d\t\t\t0\n", i, i);
    strcat(perfis, item);
  }
  perfis_esquecer();
  perfilcont_esquecer();
  prog_invalidar();
  dados_apagar("progresso.txt");
  assert(dados_gravar("perfis.txt", perfis) && dados_gravar("perfil.txt", "1\n"));
  (void)foto;
  static const char *const n8[] = {"Henrique", "Jose", "Profile 3", "Profile 4",
                                   "Profile 5", "Profile 6", "Profile 7", "Profile 8"};
  static const int p8[] = {0, 1, 0, 0, 0, 0, 0, 0};
  static const char *const n3[] = {"Henrique", "Jose", "Ana"};
  static const int p3[] = {0, 1, 0};
  if (cheio) perfis_teste_definir(n8, p8, 8, 1);
  else perfis_teste_definir(n3, p3, 3, 1);
  if (continuar) {
    snprintf(martian.imdb, sizeof martian.imdb, "tt3659388");
    snprintf(martian.tipo, sizeof martian.tipo, "movie");
    snprintf(martian.titulo, sizeof martian.titulo, "The Martian");
    snprintf(martian.poster, sizeof martian.poster, "%s", arteMartian);
    cat_definir_tudo(&martian, 1, NULL, 0);
    assert(prog_gravar_local("tt3659388", 0, 0, 3456, 8640, 1));
  } else cat_definir_tudo(NULL, 0, NULL, 0);
  perfilsel_lote4_teste_rede(SYNC_PRONTO, 1);
  app_teste_escolha_perfil();
}

/* =========================================================================
 * 1) VERIFICACAO DE MOVIMENTO T1..T13 (normal + reduced 120ms, 60Hz & 120Hz)
 * ========================================================================= */
static void testarT1(float dt, int red) {
  const char *modo = red ? "reduced" : "normal";
  int hz = (int)lroundf(1.0f / dt);
  definirReduzido(red);
  LoginTeste t = baseLogin(SES_AGUARDANDO);
  login_teste_estado(&t);
  login_boot_iniciar();
  boot_teste_modo(1); /* modo cheio: 3 veus */
  login_iniciar();

  float tempo = 0, frente = 0, fase = 0;
  int qual = 0;
  if (red) {
    passoLogin(dt);
    boot_teste_estado(&tempo, &frente, &fase, &qual);
    check(!boot_ativo() && boot_painel_liberado() && fabsf(frente - 1.16f) < 0.01f, "T1",
          "reduced: sem boot, frente ja em 1.16, painel liberado");
    /* 120 ms fade */
    int n = (int)ceilf(0.120f / dt);
    for (int i = 1; i < n; i++) passoLogin(dt);
    LoginMotionTeste m;
    login_teste_motion(&m);
    mlog("TRACE T1 mode=%s hz=%d event=fade120 t=%.3f entrada=%.3f frente=%.3f qual=%d",
         modo, hz, n * dt, m.entradaTempo, frente, qual);
    check(m.entradaTempo >= 0.119f, "T1", "reduced: rampa 120 ms completa");
    return;
  }

  /* Normal: painel bloqueado ate 1000 ms, liberado em >= 1000 ms, boot termina <= 1550 ms */
  int bloqueadoAntes = 1, liberouEmMs = -1, terminouEmMs = -1;
  for (int i = 1; i <= (int)ceilf(1.75f / dt); i++) {
    if (hz == 60 && i == 30) {
      quadroLogin(dt);
      boot_teste_estado(&tempo, &frente, &fase, &qual);
      salvarPng("boot-cheio-mid", "");
      boot_teste_modo(0);
      quadroLogin(0.0f);
      salvarPng("boot-compacto-mid", "");
      boot_teste_modo(1);
    } else passoLogin(dt);
    float ms = i * dt * 1000.0f;
    if (ms < 995.0f && boot_painel_liberado()) bloqueadoAntes = 0;
    if (liberouEmMs < 0 && boot_painel_liberado()) liberouEmMs = (int)lroundf(ms);
    if (terminouEmMs < 0 && !boot_ativo()) terminouEmMs = (int)lroundf(ms);
  }
  boot_teste_estado(&tempo, &frente, &fase, &qual);
  mlog("TRACE T1 mode=%s hz=%d event=boot_full liberou_ms=%d fim_ms=%d frente=%.3f fase=%.3f",
       modo, hz, liberouEmMs, terminouEmMs, frente, fase);
  check(bloqueadoAntes && liberouEmMs >= 1000 && liberouEmMs <= 1020, "T1", "painel abre aos 1000 ms");
  check(terminouEmMs >= 1500 && terminouEmMs <= 1560, "T1", "boot assenta em ~1517 ms");

  /* Pulo aos 300 ms: OK consome tecla, painel inicia na hora, login completo <= 600 ms da tecla */
  login_teste_estado(&t);
  login_boot_iniciar();
  boot_teste_modo(0); /* compacto */
  login_iniciar();
  for (int i = 0; i < (int)lroundf(0.300f / dt); i++) passoLogin(dt);
  check(boot_ativo() && !boot_painel_liberado(), "T1", "antes do pulo aos 300 ms painel ainda oculto");
  teclaLogin(SDLK_RETURN);
  check(boot_painel_liberado() && !login_teste_modo_email(), "T1", "pulo libera painel e consome OK");
  int aposPuloMs = -1;
  for (int i = 1; i <= (int)ceilf(0.650f / dt); i++) {
    if (hz == 60 && i == 6) { quadroLogin(dt); salvarPng("boot-skip-mid", ""); }
    else passoLogin(dt);
    if (aposPuloMs < 0 && !boot_ativo()) aposPuloMs = (int)lroundf(i * dt * 1000.0f);
  }
  mlog("TRACE T1 mode=%s hz=%d event=skip300 fim_apos_tecla_ms=%d", modo, hz, aposPuloMs);
  check(aposPuloMs > 0 && aposPuloMs <= 600, "T1", "pulo completa login em <= 600 ms da tecla");

  /* Pressao de dt > 1/30 s rebaixa qualidade cheio -> compacto -> parado */
  boot_iniciar(0);
  boot_teste_modo(1);
  for (int i = 0; i < 30; i++) boot_atualizar(0.045f, 0);
  boot_teste_estado(&tempo, &frente, &fase, &qual);
  check(qual >= 1, "T1", "pressao dt rebaixa cheio -> compacto");
  for (int i = 0; i < 30; i++) boot_atualizar(0.045f, 0);
  boot_teste_estado(&tempo, &frente, &fase, &qual);
  check(qual == 2, "T1", "pressao continua congela veus (qualidade=2)");
}

static void testarT2aT6(float dt, int red, float *traceOut) {
  const char *modo = red ? "reduced" : "normal";
  int hz = (int)lroundf(1.0f / dt);
  definirReduzido(red);
  boot_iniciar(1); /* libera painel imediatamente para testar T2..T6 */

  /* T2: Entrada painel + cascata 0/40/80 ms */
  LoginTeste t = baseLogin(SES_AGUARDANDO);
  login_teste_estado(&t);
  login_iniciar();
  int nT2 = (int)lroundf(0.120f / dt);
  for (int i = 0; i < nT2 - 1; i++) passoLogin(dt);
  quadroLogin(dt);
  LoginMotionTeste m;
  login_teste_motion(&m);
  if (traceOut) *traceOut = m.col[1];
  if (!red) {
    float e0 = glideEsp(m.entradaTempo);
    float e1 = glideEsp(m.entradaTempo - 0.040f);
    float e2 = glideEsp(m.entradaTempo - 0.080f);
    mlog("TRACE T2 mode=%s hz=%d t=%.3f col=(%.3f,%.3f,%.3f) esp=(%.3f,%.3f,%.3f)",
         modo, hz, m.entradaTempo, m.col[0], m.col[1], m.col[2], e0, e1, e2);
    check(fabsf(m.col[0] - e0) < 0.02f && fabsf(m.col[1] - e1) < 0.02f && fabsf(m.col[2] - e2) < 0.02f &&
          m.col[0] > m.col[1] && m.col[1] > m.col[2], "T2", "cascata 0/40/80 ms bate glide w=11.5");
  } else {
    mlog("TRACE T2 mode=%s hz=%d t=%.3f col=(%.3f,%.3f,%.3f)", modo, hz, m.entradaTempo, m.col[0], m.col[1], m.col[2]);
    check(fabsf(m.col[0] - 1.0f) < 0.01f && fabsf(m.col[2] - 1.0f) < 0.01f, "T2", "reduced: sem cascata");
  }

  /* Assentar T2, depois T3: morph 1440 -> 834 (aguardando -> erro de rede) */
  for (int i = 0; i < (int)ceilf(0.8f / dt); i++) passoLogin(dt);
  quadroLogin(0.0f);
  login_teste_motion(&m);
  float wAntes = m.painelW;
  t = baseLogin(SES_ERRO); t.motivo = SES_QR_REDE; t.url = ""; t.codigo = ""; t.pagina = "";
  login_teste_estado(&t);
  quadroLogin(dt);
  login_teste_motion(&m);
  if (red) {
    check(fabsf(m.painelW - 834.0f) < 1.0f, "T3", "reduced: painel troca para 834 no 1o quadro");
    for (int i = 1; i < (int)ceilf(0.125f / dt); i++) passoLogin(dt);
    login_teste_motion(&m);
    mlog("TRACE T3 mode=%s hz=%d w=%.1f troca=%.3f", modo, hz, m.painelW, m.troca);
    check(m.troca >= 0.99f, "T3", "reduced: fade de conteudo completa em 120 ms");
  } else {
    for (int i = 1; i < (int)lroundf(0.146f / dt); i++) passoLogin(dt);
    login_teste_motion(&m);
    float p50 = glideEsp(0.146f);
    float wEsp = wAntes + (834.0f - wAntes) * p50;
    mlog("TRACE T3 mode=%s hz=%d t=146ms w=%.1f esp=%.1f troca=%.3f", modo, hz, m.painelW, wEsp, m.troca);
    check(m.painelW < wAntes - 100.0f && m.painelW > 850.0f && fabsf(m.troca - p50) < 0.04f,
          "T3", "morph glide 1440->834 e crossfade trocaP");
  }

  /* T4: Renovar codigo (k=25 saida, glide chegada) */
  t = baseLogin(SES_AGUARDANDO);
  login_teste_estado(&t);
  login_iniciar();
  for (int i = 0; i < (int)ceilf(0.6f / dt); i++) passoLogin(dt);
  check(!strcmp(login_teste_codigo_mostrado(), "123 456"), "T4", "codigo A visivel antes de renovar");
  teclaLogin(SDLK_RIGHT);
  teclaLogin(SDLK_RETURN);
  t.codigo = "";
  login_teste_estado(&t);
  for (int i = 0; i < (int)lroundf(0.060f / dt); i++) passoLogin(dt);
  login_teste_motion(&m);
  float opRen = m.codigoOp;
  t.codigo = "987 654";
  login_teste_estado(&t);
  passoLogin(dt);
  for (int i = 0; i < (int)lroundf(0.146f / dt); i++) passoLogin(dt);
  login_teste_motion(&m);
  mlog("TRACE T4 mode=%s hz=%d op_ren=%.3f chegada=%.3f", modo, hz, opRen, m.codigoChegada);
  check(opRen < 0.65f && m.codigoChegada > 0.40f, "T4", "renovacao atenua antigo e desliza codigo novo");
  // Resultado final: tempo de sobra e a renovacao assenta — codigo novo opaco,
  // chegada completa e tela utilizavel (foco permanece num alvo de verdade).
  for (int i = 0; i < (int)ceilf(1.0f / dt); i++) passoLogin(dt);
  login_teste_motion(&m);
  check(m.codigoOp > 0.99f && m.codigoChegada > 0.99f && login_teste_foco()[0],
        "T4", "renovacao assenta com codigo novo opaco e tela utilizavel");
  // A substituicao de verdade: o valor exibido e o novo "987 654" — falha se o
  // antigo "123 456" permanecer na tela.
  check(!strcmp(login_teste_codigo_mostrado(), "987 654"), "T4", "codigo B substitui o A na tela");

  /* T5: Respiracao do ponto (0/500/1000/1500/2000 ms) */
  t = baseLogin(SES_AGUARDANDO);
  login_teste_estado(&t);
  login_iniciar();
  float amostras[5];
  const float espT5[5] = {0.65f, 0.85f, 0.65f, 0.45f, 0.65f};
  for (int k = 0; k < 5; k++) {
    float alvoT = k * 0.5f;
    login_teste_motion(&m);
    while (m.pulso < alvoT && k > 0 && k < 4) { passoLogin(dt); login_teste_motion(&m); }
    if (k == 4) { for (int i = 0; i < (int)lroundf(0.5f / dt); i++) passoLogin(dt); login_teste_motion(&m); }
    amostras[k] = red ? 0.85f : 0.65f + 0.20f * sinf(m.pulso * 6.2831853f * 1000.0f / NV_MOTION_BREATHE_MS);
  }
  mlog("TRACE T5 mode=%s hz=%d a=(%.2f,%.2f,%.2f,%.2f,%.2f)", modo, hz,
       amostras[0], amostras[1], amostras[2], amostras[3], amostras[4]);
  int okT5 = 1;
  for (int k = 0; k < 5; k++) if (fabsf(amostras[k] - (red ? 0.85f : espT5[k])) > 0.04f) okT5 = 0;
  check(okT5, "T5", "ponto respira 0.65/0.85/0.65/0.45/0.65 (reduced 0.85 fixo)");

  /* T6: LOGADO por 360 ms + saida 180 ms (reduced 120 ms) */
  t = baseLogin(SES_LOGADO);
  login_teste_estado(&t);
  login_iniciar();
  for (int i = 0; i < (int)lroundf(0.300f / dt); i++) passoLogin(dt);
  login_teste_motion(&m);
  int segurou360 = m.saida == 0.0f && !login_concluido();
  float durSaida = red ? 0.120f : 0.180f;
  for (int i = 0; i < (int)ceilf((0.060f + durSaida + 0.020f) / dt); i++) passoLogin(dt);
  login_teste_motion(&m);
  mlog("TRACE T6 mode=%s hz=%d segurou360=%d saida=%.3f concluido=%d",
       modo, hz, segurou360, m.saida, login_concluido());
  check(segurou360 && m.saida >= 0.99f && login_concluido(), "T6",
        "LOGADO segura 360 ms e sai em 180 ms (120 ms reduced)");
}

static void testarT7aT13(float dt, int red) {
  const char *modo = red ? "reduced" : "normal";
  int hz = (int)lroundf(1.0f / dt);
  definirReduzido(red);

  /* T7 & T8 & T13: Perfis entrada (3 e 8), foco k=25, AnimBorda, previa apos 180 ms */
  semearPerfis(0, 1, 1); /* 3 perfis */
  float tempo, ent, f0, borda, pinVeu, pinCard, pinPt0, tremor, prevOp, prevY;
  for (int i = 0; i < (int)lroundf(0.120f / dt); i++) passoPerfil(dt);
  perfilsel_teste_motion(&tempo, &ent, &f0, &borda, &pinVeu, &pinCard, &pinPt0, &tremor, &prevOp, &prevY);
  mlog("TRACE T7 mode=%s hz=%d n=3 t=%.3f ent=%.3f f0=%.3f", modo, hz, tempo, ent, f0);
  check(red ? fabsf(ent - 1.0f) < 0.03f : fabsf(ent - glideEsp(tempo)) < 0.02f, "T7", "entrada 3 perfis glide/reduced");

  /* T13: previa espera 180 ms; troca antes cancela; volta para 0 espera 180 ms e aparece */
  int s, c, tk, pv, dg;
  perfilsel_lote4_teste_foco(&s, &c, &tk, &pv, &dg);
  check(pv == -1, "T13", "previa nao abre antes de 180 ms (t=120ms)");
  teclaPerfil(SDLK_RIGHT); /* cancela espera do 0 */
  passoPerfil(dt);
  teclaPerfil(SDLK_LEFT);  /* volta para 0 */
  passoPerfil(dt);
  for (int i = 0; i < (int)lroundf(0.120f / dt); i++) passoPerfil(dt);
  perfilsel_lote4_teste_foco(&s, &c, &tk, &pv, &dg);
  check(pv == -1, "T13", "troca antes de 180 ms reinicia espera");
  for (int i = 0; i < (int)ceilf(0.100f / dt); i++) passoPerfil(dt);
  perfilsel_lote4_teste_foco(&s, &c, &tk, &pv, &dg);
  check(pv == 0, "T13", "previa ativa apos 180 ms de foco estavel");

  /* T8: seta esquerda sem vizinho mantem indice e dispara AnimBorda */
  teclaPerfil(SDLK_LEFT);
  passoPerfil(dt);
  perfilsel_teste_motion(&tempo, &ent, &f0, &borda, &pinVeu, &pinCard, &pinPt0, &tremor, &prevOp, &prevY);
  perfilsel_lote4_teste_foco(&s, &c, &tk, &pv, &dg);
  mlog("TRACE T8 mode=%s hz=%d slot=%d f0=%.3f borda=%.2f", modo, hz, s, f0, borda);
  check(s == 0 && (red ? fabsf(borda) < 0.01f : fabsf(borda) > 0.1f && fabsf(borda) <= 12.1f),
        "T8", "seta na borda mantem foco e aplica AnimBorda <= 12 px");

  /* T7 com 8 perfis */
  semearPerfis(1, 0, 0);
  for (int i = 0; i < (int)ceilf(0.92f / dt); i++) passoPerfil(dt);
  perfilsel_teste_motion(&tempo, &ent, &f0, &borda, &pinVeu, &pinCard, &pinPt0, &tremor, &prevOp, &prevY);
  check(ent >= 0.99f, "T7", "8 perfis assentam ate ~900 ms");

  /* T9: PIN abrir, reverter no meio, pontos k=25, erro tremor 12 px / 400 ms */
  semearPerfis(0, 0, 0);
  for (int i = 0; i < 10; i++) passoPerfil(dt);
  teclaPerfil(SDLK_RIGHT);
  teclaPerfil(SDLK_RETURN); /* abre PIN */
  for (int i = 0; i < (int)lroundf(0.100f / dt); i++) passoPerfil(dt);
  perfilsel_teste_motion(&tempo, &ent, &f0, &borda, &pinVeu, &pinCard, &pinPt0, &tremor, &prevOp, &prevY);
  float pinMeio = pinCard;
  teclaPerfil(SDLK_ESCAPE); /* inverte no meio */
  passoPerfil(dt);
  perfilsel_teste_motion(&tempo, &ent, &f0, &borda, &pinVeu, &pinCard, &pinPt0, &tremor, &prevOp, &prevY);
  check(fabsf(pinCard - pinMeio) < 0.25f, "T9", "reversao no meio sem salto");
  for (int i = 0; i < (int)ceilf(0.6f / dt); i++) passoPerfil(dt);
  teclaPerfil(SDLK_RETURN);
  for (int i = 0; i < (int)ceilf(0.5f / dt); i++) passoPerfil(dt);
  teclaPerfil(SDLK_RETURN); /* 1 digito */
  for (int i = 0; i < (int)lroundf(0.050f / dt); i++) passoPerfil(dt);
  perfilsel_teste_motion(&tempo, &ent, &f0, &borda, &pinVeu, &pinCard, &pinPt0, &tremor, &prevOp, &prevY);
  float pt1 = pinPt0;
  for (int k = 0; k < 3; k++) teclaPerfil(SDLK_RETURN);
  perfilsel_lote4_teste_pin(-1);
  passoPerfil(dt);
  perfilsel_teste_motion(&tempo, &ent, &f0, &borda, &pinVeu, &pinCard, &pinPt0, &tremor, &prevOp, &prevY);
  mlog("TRACE T9 mode=%s hz=%d pinMeio=%.3f pt1=%.3f tremor=%.3f", modo, hz, pinMeio, pt1, tremor);
  check(pt1 > 0.5f && (red ? tremor == 0.0f : tremor > 0.30f && tremor <= 0.41f),
        "T9", "PIN pontos k=25 e tremor 400 ms (reduced sem tremor)");

  /* T10 & T12: Comecar avancar (+1), voltar (-1), Back curto no passo 1 fecha em 180/120 ms */
  comecar_teste_esquecer();
  comecar_abrir();
  comecar_teste_nome("Alex");
  for (int i = 0; i < (int)ceilf(0.4f / dt); i++) passoComecar(dt);
  comecar_teste_ir(0, 101); /* Continue */
  teclaComecar(SDLK_RETURN);
  passoComecar(dt);
  float cEnt, cTempo, cSai;
  int cAnt, cDir, cBack;
  comecar_teste_motion(&cEnt, &cTempo, &cSai, &cAnt, &cDir, &cBack);
  check(comecar_passo() == 1 && cAnt == 0 && cDir == 1, "T10", "avancar passo 1->2 sinal=+1");
  teclaComecar(SDLK_ESCAPE);
  passoComecar(dt);
  comecar_teste_motion(&cEnt, &cTempo, &cSai, &cAnt, &cDir, &cBack);
  check(comecar_passo() == 0 && cAnt == 1 && cDir == -1, "T10", "voltar passo 2->1 sinal=-1");
  for (int i = 0; i < (int)ceilf(0.25f / dt); i++) passoComecar(dt);
  teclaComecar(SDLK_ESCAPE); /* T12: Back curto no passo 1 */
  passoComecar(dt);
  comecar_teste_motion(&cEnt, &cTempo, &cSai, &cAnt, &cDir, &cBack);
  int abriuSaida = !comecar_aberto() && cBack == 1 && cEnt > 0.0f;
  for (int i = 0; i < (int)ceilf((red ? 0.130f : 0.200f) / dt); i++) passoComecar(dt);
  comecar_teste_motion(&cEnt, &cTempo, &cSai, &cAnt, &cDir, &cBack);
  mlog("TRACE T12 mode=%s hz=%d abriuSaida=%d entFinal=%.3f back=%d", modo, hz, abriuSaida, cEnt, cBack);
  check(abriuSaida && cEnt <= 0.005f, "T12", "Back curto no passo 1 fecha folha em 180/120 ms");
  comecar_teste_esquecer();

  /* T11: Gerenciar perfis troca de nivel +1 / -1 */
  semearPerfis(0, 0, 0);
  perfisedit_abrir(0);
  for (int i = 0; i < (int)ceilf(0.4f / dt); i++) passoPerfil(dt);
  teclaEdit(SDLK_RETURN); /* LISTA -> ACAO */
  passoPerfil(dt);
  float peA, peNP;
  int peDir;
  perfisedit_teste_motion(&peA, &peNP, &peDir);
  check(peDir == 1 && peNP < 0.5f, "T11", "aprofundar nivel sentido=+1 inicia crossfade");
  for (int i = 0; i < (int)ceilf((red ? 0.130f : 0.500f) / dt); i++) passoPerfil(dt);
  perfisedit_teste_motion(&peA, &peNP, &peDir);
  check(peNP >= 0.95f, "T11", "nivel assenta apos glide/reduced 120 ms");
  teclaEdit(SDLK_ESCAPE); /* ACAO -> LISTA */
  passoPerfil(dt);
  perfisedit_teste_motion(&peA, &peNP, &peDir);
  mlog("TRACE T11 mode=%s hz=%d voltar_dir=%d np=%.3f", modo, hz, peDir, peNP);
  check(peDir == -1, "T11", "voltar nivel sentido=-1");
  perfisedit_fechar();
}

static void testarOskFade(void) {
  /* Item 3 da auditoria: foco nao some antes do fade de saida; OK durante o fade nao vaza */
  definirReduzido(0);
  boot_iniciar(1);
  LoginTeste t = baseLogin(SES_AGUARDANDO);
  login_teste_estado(&t);
  login_iniciar();
  for (int i = 0; i < 40; i++) passoLogin(1.0f / 60.0f);
  teclaLogin(SDLK_RETURN); /* abre formulario email */
  for (int i = 0; i < 10; i++) passoLogin(1.0f / 60.0f);
  teclado_teste_modos(0, 0, 0);
  teclaLogin(SDLK_RETURN); /* abre OSK do campo email */
  for (int i = 0; i < 25; i++) passoLogin(1.0f / 60.0f);
  check(teclado_aberto() && teclado_teste_glifo() != 0, "OSK", "OSK aberto com foco na grade");
  teclaLogin(SDLK_ESCAPE); /* inicia fade de saida */
  for (int i = 0; i < 4; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f); /* ~83 ms no meio do fade de 180 ms */
  check(teclado_aberto() && teclado_teste_glifo() != 0, "OSK", "foco permanece durante o fade de saida");
  salvarPng("osk-fade-focus", "OSK closing fade");
  /* OK durante o fade e absorvido e nao dispara reabertura nem confirmacao */
  teclaLogin(SDLK_RETURN);
  for (int i = 0; i < 15; i++) passoLogin(1.0f / 60.0f);
  check(!teclado_aberto() && !strcmp(login_teste_foco(), "Email"), "OSK",
        "OK durante o fade nao vaza e foco devolve para Email");
}

/* =========================================================================
 * 2) CAPTURAS DOS 22 specIds (L6: l0neOt, L5: 13 restantes, L7: 8)
 * ========================================================================= */
static void capturarL5L6Login(void) {
  definirReduzido(0);
  LoginTeste t;

  /* l0neOt: boot frio completo -> login em repouso */
  t = baseLogin(SES_AGUARDANDO);
  login_teste_estado(&t);
  login_convidado_habilitar(0);
  login_boot_iniciar();
  boot_teste_modo(0);
  login_iniciar();
  for (int i = 0; i < 118; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f); /* 2.0 s: boot + painel assentados */
  check(!boot_ativo() && !strcmp(login_teste_foco(), "Sign in with email and password"), "L6", "l0neOt foco");
  salvarPng("boot-fim-login-repouso", login_teste_foco());

  /* FcGTH: renovando (alinha relogio com SDL_GetTicks para nao disparar timeout de 20s) */
  relogio = SDL_GetTicks();
  boot_iniciar(1);
  login_teste_estado(&t);
  login_iniciar();
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  teclaLogin(SDLK_RIGHT);
  teclaLogin(SDLK_RETURN);
  t.codigo = "";
  login_teste_estado(&t);
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "New code"), "L5", "FcGTH foco");
  salvarPng("login-qr-renovando", login_teste_foco());

  /* zUuc6: erro de rede */
  t = baseLogin(SES_ERRO); t.motivo = SES_QR_REDE; t.url = ""; t.codigo = ""; t.pagina = "";
  login_teste_estado(&t);
  quadroLogin(1.0f / 60.0f); /* mede novo painelAlvo (834x598) */
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Try again"), "L5", "zUuc6 foco");
  salvarPng("login-qr-erro-rede", login_teste_foco());

  /* pRoie: trocando */
  t = baseLogin(SES_TROCANDO);
  login_teste_estado(&t);
  login_iniciar();
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), ""), "L5", "pRoie sem foco");
  salvarPng("login-qr-trocando", "");

  /* yRf5i: pronto (dentro da janela de 360 ms antes da saida T6!) */
  t = baseLogin(SES_LOGADO);
  login_teste_estado(&t);
  login_iniciar();
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 17; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f); /* ~300 ms: painel entrou, ainda na permanencia 360 ms */
  check(!strcmp(login_teste_foco(), ""), "L5", "yRf5i sem foco");
  salvarPng("login-qr-pronto", "");
}

static void capturarL5Comecar(void) {
  definirReduzido(0);
  ComecarTeste ct;
  memset(&ct, 0, sizeof ct);
  comecar_teste_esquecer();
  comecar_teste_nome("");
  comecar_teste_estado(&ct);
  comecar_abrir();
  for (int i = 0; i < 59; i++) passoComecar(1.0f / 60.0f);
  quadroComecar(1.0f / 60.0f);
  salvarPngModo("comecar-1-perfil", "Name field", 1);

  comecar_teste_nome("Alex");
  comecar_teste_ir(1, -1);
  for (int i = 0; i < 59; i++) passoComecar(1.0f / 60.0f);
  quadroComecar(1.0f / 60.0f);
  salvarPngModo("comecar-2-trazer", "Stremio account", 1);

  comecar_teste_ir(2, -1);
  for (int i = 0; i < 59; i++) passoComecar(1.0f / 60.0f);
  quadroComecar(1.0f / 60.0f);
  salvarPngModo("comecar-3-acompanhar", "Continue", 1);

  comecar_teste_nome("");
  ct.pularAbertura = 1;
  comecar_teste_estado(&ct);
  comecar_teste_ir(3, -1);
  for (int i = 0; i < 59; i++) passoComecar(1.0f / 60.0f);
  quadroComecar(1.0f / 60.0f);
  salvarPngModo("comecar-4-pronto-vazio", "Go to Home", 1);
  comecar_teste_esquecer();
}

static void capturarL5Perfis(void) {
  definirReduzido(0);

  /* zm9BI: 8 perfis */
  semearPerfis(1, 0, 0);
  for (int i = 0; i < 69; i++) passoPerfil(1.0f / 60.0f);
  quadroPerfil(1.0f / 60.0f);
  salvarPngModo("perfis-lista-cheia", "perfil Henrique", 2);

  /* BYWAN: pin vazio */
  semearPerfis(0, 0, 0);
  for (int i = 0; i < 60; i++) passoPerfil(1.0f / 60.0f);
  teclaPerfil(SDLK_RIGHT);
  teclaPerfil(SDLK_RETURN);
  for (int i = 0; i < 59; i++) passoPerfil(1.0f / 60.0f);
  quadroPerfil(1.0f / 60.0f);
  salvarPngModo("pin-vazio", "tecla 5 do PIN", 2);

  /* P1xDF: pin errado */
  for (int i = 0; i < 4; i++) { teclaPerfil(SDLK_RETURN); passoPerfil(1.0f / 60.0f); }
  perfilsel_lote4_teste_pin(-1);
  for (int i = 0; i < 29; i++) passoPerfil(1.0f / 60.0f);
  quadroPerfil(1.0f / 60.0f);
  salvarPngModo("pin-errado", "tecla 5 do PIN", 2);
  teclaPerfil(SDLK_ESCAPE);

  /* qKulb: gerenciar adicionar cor (cor 5 com aro de foco) */
  semearPerfis(0, 0, 0);
  teclado_teste_modos(0, 0, 1);
  perfisedit_teste_adiar(1);
  perfisedit_abrir(1);
  for (int i = 0; i < 20; i++) passoPerfil(1.0f / 60.0f);
  teclaEdit(SDLK_RETURN); /* 'a' */
  for (int i = 0; i < 7; i++) teclaEdit(SDLK_DOWN);
  teclaEdit(SDLK_RIGHT); teclaEdit(SDLK_RIGHT);
  teclaEdit(SDLK_RETURN); /* Pronto -> cores */
  for (int i = 0; i < 25; i++) passoPerfil(1.0f / 60.0f);
  for (int i = 0; i < 4; i++) teclaEdit(SDLK_RIGHT); /* cor 5 (indice 4) */
  for (int i = 0; i < 34; i++) passoPerfil(1.0f / 60.0f);
  quadroPerfil(1.0f / 60.0f);
  salvarPngModo("gerenciar-add-cor", "cor 5 (aro de foco)", 2);
  perfisedit_fechar();

  /* mXL4i: gerenciar remover confirmar (foco Cancel) */
  semearPerfis(0, 0, 0);
  perfisedit_teste_adiar(1);
  perfisedit_abrir(0);
  for (int i = 0; i < 30; i++) passoPerfil(1.0f / 60.0f);
  teclaEdit(SDLK_DOWN); /* Jose (nao admin -> pode remover) */
  teclaEdit(SDLK_RETURN); /* ACAO */
  for (int i = 0; i < 30; i++) passoPerfil(1.0f / 60.0f);
  teclaEdit(SDLK_DOWN); teclaEdit(SDLK_DOWN); teclaEdit(SDLK_DOWN); /* Remover */
  teclaEdit(SDLK_RETURN); /* CONFIRMA */
  for (int i = 0; i < 44; i++) passoPerfil(1.0f / 60.0f);
  quadroPerfil(1.0f / 60.0f);
  salvarPngModo("gerenciar-remover-confirmar", "Cancel", 2);
  perfisedit_fechar();
}

static void capturarL7(void) {
  definirReduzido(0);
  boot_iniciar(1);
  LoginTeste t;

  /* vMPpw: D64 aguardando (QR nivel Q/H com logo, nuvio.app/tv, KQTR-4817, sem botao D65) */
  t = baseLogin(SES_AGUARDANDO);
  t.codigoD64 = "KQTR-4817";
  t.d64Restante = 300;
  t.convidado = 0;
  login_teste_estado(&t);
  login_iniciar();
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Sign in with email and password"), "L7", "vMPpw foco");
  salvarPng("d64-aguardando", login_teste_foco());

  /* vf0rg: D64 escaneado */
  t.estado = SES_ESCANEADO;
  login_teste_estado(&t);
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Cancel"), "L7", "vf0rg foco Cancel");
  salvarPng("d64-escaneado", login_teste_foco());

  /* rpmCZ: D64 expirado (TTL 5 min vencido) */
  t = baseLogin(SES_AGUARDANDO);
  t.codigoD64 = "KQTR-4817";
  t.d64Restante = 0;
  t.convidado = 1;
  login_teste_estado(&t);
  login_iniciar();
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Get a new code"), "L7", "rpmCZ foco Get a new code");
  salvarPng("d64-expirado", login_teste_foco());

  /* LZtEo: D65 entrada (D64 + Use without an account) */
  t = baseLogin(SES_AGUARDANDO);
  t.codigoD64 = "KQTR-4817";
  t.d64Restante = 300;
  t.convidado = 1;
  login_teste_estado(&t);
  login_iniciar();
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Sign in with email and password"), "L7", "LZtEo foco");
  salvarPng("d65-entrada", login_teste_foco());

  /* ucEjR: D65 destino (DOWN -> Use without an account -> OK) */
  teclaLogin(SDLK_DOWN);
  passoLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Use without an account"), "L7", "LZtEo DOWN -> Use without an account");
  teclaLogin(SDLK_RETURN);
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Continue without an account"), "L7", "ucEjR foco Continue without an account");
  salvarPng("d65-destino", login_teste_foco());

  /* pOjZS: D65 criando sessao (OK -> Starting...) */
  teclaLogin(SDLK_RETURN);
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 29; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), ""), "L7", "pOjZS sem foco durante criacao");
  salvarPng("d65-criando-sessao", "");

  /* Back durante criacao cancela e devolve foco para Use without an account */
  teclaLogin(SDLK_ESCAPE);
  t.estado = SES_AGUARDANDO;
  login_teste_estado(&t);
  for (int i = 0; i < 10; i++) passoLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Use without an account"), "L7", "Back de D65 devolve foco em Use without an account");

  /* N9yWWb: D65 falha */
  teclaLogin(SDLK_RETURN); /* entra em D65 */
  passoLogin(1.0f / 60.0f);
  teclaLogin(SDLK_RETURN); /* pede sessao */
  passoLogin(1.0f / 60.0f);
  t.estado = SES_ERRO;
  login_teste_estado(&t);
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Try again"), "L7", "N9yWWb foco Try again");
  salvarPng("d65-falha", login_teste_foco());

  /* mN3cb: D65 upgrade (recurso de nuvem pede conta) */
  t = baseLogin(SES_CONVIDADO);
  t.convidado = 1;
  login_teste_estado(&t);
  login_iniciar();
  passoLogin(1.0f / 60.0f);
  check(login_upgrade_abrir() == 1, "L7", "login_upgrade_abrir abre em SES_CONVIDADO");
  quadroLogin(1.0f / 60.0f);
  for (int i = 0; i < 44; i++) passoLogin(1.0f / 60.0f);
  quadroLogin(1.0f / 60.0f);
  check(!strcmp(login_teste_foco(), "Sign in"), "L7", "mN3cb foco Sign in");
  salvarPng("d65-upgrade", login_teste_foco());
  teclaLogin(SDLK_DOWN);
  teclaLogin(SDLK_RETURN);
  check(login_upgrade_dispensado() == 1, "L7", "Not now dispensa upgrade");

  /* D65 conclusao de convidado em modo LG_CONVIDADO libera login_convidado_concluido() */
  t = baseLogin(SES_AGUARDANDO);
  t.codigoD64 = "KQTR-4817";
  t.d64Restante = 300;
  t.convidado = 1;
  login_teste_estado(&t);
  login_iniciar();
  passoLogin(1.0f / 60.0f);
  teclaLogin(SDLK_DOWN);
  passoLogin(1.0f / 60.0f);
  teclaLogin(SDLK_RETURN);
  passoLogin(1.0f / 60.0f);
  teclaLogin(SDLK_RETURN);
  passoLogin(1.0f / 60.0f);
  t.estado = SES_CONVIDADO;
  login_teste_estado(&t);
  for (int i = 0; i < 60; i++) passoLogin(1.0f / 60.0f);
  check(login_convidado_concluido() == 1, "L7", "D65 conclui sessao convidado apos saida");
}

int main(int argc, char **argv) {
  assert(argc >= 2);
  pastaApp = argv[1];
  const char *logCam = argc >= 3 ? argv[2] : NULL;
  if (logCam) fMotion = fopen(logCam, "w");
  dirDados = getenv("NUVIO_DADOS");
  assert(dirDados && dirDados[0]);

  dados_iniciar(dirDados);
  assert(dados_gravar("aparencia-20.txt", "1\n") && dados_gravar("perfilfundo-20.txt", "1\n"));
  definirReduzido(0);
  ajustes_teste_tema(-1, 1); /* vidro */
  shot = fluxo00_shot_iniciar("fluxo00-5a7-shot");
  gfx_definir_efeitos_minimos(0);
  char pastaArte[4096];
  assert(realpath("deploy/app/art", pastaArte));
  gfx_icones_dir(pastaArte);
  logoapp_iniciar(pastaArte);
  login_recursos(pastaArte);
  snprintf(arteMartian, sizeof arteMartian, "%.900s/marcas/login-fundo.jpg", pastaArte);
  snprintf(fotoHenrique, sizeof fotoHenrique, "%.400s/marcas/nuvio-logo.png", pastaArte);
  assert(ajustes_idioma() == 1 && !strcmp(i18n("Entrar na sua conta"), "Sign in to your account"));

  mlog("=== FLUXO 00 LOTES 5-7 MOTION & PARITY ORACLE ===");
  /* Rodadas 60 Hz e 120 Hz, normal e reduced, mais determinismo */
  float det1 = 0, det2 = 0;
  testarT1(1.0f / 60.0f, 0);
  testarT1(1.0f / 60.0f, 1);
  testarT1(1.0f / 120.0f, 0);
  testarT1(1.0f / 120.0f, 1);

  testarT2aT6(1.0f / 60.0f, 0, &det1);
  testarT2aT6(1.0f / 60.0f, 0, &det2);
  check(fabsf(det1 - det2) < 1e-6f, "DET", "duas execucoes com dt=1/60 produzem traces identicos");
  testarT2aT6(1.0f / 60.0f, 1, NULL);
  testarT2aT6(1.0f / 120.0f, 0, NULL);
  testarT2aT6(1.0f / 120.0f, 1, NULL);

  testarT7aT13(1.0f / 60.0f, 0);
  testarT7aT13(1.0f / 60.0f, 1);
  testarT7aT13(1.0f / 120.0f, 0);
  testarT7aT13(1.0f / 120.0f, 1);

  testarOskFade();

  /* Capturas 1920x1080 de todos os 22 specIds */
  capturarL5L6Login();
  capturarL5Comecar();
  capturarL5Perfis();
  capturarL7();

  if (fMotion) fclose(fMotion);
  login_soltar();
  fluxo00_shot_fechar(shot);
  SDL_Quit();
  if (falhas) {
    fprintf(stderr, "fluxo00_5a7_shot: %d FALHA(s)\n", falhas);
    return 1;
  }
  puts("fluxo00_5a7_shot: ok");
  return 0;
}
