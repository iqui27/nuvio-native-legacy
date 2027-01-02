/* End-to-end integration tests for the complete AIOStreams TV Hub (HUB-1..4 + MV-01..10 + .wgt).
 * Compiles against the real src/aiostreamsui.c (including edit, hub2, hub3, hub4, mov, regras)
 * with -Wall -Wextra -Werror -Wno-unused-parameter under S0 and S1 (ASan+UBSan). */
#include <errno.h>
#include <pthread.h>
static int mockFailPthreadCreate = 0;
static int mockPthreadCreate(pthread_t *thread, const pthread_attr_t *attr,
                             void *(*start_routine)(void *), void *arg) {
  if (mockFailPthreadCreate) return EAGAIN;
  return pthread_create(thread, attr, start_routine, arg);
}
#define AIOUI_PTHREAD_CREATE mockPthreadCreate
#include "../src/aiostreamsui.c"
/* As cenas tem unidade propria (aiohub_pecas.c); aqui so importa que sejam pedidas. */
#include "aiohub_pecas.h"
static int cenaTipo;
static GfxRect cenaRect;
void hubpeca_desenhar(const HubPeca *p, GfxRect r, float a) { cenaRect = r; (void)a; cenaTipo = p->tipo; }
void hubpeca_assistente(const HubPeca *v, const HubPeca *p, GfxRect r, float t, float tl, float tp, int red, float a) { (void)v; (void)p; (void)r; (void)t; (void)tl; (void)tp; (void)red; (void)a; }
int hubpeca_fala(const char *s) { return s && (!strncmp(s, "pt", 2) || !strncmp(s, "en", 2) || !strncmp(s, "es", 2)); }
void ajustes_ui_fundo(void) {}
int hubpeca_base_usar(unsigned k) { (void)k; return 0; }
void hubpeca_base_guardar(unsigned k) { (void)k; }
void ajustes_acento_luz(float *r, float *g, float *b) { *r = *g = *b = 0; }
int ajustes_fundo_acento(void) { return 0; }
int ajustes_vidro_fosco(void) { return 1; }
void hubpeca_liberar(void) { cenaTipo = 0; }
void gfx_degrade(GfxRect r, float raioPx, int h, int n, const float *pos, const unsigned *cor) { (void)r; (void)raioPx; (void)h; (void)n; (void)pos; (void)cor; }
int gfx_foco_dentro(GfxRect r) { (void)r; return 0; }
#include <assert.h>
#include <stdio.h>
#include <string.h>
int ajustes_player_foco, gfx_foco_sem_sombra;
int ajustes_foco_estilo(void) { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
void gfx_foco_area_limpar(void) { }
void gfx_foco_pintar(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; (void)f; (void)a; }


static int keyboardResult, keyboardMasked, keyboardType, p2p, activeProfile = 1;
static int mockReducedMotion = 0;
static char lastKeyboardTitle[128], lastKeyboardInitial[256];
static const char *keyboardText = "";
static int mockPhoneAvailable = 1, mockPhoneOpened, mockPhoneServer, mockQrDraws;
static char mockPhoneBuf[512];
static char capturedText[65536];
static char mockServerRaw[24576], mockCookie[256];
static int mockPuts;
static int mockPutFalha = 0, mockPutSegura = 0;
/* Como o servidor: Authorization vence o cookie. 1 recusa a senha; 2 recusa a sessão; 3 = 403 passageiro; 4 recusa as duas. */
static int mockCredencial = 0, mockCredPuts = 0;
static int mockPutConflict = 0, mockHealth429 = 0, mockHealthRetryAfter = 30;
static int reqTotal, reqStatus, reqHealth, reqCommunity, reqPut, reqGetUser;
static AddonRemoto mockAddons[4];
static char mockAioUuid[4][64], mockAioSenha[4][64];
static int mockAddonsN;
static AddonAioRequest mockHist[4];
static int mockHistN;
static Stream traceStream;

/* Mock aiopair state */
static int mockPairState = AIOPAIR_OFF;
static int mockPairStartOk = 1;
static int mockPairStartCalls = 0;
static int mockPairCloseCalls = 0;
static uint32_t mockPairGen = 0;
static int mockPairRemaining = 240;
static char mockPairUrl[256] = "";
static char mockPairTakeAuth[256] = "";
static char mockPairTakeOrigin[256] = "";
static int mockPairTakeReady = 0;

int fontefalha_filtro_ativo(void) { return 0; }
void fontefalha_filtro(FonteFiltroConfig *saida) { if (saida) memset(saida, 0, sizeof *saida); }
int ajustes_tamanho_max_gb(void) { return 0; }
int gfx_vidro_sem_aro = 0;
int gfx_vidro_camada = 0;
GLuint gfx_modal_blur_obter(void) { return 0; }
void gfx_vidro_cobrir(void) {}
GLuint gfx_vidro_fonte_fixa(GLuint tex) { return tex; }

int aiopair_start(const char *s) {
  (void)s;
  mockPairStartCalls++;
  if (!mockPairStartOk) { mockPairState = AIOPAIR_UNAVAILABLE; return 0; }
  mockPairGen++;
  mockPairState = AIOPAIR_WAITING;
  snprintf(mockPairUrl, sizeof mockPairUrl, "https://pair.example.invalid/s/SECRET_" "PAIR_TOKEN_%u", mockPairGen);
  return 1;
}
int aiopair_start_escopo(const char *s, const char *b) { (void)b; return aiopair_start(s); }
void aiopair_close(void) { mockPairCloseCalls++; mockPairState = AIOPAIR_OFF; mockPairTakeReady = 0; }
int aiopair_state(char *s, size_t n) {
  if (s && n) snprintf(s, n, "%s", mockPairUrl);
  return mockPairState;
}
int aiopair_expected_origin(char *o, size_t n) {
  snprintf(o, n, "%s", host[0] ? host : "aio.example.invalid");
  return o[0] != 0;
}
int aiopair_take(char *a, size_t n, char *o, size_t no) {
  if (!mockPairTakeReady) return 0;
  snprintf(a, n, "%s", mockPairTakeAuth);
  snprintf(o, no, "%s", mockPairTakeOrigin);
  mockPairTakeReady = 0;
  return 1;
}
uint32_t aiopair_generation(void) { return mockPairGen; }
int aiopair_remaining_s(uint32_t agora) { (void)agora; return mockPairRemaining; }

void ajustes_acento(float *r, float *g, float *b) { *r = 0.85f; *g = 0.16f; *b = 0.38f; }
float ajustes_acento_tinta(float *r, float *g, float *b) { ajustes_acento(r, g, b); return 0.071f; }
void plrui_material(GfxRect r, float radius, int modal, float a) { (void)r; (void)radius; (void)modal; (void)a; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0}; }
void gfx_recorte_voltar(GfxRecorteAnt r) { (void)r; }
float gfx_opacidade_grupo = 1.0f;
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
void gfx_escala_sair(float s) { (void)s; }
int ajustes_vidro(void) { return 0; }
float gfx_vidro_opacidade(void) { return 1.0f; }
GLuint tex_obter(const char *p) { (void)p; return 1; }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float a, float b, float c, float d, float e, float f, float g, float h) {
  (void)r; (void)t; (void)m; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h;
}
void gfx_sombra_sob(GfxRect r, float a, float b, float c, float d, float e, float f, float g, GfxRect s, float h, float i) {
  (void)r; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)s; (void)h; (void)i;
}
void gfx_vidro(GfxRect r, float a, int b, float c, float d, float e) { (void)r; (void)a; (void)b; (void)c; (void)d; (void)e; }
void gfx_luz_canto(GfxRect r, float a, float b, float c, float d, float e, float f, float g, float h) {
  (void)r; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h;
}
void gfx_cor(GfxRect r, float a, float b, float c, float d, float e) { (void)r; (void)a; (void)b; (void)c; (void)d; (void)e; }
void gfx_icone(GfxRect r, const char *s, float a, float b, float c, float d) { (void)r; (void)s; (void)a; (void)b; (void)c; (void)d; }
void plrui_linha_foco(GfxRect r, float radius, float alpha) { (void)r; (void)radius; (void)alpha; }

static void __attribute__((unused)) nntpCredUri(char *out, size_t n, const char *user, const char *pass, const char *authority) {
  size_t used = (size_t)snprintf(out, n, "nntps://");
  used += (size_t)snprintf(out + used, n - used, "%s", user);
  used += (size_t)snprintf(out + used, n - used, ":");
  used += (size_t)snprintf(out + used, n - used, "%s", pass);
  used += (size_t)snprintf(out + used, n - used, "@");
  (void)snprintf(out + used, n - used, "%s", authority);
}

static void captureText(const char *s) {
  if (!s || !*s) return;
  size_t cur = strlen(capturedText), sl = strlen(s);
  if (cur + sl + 2 < sizeof capturedText) {
    if (cur) capturedText[cur++] = '\n';
    memcpy(capturedText + cur, s, sl);
    capturedText[cur + sl] = 0;
  }
}

TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  (void)e; (void)r; (void)g; (void)b; (void)a; (void)w;
  captureText(s);
  return (TxtLinha){0};
}
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
TxtEstilo txt_papel(int corpo, int peso) { (void)peso; return corpo >= 28 ? TXT_ILHA_TITULO : TXT_ILHA_SUB; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)r; (void)g; (void)b; (void)a;
  captureText(s);
  return (TxtLinha){0};
}
static int mockGlyphWidth, mockHostWidth;
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  (void)e; (void)r; (void)g; (void)b; (void)a; (void)w;
  captureText(s);
  if (mockGlyphWidth && s) {
    int width = (int)fminf(w, (float)(strlen(s) * mockGlyphWidth));
    /* The instance name also appears in the smaller account card. */
    if (e == hubPapel(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT) && !strcmp(s, host)) mockHostWidth = width;
    return (TxtLinha){.w = width};
  }
  return (TxtLinha){0};
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) { (void)l; (void)x; (void)y; (void)alpha; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float alpha) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)alpha; }
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n, float x, float yc, int alinhaDir, float a) {
  (void)x; (void)yc; (void)alinhaDir; (void)a;
  for (int i = 0; i < n; i++) {
    if (teclas) captureText(teclas[i]);
    if (rotulos) captureText(rotulos[i]);
  }
  return 0.0f;
}
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a) {
  (void)cx; (void)cy; (void)d; (void)cinza; (void)agora; (void)a;
}
void gfx_textura(GfxRect r, GLuint t) { (void)r; (void)t; }
GLuint tex_obter_hero(const char *p) { (void)p; return 0; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
void txt_desenhar(TxtLinha l, float x, float y) { (void)l; (void)x; (void)y; }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float leading, float alpha, int lines) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)alpha; (void)lines;
  captureText(s);
  return leading;
}
float botao_largura(const char *s, const char *icon, int primary) { (void)s; (void)icon; (void)primary; return 200.0f; }
void botao_pilula(GfxRect r, const char *s, const char *icon, float f, int primary, int align, float alpha) {
  (void)r; (void)icon; (void)f; (void)primary; (void)align; (void)alpha;
  captureText(s);
}
#undef ponteiro_alvo
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int i, int b) {
  (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)i; (void)b;
}
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  (void)x; (void)y; (void)r; (void)g; (void)b; (void)a;
  captureText(s);
  return 20.0f;
}
int stream_n(void) { return 0; }
int stream_lista_do_alvo(const char *id) { (void)id; return 0; }
const Stream *stream_item(int i) { (void)i; return &traceStream; }
void stream_inspecao_ordem(int *r, int n) { (void)r; (void)n; }
static int mockLinkAberto; static char mockLinkDestino[1024];
int celular_abrir_link(const char *t, const char *d) {
  (void)t; mockLinkAberto++;
  snprintf(mockLinkDestino, sizeof mockLinkDestino, "%s", d);
  return 1;
}
int addons_aio_history(int i, const char *type, AddonAioRequest *out, int max) {
  (void)i; (void)type;
  int n = mockHistN < max ? mockHistN : max;
  for (int k = 0; k < n; k++) out[k] = mockHist[k];
  return n;
}
int addons_exportar(AddonRemoto *v, int n) {
  int k = mockAddonsN < n ? mockAddonsN : n;
  for (int i = 0; i < k; i++) v[i] = mockAddons[i];
  return k;
}
int perfis_ativo_addons(void) { return activeProfile; }
const char *perfis_dono(void) { return "hub-user"; }
int sync_guardar_addon_instalado(int indice) { (void)indice; return 1; }
unsigned addons_versao(void) { return 1u; }
const char *addons_nome(int i) { return (i >= 0 && i < mockAddonsN) ? mockAddons[i].nome : ""; }
const char *addons_id_manifesto(int i) { (void)i; return ""; }
const char *addons_base(int i) { return (i >= 0 && i < mockAddonsN) ? mockAddons[i].url : ""; }
const char *sessao_usuario(void) { return "hub-user"; }
int sessao_logada(void) { return 0; }
int addons_perfil_da_lista(void) { return 0; }
int addons_ativo(int i) { (void)i; return 1; }
int sessao_identidade_local_copiar(char *user, size_t nu, char *dst, size_t n) {
  (void)user; (void)nu; (void)dst; (void)n; return 0;
}
void sessao_token_recusado(const char *tok) { (void)tok; }
int nuvem_pronta(void) { return 0; }
char *nuvem_post(const char *c, const char *b, const char *t, int *s) { (void)c; (void)b; (void)t; (void)s; return NULL; }
void teclado_contexto(const char *kicker) { (void)kicker; }
void teclado_abrir_com(const char *t, const char *d, int m, const char *a, const char *i) {
  (void)d; (void)m; (void)a;
  snprintf(lastKeyboardTitle, sizeof lastKeyboardTitle, "%s", t ? t : "");
  snprintf(lastKeyboardInitial, sizeof lastKeyboardInitial, "%s", i ? i : "");
}
void teclado_mascarar(int v) { keyboardMasked = v; }
void teclado_tipo(int tipo) { keyboardType = tipo; }
void teclado_desenhar(Uint32 agora) { (void)agora; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 10 : 0; }
const char *i18n(const char *s) { return s ? s : ""; }
const char *i18n_codigo(void) { return "pt-BR"; }
int perfis_ativo(void) { return activeProfile; }
int addons_n(void) { return mockAddonsN; }
const AddonRemoto *addons_item(int i) { return (i >= 0 && i < mockAddonsN) ? &mockAddons[i] : NULL; }
const char *addons_url(int i) { return (i >= 0 && i < mockAddonsN) ? mockAddons[i].url : ""; }
int addons_adicionar(const char *n, const char *u) {
  if (mockAddonsN >= 4) return 0;
  AddonRemoto *a = &mockAddons[mockAddonsN++];
  memset(a, 0, sizeof *a);
  snprintf(a->nome, sizeof a->nome, "%s", n ? n : "");
  snprintf(a->url, sizeof a->url, "%s", u ? u : "");
  a->ativo = 1;
  return 1;
}
int addons_atualizar_url(int i, const char *u) {
  if (i < 0 || i >= mockAddonsN) return 0;
  snprintf(mockAddons[i].url, sizeof mockAddons[i].url, "%s", u ? u : "");
  return 1;
}
int addons_ativar(int i, int v) { if (i < 0 || i >= mockAddonsN) return 0; mockAddons[i].ativo = v; return 1; }
void addons_remover(int i) {
  if (i < 0 || i >= mockAddonsN) return;
  for (int k = i; k + 1 < mockAddonsN; k++) mockAddons[k] = mockAddons[k + 1];
  mockAddonsN--;
}
int addons_aio_historico(int i, AddonAioRequest *dst, int cap) {
  (void)i;
  int n = mockHistN < cap ? mockHistN : cap;
  for (int k = 0; k < n; k++) dst[k] = mockHist[k];
  return n;
}
int addons_ultimo_aio(int i, AddonAioRequest *dst) {
  (void)i;
  if (!mockHistN) return 0;
  *dst = mockHist[0];
  return 1;
}
void addons_definir_aio_credenciais(int i, const char *u, const char *p) {
  if (i < 0 || i >= mockAddonsN) return;
  snprintf(mockAioUuid[i], sizeof mockAioUuid[i], "%s", u ? u : "");
  snprintf(mockAioSenha[i], sizeof mockAioSenha[i], "%s", p ? p : "");
}
int addons_aio_credenciais(int i, char *u, size_t nu, char *p, size_t np) {
  if (i < 0 || i >= mockAddonsN) return 0;
  if (u && nu) snprintf(u, nu, "%s", mockAioUuid[i]);
  if (p && np) snprintf(p, np, "%s", mockAioSenha[i]);
  return mockAioUuid[i][0] && mockAioSenha[i][0];
}
int addons_definir_manifesto(int i, const char *n, const char *d, const char *u, const char *t) {
  (void)i; (void)n; (void)d; (void)u; (void)t; return 1;
}
void teclado_abrir(const char *t, const char *h, int m) {
  snprintf(lastKeyboardTitle, sizeof lastKeyboardTitle, "%s", t ? t : "");
  (void)h; (void)m;
  keyboardMasked = 0;
  keyboardType = 0;
  lastKeyboardInitial[0] = 0;
}
void teclado_abrir_tipo(const char *t, const char *h, int m, int tp) {
  snprintf(lastKeyboardTitle, sizeof lastKeyboardTitle, "%s", t ? t : "");
  (void)h; (void)m;
  keyboardMasked = 0;
  keyboardType = tp;
  lastKeyboardInitial[0] = 0;
}
void teclado_valor(const char *s) { snprintf(lastKeyboardInitial, sizeof lastKeyboardInitial, "%s", s ? s : ""); }
void teclado_permitir_vazio(int liga) { (void)liga; }
void teclado_segredo(int liga) { keyboardMasked = liga ? 1 : 0; }
int teclado_aberto(void) { return 0; }
void teclado_evento(const SDL_Event *e) { (void)e; }
void teclado_atualizar(float d, Uint32 a) { (void)d; (void)a; }
int teclado_resultado(void) { int r = keyboardResult; keyboardResult = 0; return r; }
const char *teclado_texto(void) { return keyboardText; }
void teclado_esquecer(void) { keyboardText = ""; }
int celular_disponivel(void) { return mockPhoneAvailable; }
int celular_abrir(const char *t) { (void)t; mockPhoneServer = mockPhoneAvailable; return mockPhoneServer; }
void celular_fechar(void) { mockPhoneServer = 0; }
int celular_estado(void) { return mockPhoneServer ? CEL_ESPERANDO : CEL_PARADO; }
int celular_pegar(char *d, size_t n) {
  if (!mockPhoneBuf[0]) return 0;
  snprintf(d, n, "%s", mockPhoneBuf);
  mockPhoneBuf[0] = 0;
  return 1;
}
const char *celular_url(void) { return mockPhoneAvailable ? "http://192.168.1.99:47802/PHONE_" "SECRET" : ""; }
float celb_qr_lado(void) { return 64.0f; }
void celb_qr_desenhar(const char *u, float x, float y, float a) { (void)x; (void)y; (void)a; if (u && *u) mockQrDraws++; }
int celb_abrir_embutido(int d, const char *t) { (void)d; mockPhoneOpened = mockPhoneAvailable; return celular_abrir(t); }
int celb_embutido(int d) { (void)d; return mockPhoneOpened; }
void celb_desenhar_em(int d, GfxRect r, float a) { (void)d; (void)r; (void)a; if (mockPhoneOpened) mockQrDraws++; }
int celb_pegar(int d, char *dst, size_t n) {
  (void)d;
  if (!mockPhoneOpened) return 0;
  int ok = celular_pegar(dst, n);
  if (ok) { mockPhoneOpened = 0; mockPhoneServer = 0; }
  return ok;
}
void celb_fechar_dono(int d) { (void)d; mockPhoneOpened = 0; mockPhoneServer = 0; }
void gfx_transformar(float ox, float oy, float s, float dx, float dy) { (void)ox; (void)oy; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
float gfx_px_por_unidade(void) { return 1.0f; }
int gfx_snap_ativo(void) { return 0; }
int gfx_mini_ativo(void) { return 0; }
int gfx_mini_alvo(GfxMini *m, int w, int h) { (void)m; (void)w; (void)h; return 0; }
void gfx_mini_comecar(GfxMini *m, float x0, float y0, float esc) { (void)m; (void)x0; (void)y0; (void)esc; }
void gfx_mini_terminar(void) {}
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raioPx, float a) { (void)m; (void)r; (void)raioPx; (void)a; }
void gfx_mini_liberar(GfxMini *m) { (void)m; }
int layout_modo_mobile(void) { return 0; }
void menu_avatar_d21(float x, float y, float size, float alpha) { (void)x; (void)y; (void)size; (void)alpha; }
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; }
void gfx_sem_girar(void) {}
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_p2p_ligado(void) { return p2p; }
int ajustes_animacoes_reduzidas_usuario(void) { return mockReducedMotion; }
void ajustes_definir_p2p_ligado(int v) { p2p = v; }
static int mockLeveOrigem[2], mockLeveGravou[2], mockLeveRecusa;
static char mockLeveChave[2][200];
int debrid_origem(const char *s) { return mockLeveOrigem[!strcmp(s, "torbox")]; }
int ajustes_debrid_celular(const char *s, const char *k) {
  int i = !strcmp(s, "torbox");
  if (mockLeveRecusa) return 0;
  mockLeveGravou[i]++; mockLeveOrigem[i] = 2;
  snprintf(mockLeveChave[i], sizeof mockLeveChave[i], "%s", k);
  return 1;
}
int fil_n(void) { return 0; }
int fil_linha_oculta(int i) { (void)i; return 0; }
const char *fil_chave(int i) { (void)i; return ""; }
void fil_alternar(int i) { (void)i; }
int fil_mover(int i, int d) { (void)i; (void)d; return 0; }
const char *ling_nome(const char *c) { return c ? c : ""; }
const char *ling_legenda(void) { return "pt"; }
const char *ling_legenda2(void) { return "en"; }
void ling_local_legenda(const char *v) { (void)v; }
void ling_local_legenda2(const char *v) { (void)v; }
void desc_remontar_fileiras(void) {}
void desc_repetir(void) {}
void desc_buscar(const char *termo) { (void)termo; }
int desc_busca_n_alvos(void) { return 0; }
int desc_busca_alvo_n(int a, const char *termo) { (void)a; (void)termo; return 0; }
int desc_busca_alvo_item(int a, int i, CatItem *dst) { (void)a; (void)i; (void)dst; return 0; }
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }

int rede_aio_sessao_definir(const char *e, const char *u, const char *v, int m) {
  (void)e; (void)u;
  if (m == 0 || !v || !*v) { mockCookie[0] = 0; return 1; }
  snprintf(mockCookie, sizeof mockCookie, "%s", v);
  return 1;
}
int rede_aio_sessao_cabecalho(const char *e, const char *u, char *dst, size_t n) {
  (void)e; (void)u;
  if (!mockCookie[0]) return 0;
  snprintf(dst, n, "Cookie: aiostreams.config-session=%s", mockCookie);
  return 1;
}
void rede_aio_sessao_limpar(const char *e) { (void)e; mockCookie[0] = 0; }

static int mockRecusa(const RedePedido *p) {
  if (mockCredencial >= 3) return mockCredencial == 3 ? 403 : 401;
  int escopo = 0;
  for (const char *const *h = (const char *const *)p->cabecalhos; h && *h; h++) {
    if (!strncmp(*h, "Authorization:", 14)) return mockCredencial == 1 ? 401 : 0;
    if (!strncmp(*h, "X-Nuvio-Aio-Scope:", 18)) escopo = 1;
  }
  return escopo && mockCookie[0] && mockCredencial == 1 ? 0 : 400;
}
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  reqTotal++;
  memset(r, 0, sizeof *r);
  r->status = 200;
  r->erro = REDE_OK;
  if (strstr(p->url, "manifest.json")) {
    r->corpo = strdup(
      "{\"id\":\"aiostreams.hub\",\"name\":\"AIOStreams Hub\",\"version\":\"2.4.0\","
      "\"resources\":[\"stream\",\"catalog\",\"meta\",\"subtitles\"],"
      "\"catalogs\":[{\"id\":\"cinemeta.movies\",\"name\":\"Filmes\",\"type\":\"movie\"}]}");
  } else if (strstr(p->url, "/api/v1/status")) {
    reqStatus++;
    r->corpo = strdup(
      "{\"success\":true,\"data\":{\"version\":\"2.4.0\",\"channel\":\"stable\","
      "\"settings\":{\"searchApiDisabled\":false,\"allowP2P\":true,"
      "\"proxy\":{\"enabled\":true,\"forced\":false,\"id\":\"mediaflow\"}},"
      "\"limits\":{\"maxAddons\":25,\"maxSize\":10485760},"
      "\"services\":["
      "{\"id\":\"realdebrid\",\"name\":\"Real-Debrid\",\"credentials\":[{\"id\":\"apiKey\",\"name\":\"API Key\",\"type\":\"password\",\"secret\":true}]},"
      "{\"id\":\"stremio_nntp\",\"name\":\"Stremio NNTP\",\"credentials\":[{\"id\":\"servers\",\"name\":\"NNTP Servers\",\"type\":\"string\"}]}"
      "],"
      "\"presets\":["
      "{\"type\":\"torrentio\",\"name\":\"Torrentio\",\"category\":\"Streams\",\"description\":\"Debrid scraper\","
      "\"supportedResources\":[\"stream\",\"catalog\"],\"supportedTypes\":[\"movie\",\"series\"],"
      "\"options\":["
      "{\"id\":\"region\",\"name\":\"Região\",\"type\":\"select\",\"options\":["
      "{\"value\":\"r0\",\"label\":\"R0\"},{\"value\":\"r1\",\"label\":\"R1\"},{\"value\":\"r2\",\"label\":\"R2\"},"
      "{\"value\":\"r3\",\"label\":\"R3\"},{\"value\":\"r4\",\"label\":\"R4\"},{\"value\":\"r5\",\"label\":\"R5\"},"
      "{\"value\":\"r6\",\"label\":\"R6\"},{\"value\":\"r7\",\"label\":\"R7\"},{\"value\":\"r8\",\"label\":\"R8\"},"
      "{\"value\":\"r9\",\"label\":\"R9\"},{\"value\":\"r10\",\"label\":\"R10\"},{\"value\":\"r11\",\"label\":\"R11\"}]},"
      "{\"id\":\"langs\",\"name\":\"Idiomas\",\"type\":\"multi-select\",\"required\":true,\"constraints\":{\"min\":1,\"max\":2},\"options\":["
      "{\"value\":\"pt\",\"label\":\"Português\"},{\"value\":\"en\",\"label\":\"Inglês\"},{\"value\":\"es\",\"label\":\"Espanhol\"}]}"
      "]},"
      "{\"type\":\"comet\",\"name\":\"Comet\",\"category\":\"Streams\",\"description\":\"Fast cached scraper\","
      "\"supportedResources\":[\"stream\",\"meta\",\"catalog\"]},"
      "{\"type\":\"opensubs\",\"name\":\"OpenSubtitles\",\"category\":\"Subtitles\",\"description\":\"Subtitles\","
      "\"supportedResources\":[\"subtitles\"]},"
      "{\"type\":\"legacy-unknown\",\"name\":\"Legacy Addon\",\"category\":\"Metadata\",\"description\":\"No declared support\"},"
      "{\"type\":\"broken-addon\",\"name\":\"Broken Addon\",\"category\":\"Streams\",\"description\":\"Disabled on instance\","
      "\"disabled\":{\"disabled\":true,\"reason\":\"Desabilitado pelo dono\"}}"
      "]}}");
  } else if (strstr(p->url, "/api/v1/user/session")) {
    r->cabecalhos = strdup("Set-Cookie: aiostreams.config-session=hubsess; HttpOnly\r\n");
    r->corpo = strdup("{\"success\":true}");
  } else if (strstr(p->url, "/api/v1/user/health-checks/test") || strstr(p->url, "/api/v1/health-checks/test")) {
    reqHealth++;
    if (mockHealth429) {
      r->status = 429;
      char hdr[64];
      snprintf(hdr, sizeof hdr, "Retry-After: %d\r\n", mockHealthRetryAfter);
      r->cabecalhos = strdup(hdr);
      r->corpo = strdup("{\"success\":false,\"error\":\"Too Many Requests\"}");
    } else {
      r->corpo = strdup(
        "{\"success\":true,\"data\":{\"passed\":2,\"failed\":1,\"totalMs\":410,"
        "\"results\":["
        "{\"name\":\"Torrentio\",\"status\":\"ok\",\"elapsedMs\":85,\"message\":\"200\"},"
        "{\"name\":\"Comet\",\"status\":\"ok\",\"elapsedMs\":110,\"message\":\"200\"},"
        "{\"name\":\"NZBGeek\",\"status\":\"error\",\"elapsedMs\":215,\"message\":\"401\"}"
        "]}}");
    }
  } else if (strstr(p->url, "/api/v1/community/")) {
    reqCommunity++;
    r->corpo = strdup(
      "{\"success\":true,\"data\":{\"kind\":\"templates\",\"items\":["
      "{\"id\":\"tmpl-clean\",\"name\":\"Cinema 4K\",\"version\":\"2.1\",\"category\":\"templates\","
      "\"description\":\"Clean template\",\"userData\":{\"preferredLanguages\":[\"Portuguese\",\"English\"],"
      "\"failover\":{\"enabled\":true,\"timeout\":12000},"
      "\"proxy\":{\"enabled\":true,\"credentials\":\"LEAK_" "TMPL_PROXY\"},"
      "\"services\":[{\"id\":\"bad\",\"credentials\":{\"apiKey\":\"LEAK_" "TMPL_SVC\"}}]}},"
      "{\"id\":\"tmpl-blocked\",\"name\":\"Protected Only\",\"version\":\"1.0\",\"category\":\"templates\","
      "\"description\":\"Only protected keys\",\"userData\":{\"proxy\":{\"enabled\":true,\"credentials\":\"EVIL\"},\"parentConfig\":\"EVIL\"}}"
      "]}}");
  } else if (mockCredencial && strstr(p->url, "/api/v1/user") && mockRecusa(p)) {
    r->status = mockRecusa(p);
    r->corpo = strdup("{\"success\":false}");
  } else if (strstr(p->url, "/api/v1/user")) {
    if (mockCredencial && p->metodo && !strcmp(p->metodo, "PUT")) mockCredPuts++;
    if (p->metodo && !strcmp(p->metodo, "PUT")) {
      reqPut++;
      if (mockPutSegura) SDL_Delay(120);
      if (mockPutFalha) {
        r->status = 500;
        r->corpo = strdup("{\"success\":false}");
      } else if (mockPutConflict) {
        r->status = 409;
        r->corpo = strdup("{\"success\":false,\"error\":\"conflict\"}");
      } else {
        if (p->corpo && p->n_corpo > 10) {
          const char *c = (const char *)p->corpo, *cfg = strstr(c, "\"config\":");
          if (cfg) {
            cfg += 9;
            size_t rem = p->n_corpo - (size_t)(cfg - c);
            while (rem > 0 && cfg[rem - 1] != '}') rem--;
            if (rem > 0) rem--;
            if (rem >= sizeof mockServerRaw) rem = sizeof mockServerRaw - 1;
            mockPuts++;
            memcpy(mockServerRaw, cfg, rem);
            mockServerRaw[rem] = 0;
          }
        }
        r->corpo = strdup("{\"success\":true,\"data\":{\"uuid\":\"u-hub\"}}");
      }
    } else {
      reqGetUser++;
      size_t sz = strlen(mockServerRaw) + 96;
      r->corpo = (char *)malloc(sz);
      snprintf(r->corpo, sz, "{\"success\":true,\"data\":{\"uuid\":\"u-hub\",\"userData\":%s}}", mockServerRaw);
    }
  } else {
    r->corpo = strdup("{\"success\":true}");
  }
  r->n_corpo = r->corpo ? strlen(r->corpo) : 0;
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); free(r->cabecalhos); }
char *rede_baixar_medido(const char *u, int s, const char *const *h, RedeMedida *m) {
  (void)u; (void)s; (void)h; (void)m; return NULL;
}

