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
#include "idiomacod.h"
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
#include <unistd.h>

/* --- Stubs & draw spies for headless Fluxo 09 C3 core verification --------- */
int gfx_vidro_sem_aro = 0;

static int stVidro = 1;
static int stDiagQr = 1;
static int stRelogio = 0;
static int stLogado = 0;
static int stIdioma = 0;
static int stEnvEstado = 1;
static int stEnvMotivo = 0;
static char stEnvCodigo[32] = "";
static int stCloudEstado = LOGCLOUD_PARADO;
static char stCloudUrl[128] = "";
static int stCelEmbutido = 0;
static int stCelEstado = CEL_PARADO;
static char stCelUrl[128] = "";
static char stDadosAvisoLog[8] = "";
static char stDadosAvisoLegal[8] = "";
static char stDadosRegAberto[8] = "";

typedef struct {
  float x, y, w, h;
  PonteiroFn focar, ativar;
  int a, b;
} SpyAlvo;

static SpyAlvo spyAlvos[128];
static int spyNAlvos = 0;
static int spyCamadaCount = 0;
static int spyDrawSeq = 0;
static int spyPanelDrawSeq = 0;
static int spyQrDrawSeq = 0;
static int spyBlurSeq = 0;
static int spyBlurObtains = 0;
static int spyClockCount = 0;
static int spySawWarnColor = 0;
#ifdef __APPLE__
static const char hostPlatform[] = "macOS";
#else
static const char hostPlatform[] = "Linux";
#endif
static int spySawHostPlatform = 0;
static int spySawPlatformLgWebos = 0;
static int spySawRedButtonText = 0;
static int spyAvisosEnviarCount = 0;
static int spyCloudEnviarCount = 0;
static char spyLastQrUrl[256] = "";
static char spyTextBuf[16384] = "";
static size_t spyTextLen = 0;

static void resetDrawSpies(void) {
  spyNAlvos = 0;
  spyCamadaCount = 0;
  spyDrawSeq = 0;
  spyPanelDrawSeq = 0;
  spyQrDrawSeq = 0;
  spyBlurSeq = 0;
  spyBlurObtains = 0;
  spyClockCount = 0;
  spySawWarnColor = 0;
  spySawHostPlatform = 0;
  spySawPlatformLgWebos = 0;
  spySawRedButtonText = 0;
  spyLastQrUrl[0] = 0;
  spyTextBuf[0] = 0;
  spyTextLen = 0;
}

const char *i18n(const char *s) {
  if (!s) return "";
  if (stIdioma == IDIOMA_ES) {
    if (!strcmp(s, "Baixar via QR")) return "Descargar por QR";
    if (!strcmp(s, "Link na nuvem")) return "Enlace en la nube";
    if (!strcmp(s, "Ao fechar (máx. 30 min)")) return "Al cerrar (máx. 30 min)";
    if (!strcmp(s, "nativo")) return "nativo";
    if (!strcmp(s, "sem fim")) return "sin fin";
  }
  return s;
}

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
int ajustes_relogio_negrito(void) { return 0; }
int ajustes_foco_branco(void) { return 0; }
int gfx_piso_copiar(void) { return 0; }
unsigned gfx_piso_geracao(void) { return 0; }
void logexport_redact(const char *input, char *output, size_t size) { if (size) snprintf(output, size, "%s", input ? input : ""); }
GfxTransforma gfx_transforma_ler(void) { GfxTransforma t; memset(&t, 0, sizeof t); return t; }
void gfx_transforma_por(GfxTransforma t) { (void)t; }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) { (void)cx; (void)cy; (void)s; (void)dx; (void)dy; }
int ajustes_diagnostics_qr(void) { return stDiagQr; }
int ajustes_envio_auto(void) { return 0; }
int ajustes_idioma(void) { return stIdioma; }
int ajustes_relogio_ligado(void) { return stRelogio; }
unsigned ajustes_tinta_sobre_acento(void) { return NV_C_OSK_FOCUS_INK >> 8; }
void ajustes_ui_ilha(GfxRect r, float raioPx, int modal) { (void)r; (void)raioPx; (void)modal; }
float ajustes_ui_kicker(const char *s, float x, float y, float a) { (void)s; (void)y; (void)a; return x + 40.0f; }
int ajustes_vidro(void) { return stVidro; }
int ajustes_vidro_contorno(void) { return 1; }

