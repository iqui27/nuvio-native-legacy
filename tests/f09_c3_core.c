#define REGISTRO_TESTE 1
#include "registro.h"
#include "modal21.h"
#include "layout.h"
#include "text.h"
#include "ajustes.h"
#include "avisos.h"
#include "celbotao.h"
#include "celular.h"
#include "dados.h"
#include "idioma.h"
#include "logcloud.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "ponteiro.h"
#include "redesaude.h"
#include "sessao.h"
#include "teclavoltar.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* --- Stubs & draw spies for headless Fluxo 09 C3 core verification --------- */
int gfx_vidro_sem_aro = 0;

static int stVidro = 1;
static int stDiagQr = 1;
static int stRelogio = 0;
static int stLogado = 0;
static int stCloudEstado = LOGCLOUD_PARADO;
static char stCloudUrl[128] = "";
static int stCelEmbutido = 0;
static int stCelEstado = CEL_PARADO;
static char stCelUrl[128] = "";
static char stDadosAvisoLog[8] = "";
static char stDadosAvisoLegal[8] = "";
static char stDadosRegAberto[8] = "";

static int spyDrawSeq = 0;
static int spyPanelDrawSeq = 0;
static int spyQrDrawSeq = 0;
static int spyClockCount = 0;
static int spySawWarnColor = 0;
static int spySawPlatformLinux = 0;
static int spySawPlatformLgWebos = 0;
static int spySawRedButtonText = 0;
static char spyLastQrUrl[256] = "";

static void resetDrawSpies(void) {
  spyDrawSeq = 0;
  spyPanelDrawSeq = 0;
  spyQrDrawSeq = 0;
  spyClockCount = 0;
  spySawWarnColor = 0;
  spySawPlatformLinux = 0;
  spySawPlatformLgWebos = 0;
  spySawRedButtonText = 0;
  spyLastQrUrl[0] = 0;
}

const char *i18n(const char *s) { return s ? s : ""; }

char *dados_ler(const char *nome) {
  if (!nome) return NULL;
  if (!strcmp(nome, "aviso-log.txt") && stDadosAvisoLog[0]) {
    char *r = malloc(strlen(stDadosAvisoLog) + 1);
    strcpy(r, stDadosAvisoLog);
    return r;
  }
  if (!strcmp(nome, "aviso-legal.txt") && stDadosAvisoLegal[0]) {
    char *r = malloc(strlen(stDadosAvisoLegal) + 1);
    strcpy(r, stDadosAvisoLegal);
    return r;
  }
  if (!strcmp(nome, "registro-aberto.txt") && stDadosRegAberto[0]) {
    char *r = malloc(strlen(stDadosRegAberto) + 1);
    strcpy(r, stDadosRegAberto);
    return r;
  }
  return NULL;
}

int dados_gravar(const char *nome, const char *conteudo) {
  if (!nome || !conteudo) return 0;
  if (!strcmp(nome, "aviso-log.txt"))
    snprintf(stDadosAvisoLog, sizeof stDadosAvisoLog, "%s", conteudo);
  else if (!strcmp(nome, "aviso-legal.txt"))
    snprintf(stDadosAvisoLegal, sizeof stDadosAvisoLegal, "%s", conteudo);
  else if (!strcmp(nome, "registro-aberto.txt"))
    snprintf(stDadosRegAberto, sizeof stDadosRegAberto, "%s", conteudo);
  return 1;
}