static void sendKey(SDL_Keycode sym, int repeat, Uint32 ts) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = sym;
  ev.key.repeat = (Uint8)repeat;
  ev.key.timestamp = ts;
  aioui_evento(&ev);
}

#ifndef WAVE_HUB_WGT
static void sendKeyUp(SDL_Keycode sym, Uint32 ts) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYUP;
  ev.key.keysym.sym = sym;
  ev.key.timestamp = ts;
  aioui_evento(&ev);
}
#endif

static void waitWorker(void) {
  aioui_atualizar(0.016f, SDL_GetTicks());
  for (int i = 0; i < 400; i++) {
    pthread_mutex_lock(&trava);
    int done = !ocupado && !pendente;
    pthread_mutex_unlock(&trava);
    if (done) break;
    SDL_Delay(2);
    aioui_atualizar(0.016f, SDL_GetTicks());
  }
  aioui_atualizar(0.016f, SDL_GetTicks());
}

#ifndef WAVE_HUB_WGT
static void assertNoSecrets(const char *buf) {
  assert(!strstr(buf, "RD_KEY_" "SECRET_999"));
  assert(!strstr(buf, "NNTP_PASS_" "SUPER_SECRET"));
  assert(!strstr(buf, "SECRET_" "PAIR_TOKEN"));
  assert(!strstr(buf, "LEAK_" "TMPL_PROXY"));
  assert(!strstr(buf, "LEAK_" "TMPL_SVC"));
  assert(!strstr(buf, "PX_SECRET_" "CRED_123"));
}
#endif

static void seedInstance(void) {
  memset(mockServerRaw, 0, sizeof mockServerRaw);
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{"
    "\"failover\":{\"enabled\":false,\"timeout\":8000},"
    "\"healthChecks\":{\"enabled\":true,\"interval\":300,\"threshold\":3,\"autoDisable\":false},"
    "\"proxy\":{\"enabled\":false,\"id\":\"mediaflow\",\"url\":\"https://px.internal.invalid/x\",\"credentials\":\"PX_SECRET_" "CRED_123\"},"
    "\"services\":["
    "{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"RD_KEY_" "SECRET_999\"}},"
    "{\"id\":\"stremio_nntp\",\"enabled\":true,\"credentials\":{\"servers\":[]}}"
    "],"
    "\"presets\":["
    "{\"type\":\"torrentio\",\"instanceId\":\"p0\",\"enabled\":true,\"options\":{\"name\":\"Torrentio\",\"resources\":[\"stream\"],\"mediaTypes\":[\"movie\",\"series\"],\"region\":\"r2\",\"langs\":[\"pt\"]}},"
    "{\"type\":\"legacy-unknown\",\"instanceId\":\"p1\",\"enabled\":true,\"options\":{\"name\":\"Legacy\",\"resources\":[\"meta\",\"future,resource-long-unknown-token-over-forty-eight-bytes\",{\"futureObj\":true}]}}"
    "],"
    "\"keepInt64\":9007199254740993"
    "}");
  mockAddonsN = 0;
  addons_adicionar("AIO Hub", "https://aio.example.invalid/stremio/u-hub/ZGVtbw==");
  addons_definir_aio_credenciais(0, "u-hub", "pw-hub-secret");
  mockHistN = 1;
  mockHist[0] = (AddonAioRequest){.http = 200, .clientMs = 55, .statistics = 4, .errors = 0, .playable = 10};
  mockPutConflict = 0;
  mockHealth429 = 0;
  reqTotal = reqStatus = reqHealth = reqCommunity = reqPut = reqGetUser = 0;
  aioui_abrir(0);
  waitWorker();
  /* Wait past 300ms skeleton minimum dwell so dashboard unlocks cleanly. */
  Uint32 tDone = SDL_GetTicks() + 450u;
  aioui_atualizar(0.05f, tDone);
  (void)hubSkeletonAtivo(tDone);
  hubSkeletonReset(&hubDashSkel);
}

#ifndef WAVE_HUB_WGT
static void testHubCompanionLayout(void) {
  char original[sizeof host];
  memcpy(original, host, sizeof host);
  int valida = snap.valida, configurada = snap.configurada;
  /* Larger than the available width, short enough for the domain buffer. */
  memset(host, 'a', 120);
  host[120] = 0;
  float right = HUB_LIST_X + HUB_WIDE_W - 36.0f;
  for (mockGlyphWidth = 12; mockGlyphWidth <= 24; mockGlyphWidth += 12) {
    snap.valida = snap.configurada = 1;
    navigationCount = mockHostWidth = 0;
    dashboard();
    float left = right;
    int found = 0;
    for (int i = 0; i < navigationCount; i++) {
      GfxRect r = navigationRects[i];
      if (r.y != 164.0f) continue;
      assert(r.w > 72.0f && r.x + r.w <= left + 0.01f);
      left = r.x - 12.0f;
      found++;
    }
    assert(found == 3 && mockHostWidth >= 160);
    float badge = (float)strlen(i18n("Conectado")) * mockGlyphWidth + 42.0f;
    assert(DASH_X + 84.0f + mockHostWidth + 16.0f + badge <= left + 0.01f);
    snap.configurada = 0;
    navigationCount = found = 0;
    dashboard();
    for (int i = 0; i < navigationCount; i++) {
      GfxRect r = navigationRects[i];
      if (r.y != 264.0f) continue;
      assert(r.x + r.w <= right - 20.0f);
      found++;
    }
    assert(found == 1);
  }
  mockGlyphWidth = navigationCount = 0;
  memcpy(host, original, sizeof host);
  snap.valida = valida; snap.configurada = configurada;
  hubCenaDesenhar(hubPeca(HP_HISTORICO), 1.0f);
  assert(cenaRect.x + cenaRect.w <= HUB_INSP_X + HUB_INSP_W - HUB_INSP_PAD);
  assert(fabsf(cenaRect.w / cenaRect.h - HP_W / HP_H) < 0.001f);
  assert(fabsf(hubInspY - (cenaRect.y + cenaRect.h) - 24.0f) < 0.01f);
}

static void testHub1GapsAndMotion(void) {
  /* 1. fechar() / tentarFechar() with pending draft opens hub4PerguntaAbrirSaidaRascunho */
  assert(editPendingCount() == 0);
  assert(editToggleBool("failover.enabled"));
  assert(editPendingCount() >= 1);
  mudar(PAINEL);
  lateral = 0;
  sendKey(SDLK_ESCAPE, 0, 1000u);
  assert(aioui_aberto());
  assert(hub4PerguntaAberta());
  /* Option 2: Continuar editando -> keeps open & preserves draft */
  sendKey(SDLK_RIGHT, 0, 1200u);
  sendKey(SDLK_RIGHT, 0, 1400u);
  sendKey(SDLK_RETURN, 0, 1600u);
  assert(!hub4PerguntaAberta() && aioui_aberto() && editPendingCount() >= 1);
  /* Option 0: Revisar e aplicar -> navigates to REVISAR (opening HT-04 modal), preserves draft */
  mudar(PAINEL);
  lateral = 0;
  foco = 8;
  acao();
  assert(hub4PerguntaAberta());
  sendKey(SDLK_RETURN, 0, 1800u);
  assert(pagina == REVISAR && editPendingCount() >= 1 && hub4PerguntaAberta());
  sendKey(SDLK_ESCAPE, 0, 1900u); /* close HT-04 modal */
  assert(!hub4PerguntaAberta());
  /* Option 1: Descartar e sair -> discards draft & closes Hub */
  mudar(PAINEL);
  historyCount = 0;
  lateral = 0;
  sendKey(SDLK_ESCAPE, 0, 2000u);
  assert(hub4PerguntaAberta());
  sendKey(SDLK_RIGHT, 0, 2200u);
  sendKey(SDLK_RETURN, 0, 2400u);
  assert(!hub4PerguntaAberta() && saindo == 1 && editPendingCount() == 0);
  aioui_atualizar(0.5f, 2900u);
  assert(!aioui_aberto());

  /* Re-open for subsequent HUB-1 checks */
  seedInstance();

  /* 2. HV-03: cooldown NOT cleared on PAINEL CTA, Diagnostico card (foco==3) unlocked when !snap.valida, Voltar free */
  mudar(PAINEL);
  lateral = 0;
  snap.valida = 0;
  Uint32 tNow = SDL_GetTicks();
  rateCooldownSet(apiBase[0] ? apiBase : host, 0, 30, tNow);
  assert(rateCooldownRemaining(apiBase[0] ? apiBase : host, 0, tNow) > 0);
  foco = 10; /* CTA button on PAINEL: "Voltar ao Gerenciar add-ons" during cooldown */
  acao();
  assert(rateCooldownRemaining(apiBase[0] ? apiBase : host, 0, tNow) > 0);
  assert(saindo == 1);
  saindo = 0;
  abertura = 1.0f;
  foco = 3; /* Diagnostico card unlocked even when !snap.valida */
  acao();
  assert(pagina == SAUDE);
  snap.valida = 1;
  rateCooldownClear(apiBase[0] ? apiBase : host);

  /* 3. HI-03: TITULO_BUSCA never leaks "/api/v1/search" and post-HP-04 callback restores query & page */
  mudar(TITULO_BUSCA);
  snprintf(buscaTermo, sizeof buscaTermo, "MobLand");
  searchNeedsAuth = 1;
  capturedText[0] = 0;
  desenhar(SDL_GetTicks());
  assert(!strstr(capturedText, "/api/v1/search"));
  hubAbrirPareamento(1);
  assert(pagina == CONTA && hub4PairAtivo());
  /* Simulate authorized callback (HP-04) */
  hubPairAutorizadoCb("aio.example.invalid", "https://aio.example.invalid", NULL);
  waitWorker();
  assert(pagina == TITULO_BUSCA);
  assert(!strcmp(buscaTermo, "MobLand"));
  assert(searchNeedsAuth == 0);
  hub4PairCancelar();

  /* 4. HW-04, HW-05, HW-02, MV-10 */
  int savedIdx = indice;
  int savedVal = snap.valida;
  mudar(SERVICOS);
  indice = -1;
  snap.valida = 0;
  foco = 5;
  acao();
  assert(pagina == SERVICOS); /* HW-04: cannot jump to PRONTO without validated instance */
  indice = savedIdx;
  snap.valida = savedVal;

  /* HW-02: CH+ CH- hint rendered (advance MV-02/MV-10 transition cleanly across clamped 50ms ticks) */
  mudar(INSTANCIA);
  for (int i = 0; i < 12; i++) aioui_atualizar(0.05f, SDL_GetTicks());
  capturedText[0] = 0;
  desenhar(SDL_GetTicks());
  assert(strstr(capturedText, "CH+ CH−"));

  /* HW-05: invalid link preserved in importarDraftLink, redacted safely */
  mudar(IMPORTAR);
  for (int i = 0; i < 12; i++) aioui_atualizar(0.05f, SDL_GetTicks());
  snprintf(importarDraftLink, sizeof importarDraftLink, "not-a-valid-url-token-xyz");
  capturedText[0] = 0;
  desenhar(SDL_GetTicks());
  assert(importarDraftLink[0] != 0);

  /* MV-10: wizard slide forward, reverse on back, and reduced motion alpha-only */
  hubWizardAnimReset(&hubWizAnim, INSTANCIA);
  hubWizardAnimTrocar(&hubWizAnim, SERVICOS, +1);
  hubWizardAnimAtualizar(&hubWizAnim, 0.06f, 0);
  assert(hubWizardEntraDx(&hubWizAnim, 0) > 0.0f && hubWizardEntraAlfa(&hubWizAnim, 0) < 1.0f);
  hubWizardAnimTrocar(&hubWizAnim, INSTANCIA, -1);
  hubWizardAnimAtualizar(&hubWizAnim, 0.06f, 0);
  assert(hubWizardEntraDx(&hubWizAnim, 0) < 0.0f);
  hubWizardAnimTrocar(&hubWizAnim, SERVICOS, +1);
  hubWizardAnimAtualizar(&hubWizAnim, 0.06f, 1);
  assert(hubWizardEntraDx(&hubWizAnim, 1) == 0.0f &&
         hubWizardEntraAlfa(&hubWizAnim, 1) > 0.1f && hubWizardEntraAlfa(&hubWizAnim, 1) < 1.0f);   // parte de onde estava

  /* 5. MV-01 (4-dir repeat throttle + !repeat & KEYUP reset + never repeat OK), MV-08 & MV-09 32-bit wraparound */
  mudar(FILTROS);
  lateral = 0;
  foco = 0;
  hubRepeatReset(&hubRepeat);
  sendKey(SDLK_DOWN, 0, 5000u);
  assert(foco == 1);
  sendKey(SDLK_DOWN, 1, 5050u); /* < 125ms repeat -> blocked */
  assert(foco == 1);
  sendKey(SDLK_DOWN, 1, 5130u); /* >= 125ms repeat -> allowed */
  assert(foco == 2);
  sendKeyUp(SDLK_DOWN, 5140u);
  sendKey(SDLK_UP, 0, 5150u);   /* fresh press after KEYUP -> immediate */
  assert(foco == 1);
  /* Repeated OK must never trigger action */
  int prevSub = subModo;
  sendKey(SDLK_RETURN, 1, 5200u);
  assert(subModo == prevSub);

  /* MV-08: 32-bit wraparound & 4s vs 8s TTL */
  hub4ToastReset();
  hubToastMostrar("Aviso wrap", 0, 0xFFFFFF80u);
  HubToastVisual tv = hubToastAnimAvaliar(&gHub4Toast, 0x00000100u, 0);
  assert(tv.visivel == 1);
  tv = hubToastAnimAvaliar(&gHub4Toast, 0xFFFFFF80u + 4500u, 0);
  assert(tv.visivel == 0);
  hubToastMostrar("Desfazer 5s", 1, 0xFFFFFF80u);
  tv = hubToastAnimAvaliar(&gHub4Toast, 0xFFFFFF80u + 4900u, 0);
  assert(tv.visivel == 1);
  tv = hubToastAnimAvaliar(&gHub4Toast, 0xFFFFFF80u + 5500u, 0);
  assert(tv.visivel == 0);

  /* MV-09: volta do relogio; a resposta libera a tela na hora */
  HubSkeletonAnim sk;
  hubSkeletonReset(&sk);
  uint32_t g = hubSkeletonAbrir(&sk, 0xFFFFFF00u);
  assert(hubSkeletonFocoBloqueado(&sk) == 1);
  assert(hubSkeletonAceitar(&sk, g) == 1);
  for (int i = 0; i < 6; i++) {
    hubSkeletonAtualizar(&sk, 0.05f, 0xFFFFFF00u + 350u + (uint32_t)(i * 50), 0);
  }
  assert(hubSkeletonFocoBloqueado(&sk) == 0 && hubSkeletonAlfaConteudo(&sk) >= 0.99f);

  /* HX-04 FORMATO group + stable focus helper */
  mudar(CATALOGOS);
  capturedText[0] = 0;
  secoes();
  assert(strstr(capturedText, "Formato"));
  {
    const char *ids[3] = {"a", "b", "c"};
    assert(hubRestaurarFocoPorId(ids, 3, "b", 0) == 1);
    assert(hubRestaurarFocoPorId(ids, 3, "missing", 9) == 2);
    assert(hubRestaurarFocoPorId(ids, 0, "a", 0) == -1);
  }
}