void avisos_enviar_registro_atual(void) { spyAvisosEnviarCount++; }
int avisos_envio_info(AvisosEnvio *o) {
  if (o) {
    memset(o, 0, sizeof *o);
    o->disponivel = 1;
    o->estado = stEnvEstado;
    o->motivo = stEnvMotivo;
    snprintf(o->codigo, sizeof o->codigo, "%s", stEnvCodigo);
  }
  return stEnvEstado;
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

int logcloud_enviar(void) { spyCloudEnviarCount++; stCloudEstado = LOGCLOUD_ENVIANDO; return 1; }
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
  if (w > 0.0f && h > 0.0f && spyNAlvos < (int)(sizeof spyAlvos / sizeof *spyAlvos)) {
    spyAlvos[spyNAlvos++] = (SpyAlvo){ x, y, w, h, focar, ativar, a, b };
  }
}
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1,
                         PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (y < y0) { h -= y0 - y; y = y0; }
  if (y + h > y1) h = y1 - y;
  ponteiro_alvo(x, y, w, h, focar, ativar, a, b);
}
void ponteiro_camada(void) { spyNAlvos = 0; spyCamadaCount++; }

int layout_modo_mobile(void) { return 0; }
void menu_avatar_d21(float x, float y, float size, float a) { (void)x; (void)y; (void)size; (void)a; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)r; (void)g; (void)b; txt_desenhar_alpha(l, x, y, a); }
void gfx_transformar(float ox, float oy, float s, float dx, float dy) { (void)ox; (void)oy; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
float gfx_escala(void) { return 1.0f; }
void gfx_degrade(GfxRect r, float raio, int h, int n, const float *pos, const unsigned *cor) { (void)r; (void)raio; (void)h; (void)n; (void)pos; (void)cor; }
void gfx_sombra_caixa_sob(GfxRect r, float raio, float dx, float dy, float blur, unsigned cor, float a) { (void)r; (void)raio; (void)dx; (void)dy; (void)blur; (void)cor; (void)a; }
int ponteiro_ativo(void) { return 0; }
int ajustes_relogio_12h(void) { return 0; }
TxtFamilia txt_fonte_interface(void) { return (TxtFamilia)0; }
size_t txt_token_tam(const char *s) { return strlen(s); }
int txt_largura_familia(TxtEstilo e, const char *s, TxtFamilia f) { (void)f; return txt_largura(e, s); }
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
unsigned gfx_mat_foco_tinta(void) { return 0x0B0C0EFFu; }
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
GLuint gfx_modal_blur_obter(void) {
  spyBlurObtains++;
  spyBlurSeq = ++spyDrawSeq;
  return 1u;
}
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

static void recordText(const char *s) {
  size_t len;
  if (!s || !s[0]) return;
  len = strlen(s);
  if (spyTextLen + len + 2 < sizeof spyTextBuf) {
    memcpy(spyTextBuf + spyTextLen, s, len);
    spyTextLen += len;
    spyTextBuf[spyTextLen++] = '\n';
    spyTextBuf[spyTextLen] = 0;
  }
}

static void inspectText(const char *s, int r, int g, int b, int a) {
  (void)a;
  if (!s) return;
  recordText(s);
  if (!strcmp(s, "21:31")) spyClockCount++;
  if (strstr(s, hostPlatform)) spySawHostPlatform = 1;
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
  return (TxtLinha){ .tex = 1u, .w = n * 9, .h = 20 };
}

int txt_largura(TxtEstilo estilo, const char *s) {
  const char *t = i18n(s);
  (void)estilo;
  return t ? (int)strlen(t) * 9 : 0;
}
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)e; return makeTxt(i18n(s), r, g, b, a); }
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)e; return makeTxt(s, r, g, b, a); }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) { (void)e; (void)maxW; return makeTxt(i18n(s), r, g, b, a); }
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) { (void)e; (void)maxW; return makeTxt(s, r, g, b, a); }
void txt_desenhar(TxtLinha l, float x, float y) { (void)l; (void)x; (void)y; ++spyDrawSeq; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) { (void)l; (void)x; (void)y; (void)alpha; ++spyDrawSeq; }
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float alpha, float tracking) {
  const char *t = i18n(s);
  (void)e; (void)y; (void)alpha; (void)tracking;
  inspectText(t, r, g, b, 255);
  int w = t ? (int)strlen(t) * 9 : 0;
  return x >= 0.0f ? x + (float)w : (float)w;
}
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)e; (void)x; (void)y; (void)larg; (void)alpha;
  inspectText(i18n(s), r, g, b, 255);
  return leading * (float)(maxLinhas > 0 ? 1 : 0);
}
float txt_bloco_bruto(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)e; (void)x; (void)y; (void)larg; (void)alpha;
  inspectText(s, r, g, b, 255);
  return leading * (float)(maxLinhas > 0 ? 1 : 0);
}
float txt_bloco_corta_bruto(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  return txt_bloco_bruto(e, s, r, g, b, x, y, larg, leading, alpha, maxLinhas);
}