void ajustes_acento(float *r, float *g, float *b) { *r = 0.25f; *g = 0.52f; *b = 0.96f; }
int ajustes_animacoes_reduzidas(void) { return 1; }
int ajustes_diagnostics_qr(void) { return stDiagQr; }
int ajustes_envio_auto(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int ajustes_relogio_ligado(void) { return stRelogio; }
unsigned ajustes_tinta_sobre_acento(void) { return NV_C_OSK_FOCUS_INK >> 8; }
void ajustes_ui_ilha(GfxRect r, float raioPx, int modal) { (void)r; (void)raioPx; (void)modal; }
float ajustes_ui_kicker(const char *s, float x, float y, float a) { (void)s; (void)y; (void)a; return x + 40.0f; }
int ajustes_vidro(void) { return stVidro; }
int ajustes_vidro_contorno(void) { return 1; }

void avisos_enviar_registro_atual(void) {}
int avisos_envio_info(AvisosEnvio *o) {
  if (o) {
    memset(o, 0, sizeof *o);
    o->estado = 1;
  }
  return 1;
}

int celb_abrir_embutido(int d, const char *t) { (void)d; (void)t; return stCelEmbutido; }
int celb_embutido(int d) { return d == CELB_LOG && stCelEmbutido; }
void celb_fechar_dono(int d) { (void)d; stCelEmbutido = 0; }
void celb_qr_desenhar_placa(const char *url, float x, float y, float lado, float raio, float a) {
  (void)x; (void)y; (void)lado; (void)raio; (void)a;
  spyQrDrawSeq = ++spyDrawSeq;
  snprintf(spyLastQrUrl, sizeof spyLastQrUrl, "%s", url ? url : "");
}

int celular_estado(void) { return stCelEstado; }
const char *celular_url(void) { return stCelUrl; }

int logcloud_enviar(void) { stCloudEstado = LOGCLOUD_ENVIANDO; return 1; }
void logcloud_esquecer(void) { stCloudEstado = LOGCLOUD_PARADO; stCloudUrl[0] = 0; }
int logcloud_estado(void) { return stCloudEstado; }
void logcloud_url(char *dst, int n) { if (dst && n > 0) snprintf(dst, (size_t)n, "%s", stCloudUrl); }

const ContaPerfil *perfis_item_ativo(void) { return NULL; }
int sessao_logada(void) { return stLogado; }
int rede_saude_resumo(int *falhas, int *hosts, char *ultHost, size_t tam, unsigned *haMs) {
  if (falhas) *falhas = 0;
  if (hosts) *hosts = 2;
  if (ultHost && tam) snprintf(ultHost, tam, "api.example.com");
  if (haMs) *haMs = 500u;
  return 1;
}

void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  (void)x; (void)y; (void)w; (void)h; (void)focar; (void)ativar; (void)a; (void)b;
}
void ponteiro_camada(void) {}

void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float a) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  (void)raio; (void)a;
  int seq = ++spyDrawSeq;
  /* Log left column panel card at y=211, w > 800, h > 600 */
  if (r.x >= 115.0f && r.x <= 125.0f && r.y >= 205.0f && r.y <= 215.0f &&
      r.w > 800.0f && r.h > 600.0f) {
    spyPanelDrawSeq = seq;
  }
  int wr = (int)GFX_TOK_R(NV_C_PRESSURE_WARN), wg = (int)GFX_TOK_G(NV_C_PRESSURE_WARN), wb = (int)GFX_TOK_B(NV_C_PRESSURE_WARN);
  if ((int)lroundf(cr * 255.0f) == wr && (int)lroundf(cg * 255.0f) == wg && (int)lroundf(cb * 255.0f) == wb)
    spySawWarnColor = 1;
}
int gfx_efeitos_leves(void) { return 0; }
int gfx_efeitos_minimos(void) { return 0; }
float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float ant) { (void)ant; }
float gfx_escala_ui(void) { return 1.0f; }
int gfx_foco_placa(GfxRect r, float raio, float foco, float a) {
  (void)r; (void)raio; (void)foco; (void)a;
  return 0;
}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float a) {
  (void)r; (void)nome; (void)a;
  int wr = (int)GFX_TOK_R(NV_C_PRESSURE_WARN), wg = (int)GFX_TOK_G(NV_C_PRESSURE_WARN), wb = (int)GFX_TOK_B(NV_C_PRESSURE_WARN);
  if ((int)lroundf(cr * 255.0f) == wr && (int)lroundf(cg * 255.0f) == wg && (int)lroundf(cb * 255.0f) == wb)
    spySawWarnColor = 1;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance, float cr, float cg, float cb, float a) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alcance; (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_material_tv(GfxRect r, float raio, int papel, float a) {
  (void)r; (void)raio; (void)papel; (void)a;
  ++spyDrawSeq;
}
GLuint gfx_modal_blur_obter(void) { return 1u; }
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0}; }
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float a0, float a1, float a2,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)foco; (void)a0; (void)a1; (void)a2;
  (void)cr; (void)cg; (void)cb; (void)ca;
  ++spyDrawSeq;
}
void gfx_sem_recorte(void) {}
void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb,
                    float ca, GfxRect dest, float destRaio, float destA) {
  (void)s; (void)foco; (void)parx; (void)raio; (void)cr; (void)cg; (void)cb;
  (void)ca; (void)dest; (void)destRaio; (void)destA;
}
void gfx_vidro_cobrir(void) {}
GLuint gfx_vidro_fonte_fixa(GLuint tex) { (void)tex; return 0u; }