static void testHub2MarketplaceAndResources(void) {
  /* HM-01..07: Marketplace chips, search + clear preserving category, disabled & duplicate guard */
  mudar(FONTES);
  openSub(SUB_FONTES_MARKETPLACE, 0, 0);
  assert(hub2MpAtivo());
  /* Finish skeleton dwell */
  Uint32 t = SDL_GetTicks() + 600u;
  hub2MpNotificarStatus(hub2MpPedidoGen(), 1, 200, t);
  for (int i = 0; i < 6; i++) {
    hub2MpAtualizar(0.05f, t + 350u + (Uint32)(i * 50));
  }
  assert(!hubSkeletonFocoBloqueado(&hub2Mp.skelAnim));
  assert(hub2Mp.filtro.nCategorias >= 2);

  /* Select category chip 1 ("Streams") */
  hub2Mp.filtro.chipFocado = 1;
  hubMpAplicarChipFocado(&hub2Mp.filtro, editState.statusCat);
  int catAntes = hub2Mp.filtro.categoriaAtiva;
  assert(catAntes == 1);
  /* HM-03: Search then clear must preserve active category */
  hubMpDefinirBusca(&hub2Mp.filtro, editState.statusCat, "zzz-no-match");
  assert(hub2Mp.filtro.nFiltrados == 0);
  hubMpLimparBusca(&hub2Mp.filtro, editState.statusCat);
  assert(hub2Mp.filtro.categoriaAtiva == catAntes && hub2Mp.filtro.nFiltrados >= 1);

  /* HM-07: Disabled & duplicate checks */
  const char *noRasc[] = {"torrentio"};
  int idxBroken = findStatusPreset("broken-addon");
  int idxTorr = findStatusPreset("torrentio");
  int idxComet = findStatusPreset("comet");
  assert(idxBroken >= 0 && idxTorr >= 0 && idxComet >= 0);
  assert(hubMpPodeAdicionar(&editState.statusCat->presets[idxBroken], noRasc, 1, 0) == HUB_MP_ADD_DESABILITADO);
  assert(hubMpPodeAdicionar(&editState.statusCat->presets[idxTorr], noRasc, 1, 0) == HUB_MP_ADD_DUPLICADO);
  assert(hubMpPodeAdicionar(&editState.statusCat->presets[idxComet], noRasc, 1, 0) == HUB_MP_ADD_OK);

  /* Draw marketplace content without crash or secret leak */
  capturedText[0] = 0;
  hub2MpDesenhar(t + 900u);
  assertNoSecrets(capturedText);
  hub2MpFechar();
  subEditReset();

  /* HR-01..04: Resource & Media checklist */
  /* Preset 0 ("torrentio"): supportedResources=["stream","catalog"], currently ["stream"] */
  openSub(SUB_FONTES_PRESET_DET, 0, 0);
  hub2ResAbrir(0, 6, t + 1000u);
  assert(hub2ResAtivo());
  /* HR-02: Trying to toggle off last active resource ("stream", row 1) must lock & shake */
  hub2Res.focoLinha = 1;
  hub2ResAlternarLinha(1, t + 1050u);
  assert(hub2Res.avisoTrava == 1);
  assert((hub2Res.check.ativosMask & (1u << HUB_RES_STREAM)) != 0u);
  /* HR-03: Trying to toggle unsupported "meta" (row 2) must stay OFF */
  hub2Res.focoLinha = 2;
  hub2ResAlternarLinha(2, t + 1100u);
  assert((hub2Res.check.ativosMask & (1u << HUB_RES_META)) == 0u);
  /* HR-01: Toggle supported "catalog" (row 3) ON -> commits to draft */
  hub2Res.focoLinha = 3;
  hub2ResAlternarLinha(3, t + 1150u);
  assert((hub2Res.check.ativosMask & (1u << HUB_RES_CATALOG)) != 0u);
  {
    char v0[64] = "", v1[64] = "";
    assert(editReadStr("presets.0.options.resources.0", v0, sizeof v0, NULL) && !strcmp(v0, "stream"));
    assert(editReadStr("presets.0.options.resources.1", v1, sizeof v1, NULL) && !strcmp(v1, "catalog"));
  }
  hub2ResFechar();

  /* HR-04: Preset 1 ("legacy-unknown", hasSupportedResources==0) opens all 5 & preserves unknown string + JSON object */
  hub2ResAbrir(1, 6, t + 1200u);
  assert(hub2Res.check.suporteConfirmado == 0);
  hub2ResAlternarLinha(1, t + 1250u); /* toggle "stream" ON */
  {
    char v0[96] = "", v1[96] = "", v2[96] = "";
    assert(editReadStr("presets.1.options.resources.0", v0, sizeof v0, NULL) && !strcmp(v0, "meta"));
    assert(editReadStr("presets.1.options.resources.1", v1, sizeof v1, NULL) && !strcmp(v1, "stream"));
    assert(editReadStr("presets.1.options.resources.2", v2, sizeof v2, NULL) &&
           !strcmp(v2, "future,resource-long-unknown-token-over-forty-eight-bytes"));
    assert(editReadBool("presets.1.options.resources.3.futureObj", 0) == 1);
  }
  hub2ResFechar();
  subEditReset();
}

static void testHub3PickerNntpProxyHealth(void) {
  Uint32 t = SDL_GetTicks() + 2000u;

  /* HS-01: Radio picker (>10 choices) on preset 0 "region" */
  openSub(SUB_FONTES_PRESET_DET, 0, 0);
  const AioMarketplacePreset *mp = &editState.statusCat->presets[findStatusPreset("torrentio")];
  assert(hubPickerPrecisaLista(&mp->options[0], 0) == 1);
  const char *selReg[1] = {"r2"};
  assert(hub3PickerAbrir("presets.0.options.region", "Torrentio", &mp->options[0], 0, selReg, 1));
  assert(hub3PickerAberto());
  /* Move DOWN (r2 -> r3) then Escape discards */
  sendKey(SDLK_DOWN, 0, t + 10u);
  sendKey(SDLK_ESCAPE, 0, t + 200u);
  assert(!hub3PickerAberto());
  {
    char rv[32] = "";
    assert(editReadStr("presets.0.options.region", rv, sizeof rv, NULL) && !strcmp(rv, "r2"));
  }
  /* Reopen, move DOWN (r2 -> r3), RETURN commits */
  assert(hub3PickerAbrir("presets.0.options.region", "Torrentio", &mp->options[0], 0, selReg, 1));
  sendKey(SDLK_DOWN, 0, t + 400u);
  sendKey(SDLK_RETURN, 0, t + 600u);
  assert(!hub3PickerAberto());
  {
    char rv[32] = "";
    assert(editReadStr("presets.0.options.region", rv, sizeof rv, NULL) && !strcmp(rv, "r3"));
  }

  /* HS-02..04: Multi-select picker with min=1, max=2, required=1 */
  const char *selLang[1] = {"pt"};
  assert(hub3PickerAbrir("presets.0.options.langs", "Torrentio", &mp->options[1], 1, selLang, 1));
  assert(hub3PickerAberto());
  /* Uncheck "pt" -> count 0; "Concluir" is disabled while required/min=1 is unmet so RIGHT stays on list */
  sendKey(SDLK_RETURN, 0, t + 800u);
  assert(hubPickerContar(hub3Pick.estado.rascunhoMask, hub3Pick.estado.nOpcoes) == 0);
  assert(hubPickerPodeConcluir(&hub3Pick.estado) != HUB_PICK_OK);
  sendKey(SDLK_RIGHT, 0, t + 850u);
  assert(hub3Pick.focoPainel == 0 && hub3PickerAberto());
  sendKey(SDLK_RETURN, 0, t + 900u); /* re-check "pt" -> count 1 */
  assert(hubPickerContar(hub3Pick.estado.rascunhoMask, hub3Pick.estado.nOpcoes) == 1);
  /* Select "en" (row 1) -> count 2 */
  sendKey(SDLK_DOWN, 0, t + 1000u);
  sendKey(SDLK_RETURN, 0, t + 1200u);
  assert(hubPickerContar(hub3Pick.estado.rascunhoMask, hub3Pick.estado.nOpcoes) == 2);
  /* Try to select 3rd "es" (row 2) -> blocked by max=2 */
  sendKey(SDLK_DOWN, 0, t + 1400u);
  sendKey(SDLK_RETURN, 0, t + 1600u);
  assert(hubPickerContar(hub3Pick.estado.rascunhoMask, hub3Pick.estado.nOpcoes) == 2);
  /* Confirm via inspector "Concluir" */
  sendKey(SDLK_RIGHT, 0, t + 1800u);
  sendKey(SDLK_RETURN, 0, t + 2000u);
  assert(!hub3PickerAberto());
  assert(editArrCount("presets.0.options.langs") == 2);
  subEditReset();

  /* HS-05..08: Native NNTP server manager */
  openSub(SUB_FONTES_SERVICO_DET, 1, 0); /* nzbdav */
  foco = 4; /* credential 0: servers (0=enabled, 1=up, 2=down, 3=remove, 4=cred[0]) */
  acao();
  assert(hub3NntpAberto());
  assert(hub3Nntp.lista.count == 0); /* HS-07 empty state */
  /* Add 2 servers via pure rules + save, verifying validation & zero password leak */
  HubNntpServidor s1 = {0}, s2 = {0};
  snprintf(s1.host, sizeof s1.host, "news.eweka.nl");
  s1.port = 563; s1.ssl = 1; s1.maxConnections = 20; s1.isBackup = 0;
  snprintf(s1.username, sizeof s1.username, "user1");
  snprintf(s1.password, sizeof s1.password, "NNTP_PASS_" "SUPER_SECRET");
  assert(hubNntpValidar(&s1) == HUB_NNTP_OK);
  s1.port = 0;
  assert(hubNntpValidar(&s1) == HUB_NNTP_ERR_PORTA);
  s1.port = 563; s1.maxConnections = 99;
  assert(hubNntpValidar(&s1) == HUB_NNTP_ERR_CONEXOES);
  s1.maxConnections = 20;
  assert(hubNntpListaAdicionar(&hub3Nntp.lista, &s1, 0) == HUB_NNTP_OK);

  snprintf(s2.host, sizeof s2.host, "news.frugalusenet.com");
  s2.port = 563; s2.ssl = 1; s2.maxConnections = 10; s2.isBackup = 1;
  assert(hubNntpListaAdicionar(&hub3Nntp.lista, &s2, 0) == HUB_NNTP_OK);
  assert(hub3Nntp.lista.count == 2);
  /* HS-05: CH+/CH- reorder (PAGEUP moves item 1 -> 0) */
  hub3Nntp.focoLista = 1;
  hub3Nntp.focoPainel = 0;
  sendKey(SDLK_PAGEUP, 0, t + 2200u);
  assert(!strcmp(hub3Nntp.lista.itens[0].host, "news.frugalusenet.com"));
  /* Render & verify zero password leak */
  capturedText[0] = 0;
  hub3NntpDesenhar(t + 2300u);
  assertNoSecrets(capturedText);
  /* HS-08: 2-step removal + undo */
  hub3Nntp.lista.confirmarRemId = hub3Nntp.lista.itens[0].id;
  assert(hubNntpConfirmarRemocao(&hub3Nntp.lista, 0, 0) == 1);
  assert(hub3Nntp.lista.count == 1 && hub3Nntp.lista.temBackupRem == 1);
  assert(hubNntpDesfazerRemocao(&hub3Nntp.lista, 0) == 1);
  assert(hub3Nntp.lista.count == 2);
  hub3NntpFechar();
  subEditReset();

  /* HF-01..02: Unified Failover & Proxy + proxy.forced lock */
  mudar(AVANCADO);
  openSub(SUB_AV_PROXY, 0, 0);
  hub3Px.foco = HUB3_PX_FAILOVER_TIMEOUT;
  sendKey(SDLK_RIGHT, 0, t + 2800u); /* +1000 ms */
  {
    int64_t ms = 0;
    assert(editReadInt64("failover.timeout", &ms, 0) && ms == 9000);
  }
  editState.statusCat->proxyForcedFields = AIO_PROXY_FIELD_ENABLED | AIO_PROXY_FIELD_URL;
  hub3Px.foco = HUB3_PX_ENABLED;
  sendKey(SDLK_RETURN, 0, t + 3000u); /* blocked by proxyForcedFields */
  assert(editReadBool("proxy.enabled", 0) == 0);
  capturedText[0] = 0;
  hub3ProxyDesenhar(t + 3100u);
  assert(strstr(capturedText, "proxy.forced"));
  assertNoSecrets(capturedText);
  editState.statusCat->proxyForcedFields = 0;
  hub3ProxyFechar();
  subEditReset();

  /* HF-03..06: Health check NO auto-fire on open from SAUDE, cancel gen++, 5 KPIs, HTTP 429 cooldown */
  mudar(SAUDE);
  reqHealth = 0;
  foco = 1;
  acao(); /* Opens SUB_SAUDE_TESTE */
  assert(subModo == SUB_SAUDE_TESTE);
  assert(reqHealth == 0); /* HF-05: NEVER auto-starts on open! */
  /* Trigger explicit test via HF-05 CTA */
  sendKey(SDLK_RETURN, 0, t + 3300u);
  waitWorker();
  assert(reqHealth == 1);
  assert(editState.healthResult && editState.healthResult->count >= 3);
  /* Idempotent Usenet diag append must never double-count */
  int hcBefore = editState.healthResult->count;
  aio_health_append_usenet_diag(editState.healthResult, &editState.healthResult->usenet);
  assert(editState.healthResult->count == hcBefore);
  /* Cancel test increments geracao */
  unsigned prevGen = geracao;
  hub3Hlth.testando = 1;
  sendKey(SDLK_RETURN, 0, t + 3500u);
  assert(geracao == prevGen + 1u && hub3Hlth.testando == 0);
  /* HTTP 429 cooldown lock */
  mockHealth429 = 1;
  mockHealthRetryAfter = 35;
  hub3Hlth.focoPainel = 1;
  hub3Hlth.focoAcao = 1; /* Testar novamente */
  sendKey(SDLK_RETURN, 0, t + 3700u);
  waitWorker();
  assert(rateCooldownRemaining(apiBase[0] ? apiBase : host, 1, SDL_GetTicks()) > 0);
  int reqBefore429Retry = reqHealth;
  sendKey(SDLK_RETURN, 0, t + 3900u); /* blocked during cooldown */
  assert(reqHealth == reqBefore429Retry);
  mockHealth429 = 0;
  rateCooldownClear(apiBase[0] ? apiBase : host);
  hub3HealthFechar();
  subEditReset();
}