/* --- Helpers --------------------------------------------------------------- */
static void sendKey(SDL_Keycode sym) {
  SDL_Event kd = {0}, ku = {0};
  kd.type = SDL_KEYDOWN; kd.key.state = SDL_PRESSED; kd.key.keysym.sym = sym;
  ku.type = SDL_KEYUP;   ku.key.state = SDL_RELEASED; ku.key.keysym.sym = sym;
  assert(registro_evento(&kd) == 1);
  assert(registro_evento(&ku) == 1);
}

static void sendKeyRepeat(SDL_Keycode sym) {
  SDL_Event kd = {0};
  kd.type = SDL_KEYDOWN;
  kd.key.state = SDL_PRESSED;
  kd.key.repeat = 1;
  kd.key.keysym.sym = sym;
  assert(registro_evento(&kd) == 1);
}

/* Must run BEFORE any call to registro_arquivo() caches NUVIO_LOG. */
static void testP1_6ZeroByteFileNoLoop(void) {
  char path[] = "/tmp/nuvio-f09-empty-XXXXXX";
  int fd = mkstemp(path);
  assert(fd >= 0);
  close(fd);
  assert(setenv("NUVIO_LOG", path, 1) == 0);

  stDadosAvisoLog[0] = 0;
  registro_teste_texto(NULL);
  registro_teste_sem_fonte(0);
  registro_teste_resetar_carregar_cont();
  registro_teste_aviso(1);
  assert(registro_teste_aviso_ativo() == 1);

  for (int i = 0; i < 10; i++) {
    resetDrawSpies();
    registro_desenhar();
  }
  assert(registro_teste_carregar_cont() == 1);

  sendKey(SDLK_RETURN);
  assert(registro_teste_aviso_ativo() == 0);
  unlink(path);
  printf("P1-6 zero-byte file single-load OK\n");
}