static void inspectText(const char *s, int r, int g, int b, int a) {
  (void)a;
  if (!s) return;
  if (!strcmp(s, "21:31")) spyClockCount++;
  if (strstr(s, "Linux")) spySawPlatformLinux = 1;
  if (strstr(s, "LG") || strstr(s, "webOS")) spySawPlatformLgWebos = 1;
  if (strstr(s, "botão vermelho") || strstr(s, "tecla vermelha")) spySawRedButtonText = 1;
  if (r == (int)GFX_TOK_R(NV_C_PRESSURE_WARN) &&
      g == (int)GFX_TOK_G(NV_C_PRESSURE_WARN) &&
      b == (int)GFX_TOK_B(NV_C_PRESSURE_WARN)) {
    spySawWarnColor = 1;
  }
}

static TxtLinha makeTxt(const char *s, int r, int g, int b, int a) {
  inspectText(s, r, g, b, a);
  int n = s ? (int)strlen(s) : 0;
  return (TxtLinha){ 1u, n * 9, 20, 0, 0 };
}

int txt_largura(TxtEstilo estilo, const char *s) { (void)estilo; return s ? (int)strlen(s) * 9 : 0; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)e; return makeTxt(s, r, g, b, a); }
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)e; return makeTxt(s, r, g, b, a); }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) { (void)e; (void)maxW; return makeTxt(s, r, g, b, a); }
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) { (void)e; (void)maxW; return makeTxt(s, r, g, b, a); }
void txt_desenhar(TxtLinha l, float x, float y) { (void)l; (void)x; (void)y; ++spyDrawSeq; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) { (void)l; (void)x; (void)y; (void)alpha; ++spyDrawSeq; }
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float alpha, float tracking) {
  (void)e; (void)y; (void)alpha; (void)tracking;
  inspectText(s, r, g, b, 255);
  int w = s ? (int)strlen(s) * 9 : 0;
  return x >= 0.0f ? x + (float)w : (float)w;
}
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)e; (void)x; (void)y; (void)larg; (void)alpha;
  inspectText(s, r, g, b, 255);
  return leading * (float)(maxLinhas > 0 ? 1 : 0);
}
float txt_bloco_bruto(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  return txt_bloco(e, s, r, g, b, x, y, larg, leading, alpha, maxLinhas);
}
float txt_bloco_corta_bruto(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  return txt_bloco(e, s, r, g, b, x, y, larg, leading, alpha, maxLinhas);
}

/* --- Helpers --------------------------------------------------------------- */
static void sendKey(SDL_Keycode sym) {
  SDL_Event kd = {0}, ku = {0};
  kd.type = SDL_KEYDOWN; kd.key.state = SDL_PRESSED; kd.key.keysym.sym = sym;
  ku.type = SDL_KEYUP;   ku.key.state = SDL_RELEASED; ku.key.keysym.sym = sym;
  assert(registro_evento(&kd) == 1);
  assert(registro_evento(&ku) == 1);
}