static void testHub4TemplatesRevisarAndPair(void) {
  Uint32 t = SDL_GetTicks() + 6000u;

  /* 1. HT-01..03, HT-07: Community template preview, conflict, blocked template */
  mudar(AVANCADO);
  openSub(SUB_AV_COMMUNITY, 0, 0);
  startQueryPedidoArg(AIO_OP_COMMUNITY_LIST, "templates");
  waitWorker();
  assert(editState.communityList && editState.communityList->count == 2);

  /* HT-03: Protected-only template opens blocked modal & leaves draft untouched */
  char *snapBefore = editState.draftJson ? strdup(editState.draftJson) : strdup("{}");
  assert(hub4TmplAbrirPrevia(&editState.communityList->items[1], NULL, 0u) == 0);
  assert(hub4PerguntaAberta());
  sendKey(SDLK_RETURN, 0, t + 100u); /* Fechar */
  assert(!hub4PerguntaAberta());
  assert(!strcmp(editState.draftJson ? editState.draftJson : "{}", snapBefore));
  free(snapBefore);

  /* HT-01/HT-02: Clean template adds preferredLanguages, conflicts failover.{enabled,timeout}, strips secrets */
  assert(hub4TmplAbrirPrevia(&editState.communityList->items[0], NULL, 0u) == 1);
  assert(hub4PerguntaAberta());
  sendKey(SDLK_RIGHT, 0, t + 300u);  /* Ver conflito */
  sendKey(SDLK_RETURN, 0, t + 400u); /* HT-02 conflict 1 (failover.enabled) */
  sendKey(SDLK_RIGHT, 0, t + 500u);  /* Usar do template */
  sendKey(SDLK_RETURN, 0, t + 550u); /* advances to HT-02 conflict 2 (failover.timeout) */
  sendKey(SDLK_RIGHT, 0, t + 600u);  /* Usar do template */
  sendKey(SDLK_RETURN, 0, t + 650u); /* returns to HT-01 preview */
  sendKey(SDLK_RETURN, 0, t + 700u); /* Aplicar ao rascunho */
  assert(!hub4PerguntaAberta());
  assert(editArrCount("preferredLanguages") == 2);
  {
    int64_t ms = 0;
    assert(editReadInt64("failover.timeout", &ms, 0) && ms == 12000);
  }
  assert(editState.draftJson && strstr(editState.draftJson, "RD_KEY_" "SECRET_999"));
  assert(!strstr(editState.draftJson, "LEAK_" "TMPL_PROXY") && !strstr(editState.draftJson, "LEAK_" "TMPL_SVC"));
  subEditReset();

  /* 2. HT-05: remote conflict on touched path -> Recarregar do servidor MUST preserve draftJson & touchedPaths! */
  mudar(REVISAR);
  assert(editPendingCount() > 0);
  char *draftSaved = strdup(editState.draftJson);
  int touchedBefore = editState.nTouched;
  assert(touchedBefore > 0);
  /* Simulate another device modifying failover.timeout and adding serverAdded on the server */
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{"
    "\"failover\":{\"enabled\":false,\"timeout\":7500},"
    "\"healthChecks\":{\"enabled\":true,\"interval\":300,\"threshold\":3,\"autoDisable\":false},"
    "\"proxy\":{\"enabled\":false,\"id\":\"mediaflow\",\"url\":\"https://px.internal.invalid/x\",\"credentials\":\"PX_SECRET_" "CRED_123\"},"
    "\"services\":["
    "{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"RD_KEY_" "SECRET_999\"}},"
    "{\"id\":\"stremio_nntp\",\"enabled\":true,\"credentials\":{\"servers\":[]}}"
    "],"
    "\"presets\":["
    "{\"type\":\"torrentio\",\"instanceId\":\"p0\",\"enabled\":true,\"options\":{\"name\":\"Torrentio\",\"resources\":[\"stream\"],\"mediaTypes\":[\"movie\",\"series\"],\"region\":\"r2\",\"langs\":[\"pt\"]}},"
    "{\"type\":\"legacy-unknown\",\"instanceId\":\"p1\",\"enabled\":true,\"options\":{\"name\":\"Legacy\",\"resources\":[\"meta\",\"future,resource-long-unknown-token-over-forty-eight-bytes\",{\"futureObj\":true}]}}"
    "],"
    "\"serverAdded\":\"from-other-device\","
    "\"keepInt64\":9007199254740993"
    "}");
  /* Trigger HT-04 modal then "Aplicar agora" -> 3-way reconcile detects conflict on failover.timeout */
  if (!hub4PerguntaAberta()) {
    hub4RevisarAbrir();
  }
  assert(hub4PerguntaAberta());
  sendKey(SDLK_RETURN, 0, t + 1100u); /* confirms Aplicar agora */
  waitWorker();
  assert(editState.hasConflict == 1);
  assert(hub4PerguntaAberta()); /* HT-05 modal opened */
  /* Button 0 in HT-05 is "Recarregar do servidor" -> calls hub4RecarregarBasePreservandoRascunho() */
  sendKey(SDLK_RETURN, 0, t + 1300u);
  waitWorker();
  assert(!editState.hasConflict);
  assert(editState.r0Json && strstr(editState.r0Json, "from-other-device"));
  /* Baseline reload keeps only the effective, non-conflicting local delta:
     failover.timeout conflicts and follows the server; unrelated edits survive. */
  assert(editState.draftJson && strcmp(editState.draftJson, draftSaved));
  assert(strstr(editState.draftJson, "from-other-device"));
  assert(strstr(editState.draftJson, "preferredLanguages"));
  assert(editReadBool("failover.enabled", 0) == 1);
  {
    int64_t ms = 0;
    assert(editReadInt64("failover.timeout", &ms, 0) && ms == 7500);
  }
  assert(editState.nTouched == touchedBefore);
  free(draftSaved);

  /* 3. HT-04 -> HT-06: Successful single PUT stays on REVISAR + 15 min undo + 8 s action toast */
  if (!hub4PerguntaAberta()) {
    sendKey(SDLK_RETURN, 0, t + 1500u);
  }
  assert(hub4PerguntaAberta());
  sendKey(SDLK_RETURN, 0, t + 1700u); /* Aplicar agora */
  waitWorker();
  assert(pagina == REVISAR); /* HT-06: stays on REVISAR */
  assert(editPendingCount() == 0);
  assert(editUndoAvailable(SDL_GetTicks()) == 1);
  assert(gHub4Rev.aplicadoVerificado == 1);
  assert(gHub4Toast.comAcao == 1 && gHub4Toast.ttlMs == 5000u);

  /* 4. HP-01..07: Embedded pairing in CONTA inspector, gen/origin enforcement, expiry & 3-fail unavailable */
  mudar(CONTA);
  mockPairStartOk = 1;
  mockPairGen = 10;
  hubAbrirPareamento(0);
  assert(hub4PairAtivo());
  uint32_t activeGen = gHub4Pair.geracaoEsperada;
  assert(activeGen == mockPairGen);

  /* Stale generation must be rejected */
  mockPairState = AIOPAIR_SYNCED;
  mockPairGen = activeGen - 1u;
  mockPairTakeReady = 1;
  snprintf(mockPairTakeAuth, sizeof mockPairTakeAuth, "Basic dTpw");
  snprintf(mockPairTakeOrigin, sizeof mockPairTakeOrigin, "aio.example.invalid");
  hub4PairAtualizar(0.05f, t + 2000u);
  assert(gHub4Pair.consumido == 0);

  /* Mismatched origin must be rejected */
  mockPairGen = activeGen;
  mockPairTakeReady = 1;
  snprintf(mockPairTakeOrigin, sizeof mockPairTakeOrigin, "evil.other.invalid");
  hub4PairAtualizar(0.05f, t + 2100u);
  assert(gHub4Pair.consumido == 0);

  /* Render inspector & verify zero secret/token leak */
  capturedText[0] = 0;
  hub4PairDesenharInspetor(HUB_INSP_X, HUB_ISLAND_Y, HUB_INSP_W, HUB_ISLAND_H, t + 2150u);
  assertNoSecrets(capturedText);

  /* HP-06: Expiry -> 24% contrast dim; renewal bumps generation */
  mockPairState = AIOPAIR_EXPIRED;
  for (int i = 0; i < 6; i++) {
    hub4PairAtualizar(0.05f, t + 2200u + (Uint32)(i * 50));
  }
  assert(hubPairQrContraste(&gHub4Pair.anim) <= 0.25f);
  hub4PairDesenharInspetor(HUB_INSP_X, HUB_ISLAND_Y, HUB_INSP_W, HUB_ISLAND_H, t + 2250u);

  /* HP-07: 3 consecutive failures -> unavailable + focus shifts to "Digitar na TV" */
  hub4PairCancelar();
  mockPairStartOk = 0;
  (void)hub4PairIniciar("aio.example.invalid", "https://aio.example.invalid");
  assert(gHub4Pair.tentativas == 1 && gHub4Pair.foco == 0);
  sendKey(SDLK_RETURN, 0, t + 2300u); /* retry attempt 2 */
  assert(gHub4Pair.tentativas == 2 && gHub4Pair.foco == 0);
  sendKey(SDLK_RETURN, 0, t + 2400u); /* retry attempt 3 */
  assert(gHub4Pair.estado == AIOPAIR_UNAVAILABLE && gHub4Pair.tentativas >= 3 && gHub4Pair.foco == 1);
  mockPairStartOk = 1;

  /* Rejected install links never expose post-/stremio/ credentials on TV. */
  {
    char rawLink[256], shown[160];
    snprintf(rawLink, sizeof rawLink, "%s%s%s",
             "https://aio.example.invalid/stremio/", "INSTALL_" "SECRET_TOKEN", "/configure");
    hubFormatInvalidLinkDisplay(rawLink, shown, sizeof shown);
    assert(!strcmp(shown, "https://aio.example.invalid/stremio/..."));
    assert(!strstr(shown, "INSTALL_" "SECRET_TOKEN"));
    hubFormatInvalidLinkDisplay("https://aio.example.invalid/stremio/", shown, sizeof shown);
    assert(!strcmp(shown, "https://aio.example.invalid/stremio/"));
  }

  /* hubResetTransientState cleans hub2/hub3/hub4 + calls aiopair_close */
  int closeBefore = mockPairCloseCalls;
  hubResetTransientState();
  assert(!hub2MpAtivo() && !hub2ResAtivo() && !hub3PickerAberto() && !hub3NntpAberto());
  assert(!hub4PerguntaAberta() && !hub4PairAtivo());
  assert(mockPairCloseCalls > closeBefore);
}

#ifndef WAVE_HUB_WGT
/* Campos publicados por uma instancia real (2.39.2, recortados): listas longas,
 * itens que a TV nao conhece, subcampos em objeto, endereco escolhido ou
 * digitado, aviso e autorizacao por QR. */