static void testB4PlatformLabels(void) {
  char marca[64], os[64];

  /* On Linux and macOS desktop builds, empty/NULL platform never falls back to LG webOS */
  registro_plataforma_rotulo("", "", marca, sizeof marca, os, sizeof os);
  assert(strcmp(marca, hostPlatform) == 0);
  assert(strcmp(os, hostPlatform) == 0);
  assert(strstr(marca, "LG") == NULL && strstr(os, "webOS") == NULL);

  registro_plataforma_rotulo(NULL, NULL, marca, sizeof marca, os, sizeof os);
  assert(strcmp(marca, hostPlatform) == 0);
  assert(strcmp(os, hostPlatform) == 0);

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

  stDiagQr = 1;
  stLogado = 0;
  stRelogio = 0;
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

  /* Draw S06: check Warning color token ($pressure-warn), B4 desktop platform, single clock */
  resetDrawSpies();
  registro_desenhar();
  assert(spySawWarnColor == 1);
  assert(spySawHostPlatform == 1);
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
  assert(spyBlurObtains == 1 && spyBlurSeq > spyPanelDrawSeq); /* P1-1 single fresh blur after panel */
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
  assert(spyBlurObtains == 1 && spyBlurSeq > spyPanelDrawSeq);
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

  /* S08 Read Error screen: toggle Tentar de novo <-> Fechar, B4 desktop platform, Esc/Close */
  registro_teste_sem_fonte(1);
  registro_abrir();
  assert(registro_aberto() == 1);
  registro_teste_info(NULL, NULL, &erroFoco, NULL, NULL, NULL, NULL, 0);
  assert(erroFoco == 0);
  resetDrawSpies();
  registro_desenhar();
  assert(spySawHostPlatform == 1 && spySawPlatformLgWebos == 0);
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
  assert(spyBlurObtains == 1 && spyBlurSeq > spyPanelDrawSeq);
  assert(spySawRedButtonText == 0);
  sendKey(SDLK_RETURN);
  assert(registro_teste_aviso_ativo() == 0);
  assert(stDadosAvisoLog[0] == '1');

  /* S12 Legal notice: short (legal==1) including P1-5 clock test + full (legal==2) */
  stDadosAvisoLegal[0] = 0;
  registro_aviso_legal();
  assert(registro_legal_aberto() == 1);
  stLogado = 0; stRelogio = 0;
  resetDrawSpies();
  registro_desenhar();
  assert(spyClockCount == 1);
  stLogado = 1; stRelogio = 1;
  resetDrawSpies();
  registro_desenhar();
  assert(spyClockCount == 0); /* P1-5: no duplicate clock when ilha draws */
  stLogado = 1; stRelogio = 0;
  resetDrawSpies();
  registro_desenhar();
  assert(spyClockCount == 1);
  stLogado = 0; stRelogio = 0;
  sendKey(SDLK_RETURN);
  assert(registro_legal_aberto() == 0);

  registro_legal_abrir();
  assert(registro_legal_aberto() == 2);
  sendKey(SDLK_ESCAPE);
  assert(registro_legal_aberto() == 0);

  printf("S06-S12 + B2 Z-order + filters + D-pad navigation OK\n");
}