static void testB4PlatformLabels(void) {
  char marca[64], os[64];

  /* On Linux desktop build, empty/NULL platform never falls back to LG webOS */
  registro_plataforma_rotulo("", "", marca, sizeof marca, os, sizeof os);
  assert(strcmp(marca, "Linux") == 0);
  assert(strcmp(os, "Linux") == 0);
  assert(strstr(marca, "LG") == NULL && strstr(os, "webOS") == NULL);

  registro_plataforma_rotulo(NULL, NULL, marca, sizeof marca, os, sizeof os);
  assert(strcmp(marca, "Linux") == 0);
  assert(strcmp(os, "Linux") == 0);

  registro_plataforma_rotulo("webos-5.4", "OLED55C9", marca, sizeof marca, os, sizeof os);
  assert(strcmp(marca, "LG") == 0 && strcmp(os, "webOS 5.4") == 0);

  registro_plataforma_rotulo("tizen-7.0", "QN90C", marca, sizeof marca, os, sizeof os);
  assert(strcmp(marca, "Samsung") == 0 && strcmp(os, "Tizen 7.0") == 0);

  registro_plataforma_rotulo("android-14", "TCL", marca, sizeof marca, os, sizeof os);
  assert(strcmp(os, "Android 14") == 0);

  registro_plataforma_rotulo("linux-6.8", "x86_64", marca, sizeof marca, os, sizeof os);
  assert(strcmp(marca, "Linux") == 0 && strcmp(os, "Linux 6.8") == 0);

  registro_plataforma_rotulo("macos-15", "Mac14,3", marca, sizeof marca, os, sizeof os);
  assert(strcmp(marca, "macOS") == 0 && strcmp(os, "macOS 15") == 0);

  printf("B4 platform labels OK\n");
}