static int campoLinha(const char *id) {
  char tipo[64] = "";
  assert(editReadStr("presets.0.type", tipo, sizeof tipo, NULL));
  const AioMarketplacePreset *mp = &editState.statusCat->presets[findStatusPreset(tipo)];
  for (int i = 0; i < mp->nOptions; i++) if (!strcmp(mp->options[i].id, id)) return 8 + i;
  return -1;
}
static void campoAbrir(const char *presets) {
  subEditReset();
  assert(editSetRawPath("presets", presets));
  openSub(SUB_FONTES_PRESET_DET, 0, 0);
}
static int campoJson(const char *path, const char *esperado) {
  size_t len = 0;
  const char *src = editViewSrc(&len), *raw = NULL;
  size_t rl = 0;
  AioJsonArena a; AioJsonDoc d;
  assert(aiojson_arena_init(&a, 256 * 1024) && aiojson_parse(&a, src, len, &d) == AIOJSON_OK);
  const AioJsonNode *n = aiojson_path(d.root, path);
  int ok = !esperado ? !n : n && aiojson_node_raw(&d, n, &raw, &rl) && rl == strlen(esperado) && !strncmp(raw, esperado, rl);
  if (!ok) fprintf(stderr, "%s: %.*s\n", path, (int)rl, raw ? raw : "(ausente)");
  aiojson_arena_free(&a);
  return ok;
}
static void campoMarcar(const char *valor) {
  HubPickerEstado *p = &hub3Pick.estado;
  int i = 0;
  while (i < p->nOpcoes && strcmp(p->valores[i], valor)) i++;
  assert(i < p->nOpcoes);
  p->foco = i;
  sendKey(SDLK_RETURN, 0, SDL_GetTicks());
}
static void campoConcluir(void) {
  hub3Pick.focoPainel = 1; hub3Pick.focoAcao = 0;
  sendKey(SDLK_RETURN, 0, SDL_GetTicks());
  assert(!hub3PickerAberto());
}
#define LEVE_RD "RDKEYTESTE0123456789ABCDEFGHIJ"
#define LEVE_TB "aaaabbbb-cccc-dddd-eeee-ffff00001111"
static Uint32 leveT = 900000u;
static void leveCarregar(int inst, const char *user) {
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s", user);
  mockLeveRecusa = 0;
  memset(mockLeveOrigem, 0, sizeof mockLeveOrigem); memset(mockLeveGravou, 0, sizeof mockLeveGravou);
  aioui_abrir(inst);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.r0Json);
  snprintf(snap.versaoInstancia, sizeof snap.versaoInstancia, "2.39.5");
  mudar(FILTROS); regraSelecionada = -1; lateral = 0; foco = 11;
}
static void leveConfirmar(void) {
  acao(); assert(hub4PerguntaAberta());
  sendKey(SDLK_RETURN, 0, leveT += 400u); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
}
static int leveConta(const char *t, const char *o) { int n = 0; for (; (t = strstr(t, o)); t++) n++; return n; }
static void testRedeFraca(int inst) {
  char guardado[sizeof mockServerRaw];
  memcpy(guardado, mockServerRaw, sizeof guardado);
  /* Sem regra, com RD ligado, TorBox desligado e chave escondida: só o RD entra. */
  leveCarregar(inst, "{\"excludedStreamExpressions\":[{\"expression\":\"minha(streams)\",\"enabled\":true}],"
    "\"resultLimits\":{\"global\":20},\"services\":["
    "{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"" LEVE_RD "\"}},"
    "{\"id\":\"torbox\",\"enabled\":false,\"credentials\":{\"apiKey\":\"" LEVE_TB "\"}}],\"big\":9007199254740993}");
  assert(editState.cachedLeveIdx == -1 && editState.cachedLeveChaves == 1 && editState.cachedLimiteGlobal == 20);
  assert(!strcmp(leveEstado(), i18n("Preparar")));
  int putsA = mockPuts;
  acao(); assert(hub4PerguntaAberta());
  assert(strstr(gHub4Perg.cfg.sub, "Real-Debrid") && !strstr(gHub4Perg.cfg.sub, "TorBox") && strstr(gHub4Perg.cfg.sub, "20"));
  assert(!strstr(gHub4Perg.cfg.sub, LEVE_RD));
  /* Cancelar não muda nada. */
  hub4PerguntaCancelar(); assert(!mockLeveGravou[0] && !editPendingCount() && mockPuts == putsA);
  leveConfirmar();
  assert(mockLeveGravou[0] == 1 && !mockLeveGravou[1] && !strcmp(mockLeveChave[0], LEVE_RD));
  assert(mockPuts == putsA + 1 && !editPendingCount() && !editState.hasConflict);
  assert(strstr(mockServerRaw, "minha(streams)") && strstr(mockServerRaw, "9007199254740993") && strstr(mockServerRaw, LEVE_RD));
  assert(leveConta(mockServerRaw, LEVE_MARCA) == 1);
  assert(editState.cachedLeveIdx == 1 && editState.cachedLeveLigada && !strcmp(leveEstado(), i18n("Pronto")));
  assert(!strstr(mensagem, LEVE_RD) && editUndoAvailable(SDL_GetTicks()));
  /* Já pronto: o foco nasce em "Manter"; remover tira só a nossa regra. */
  mudar(FILTROS); foco = 11; putsA = mockPuts; leveConfirmar();
  assert(pagina == FILTROS && mockPuts == putsA && strstr(mockServerRaw, LEVE_MARCA));
  acao(); sendKey(SDLK_RIGHT, 0, leveT += 400u); sendKey(SDLK_RETURN, 0, leveT += 400u); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(!strstr(mockServerRaw, LEVE_MARCA) && strstr(mockServerRaw, "minha(streams)") && editState.cachedLeveIdx == -1);
  /* Regra desligada volta a valer sem duplicar; sem a lista, ela nasce. */
  leveCarregar(inst, "{\"excludedStreamExpressions\":[{\"expression\":\"" LEVE_EXPR "\",\"enabled\":false}]}");
  assert(editState.cachedLeveIdx == 0 && !editState.cachedLeveLigada);
  leveConfirmar(); assert(leveConta(mockServerRaw, LEVE_MARCA) == 1 && editState.cachedLeveLigada);
  leveCarregar(inst, "{\"excludeUncached\":false}");
  leveConfirmar(); assert(editState.cachedLeveIdx == 0 && editState.cachedLeveLigada && !mockLeveGravou[0]);
  /* Chave já no app não é trocada; máscara e modelo não são chave. */
  leveCarregar(inst, "{\"services\":[{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"********************\"}},"
    "{\"id\":\"torbox\",\"enabled\":true,\"credentials\":{\"apiKey\":\"" LEVE_TB "\"}}]}");
  assert(editState.cachedLeveChaves == 2);
  mockLeveOrigem[1] = 1; assert(!leveChavesFaltando());
  leveConfirmar(); assert(!mockLeveGravou[0] && !mockLeveGravou[1] && editState.cachedLeveLigada);
  /* Regra pronta e chave faltando: copia a chave sem gravar no servidor. */
  mockLeveOrigem[1] = 0; mudar(FILTROS); foco = 11; putsA = mockPuts;
  assert(!strcmp(leveEstado(), i18n("Falta a chave")));
  mockLeveRecusa = 1; leveConfirmar(); assert(!mockLeveGravou[1]);
  mockLeveRecusa = 0; foco = 11; leveConfirmar();
  assert(mockLeveGravou[1] == 1 && mockPuts == putsA && !strcmp(mockLeveChave[1], LEVE_TB));
  /* Com rascunho anterior, só entra no rascunho: nada vai sem rever. */
  leveCarregar(inst, "{\"excludeUncached\":false}");
  foco = 0; acao(); assert(editPendingCount() == 1); foco = 11; putsA = mockPuts;
  leveConfirmar(); assert(pagina == REVISAR && editPendingCount() == 2 && mockPuts == putsA);
  editDiscard();
  /* P1: com a gravação em voo, nada na tela promete cancelar. */
  leveCarregar(inst, "{\"excludeUncached\":false}");
  mockPutSegura = 1; acao(); assert(hub4PerguntaAberta());
  sendKey(SDLK_RETURN, 0, leveT += 400u);
  assert(pagina == REVISAR && hub4RevisarEnvioEmVoo() && !hub4PerguntaAberta());
  sendKey(SDLK_RETURN, 0, leveT += 400u);
  assert(!hub4PerguntaAberta() && editPendingCount() == 1);
  hub4RevisarAbrir(); assert(!hub4PerguntaAberta() && gHub4Rev.enviando);
  waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  mockPutSegura = 0;
  assert(!hub4RevisarEnvioEmVoo() && !editPendingCount() && strstr(mockServerRaw, LEVE_MARCA));
  /* Gravação recusada: a linha não diz "Pronto", e OK leva à revisão. */
  leveCarregar(inst, "{\"excludeUncached\":false}");
  mockPutFalha = 1; leveConfirmar(); mockPutFalha = 0;
  assert(!strstr(mockServerRaw, LEVE_MARCA) && editState.cachedLeveLigada && !editState.cachedLeveServidor);
  assert(!strcmp(leveEstado(), i18n("Rascunho")) && !hub4RevisarEnvioEmVoo());
  mudar(FILTROS); foco = 11; acao();
  assert(pagina == REVISAR && hub4PerguntaAberta() && strstr(gHub4Perg.cfg.titulo, "1"));
  sendKey(SDLK_RETURN, 0, leveT += 400u); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(strstr(mockServerRaw, LEVE_MARCA) && !strcmp(leveEstado(), i18n("Pronto")));
  /* Login pelo celular: a senha cifrada do manifesto não pode ir junto da
   * sessão (401); sessão morta no servidor cai para a senha. */
  for (int modo = 1; modo <= 2; modo++) {
    leveCarregar(inst, "{\"excludeUncached\":false}");
    snprintf(configAuth, sizeof configAuth, "%s", "Authorization: Basic dTpw");
    snprintf(configOrigin, sizeof configOrigin, "%s", host);
    snprintf(configApiBase, sizeof configApiBase, "%s", apiBase[0] ? apiBase : host);
    assert(sessScope[0]);
    snprintf(mockCookie, sizeof mockCookie, "%s", "hubsess");
    mockCredencial = modo; mockCredPuts = 0;
    leveConfirmar();
    mockCredencial = 0;
    assert(mockCredPuts == 1 && strstr(mockServerRaw, LEVE_MARCA) && !strcmp(leveEstado(), i18n("Pronto")));
    assert(!!mockCookie[0] == (modo == 1));
    assert(modo == 1 || authMode == AIO_AUTH_BASIC);
    mockCookie[0] = 0; wipeBuf(configAuth, sizeof configAuth);
  }
  /* 403 passageiro não apaga o login do celular, e o aviso não sai com "certo". */
  leveCarregar(inst, "{\"excludeUncached\":false}");
  snprintf(configAuth, sizeof configAuth, "%s", "Authorization: Basic dTpw");
  snprintf(mockCookie, sizeof mockCookie, "%s", "hubsess");
  mockCredencial = 3; leveConfirmar(); mockCredencial = 0;
  assert(mockCookie[0] && !strstr(mockServerRaw, LEVE_MARCA) && mensagem[0] && hub4AvisoErro(mensagem));
  assert(!hub4AvisoErro(i18n("Salvo e verificado · Desfazer disponível por 15 min")) && !hub4AvisoErro(i18n("Enviando…")));
  mockCookie[0] = 0; wipeBuf(configAuth, sizeof configAuth); editDiscard();
  /* Atualizar com 403: ficam o login, o rascunho e o desfazer. Com 401, sai tudo. */
  for (int modo = 3; modo <= 4; modo++) {
    leveCarregar(inst, "{\"excludeUncached\":false}"); leveConfirmar(); assert(editState.hasUndo);
    mudar(FILTROS); foco = 0; acao(); assert(editPendingCount() == 1);
    snprintf(configAuth, sizeof configAuth, "%s", "Authorization: Basic dTpw");
    snprintf(configOrigin, sizeof configOrigin, "%s", host);
    snprintf(configApiBase, sizeof configApiBase, "%s", apiBase[0] ? apiBase : host);
    authMode = AIO_AUTH_SESSION; snprintf(mockCookie, sizeof mockCookie, "%s", "hubsess");
    mockCredencial = modo; atualizarRede(0); iniciarRede(); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks()); mockCredencial = 0;
    assert(snap.http[2] == (modo == 3 ? 403 : 401) && hub4AvisoErro(mensagem));
    assert(!!mockCookie[0] == (modo == 3) && !!configAuth[0] == (modo == 3));
    assert(editPendingCount() == (modo == 3) && !!editState.hasUndo == (modo == 3) && !!editState.r0Json == (modo == 3));
    assert(authMode == (modo == 3 ? AIO_AUTH_SESSION : AIO_AUTH_NONE));
    if (modo == 3) { /* Passou: a próxima leitura volta ao normal sem novo login. */
      atualizarRede(0); iniciarRede(); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
      assert(snap.http[2] == 200 && editState.r0Json && editPendingCount() == 1);
    }
    mockCookie[0] = 0; wipeBuf(configAuth, sizeof configAuth); editDiscard();
  }
  /* Serviços e limites herdados: a chave e o teto daqui não valem. */
  #define LEVE_FILHA(m) "{\"parentConfig\":{\"uuid\":\"u\",\"password\":\"p\",\"mergeStrategies\":{\"filters\":\"override\"" m "}}," \
    "\"resultLimits\":{\"global\":20},\"services\":[{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"" LEVE_RD "\"}}]}"
  leveCarregar(inst, LEVE_FILHA(""));
  assert(!editState.cachedLeveHerda && !editState.cachedLeveChaves && !editState.cachedLimiteGlobal);
  leveCarregar(inst, LEVE_FILHA(",\"services\":\"extend\",\"sorting\":\"override\""));
  assert(editState.cachedLeveChaves == 1 && editState.cachedLimiteGlobal == 20);
  /* Chave que faltou + envio que falhou + descarte: o próximo Aplicar não fala dela. */
  leveCarregar(inst, "{\"services\":[{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"" LEVE_RD "\"}}]}");
  mockLeveRecusa = 1; mockPutFalha = 1; leveConfirmar(); mockPutFalha = 0; mockLeveRecusa = 0;
  assert(leveFaltouChave); editDiscard();
  mudar(FILTROS); foco = 0; acao(); assert(editPendingCount() == 1);
  hub4RevisarDispararEnvioUnico(AIO_OP_APPLY_DRAFT, 0); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(!editPendingCount() && !strstr(mockServerRaw, LEVE_MARCA) && !leveFaltouChave);
  assert(strcmp(gHub4Toast.texto, i18n("Regra salva. A chave não foi copiada para esta TV.")));
  /* Gravação em voo: sair não oferece descartar. */
  leveCarregar(inst, "{\"excludeUncached\":false}");
  mockPutSegura = 1; acao(); sendKey(SDLK_RETURN, 0, leveT += 400u);
  assert(hub4RevisarEnvioEmVoo()); tentarFechar();
  assert(!saindo && !hub4PerguntaAberta() && editPendingCount() == 1);
  waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks()); mockPutSegura = 0;
  assert(strstr(mockServerRaw, LEVE_MARCA));
  /* Filtro que exclui não se chama "apagar". */
  { char rot[96]; dashboardLabel("excludedStreamExpressions", rot, sizeof rot); assert(strstr(rot, i18n("Excluído")) == rot); }
  /* Filha que herda os filtros ignora a própria regra: não se oferece. */
  #define LEVE_PAI "{\"parentConfig\":{\"uuid\":\"u\",\"password\":\"p\""
  static const struct { const char *cfg; int herda; } H[] = {
    { LEVE_PAI "}}", 1 }, { LEVE_PAI ",\"mergeStrategies\":{\"filters\":\"inherit\"}}}", 1 },
    { LEVE_PAI ",\"mergeStrategies\":{\"filters\":\"override\"}}}", 0 },
    { LEVE_PAI ",\"mergeStrategies\":{\"fieldOverrides\":{\"excludedStreamExpressions\":\"extend\"}}}}", 0 },
    { LEVE_PAI ",\"mergeStrategies\":{\"filters\":\"override\",\"fieldOverrides\":{\"excludedStreamExpressions\":\"inherit\"}}}}", 1 },
    { "{\"parentConfig\":null}", 0 } };
  for (size_t i = 0; i < sizeof H / sizeof *H; i++) {
    leveCarregar(inst, H[i].cfg); putsA = mockPuts;
    assert(editState.cachedLeveHerda == H[i].herda);
    assert(!strcmp(leveEstado(), i18n(H[i].herda ? "Herdada" : "Preparar")));
    acao(); assert(hub4PerguntaAberta() == !H[i].herda && mockPuts == putsA);
    if (!H[i].herda) hub4PerguntaCancelar();
  }
  /* AIOStreams sem "enabled" na regra. */
  leveCarregar(inst, "{\"excludeUncached\":false}");
  char verA[sizeof snap.versaoInstancia]; memcpy(verA, snap.versaoInstancia, sizeof verA);
  static const struct { const char *v; int velha; } V[] = { { "2.23.3", 1 }, { "v1.99.0", 1 }, { "2.24.0", 0 }, { "v2.39.5", 0 }, { "3.0.0", 0 }, { "nightly", 0 } };
  for (size_t i = 0; i < sizeof V / sizeof *V; i++) {
    snprintf(snap.versaoInstancia, sizeof snap.versaoInstancia, "%s", V[i].v);
    assert(leveVersaoAntiga() == V[i].velha);
  }
  snprintf(snap.versaoInstancia, sizeof snap.versaoInstancia, "2.23.3");
  acao(); assert(!hub4PerguntaAberta() && !strcmp(leveEstado(), i18n("Indisponível")));
  memcpy(snap.versaoInstancia, verA, sizeof verA);
  /* Religar com a lista mudada na web: conflito, nunca a regra de outra pessoa. */
  leveCarregar(inst, "{\"excludedStreamExpressions\":[{\"expression\":\"" LEVE_EXPR "\",\"enabled\":false}]}");
  acao(); assert(hub4PerguntaAberta());
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{\"excludedStreamExpressions\":[{\"expression\":\"alheia(streams)\",\"enabled\":false},{\"expression\":\"" LEVE_EXPR "\",\"enabled\":false}]}");
  sendKey(SDLK_RETURN, 0, leveT += 400u); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editState.hasConflict && leveConta(mockServerRaw, "\"enabled\":false") == 2 && !strstr(mockServerRaw, "\"enabled\":true"));
  if (hub4PerguntaAberta()) hub4PerguntaCancelar();
  /* Chave só no rascunho não vai para a TV. */
  leveCarregar(inst, "{\"services\":[{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"\"}}]}");
  assert(editSetRawPath("services.0.credentials.apiKey", "\"" LEVE_RD "\""));
  assert(!leveChavesFaltando() && !leveCopiarChaves(1) && !mockLeveGravou[0]);
  editDiscard();
  /* Cópia recusada e regra salva: o aviso sobrevive ao toast da gravação. */
  leveCarregar(inst, "{\"services\":[{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"" LEVE_RD "\"}}]}");
  mockLeveRecusa = 1; leveConfirmar(); mockLeveRecusa = 0;
  assert(strstr(mockServerRaw, LEVE_MARCA) && !mockLeveGravou[0]);
  assert(!strcmp(gHub4Toast.texto, i18n("Regra salva. A chave não foi copiada para esta TV.")) && gHub4Toast.comAcao == 1);
  assert(!strcmp(leveEstado(), i18n("Falta a chave")));
  memcpy(mockServerRaw, guardado, sizeof guardado);
  memset(mockLeveOrigem, 0, sizeof mockLeveOrigem);
  aioui_abrir(inst);
  aioui_atualizar(0.01f, SDL_GetTicks()); waitWorker(); aioui_atualizar(0.01f, SDL_GetTicks());
}
static void testCamposDaInstancia(void) {
  FILE *f = fopen("tests/fixtures/aio_status_campos.json", "rb"); assert(f);
  fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
  char *js = calloc(1, (size_t)n + 1u); assert(js && fread(js, 1, (size_t)n, f) == (size_t)n); fclose(f);
  freeStatusCat();
  editState.statusCat = calloc(1, sizeof *editState.statusCat); assert(editState.statusCat);
  assert(aio_status_catalog(js, editState.statusCat)); free(js);
  const AioStatusCatalog *c = editState.statusCat;
  for (int i = 0; i < c->nPresets; i++) {
    const AioMarketplacePreset *mp = &c->presets[i];
    char elem[8192];
    assert(!mp->optionsOmitidas && buildPresetAddJson(mp, mp->type, mp->name, NULL, elem, sizeof elem));
    for (int j = 0; j < mp->nOptions; j++) {
      assert(!mp->options[j].choicesOmitidas && strcmp(mp->options[j].type, "socials"));
      for (int k = 0; k < mp->options[j].nChoices; k++) assert(!strstr(mp->options[j].choiceLabels[k], "://"));
    }
  }

  /* Lista longa: pt-br e a 100a escolha. Item desconhecido e ordem ficam. */
  campoAbrir("[{\"type\":\"opensubtitles-v3-plus\",\"options\":{\"language\":[\"pt-br\",\"idioma-futuro\",\"ar\"]}}]");
  foco = campoLinha("language"); acao();
  assert(hub3PickerAberto() && hub3Pick.estado.nOpcoes > 100 && hub3Pick.estado.extras == 1);
  assert(!strcmp(hub3Pick.estado.focoId, "pt-br") && hubPickerSelecionadosRascunho(&hub3Pick.estado) == 3);
  campoConcluir();
  assert(campoJson("presets.0.options.language", "[\"pt-br\",\"idioma-futuro\",\"ar\"]"));
  foco = campoLinha("language"); acao();
  campoMarcar("ar"); campoMarcar("en"); campoConcluir();
  assert(campoJson("presets.0.options.language", "[\"pt-br\",\"idioma-futuro\",\"en\"]"));
  /* Limpar e a unica acao que tira o desconhecido. */
  foco = campoLinha("language"); acao();
  hub3Pick.focoPainel = 1; hub3Pick.focoAcao = 1; sendKey(SDLK_RETURN, 0, SDL_GetTicks());
  campoMarcar("pt-br"); campoConcluir();
  assert(campoJson("presets.0.options.language", "[\"pt-br\"]"));

  /* 200 idiomas: CH- pula uma pagina, e o do Brasil grava. */
  campoAbrir("[{\"type\":\"tmdb-addon\",\"options\":{}}]");
  foco = campoLinha("language"); acao();
  assert(hub3PickerAberto() && hub3Pick.estado.nOpcoes == 200);
  int antes = hub3Pick.estado.foco;
  sendKey(SDLK_PAGEDOWN, 0, SDL_GetTicks());
  assert(hub3Pick.estado.foco == antes + 9);
  campoMarcar("pt-BR");
  assert(!hub3PickerAberto() && campoJson("presets.0.options.language", "\"pt-BR\""));

  /* Newznab: `api` e objeto, mesmo se uma versao antiga gravou texto. */
  campoAbrir("[{\"type\":\"newznab\",\"options\":{\"api\":\"texto-antigo\"}}]");
  foco = campoLinha("api.url"); acao();
  assert(hub3PickerAberto());
  campoMarcar("https://api.nzbgeek.info/api");
  assert(campoJson("presets.0.options.api", "{\"url\":\"https://api.nzbgeek.info/api\"}"));
  foco = campoLinha("api.apiKey"); acao();
  assert(entrada == 30); subReceber("chave-de-teste"); entrada = 0;
  assert(campoJson("presets.0.options.api", "{\"url\":\"https://api.nzbgeek.info/api\",\"apiKey\":\"chave-de-teste\"}"));
  capturedText[0] = 0; secoes();
  assert(!strstr(capturedText, "chave-de-teste") && !strstr(capturedText, "https://"));

  campoAbrir("[{\"type\":\"xtream\",\"options\":{}}]");
  foco = campoLinha("login.server"); acao(); subReceber("http://exemplo.invalid:8080"); entrada = 0;
  foco = campoLinha("login.username"); acao(); subReceber("alguem"); entrada = 0;
  assert(campoJson("presets.0.options.login", "{\"server\":\"http://exemplo.invalid:8080\",\"username\":\"alguem\"}"));

  /* Secao nasce com os padroes dos irmaos; numero respeita o limite. */
  campoAbrir("[{\"type\":\"meteor\",\"options\":{}}]");
  foco = campoLinha("yourMedia.enabled"); acao();
  assert(campoJson("presets.0.options.yourMedia",
    "{\"enabled\":true,\"legacyMode\":false,\"sources\":[\"torrent\"],\"showStreams\":false}"));
  campoAbrir("[{\"type\":\"flix-streams\",\"options\":{}}]");
  foco = campoLinha("providers.moreProviders.enable_jellyfin"); assert(foco > 0); acao();
  assert(editReadBool("presets.0.options.providers.moreProviders.enable_jellyfin", 0) == 1);
  assert(editReadBool("presets.0.options.providers.enable_emby", 0) == 1);
  foco = campoLinha("wyzie.wyzie_max_results"); acao(); entrada = 26; subReceber("99");
  assert(campoJson("presets.0.options.wyzie", NULL));
  acao(); entrada = 26; subReceber("12"); entrada = 0;
  assert(campoJson("presets.0.options.wyzie.wyzie_max_results", "12"));
  /* emptyIsUndefined: esvaziar apaga a chave em vez de gravar []. */
  foco = campoLinha("wyzie.wyzie_languages"); acao();
  campoMarcar("en"); campoConcluir();
  assert(campoJson("presets.0.options.wyzie.wyzie_languages", NULL));

  /* Endereco: escolher, digitar e voltar ao padrao. O digitado nao aparece. */
  campoAbrir("[{\"type\":\"comet\",\"options\":{\"url\":\"https://privado.invalid/segredo\"}}]");
  secoes();
  for (int i = 0; i < secN; i++) {
    assert(!strstr(secItem[i].sub, "privado.invalid") && !strstr(secItem[i].val, "privado.invalid"));
    if (secItem[i].id == campoLinha("url")) assert(!strcmp(secItem[i].sub, "Personalizado"));
  }
  foco = campoLinha("url"); acao();
  assert(hub3PickerAberto() && hub3Pick.estado.foco == hub3Pick.idxPersonalizado);
  sendKey(SDLK_RETURN, 0, SDL_GetTicks());
  assert(!hub3PickerAberto() && entrada == 30); entrada = 0;
  assert(campoJson("presets.0.options.url", "\"https://privado.invalid/segredo\""));
  foco = campoLinha("url"); acao(); campoMarcar("https://comet.stremio.ru");
  assert(campoJson("presets.0.options.url", "\"https://comet.stremio.ru\""));
  foco = campoLinha("url"); acao(); campoMarcar("undefined");
  assert(campoJson("presets.0.options.url", NULL));

  /* Google Drive: 1o OK mostra o QR, 2o recebe o codigo. Voltar so fecha o QR. */
  campoAbrir("[{\"type\":\"stremio-gdrive\",\"options\":{}}]");
  foco = campoLinha("refreshToken"); acao();
  assert(subOauthLinha == foco && mockLinkAberto && strstr(mockLinkDestino, "https://accounts.google.com/") == mockLinkDestino);
  assert(subVoltar() && subOauthLinha < 0 && subModo == SUB_FONTES_PRESET_DET);
  acao(); acao();
  assert(subOauthLinha < 0 && entrada == 30); subReceber("codigo-de-teste"); entrada = 0;
  assert(campoJson("presets.0.options.refreshToken", "\"codigo-de-teste\""));

  /* Aviso do add-on se le; nao se edita. */
  campoAbrir("[{\"type\":\"jackett\",\"options\":{}}]");
  foco = campoLinha("aggregateNote"); assert(foco > 0); acao();
  assert(!entrada && !hub3PickerAberto() && campoJson("presets.0.options", "{}"));
  subEditReset(); editDiscard();
}