static void testP1AndP2Fixes(void) {
  static const char *ETAPA_LOG =
    "21:31:01.000 [etapa] begin arranque @0.10\n"
    "21:31:02.000 [etapa] ok arranque @1.20\n"
    "21:31:03.000 [player] Stream aberto\n"
    "21:31:04.000 [addons] Falha HTTP 502 ao consultar backup\n";

  int nErr = 0, nAv = 0, acao = -1, ef = -1;

  registro_teste_relogio("21:31", "H");
  registro_teste_texto(ETAPA_LOG);

  /* P1-2: S11 hover must NEVER close or persist aviso-log.txt; click MUST close */
  stDadosAvisoLog[0] = 0;
  registro_teste_aviso(1);
  assert(registro_teste_aviso_ativo() == 1);
  resetDrawSpies();
  registro_desenhar();
  assert(spyNAlvos == 1);
  assert(spyAlvos[0].focar == NULL);
  assert(spyAlvos[0].ativar != NULL);
  assert(registro_teste_aviso_ativo() == 1 && stDadosAvisoLog[0] == 0);
  spyAlvos[0].ativar(spyAlvos[0].a, spyAlvos[0].b);
  assert(registro_teste_aviso_ativo() == 0 && stDadosAvisoLog[0] == '1');
  printf("P1-2 S11 hover vs click OK\n");

  /* P1-3: diagnostics_qr == 0 hides/blocks Baixar via QR & prevents cloud upload */
  stDiagQr = 0;
  stCelEmbutido = 0; stCelEstado = CEL_PARADO; stCelUrl[0] = 0;
  stCloudEstado = LOGCLOUD_PARADO; stCloudUrl[0] = 0;
  spyCloudEnviarCount = 0;
  registro_teste_qr_url(NULL);
  registro_abrir();
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "Baixar via QR") == NULL);
  sendKey(SDLK_RIGHT); /* Enviar (acao = 1) */
  sendKey(SDLK_RIGHT); /* clamped at acao = 1 */
  registro_teste_estado_foco(NULL, &acao, NULL, NULL);
  assert(acao == 1);
  sendKey(SDLK_F10);
  assert(registro_qr_aberto() == 0 && spyCloudEnviarCount == 0);
  registro_teste_abrir_s10();
  assert(registro_qr_aberto() == 0 && spyCloudEnviarCount == 0);
  sendKey(SDLK_ESCAPE);
  assert(registro_aberto() == 0);

  /* P1-3 + P2-3: diagnostics_qr == 1 without LAN never auto-uploads without consent */
  stDiagQr = 1;
  registro_abrir();
  registro_teste_abrir_s10();
  assert(registro_qr_aberto() == 1 && spyCloudEnviarCount == 0);
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "Sem rede local.") != NULL);
  assert(strstr(spyTextBuf, "Link na nuvem") != NULL);
  assert(strstr(spyTextBuf, "Ao fechar (máx. 30 min)") != NULL);
  assert(strstr(spyTextBuf, "72 horas") == NULL);
  sendKey(SDLK_RIGHT); /* focus Link na nuvem */
  sendKey(SDLK_RETURN); /* explicit consent triggers cloud upload */
  assert(spyCloudEnviarCount == 1);
  sendKey(SDLK_ESCAPE); /* close S10 */
  sendKey(SDLK_ESCAPE); /* close panel */

  /* P2-3 + S10 LAN -> Cloud fail -> Cloud ready */
  stCelEmbutido = 1; stCelEstado = CEL_ESPERANDO;
  snprintf(stCelUrl, sizeof stCelUrl, "http://192.168.1.50:47801/tok");
  stCloudEstado = LOGCLOUD_PARADO; stCloudUrl[0] = 0;
  spyCloudEnviarCount = 0;
  registro_abrir();
  registro_teste_abrir_s10();
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "rede local") != NULL);
  assert(strstr(spyTextBuf, "Ao fechar (máx. 30 min)") != NULL);
  assert(strstr(spyTextBuf, "Link na nuvem") != NULL);
  assert(strstr(spyTextBuf, "72 horas") == NULL);
  assert(strcmp(spyLastQrUrl, stCelUrl) == 0);

  /* Switch LAN -> Cloud via explicit RIGHT + OK */
  sendKey(SDLK_RIGHT);
  sendKey(SDLK_RETURN);
  assert(spyCloudEnviarCount == 1);
  stCloudEstado = LOGCLOUD_FALHOU;
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "Link indisponível agora.") != NULL);
  assert(strstr(spyTextBuf, "Tentar de novo") != NULL);
  sendKey(SDLK_RIGHT);
  sendKey(SDLK_RETURN);
  assert(spyCloudEnviarCount == 2);
  stCloudEstado = LOGCLOUD_PRONTO;
  snprintf(stCloudUrl, sizeof stCloudUrl, "https://nuvio.app/logs/cloud-ok");
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "72 horas") != NULL);
  assert(strstr(spyTextBuf, "Em 72 horas · 21:31") != NULL);
  assert(strcmp(spyLastQrUrl, stCloudUrl) == 0);
  sendKey(SDLK_ESCAPE);
  sendKey(SDLK_ESCAPE);
  stCelEmbutido = 0; stCelUrl[0] = 0;
  printf("P1-3 + P2-3 S10 consent/LAN/cloud OK\n");

  /* P1-5: S12 (legal==2) & S06 logged-in clock suppression + P1-7 S12 pointer target */
  registro_legal_abrir();
  assert(registro_legal_aberto() == 2);
  stLogado = 1; stRelogio = 1;
  resetDrawSpies();
  registro_desenhar();
  assert(spyClockCount == 0);
  stLogado = 0; stRelogio = 0;
  resetDrawSpies();
  registro_desenhar();
  assert(spyClockCount == 1);
  assert(spyNAlvos == 1 && spyAlvos[0].focar == NULL && spyAlvos[0].ativar != NULL);
  /* P2-1 repeat on S12 */
  sendKeyRepeat(SDLK_RETURN);
  sendKeyRepeat(SDLK_ESCAPE);
  assert(registro_legal_aberto() == 2);
  spyAlvos[0].ativar(spyAlvos[0].a, spyAlvos[0].b);
  assert(registro_legal_aberto() == 0);

  stLogado = 1; stRelogio = 1;
  registro_abrir();
  resetDrawSpies();
  registro_desenhar();
  assert(spyClockCount == 0);
  stLogado = 0; stRelogio = 0;
  sendKey(SDLK_ESCAPE);
  printf("P1-5 single-clock logged-in & S12 pointer OK\n");

  /* P1-7: toolbar + S08 pointer targets */
  stDiagQr = 1;
  registro_abrir();
  resetDrawSpies();
  registro_desenhar();
  assert(spyNAlvos >= 8); /* 5 filter pills + 3 action buttons + rows */
  {
    int clicouQr = 0;
    for (int i = 0; i < spyNAlvos; i++) {
      if (spyAlvos[i].a == 2 && spyAlvos[i].ativar != NULL && spyAlvos[i].focar != NULL) {
        spyAlvos[i].ativar(spyAlvos[i].a, spyAlvos[i].b);
        clicouQr = 1;
        break;
      }
    }
    assert(clicouQr == 1 && registro_qr_aberto() == 1);
  }
  sendKey(SDLK_ESCAPE);
  sendKey(SDLK_ESCAPE);

  registro_teste_sem_fonte(1);
  registro_abrir();
  resetDrawSpies();
  registro_desenhar();
  assert(spyNAlvos == 2 && spyAlvos[1].ativar != NULL);
  spyAlvos[1].ativar(spyAlvos[1].a, spyAlvos[1].b); /* Fechar */
  assert(registro_aberto() == 0);
  registro_teste_sem_fonte(0);
  registro_teste_texto(ETAPA_LOG);
  printf("P1-7 toolbar + S08 pointer targets OK\n");

  /* P2-1: key repeat on S11/S09/S10/panel and stray keys on S11 */
  registro_teste_aviso(1);
  sendKey(SDLK_DOWN);
  sendKey(SDLK_LEFT);
  sendKeyRepeat(SDLK_RETURN);
  assert(registro_teste_aviso_ativo() == 1);
  sendKey(SDLK_RETURN);
  assert(registro_teste_aviso_ativo() == 0);

  registro_abrir();
  sendKeyRepeat(SDLK_F10);
  assert(registro_qr_aberto() == 0);
  registro_teste_abrir_s10();
  sendKeyRepeat(SDLK_ESCAPE);
  assert(registro_qr_aberto() == 1);
  sendKey(SDLK_ESCAPE);
  assert(registro_qr_aberto() == 0 && registro_aberto() == 1);
  sendKeyRepeat(SDLK_ESCAPE);
  assert(registro_aberto() == 1);
  sendKey(SDLK_ESCAPE);
  assert(registro_aberto() == 0);
  printf("P2-1 repeat & S11 key guards OK\n");

  /* P2-4 & P2-5: capitalized "Falha" -> nErros==1, and montaEtapas() cached across 60 Hz redraws */
  registro_teste_resetar_etapas_builds();
  registro_abrir();
  registro_teste_n_erros_avisos(&nErr, &nAv);
  assert(nErr == 1 && nAv == 0);
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "Erro") != NULL);

  for (int i = 0; i < 5; i++) {
    resetDrawSpies();
    registro_desenhar();
  }
  assert(registro_teste_etapas_builds() == 1);

  /* Navigate to Sistema (area == 4) to render etapas timeline with cache intact */
  sendKey(SDLK_LEFT); /* filtros (area=0) */
  for (int i = 0; i < 4; i++) sendKey(SDLK_RIGHT); /* Sistema */
  for (int i = 0; i < 3; i++) {
    resetDrawSpies();
    registro_desenhar();
  }
  assert(registro_teste_etapas_builds() == 1);

  /* Non-PT locale (IDIOMA_ES): invalidates cache once + renders ES strings */
  stIdioma = IDIOMA_ES;
  resetDrawSpies();
  registro_desenhar();
  assert(registro_teste_etapas_builds() == 2);
  assert(strstr(spyTextBuf, "Descargar por QR") != NULL);
  resetDrawSpies();
  registro_desenhar();
  assert(registro_teste_etapas_builds() == 2);
  stIdioma = 0;
  printf("P2-4 + P2-5 + non-PT locale OK\n");

  /* S09 phase 1: sending -> sent with code -> offline -> retryable error -> Fechar */
  spyAvisosEnviarCount = 0;
  stEnvEstado = 1; stEnvMotivo = 0; stEnvCodigo[0] = 0;
  registro_teste_abrir_s09();
  sendKey(SDLK_RIGHT); /* focus Enviar registro */
  sendKey(SDLK_RETURN);
  assert(registro_enviar_folha_aberta() == 1 && spyAvisosEnviarCount == 1);
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "Enviando o registro") != NULL);
  assert(spyNAlvos == 1);

  stEnvEstado = 2; snprintf(stEnvCodigo, sizeof stEnvCodigo, "AB12CD");
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "AB12CD") != NULL);
  assert(spyNAlvos == 1);

  stEnvEstado = 3; stEnvMotivo = AVISOS_ENVIO_OFFLINE; stEnvCodigo[0] = 0;
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "Sem conexão") != NULL || strstr(spyTextBuf, "sem conexão") != NULL);
  assert(spyNAlvos == 1);

  stEnvMotivo = AVISOS_ENVIO_SERVIDOR;
  resetDrawSpies();
  registro_desenhar();
  assert(strstr(spyTextBuf, "Tentar de novo") != NULL);
  assert(spyNAlvos == 2);
  registro_teste_estado_foco(NULL, NULL, &ef, NULL);
  assert(ef == 0);
  sendKey(SDLK_RETURN); /* retries upload */
  assert(spyAvisosEnviarCount == 2 && registro_enviar_folha_aberta() == 1);
  sendKey(SDLK_RIGHT); /* focus Fechar */
  sendKey(SDLK_RETURN); /* closes S09 */
  assert(registro_enviar_folha_aberta() == 0);
  sendKey(SDLK_ESCAPE); /* closes panel */
  assert(registro_aberto() == 0);
  printf("S09 phase 1 (sending/sent/offline/retry) OK\n");
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  testP1_6ZeroByteFileNoLoop();
  testB4PlatformLabels();
  testLogS06ToS12AndB2();
  testP1AndP2Fixes();
  SDL_Quit();
  printf("f09_c3_core: 0 FAIL\n");
  return 0;
}

// Escala da tela (gfx.c): neste teste a interface fica em 100%.
float gfx_escala_txt(void) { return 1.0f; }