static void testLogS06ToS12AndB2(void) {
  static const char *SAMPLE_LOG =
    "21:31:08.112 [player] Abertura de stream HLS 4K iniciada\n"
    "21:31:10.420 [net] GET https://edge.exemplo/d/CHAVE_SECRETA/video.mkv -> 200\n"
    "21:31:12.015 [player] WARN Buffer abaixo de 2.0s no segmento 18\n"
    "21:31:13.504 [rede] Tempo esgotado ao consultar backup\n"
    "21:31:14.208 [player] ERRO Falha de decodificacao no bloco 19\n";

  int area = -1, pausado = -1, erroFoco = -1, nVis = -1, envFase = -1, foco = -1;
  int cont[5] = {0};
  int zona = -1, acao = -1, ef = -1, qf = -1;
  int zP = 0, zQ = 0, zE = 0;

  assert(NV_C_PRESSURE_WARN == 0xE8B84AFFu);

  registro_teste_relogio("21:31", "H");
  registro_teste_pausa_hora("21:31:15");
  registro_teste_qr_url("https://nuvio.app/logs/f09-c3-unit");
  registro_teste_texto(SAMPLE_LOG);

  /* Open log (S06 Ao vivo) */
  registro_abrir();
  assert(registro_aberto() == 1);
  assert(registro_qr_aberto() == 0);
  assert(registro_enviar_folha_aberta() == 0);

  registro_teste_estado_foco(&zona, &acao, &ef, &qf);
  assert(zona == 1); /* RG_ZONA_ACOES */
  assert(acao == 0); /* RG_ACAO_PAUSA */

  registro_teste_info(&area, &pausado, &erroFoco, &nVis, &envFase, &foco, cont, 5);
  assert(area == 0); /* RG_TUDO */
  assert(pausado == 0);
  assert(nVis == 5);
  assert(cont[0] == 5); /* Tudo */
  assert(cont[1] == 3); /* Player */
  assert(cont[2] == 2); /* Rede */
  assert(cont[3] == 2); /* Erros (WARN + ERRO) */
  assert(registro_teste_achar("CHAVE_SECRETA", 0) == -1); /* URL masked */
  assert(registro_teste_achar("edge.exemplo", 0) == 1);

  /* Draw S06: check Warning color token ($pressure-warn), B4 Linux, single clock */
  resetDrawSpies();
  registro_desenhar();
  assert(spySawWarnColor == 1);
  assert(spySawPlatformLinux == 1);
  assert(spySawPlatformLgWebos == 0);
  assert(spyClockCount == 1);

  /* Toggle Pausar -> S07 Pausado -> Retomar -> S06 Ao vivo */
  sendKey(SDLK_RETURN);
  registro_teste_info(&area, &pausado, NULL, NULL, NULL, NULL, NULL, 0);
  assert(pausado == 1);
  resetDrawSpies();
  registro_desenhar();
  assert(spyClockCount == 1);

  sendKey(SDLK_RETURN);
  registro_teste_info(&area, &pausado, NULL, NULL, NULL, NULL, NULL, 0);
  assert(pausado == 0);

  /* Segmented filters navigation: LEFT from RG_ACAO_PAUSA enters RG_ZONA_FILTROS */
  sendKey(SDLK_LEFT);
  registro_teste_estado_foco(&zona, &acao, NULL, NULL);
  assert(zona == 0 && area == 0);
  sendKey(SDLK_RIGHT); /* -> Player */
  registro_teste_info(&area, NULL, NULL, &nVis, NULL, NULL, NULL, 0);
  assert(area == 1 && nVis == 3);
  sendKey(SDLK_RIGHT); /* -> Rede */
  registro_teste_info(&area, NULL, NULL, &nVis, NULL, NULL, NULL, 0);
  assert(area == 2 && nVis == 2);
  sendKey(SDLK_RIGHT); /* -> Erros */
  registro_teste_info(&area, NULL, NULL, &nVis, NULL, NULL, NULL, 0);
  assert(area == 3 && nVis == 2);
  /* Return to Tudo and then to Actions */
  sendKey(SDLK_LEFT);
  sendKey(SDLK_LEFT);
  sendKey(SDLK_LEFT);
  registro_teste_info(&area, NULL, NULL, &nVis, NULL, NULL, NULL, 0);
  assert(area == 0 && nVis == 5);
  /* Enter list via DOWN, UP auto-pauses on previous line, DOWN resumes at bottom */
  sendKey(SDLK_DOWN);
  registro_teste_estado_foco(&zona, NULL, NULL, NULL);
  assert(zona == 2); /* RG_ZONA_LISTA */
  sendKey(SDLK_UP);
  registro_teste_info(NULL, &pausado, NULL, NULL, NULL, &foco, NULL, 0);
  assert(pausado == 1 && foco == 3);
  sendKey(SDLK_DOWN);
  sendKey(SDLK_DOWN);
  registro_teste_info(NULL, &pausado, NULL, NULL, NULL, NULL, NULL, 0);
  assert(pausado == 0);

  /* Navigate back up to filters and right to Actions */
  for (int i = 0; i < 6; i++) sendKey(SDLK_UP);
  registro_teste_estado_foco(&zona, NULL, NULL, NULL);
  assert(zona == 0);
  sendKey(SDLK_RIGHT); /* Player */
  sendKey(SDLK_RIGHT); /* Rede */
  sendKey(SDLK_RIGHT); /* Erros */
  sendKey(SDLK_RIGHT); /* -> RG_ZONA_ACOES (Pausar) */
  sendKey(SDLK_LEFT);  /* keep Tudo cleanly via left back */
  sendKey(SDLK_LEFT);
  sendKey(SDLK_LEFT);
  sendKey(SDLK_LEFT);
  registro_teste_info(&area, NULL, NULL, NULL, NULL, NULL, NULL, 0);
  assert(area == 0);
  sendKey(SDLK_RIGHT);
  sendKey(SDLK_RIGHT);
  sendKey(SDLK_RIGHT);
  sendKey(SDLK_RIGHT);
  registro_teste_estado_foco(&zona, &acao, NULL, NULL);
  assert(zona == 1 && acao == 0);

  /* S09 Enviar Folha: safe initial focus = 0 ("Agora nao") */
  sendKey(SDLK_RIGHT); /* acao = 1 (Enviar) */
  sendKey(SDLK_RETURN);
  assert(registro_enviar_folha_aberta() == 1 && registro_aberto() == 1);
  registro_teste_estado_foco(NULL, NULL, &ef, NULL);
  assert(ef == 0);
  sendKey(SDLK_RIGHT);
  registro_teste_estado_foco(NULL, NULL, &ef, NULL);
  assert(ef == 1);
  resetDrawSpies();
  registro_desenhar();
  registro_teste_z_ordem(&zP, &zQ, &zE);
  assert(zE > zP && zP > 0);
  assert(spyClockCount == 1); /* Zero duplicate clock behind S09 Folha */
  sendKey(SDLK_ESCAPE);
  assert(registro_enviar_folha_aberta() == 0 && registro_aberto() == 1);

  /* B2: S10 Baixar via QR Folha opens ABOVE log panel */
  sendKey(SDLK_RIGHT); /* acao = 2 (Baixar via QR) */
  registro_teste_estado_foco(NULL, &acao, NULL, NULL);
  assert(acao == 2);
  sendKey(SDLK_RETURN);
  assert(registro_qr_aberto() == 1 && registro_aberto() == 1);
  /* Swallow unrelated D-pad keys while S10 is modal */
  sendKey(SDLK_DOWN);
  sendKey(SDLK_LEFT);
  assert(registro_qr_aberto() == 1 && registro_aberto() == 1);
  resetDrawSpies();
  registro_desenhar();
  registro_teste_z_ordem(&zP, &zQ, &zE);
  assert(zP > 0 && zQ > zP);
  assert(spyPanelDrawSeq > 0 && spyQrDrawSeq > spyPanelDrawSeq);
  assert(strcmp(spyLastQrUrl, "https://nuvio.app/logs/f09-c3-unit") == 0);
  assert(spyClockCount == 1); /* Zero duplicate clock behind S10 Folha */
  sendKey(SDLK_RETURN); /* Concluido closes only S10 */
  assert(registro_qr_aberto() == 0 && registro_aberto() == 1);

  /* Also verify F10 opens S10 and ESCAPE closes only S10 */
  sendKey(SDLK_F10);
  assert(registro_qr_aberto() == 1 && registro_aberto() == 1);
  sendKey(SDLK_ESCAPE);
  assert(registro_qr_aberto() == 0 && registro_aberto() == 1);

  /* Close panel via ESCAPE */
  sendKey(SDLK_ESCAPE);
  assert(registro_aberto() == 0);

  /* S08 Read Error screen: toggle Tentar de novo <-> Fechar, B4 Linux, Esc/Close */
  registro_teste_sem_fonte(1);
  registro_abrir();
  assert(registro_aberto() == 1);
  registro_teste_info(NULL, NULL, &erroFoco, NULL, NULL, NULL, NULL, 0);
  assert(erroFoco == 0);
  resetDrawSpies();
  registro_desenhar();
  assert(spySawPlatformLinux == 1 && spySawPlatformLgWebos == 0);
  sendKey(SDLK_RIGHT);
  registro_teste_info(NULL, NULL, &erroFoco, NULL, NULL, NULL, NULL, 0);
  assert(erroFoco == 1);
  sendKey(SDLK_RETURN);
  assert(registro_aberto() == 0);
  registro_teste_sem_fonte(0);
  registro_teste_texto(SAMPLE_LOG);

  /* S11 First-time notice: draws over log panel without duplicate clock or red-button copy */
  stDadosAvisoLog[0] = 0;
  registro_aviso_primeira_vez();
  assert(registro_teste_aviso_ativo() == 1);
  resetDrawSpies();
  registro_desenhar();
  assert(spyPanelDrawSeq > 0);
  assert(spyClockCount == 1);
  assert(spySawRedButtonText == 0);
  sendKey(SDLK_RETURN);
  assert(registro_teste_aviso_ativo() == 0);
  assert(stDadosAvisoLog[0] == '1');

  /* S12 Legal notice: short and full */
  stDadosAvisoLegal[0] = 0;
  registro_aviso_legal();
  assert(registro_legal_aberto() == 1);
  resetDrawSpies();
  registro_desenhar();
  assert(spyClockCount == 1);
  sendKey(SDLK_RETURN);
  assert(registro_legal_aberto() == 0);

  registro_legal_abrir();
  assert(registro_legal_aberto() == 2);
  sendKey(SDLK_ESCAPE);
  assert(registro_legal_aberto() == 0);

  printf("S06-S12 + B2 Z-order + filters + D-pad navigation OK\n");
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  testB4PlatformLabels();
  testLogS06ToS12AndB2();
  SDL_Quit();
  printf("f09_c3_core: 0 FAIL\n");
  return 0;
}