#endif

static void testCodexR2Regressions(void) {
  Uint32 t = SDL_GetTicks() + 9000u;

  /* ------------------------------------------------------------------------
   * Codex P1-1: Lossless resources checklist with 20 unknown entries
   * (including a >300-byte entry): catalog ON -> catalog OFF preserves all 20
   * byte-for-byte in original order; non-array JSON blocks edit safely.
   * ------------------------------------------------------------------------ */
  {
    char longRes[340];
    memset(longRes, 'x', 320u);
    longRes[320] = '\0';
    char origArr[4096];
    size_t opos = (size_t)snprintf(origArr, sizeof origArr, "[\"stream\"");
    for (int i = 1; i <= 19; i++) {
      opos += (size_t)snprintf(origArr + opos, sizeof origArr - opos, ",\"u%d\"", i);
    }
    opos += (size_t)snprintf(origArr + opos, sizeof origArr - opos, ",\"%s\"]", longRes);

    assert(editSetRawPath("presets.0.options.resources", origArr) == 1);
    openSub(SUB_FONTES_PRESET_DET, 0, 0);
    hub2ResAbrir(0, 6, t);
    assert(hub2Res.check.ativosMask == (1u << HUB_RES_STREAM));
    assert(hub2Res.check.nDesconhecidosTotal == 20);
    hub2ResAlternarLinha(3, t + 50u);  /* catalog ON */
    assert((hub2Res.check.ativosMask & (1u << HUB_RES_CATALOG)) != 0u);
    hub2ResAlternarLinha(3, t + 100u); /* catalog OFF */
    assert((hub2Res.check.ativosMask & (1u << HUB_RES_CATALOG)) == 0u);
    {
      size_t dlen = 0u;
      const char *dsrc = editViewSrc(&dlen);
      AioJsonArena a;
      AioJsonDoc doc;
      assert(aiojson_arena_init(&a, 256u * 1024u));
      assert(aiojson_parse(&a, dsrc, dlen, &doc) == AIOJSON_OK && doc.root);
      const AioJsonNode *rn = aiojson_path(doc.root, "presets.0.options.resources");
      const char *raw = NULL;
      size_t rawLen = 0u;
      assert(rn && rn->type == AIOJSON_ARRAY && aiojson_node_raw(&doc, rn, &raw, &rawLen));
      assert(rawLen == opos && !memcmp(raw, origArr, opos));
      aiojson_arena_free(&a);
    }
    hub2ResFechar();

    /* Malformed / non-array node blocks edit without mutating draft */
    assert(editSetRawPath("presets.0.options.resources", "{\"unexpected\":true}") == 1);
    char *snapBefore = strdup(editState.draftJson);
    hub2ResAbrir(0, 6, t + 150u);
    hub2ResAlternarLinha(3, t + 200u);
    assert(!strcmp(editState.draftJson, snapBefore));
    free(snapBefore);
    hub2ResFechar();
    subEditReset();
    editDiscard();
  }

  /* ------------------------------------------------------------------------
   * Codex P1-2: Confirming Apply during cooldown must NOT leave enviando=1
   * stuck; once cooldown expires, confirming again dispatches the PUT.
   * ------------------------------------------------------------------------ */
  {
    assert(editToggleBool("failover.enabled") == 1);
    assert(editPendingCount() > 0);
    mudar(REVISAR);
    const char *ep = apiBase[0] ? apiBase : host;
    rateCooldownSet(ep, 2, 30, SDL_GetTicks());
    int putsBefore = reqPut;
    hub4RevisarAbrir();
    assert(hub4PerguntaAberta());
    sendKey(SDLK_RETURN, 0, t + 300u); /* Confirmar Aplicar agora sob cooldown */
    assert(gHub4Rev.enviando == 0);
    assert(reqPut == putsBefore);

    /* Expirar cooldown -> confirmar novamente despacha PUT e marca enviando=1 */
    rateCooldownClear(ep);
    if (!hub4PerguntaAberta()) hub4RevisarAbrir();
    assert(hub4PerguntaAberta());
    sendKey(SDLK_RETURN, 0, t + 400u);
    assert(gHub4Rev.enviando == 1 || reqPut > putsBefore);
    waitWorker();
    assert(reqPut == putsBefore + 1);
    assert(gHub4Rev.enviando == 0);
  }

  /* ------------------------------------------------------------------------
   * Codex P2-1: NNTP URI format round-trips maxConnections (/30) losslessly
   * and blocks non-representable isBackup toggle honestly; object format
   * round-trips both maxConnections and isBackup.
   * ------------------------------------------------------------------------ */
  {
    char uri10[256], uri30[256];
    nntpCredUri(uri10, sizeof uri10, "user1", "pw123", "news.eweka.nl:563/10");
    nntpCredUri(uri30, sizeof uri30, "user1", "pw123", "news.eweka.nl:563/30");
    char serverArr[320];
    snprintf(serverArr, sizeof serverArr, "[\"%s\"]", uri10);
    assert(editSetRawPath("services.1.credentials.servers", serverArr) == 1);
    assert(hub3NntpAbrir(1, "services.1.credentials.servers") == 1);
    assert(hub3Nntp.formatoUri == 1 && hub3Nntp.lista.count == 1);
    assert(hub3Nntp.lista.itens[0].maxConnections == 10 && hub3Nntp.lista.itens[0].isBackup == 0);

    hub3NntpAbrirEditor(0);
    hub3NntpAplicarTextoCampo(HUB3_NNTP_CAMPO_CONEXOES, "30");
    assert(hub3Nntp.editBuf.maxConnections == 30);

    /* Attempt to toggle Prioridade (isBackup) on URI server -> blocked honestly */
    hub3Nntp.editCampo = HUB3_NNTP_CAMPO_PRIORIDADE;
    sendKey(SDLK_RETURN, 0, t + 500u);
    assert(hub3Nntp.editBuf.isBackup == 0);
    hub3NntpFechar();

    /* Reopen from draft and verify /30 persisted losslessly */
    assert(editState.draftJson && strstr(editState.draftJson, uri30));
    assert(hub3NntpAbrir(1, "services.1.credentials.servers") == 1);
    assert(hub3Nntp.lista.count == 1 && hub3Nntp.lista.itens[0].maxConnections == 30);
    hub3NntpFechar();

    /* Object format round-trips both maxConnections and isBackup */
    assert(editSetRawPath("services.1.credentials.servers",
                          "[{\"host\":\"news.obj.example\",\"port\":563,\"ssl\":true,"
                          "\"username\":\"u\",\"password\":\"p\",\"maxConnections\":10,\"isBackup\":false}]") == 1);
    assert(hub3NntpAbrir(1, "services.1.credentials.servers") == 1);
    assert(hub3Nntp.formatoUri == 0 && hub3Nntp.lista.count == 1);
    hub3NntpAbrirEditor(0);
    hub3NntpAplicarTextoCampo(HUB3_NNTP_CAMPO_CONEXOES, "30");
    hub3Nntp.editCampo = HUB3_NNTP_CAMPO_PRIORIDADE;
    sendKey(SDLK_RETURN, 0, t + 600u);
    assert(hub3Nntp.editBuf.isBackup == 1);
    hub3NntpFechar();
    assert(hub3NntpAbrir(1, "services.1.credentials.servers") == 1);
    assert(hub3Nntp.lista.itens[0].maxConnections == 30 && hub3Nntp.lista.itens[0].isBackup == 1);
    hub3NntpFechar();

    /* Mixed URI/object entries keep their own formats; unknown fields and
       unrecognized entries survive an unrelated edit byte-for-byte. */
    char mixedServers[1024];
    snprintf(mixedServers, sizeof mixedServers, "%s%s%s%s%s%s%s",
      "[{\"host\":\"news.obj.example\",\"port\":563,\"tls\":false,"
      "\"user\":\"u\",\"pass\":\"p\",\"connections\":10,"
      "\"backup\":true,\"futureField\":{\"keep\":42}},",
      "\"nntps://", "u2", ":", "p2", "@news.uri.example:563/20\"",
      ",{\"unparsed\":1}]");
    assert(editSetRawPath("services.1.credentials.servers", mixedServers) == 1);
    assert(hub3NntpAbrir(1, "services.1.credentials.servers") == 1);
    assert(hub3Nntp.lista.count == 2);
    hub3NntpAbrirEditor(0);
    hub3NntpAplicarTextoCampo(HUB3_NNTP_CAMPO_CONEXOES, "30");
    hub3NntpFechar();
    assert(strstr(editState.draftJson, "\"futureField\":{\"keep\":42}"));
    assert(strstr(editState.draftJson, "\"connections\":30"));
    assert(strstr(editState.draftJson, "\"tls\":false"));
    assert(strstr(editState.draftJson, "news.uri.example:563/20"));
    assert(strstr(editState.draftJson, "{\"unparsed\":1}"));
    editDiscard();
  }

  /* ------------------------------------------------------------------------
   * Codex P2-2: Template modal in SUB_AV_COMMUNITY must advance ONCE per
   * frame: in reduced motion (120 ms linear), dt=0.030f gives alfa=0.250 +/- 0.01.
   * ------------------------------------------------------------------------ */
  {
    mudar(AVANCADO);
    openSub(SUB_AV_COMMUNITY, 0, 0);
    if (!editState.communityList || editState.communityList->count == 0) {
      startQueryPedidoArg(AIO_OP_COMMUNITY_LIST, "templates");
      waitWorker();
    }
    assert(editState.communityList && editState.communityList->count > 0);
    mockReducedMotion = 1;
    hub4PerguntaReset();
    assert(hub4TmplAbrirPrevia(&editState.communityList->items[0], NULL, 0u) == 1);
    assert(hub4PerguntaAberta() && gHub4Perg.anim.alfa == 0.0f);
    aioui_atualizar(0.030f, t + 700u);
    assert(fabsf(gHub4Perg.anim.alfa - 0.250f) <= 0.01f);
    hub4PerguntaReset();
    mockReducedMotion = 0;
    subEditReset();
  }
}

static void assertValidUtf8(const char *s) {
  assert(s != NULL);
  const unsigned char *p = (const unsigned char *)s;
  while (*p) {
    if ((*p & 0x80u) == 0x00u) {
      p += 1;
    } else if ((*p & 0xE0u) == 0xC0u) {
      assert(p[1] && (p[1] & 0xC0u) == 0x80u);
      p += 2;
    } else if ((*p & 0xF0u) == 0xE0u) {
      assert(p[1] && (p[1] & 0xC0u) == 0x80u);
      assert(p[2] && (p[2] & 0xC0u) == 0x80u);
      p += 3;
    } else if ((*p & 0xF8u) == 0xF0u) {
      assert(p[1] && (p[1] & 0xC0u) == 0x80u);
      assert(p[2] && (p[2] & 0xC0u) == 0x80u);
      assert(p[3] && (p[3] & 0xC0u) == 0x80u);
      p += 4;
    } else {
      assert(!"invalid UTF-8 lead byte");
    }
  }
}

static void testCodexR3Regressions(void) {
  Uint32 t = SDL_GetTicks() + 12000u;

  /* ------------------------------------------------------------------------
   * Codex R3 P2-1: NNTP URI editor round-trip with reserved chars in password
   * ("has/" "slash@: ?#%") and bracketed IPv6 without port ([2001:db8::1]/30).
   * ------------------------------------------------------------------------ */
  {
    char serverArr[320];
    char uri6[256];
    nntpCredUri(uri6, sizeof uri6, "user", "has%2Fslash", "[2001:db8::1]/30");
    snprintf(serverArr, sizeof serverArr, "[\"%s\",\"nntps://[2001:db8::1]\"]", uri6);
    assert(editSetRawPath("services.1.credentials.servers", serverArr) == 1);
    assert(hub3NntpAbrir(1, "services.1.credentials.servers") == 1);
    assert(hub3Nntp.formatoUri == 1 && hub3Nntp.lista.count == 2);
    assert(!strcmp(hub3Nntp.lista.itens[0].host, "2001:db8::1"));
    assert(hub3Nntp.lista.itens[0].port == 563 && hub3Nntp.lista.itens[0].maxConnections == 30);
    assert(!strcmp(hub3Nntp.lista.itens[0].password, "has/" "slash"));
    assert(!strcmp(hub3Nntp.lista.itens[1].host, "2001:db8::1"));
    assert(hub3Nntp.lista.itens[1].port == 563 && hub3Nntp.lista.itens[1].maxConnections == 10);

    hub3NntpAbrirEditor(0);
    hub3NntpAplicarTextoCampo(HUB3_NNTP_CAMPO_SENHA, "has/" "slash@: ?#%");
    hub3NntpFechar();

    /* Reopen from saved draft JSON and confirm full lossless round-trip */
    assert(hub3NntpAbrir(1, "services.1.credentials.servers") == 1);
    assert(hub3Nntp.lista.count == 2);
    assert(!strcmp(hub3Nntp.lista.itens[0].host, "2001:db8::1"));
    assert(!strcmp(hub3Nntp.lista.itens[0].password, "has/" "slash@: ?#%"));
    assert(hub3Nntp.lista.itens[0].maxConnections == 30 && hub3Nntp.lista.itens[0].port == 563);
    assert(!strcmp(hub3Nntp.lista.itens[1].host, "2001:db8::1"));
    assert(hub3Nntp.lista.itens[1].maxConnections == 10 && hub3Nntp.lista.itens[1].port == 563);
    hub3NntpFechar();
    editDiscard();
  }

  /* ------------------------------------------------------------------------
   * Codex R3 P2-2: pthread_create() failure (EAGAIN) in dispatchPedido() must
   * propagate 0 through startMutationPedido(), reset ocupado=0, keep enviando=0
   * and leak zero memory under ASan/LSan.
   * ------------------------------------------------------------------------ */
  {
    assert(editToggleBool("failover.enabled") == 1);
    assert(editPendingCount() > 0);
    mudar(REVISAR);
    rateCooldownClear(apiBase[0] ? apiBase : host);
    int putsBefore = reqPut;

    mockFailPthreadCreate = 1;
    assert(startMutationPedido(AIO_OP_APPLY_DRAFT, 0) == 0);
    assert(ocupado == 0);
    assert(gHub4Rev.enviando == 0);
    assert(reqPut == putsBefore);

    /* Confirming Apply through hub4Revisar modal under EAGAIN must not stick enviando=1 */
    hub4RevisarAbrir();
    assert(hub4PerguntaAberta());
    sendKey(SDLK_RETURN, 0, t + 100u);
    assert(ocupado == 0);
    assert(gHub4Rev.enviando == 0);
    assert(reqPut == putsBefore);

    /* Clear EAGAIN -> next confirmation succeeds cleanly */
    mockFailPthreadCreate = 0;
    if (!hub4PerguntaAberta()) hub4RevisarAbrir();
    assert(hub4PerguntaAberta());
    sendKey(SDLK_RETURN, 0, t + 200u);
    waitWorker();
    assert(reqPut == putsBefore + 1);
    assert(ocupado == 0);
    assert(gHub4Rev.enviando == 0);
    subEditReset();
  }

  /* ------------------------------------------------------------------------
   * Codex R3 P3-1: UTF-8-safe truncation in hub4CopiarUtf8Seguro() and
   * hub4FormatarValorDiff() for 2-byte ('é'), 3-byte ('李') and 4-byte (emoji).
   * ------------------------------------------------------------------------ */
  {
    /* 40x 'é' (0xC3 0xA9, 80 bytes) in 64-byte buffer -> 62 bytes (31x 'é'), never ending in 0xC3 */
    char fortyE[128] = "";
    for (int i = 0; i < 40; i++) strcat(fortyE, "\xC3\xA9");
    char out64[64];
    size_t nE = hub4CopiarUtf8Seguro(out64, sizeof out64, fortyE);
    assert(nE == 62u && strlen(out64) == 62u);
    assert((unsigned char)out64[61] == 0xA9u);
    assertValidUtf8(out64);

    /* JSON array path (itemBuf[64] inside hub4FormatarValorDiff) + non-array path */
    char arrJson[256];
    char out96[96];
    snprintf(arrJson, sizeof arrJson, "[\"%s\"]", fortyE);
    hub4FormatarValorDiff("preferredLanguages", arrJson, out96, sizeof out96);
    assert(strlen(out96) == 62u && (unsigned char)out96[61] == 0xA9u);
    assertValidUtf8(out96);
    hub4FormatarValorDiff("custom.note", fortyE, out64, sizeof out64);
    assert(strlen(out64) == 62u && (unsigned char)out64[61] == 0xA9u);
    assertValidUtf8(out64);

    /* 3-byte codepoint: '李' (0xE6 0x9D 0x8E) at all offsets mod 3 */
    char cjk0[128] = "";
    char cjk1[128] = "a";
    char cjk2[128] = "ab";
    for (int i = 0; i < 25; i++) {
      strcat(cjk0, "\xE6\x9D\x8E");
      strcat(cjk1, "\xE6\x9D\x8E");
      strcat(cjk2, "\xE6\x9D\x8E");
    }
    assert(hub4CopiarUtf8Seguro(out64, sizeof out64, cjk0) == 63u);
    assertValidUtf8(out64);
    assert(hub4CopiarUtf8Seguro(out64, sizeof out64, cjk1) == 61u);
    assertValidUtf8(out64);
    assert(hub4CopiarUtf8Seguro(out64, sizeof out64, cjk2) == 62u);
    assertValidUtf8(out64);
    snprintf(arrJson, sizeof arrJson, "[\"%s\"]", cjk1);
    hub4FormatarValorDiff("preferredLanguages", arrJson, out96, sizeof out96);
    assert(strlen(out96) == 61u);
    assertValidUtf8(out96);

    /* 4-byte codepoint: '😀' (0xF0 0x9F 0x98 0x80) at all offsets mod 4 */
    char emo0[128] = "";
    char emo1[128] = "a";
    char emo2[128] = "ab";
    char emo3[128] = "abc";
    for (int i = 0; i < 20; i++) {
      strcat(emo0, "\xF0\x9F\x98\x80");
      strcat(emo1, "\xF0\x9F\x98\x80");
      strcat(emo2, "\xF0\x9F\x98\x80");
      strcat(emo3, "\xF0\x9F\x98\x80");
    }
    assert(hub4CopiarUtf8Seguro(out64, sizeof out64, emo0) == 60u);
    assertValidUtf8(out64);
    assert(hub4CopiarUtf8Seguro(out64, sizeof out64, emo1) == 61u);
    assertValidUtf8(out64);
    assert(hub4CopiarUtf8Seguro(out64, sizeof out64, emo2) == 62u);
    assertValidUtf8(out64);
    assert(hub4CopiarUtf8Seguro(out64, sizeof out64, emo3) == 63u);
    assertValidUtf8(out64);
    snprintf(arrJson, sizeof arrJson, "[\"%s\"]", emo0);
    hub4FormatarValorDiff("preferredLanguages", arrJson, out96, sizeof out96);
    assert(strlen(out96) == 60u);
    assertValidUtf8(out96);

    /* Multi-item array truncating across out[64] stays valid UTF-8 */
    snprintf(arrJson, sizeof arrJson, "[\"ok\",\"%s\"]", emo0);
    hub4FormatarValorDiff("preferredLanguages", arrJson, out64, sizeof out64);
    assertValidUtf8(out64);

    /* Tiny capacities never emit partial codepoint */
    char tiny[4];
    assert(hub4CopiarUtf8Seguro(tiny, 1u, "\xC3\xA9") == 0u && tiny[0] == '\0');
    assert(hub4CopiarUtf8Seguro(tiny, 2u, "\xC3\xA9") == 0u && tiny[0] == '\0');
    assert(hub4CopiarUtf8Seguro(tiny, 4u, "\xF0\x9F\x98\x80") == 0u && tiny[0] == '\0');
  }
}
#else
static void testReadOnlyWgt(void) {
  assert(hubReadOnlyWgt() == 1);
  assert(!aio_transporte_permite_edicao());
  Uint32 t = SDL_GetTicks() + 1000u;

  /* HUB-2 Marketplace & Resources blocked in .wgt */
  int idxComet = findStatusPreset("comet");
  assert(idxComet >= 0);
  assert(hubMpPodeAdicionar(&editState.statusCat->presets[idxComet], NULL, 0, hubReadOnlyWgt()) ==
         HUB_MP_ADD_SOMENTE_LEITURA);
  hub2ResAbrir(0, 6, t);
  unsigned maskAntes = hub2Res.check.ativosMask;
  hub2ResAlternarLinha(3, t + 50u);
  assert(hub2Res.check.ativosMask == maskAntes);
  hub2ResFechar();

  /* HUB-3 Picker, NNTP, Proxy blocked in .wgt */
  const AioMarketplacePreset *mp = &editState.statusCat->presets[findStatusPreset("torrentio")];
  const char *selReg[1] = {"r2"};
  assert(hub3PickerAbrir("presets.0.options.region", "Torrentio", &mp->options[0], 0, selReg, 1));
  sendKey(SDLK_DOWN, 0, t + 100u);
  sendKey(SDLK_RETURN, 0, t + 200u);
  {
    char rv[32] = "";
    assert(editReadStr("presets.0.options.region", rv, sizeof rv, NULL) && !strcmp(rv, "r2"));
  }
  hub3PickerFechar();

  HubNntpLista ne;
  hubNntpListaIniciar(&ne);
  HubNntpServidor sv = {0};
  snprintf(sv.host, sizeof sv.host, "news.example.invalid");
  sv.port = 563; sv.ssl = 1; sv.maxConnections = 10;
  assert(hubNntpListaAdicionar(&ne, &sv, hubReadOnlyWgt()) == HUB_NNTP_ERR_SOMENTE_LEITURA);

  openSub(SUB_AV_PROXY, 0, 0);
  hub3Px.foco = HUB3_PX_FAILOVER_EN;
  sendKey(SDLK_RETURN, 0, t + 300u);
  assert(editReadBool("failover.enabled", 0) == 0);
  hub3ProxyFechar();
  subEditReset();

  /* HUB-4 Template import & Revisar apply blocked in .wgt */
  AioCommunityItem it = {.id = "c1", .name = "Safe", .hasConfig = 1};
  snprintf(it.configJson, sizeof it.configJson, "%s", "{\"preferredLanguages\":[\"Portuguese\"]}");
  assert(editSafeImportCommunityItem(&it) == 0);
  assert(editPendingCount() == 0);
}
#endif

int main(void) {
  seedInstance();
#ifdef WAVE_HUB_WGT
  testReadOnlyWgt();
  puts("hub_aiostreams_completo (.wgt read-only): HUB-1..4 guards PASS");
#else
  testHubCompanionLayout();
  testHub1GapsAndMotion();
  testHub2MarketplaceAndResources();
  testHub3PickerNntpProxyHealth();
  testHub4TemplatesRevisarAndPair();
  testCodexR2Regressions();
  testCodexR3Regressions();
  testCamposDaInstancia();
  testRedeFraca(0);
  puts("hub_aiostreams_completo: HUB-1..4 + MV-01..10 + Codex R2/R3 regressions PASS");
#endif
  return 0;
}
