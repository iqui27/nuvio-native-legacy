// Wave 5 UI + Avancado editors, proxy.forced, safe community import, redaction & .wgt test (ASan+UBSan).
#include "../src/aiostreamsui.c"
/* As cenas tem unidade propria (aiohub_pecas.c); aqui so importa que sejam pedidas. */
#include "aiohub_pecas.h"
static int cenaTipo;
void hubpeca_desenhar(const HubPeca *p, GfxRect r, float a) { (void)r; (void)a; cenaTipo = p->tipo; }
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
int ajustes_player_foco, gfx_foco_sem_sombra;
int ajustes_foco_estilo(void) { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
void gfx_foco_area_limpar(void) { }
void gfx_foco_pintar(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; (void)f; (void)a; }


static int keyboardResult, keyboardMasked, keyboardType, p2p, activeProfile = 1;
static char lastKeyboardTitle[128], lastKeyboardInitial[256];
static const char *keyboardText = "";
static int mockPhoneAvailable, mockPhoneOpened, mockPhoneServer, mockPhoneServerFail, mockQrDraws;
static char mockPhoneBuf[512];
static char capturedText[32768], mockServerRaw[24576], mockCookie[256];
static int mockServerUserPut, mockServerUserDelete, reqTotal;
static int reqStatus, reqSyncResolve, reqVariantsEval, reqCommunity, reqHealth, reqFormat, reqCatalogs;
static AddonRemoto mockAddons[4];
static int mockAddonsN;
static AddonAioRequest mockHist[4];
static int mockHistN;
static Stream traceStream;

int fontefalha_filtro_ativo(void) { return 0; }
void fontefalha_filtro(FonteFiltroConfig *saida) { if (saida) memset(saida, 0, sizeof *saida); }
int ajustes_tamanho_max_gb(void) { return 0; }
int gfx_vidro_sem_aro = 0;
int gfx_vidro_camada = 0;
GLuint gfx_modal_blur_obter(void) { return 0; }
void gfx_vidro_cobrir(void) {}
GLuint gfx_vidro_fonte_fixa(GLuint tex) { return tex; }
int aiopair_start(const char *s) { (void)s; return 1; }
int aiopair_start_escopo(const char *s, const char *b) { (void)s; (void)b; return 1; }
void aiopair_close(void) { }
int aiopair_state(char *s, size_t n) { if (n) s[0] = 0; return AIOPAIR_UNAVAILABLE; }
int aiopair_expected_origin(char *o, size_t n) { snprintf(o, n, "%s", host); return o[0] != 0; }
int aiopair_take(char *a, size_t n, char *o, size_t no) { (void)a; (void)n; (void)o; (void)no; return 0; }
uint32_t aiopair_generation(void) { return 1u; }
int aiopair_remaining_s(uint32_t agora) { (void)agora; return 270; }
void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = .9f; }
float ajustes_acento_tinta(float *r, float *g, float *b) { ajustes_acento(r, g, b); return .071f; }
void plrui_material(GfxRect r, float radius, int modal, float a) { (void)r; (void)radius; (void)modal; (void)a; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0}; }
void gfx_recorte_voltar(GfxRecorteAnt r) { (void)r; }
float gfx_opacidade_grupo = 1;
float gfx_escala_txt(void) { return 1; }
float gfx_escala_txt_entrar(void) { return 1; }
void gfx_escala_sair(float s) { (void)s; }
int ajustes_vidro(void) { return 0; }
float gfx_vidro_opacidade(void) { return 1; }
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
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;  }
TxtEstilo txt_papel(int corpo, int peso) { (void)peso; return corpo >= 28 ? TXT_ILHA_TITULO : TXT_ILHA_SUB; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)e; (void)r; (void)g; (void)b; (void)a; captureText(s); return (TxtLinha){0}; }
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { (void)e; (void)r; (void)g; (void)b; (void)a; (void)w; captureText(s); return (TxtLinha){0}; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) { (void)l; (void)x; (void)y; (void)alpha; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float alpha) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)alpha; }
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n, float x, float yc, int alinhaDir, float a) { (void)x; (void)yc; (void)alinhaDir; (void)a; for (int i = 0; i < n; i++) { if (teclas) captureText(teclas[i]); if (rotulos) captureText(rotulos[i]); } return 0; }
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a) { (void)cx; (void)cy; (void)d; (void)cinza; (void)agora; (void)a; }
void gfx_textura(GfxRect r, GLuint t) { (void)r; (void)t; }
GLuint tex_obter_hero(const char *p) { (void)p; return 0; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
void txt_desenhar(TxtLinha l, float x, float y) { (void)l; (void)x; (void)y; }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float leading, float alpha, int lines) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)alpha; (void)lines;
  captureText(s);
  return leading;
}
float botao_largura(const char *s, const char *icon, int primary) { (void)s; (void)icon; (void)primary; return 200; }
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
  return 20;
}
int stream_n(void) { return 0; }
int stream_lista_do_alvo(const char *id) { (void)id; return 0; }
const Stream *stream_item(int i) { (void)i; return &traceStream; }
void stream_inspecao_ordem(int *r, int n) { (void)r; (void)n; }
int celular_abrir_link(const char *t, const char *d) { (void)t; (void)d; return 0; }
int addons_n(void) { return mockAddonsN; }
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
const char *perfis_dono(void) { return "w5-user"; }
int sync_guardar_addon_instalado(int indice) { (void)indice; return 1; }
unsigned addons_versao(void) { return 1; }
const char *addons_nome(int i) { return (i >= 0 && i < mockAddonsN) ? mockAddons[i].nome : ""; }
const char *addons_id_manifesto(int i) { (void)i; return ""; }
const char *addons_base(int i) { return (i >= 0 && i < mockAddonsN) ? mockAddons[i].url : ""; }
int addons_adicionar(const char *n, const char *u) {
  if (mockAddonsN >= 4) return 0;
  snprintf(mockAddons[mockAddonsN].nome, sizeof mockAddons[0].nome, "%s", n);
  snprintf(mockAddons[mockAddonsN].url, sizeof mockAddons[0].url, "%s", u);
  mockAddons[mockAddonsN].ativo = 1;
  mockAddonsN++;
  return 1;
}
int perfis_ativo(void) { return activeProfile; }
const char *sessao_usuario(void) { return "w5-user"; }
int sessao_logada(void) { return 0; }
int addons_perfil_da_lista(void) { return 0; }
int addons_ativo(int i) { (void)i; return 1; }
int sessao_identidade_local_copiar(char *user, size_t nu, char *dst, size_t n) {
  (void)user; (void)nu; (void)dst; (void)n; return 0;
}
void sessao_token_recusado(const char *tok) { (void)tok; }
int nuvem_pronta(void) { return 0; }
char *nuvem_post(const char *c, const char *b, const char *t, int *s) { (void)c; (void)b; (void)t; (void)s; return NULL; }
const char *i18n(const char *s) { return s; }
void teclado_contexto(const char *kicker) { (void)kicker; }
void teclado_abrir_com(const char *t, const char *d, int m, const char *a, const char *i) {
  (void)d; (void)m; (void)a;
  snprintf(lastKeyboardTitle, sizeof lastKeyboardTitle, "%s", t ? t : "");
  snprintf(lastKeyboardInitial, sizeof lastKeyboardInitial, "%s", i ? i : "");
}
void teclado_mascarar(int v) { keyboardMasked = v; }
void teclado_tipo(int tipo) { keyboardType = tipo; }
void teclado_permitir_vazio(int permitir) { (void)permitir; }
void teclado_segredo(int liga) { (void)liga; }
int teclado_aberto(void) { return 0; }
void teclado_evento(const SDL_Event *e) { (void)e; }
void teclado_atualizar(float d, Uint32 a) { (void)d; (void)a; }
int teclado_resultado(void) { int r = keyboardResult; keyboardResult = 0; return r; }
const char *teclado_texto(void) { return keyboardText; }
void teclado_esquecer(void) { keyboardText = ""; }
int celular_disponivel(void) { return mockPhoneAvailable; }
int celular_abrir(const char *t) { (void)t; mockPhoneServer = mockPhoneAvailable && !mockPhoneServerFail; return mockPhoneServer; }
void celular_fechar(void) { mockPhoneServer = 0; }
int celular_estado(void) { return mockPhoneServer ? CEL_ESPERANDO : CEL_PARADO; }
int celular_pegar(char *d, size_t n) {
  if (!mockPhoneBuf[0]) return 0;
  snprintf(d, n, "%s", mockPhoneBuf);
  mockPhoneBuf[0] = 0;
  return 1;
}
const char *celular_url(void) { return mockPhoneAvailable ? "http://192.168.1.99:47802/SECRETTOKEN" : ""; }
float celb_qr_lado(void) { return 64; }
void celb_qr_desenhar(const char *u, float x, float y, float a) { (void)x; (void)y; (void)a; if (u && *u) mockQrDraws++; }
int celb_abrir_embutido(int d, const char *t) { (void)d; mockPhoneOpened = mockPhoneAvailable; mockPhoneServer = mockPhoneAvailable && !mockPhoneServerFail; (void)celular_abrir(t); return mockPhoneAvailable; }
int celb_embutido(int d) { (void)d; return mockPhoneOpened; }
void celb_desenhar_em(int d, GfxRect r, float a) { (void)d; (void)r; (void)a; if (mockPhoneOpened) mockQrDraws++; }
int celb_pegar(int d, char *dst, size_t n) { (void)d; if (!mockPhoneOpened) return 0; int ok = celular_pegar(dst, n); if (ok) { mockPhoneOpened = 0; mockPhoneServer = 0; } return ok; }
void celb_fechar_dono(int d) { (void)d; mockPhoneOpened = 0; mockPhoneServer = 0; }
void gfx_transformar(float ox, float oy, float s, float dx, float dy) { (void)ox; (void)oy; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) { }
float gfx_px_por_unidade(void) { return 1.0f; }
int gfx_snap_ativo(void) { return 0; }
int gfx_mini_ativo(void) { return 0; }
int gfx_mini_alvo(GfxMini *m, int w, int h) { (void)m; (void)w; (void)h; return 0; }
void gfx_mini_comecar(GfxMini *m, float x0, float y0, float esc) { (void)m; (void)x0; (void)y0; (void)esc; }
void gfx_mini_terminar(void) {}
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raioPx, float a) { (void)m; (void)r; (void)raioPx; (void)a; }
void gfx_mini_liberar(GfxMini *m) { (void)m; }
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; }
void gfx_sem_girar(void) { }
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_p2p_ligado(void) { return p2p; }
int ajustes_animacoes_reduzidas_usuario(void) { return 0; }
void ajustes_definir_p2p_ligado(int v) { p2p = v; }
int debrid_origem(const char *s) { (void)s; return 0; }
int ajustes_debrid_celular(const char *s, const char *k) { (void)s; (void)k; return 0; }
int fil_n(void) { return 0; }
int fil_linha_oculta(int i) { (void)i; return 0; }
const char *fil_chave(int i) { (void)i; return ""; }
void fil_alternar(int i) { (void)i; }
int fil_mover(int i, int d) { (void)i; (void)d; return 0; }
const char *ling_nome(const char *c) { return c ? c : ""; }
static char testMockLeg1[16] = "pt", testMockLeg2[16] = "en";
const char *ling_legenda(void) { return testMockLeg1; }
const char *ling_legenda2(void) { return testMockLeg2; }
void ling_local_legenda(const char *v) { snprintf(testMockLeg1, sizeof testMockLeg1, "%s", v ? v : ""); }
void ling_local_legenda2(const char *v) { snprintf(testMockLeg2, sizeof testMockLeg2, "%s", v ? v : ""); }
void desc_remontar_fileiras(void) { }
void desc_repetir(void) { }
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

int rede_pedir(const RedePedido *p, RedeResposta *r) {
  reqTotal++;
  memset(r, 0, sizeof *r);
  r->status = 200;
  r->erro = REDE_OK;
  if (strstr(p->url, "manifest.json")) {
    r->corpo = strdup("{\"id\":\"aiostreams.w5\",\"name\":\"AIO W5 Mock\",\"version\":\"2.38.1\",\"resources\":[\"stream\",\"catalog\"],\"catalogs\":[]}");
  } else if (strstr(p->url, "/api/v1/status")) {
    reqStatus++;
    r->corpo = strdup(
      "{\"success\":true,\"data\":{\"version\":\"2.38.1\",\"channel\":\"stable\","
      "\"settings\":{\"searchApiDisabled\":false,\"allowP2P\":true,\"proxy\":{\"enabled\":true,\"forced\":false,\"id\":\"mediaflow\"}},"
      "\"limits\":{\"maxAddons\":25,\"maxSize\":10485760,\"maxFilters\":120,\"maxCatalogs\":40,\"maxMergedCatalogs\":12},"
      "\"services\":[{\"id\":\"realdebrid\",\"name\":\"Real-Debrid\",\"credentials\":[{\"id\":\"apiKey\",\"name\":\"API Key\",\"type\":\"password\",\"secret\":true}]}],"
      "\"presets\":[]}}");
  } else if (strstr(p->url, "/api/v1/user/session")) {
    if (p->metodo && !strcmp(p->metodo, "DELETE")) { mockServerUserDelete++; mockCookie[0] = 0; r->corpo = strdup("{\"success\":true}"); }
    else { r->cabecalhos = strdup("Set-Cookie: aiostreams.config-session=w5sess; HttpOnly\r\n"); r->corpo = strdup("{\"success\":true}"); }
  } else if (strstr(p->url, "/api/v1/user") && !strstr(p->url, "/api/v1/user/variants/evaluate") && !strstr(p->url, "/api/v1/user/health-checks/test")) {
    if (p->metodo && !strcmp(p->metodo, "PUT")) {
      mockServerUserPut++;
      if (p->corpo && p->n_corpo > 10) {
        const char *c = (const char *)p->corpo, *cfg = strstr(c, "\"config\":");
        if (cfg) {
          cfg += 9;
          size_t rem = p->n_corpo - (size_t)(cfg - c);
          while (rem > 0 && cfg[rem - 1] != '}') rem--;
          if (rem > 0) rem--;
          if (rem >= sizeof mockServerRaw) rem = sizeof mockServerRaw - 1;
          memcpy(mockServerRaw, cfg, rem);
          mockServerRaw[rem] = 0;
        }
      }
      r->corpo = strdup("{\"success\":true,\"data\":{\"uuid\":\"u-w5\"}}");
    } else {
      size_t sz = strlen(mockServerRaw) + 96;
      r->corpo = malloc(sz);
      snprintf(r->corpo, sz, "{\"success\":true,\"data\":{\"uuid\":\"u-w5\",\"userData\":%s}}", mockServerRaw);
    }
  } else if (strstr(p->url, "/api/v1/sync/resolve")) {
    reqSyncResolve++;
    r->corpo = strdup("{\"success\":true,\"data\":{\"resolved\":true,\"count\":2,\"items\":[{\"name\":\"4K HDR\",\"pattern\":\"(?i)hdr\"},{\"expression\":\"cached == true\",\"enabled\":true}]}}");
  } else if ((strstr(p->url, "/api/v1/variants/evaluate") || strstr(p->url, "/api/v1/user/variants/evaluate"))) {
    reqVariantsEval++;
    r->corpo = strdup("{\"success\":true,\"data\":{\"matched\":\"Living TV\",\"variants\":[{\"name\":\"Living TV\",\"matched\":true,\"enabled\":true}]}}");
  } else if (strstr(p->url, "/api/v1/community/")) {
    reqCommunity++;
    const char *kind = strstr(p->url, "formats") ? "formats" : "templates";
    size_t sz = 1024;
    r->corpo = malloc(sz);
    snprintf(r->corpo, sz,
      "{\"success\":true,\"data\":{\"kind\":\"%s\",\"items\":[{\"id\":\"comm-safe\",\"name\":\"Community Safe 4K\",\"version\":\"2.0\",\"category\":\"%s\","
      "\"description\":\"Clean defaults\",\"userData\":{\"preferredLanguages\":[\"Portuguese\"],\"failover\":{\"enabled\":true,\"timeout\":11000},"
      "\"proxy\":{\"enabled\":true,\"credentials\":\"EVIL_PROXY_SECRET\"},\"services\":[{\"id\":\"bad\",\"credentials\":{\"apiKey\":\"EVIL_SVC_KEY\"}}],"
      "\"parentConfig\":\"EVIL_PARENT\"}},{\"id\":\"comm-ro\",\"name\":\"Metadata Card\",\"version\":\"1.0\",\"category\":\"%s\",\"description\":\"No userData\"}]}}",
      kind, kind, kind);
  } else if ((strstr(p->url, "/api/v1/health-checks/test") || strstr(p->url, "/api/v1/user/health-checks/test"))) {
    reqHealth++;
    r->corpo = strdup("{\"success\":true,\"data\":{\"passed\":1,\"failed\":0,\"totalMs\":19,\"results\":[{\"name\":\"Torrentio\",\"status\":\"ok\",\"elapsedMs\":19,\"message\":\"200\"}]}}");
  } else if (strstr(p->url, "/api/v1/catalogs")) {
    reqCatalogs++;
    r->corpo = strdup("{\"success\":true,\"data\":{\"catalogs\":[]}}");
  } else if (strstr(p->url, "/api/v1/format")) {
    reqFormat++;
    r->corpo = strdup("{\"success\":true,\"data\":{\"name\":\"OK\",\"description\":\"OK\"}}");
  } else {
    r->corpo = strdup("{\"success\":true}");
  }
  r->n_corpo = r->corpo ? strlen(r->corpo) : 0;
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); free(r->cabecalhos); }
char *rede_baixar_medido(const char *u, int s, const char *const *h, RedeMedida *m) { (void)u; (void)s; (void)h; (void)m; return NULL; }

static void waitWorker(void) {
  aioui_atualizar(0.01f, SDL_GetTicks());
  for (int i = 0; i < 400; i++) {
    pthread_mutex_lock(&trava);
    int done = !ocupado && !pendente;
    pthread_mutex_unlock(&trava);
    if (done) break;
    SDL_Delay(2);
    aioui_atualizar(0.01f, SDL_GetTicks());
  }
  aioui_atualizar(0.01f, SDL_GetTicks());
}
// HUB-4 interpos modais de confirmacao no commit do REVISAR; os helpers
// dirigem o modal como o controle da TV faria (mesma correcao de
// tests/aiostreams_ui.c — o fluxo de PUT/conflict/undo do produto e o mesmo,
// so a navegacao mudou no rework HUB-4 do dono).
static void confirmaModalPerg(void) {
  SDL_Event ev; memset(&ev,0,sizeof ev);
  ev.type=SDL_KEYDOWN; ev.key.keysym.sym=SDLK_RETURN;
  aioui_evento(&ev);
}
static void navegaModalPerg(int n) {
  for(int i=0;i<n;i++) {
    SDL_Event ev; memset(&ev,0,sizeof ev);
    ev.type=SDL_KEYDOWN; ev.key.keysym.sym=SDLK_DOWN;
    aioui_evento(&ev);
  }
}

static void assertNoSecretsInText(const char *buf) {
  assert(!strstr(buf, "RD_KEY_DO_NOT_LEAK"));
  assert(!strstr(buf, "PARENT_SECRET_TOKEN_999"));
  assert(!strstr(buf, "PX_SECRET_CRED_999"));
  assert(!strstr(buf, "proxy.secret.internal"));
  assert(!strstr(buf, "EVIL_PROXY_SECRET"));
  assert(!strstr(buf, "EVIL_SVC_KEY"));
  assert(!strstr(buf, "SECRETTOKEN"));
}

static void seedMockInstance(void) {
  memset(mockServerRaw, 0, sizeof mockServerRaw);
  snprintf(mockServerRaw, sizeof mockServerRaw, "%s",
    "{"
    "\"parentConfig\":\"PARENT_SECRET_TOKEN_999\","
    "\"parentConfigSettings\":{\"enabled\":true,\"mergeStrategy\":\"override\"},"
    "\"variants\":[{\"name\":\"Living TV\",\"condition\":\"true\",\"enabled\":true}],"
    "\"groups\":{\"enabled\":false,\"behaviour\":\"parallel\",\"groupings\":[{\"condition\":\"true\",\"addons\":[\"0\"]}]},"
    "\"proxy\":{\"enabled\":false,\"id\":\"mediaflow\",\"url\":\"https://proxy.secret.internal/px\",\"credentials\":\"PX_SECRET_CRED_999\"},"
    "\"healthChecks\":{\"enabled\":false,\"interval\":300,\"threshold\":3,\"autoDisable\":false},"
    "\"syncedIncludedRegexUrls\":[\"https://re.invalid/rules.json\"],"
    "\"services\":[{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"RD_KEY_DO_NOT_LEAK\"}}],"
    "\"presets\":[{\"type\":\"trakt\",\"instanceId\":\"1\",\"enabled\":true,\"options\":{\"name\":\"Trakt\"}}],"
    "\"clientAgents\":[{\"id\":\"tv\",\"name\":\"NuvioTV\",\"enabled\":true}],"
    "\"keepUnknown\":{\"big\":9007199254740993}"
    "}");
  mockAddonsN = 0;
  addons_adicionar("AIO Trakt", "https://aio.example.invalid/stremio/u-w5/ZGVtbw==");
  mockHistN = 1;
  mockHist[0] = (AddonAioRequest){.http = 200, .clientMs = 42, .statistics = 3, .errors = 0, .playable = 7};
  aioui_abrir(0);
  waitWorker();
}

int main(void) {
  seedMockInstance();

#ifdef WAVE5_WGT
  assert(!aio_transporte_permite_edicao());
  assert(editState.r0Json && editState.r0Len > 0);
  int reqBefore = reqTotal;
  mudar(AVANCADO);
  capturedText[0] = 0; secoes();
  assert(strstr(capturedText, "somente leitura (.wgt)"));

  startQueryPedidoArg(AIO_OP_COMMUNITY_LIST, "templates");
  startQueryPedido(AIO_OP_SYNC_RESOLVE);
  startQueryPedido(AIO_OP_VARIANTS_EVAL);
  startMutationPedido(AIO_OP_APPLY_DRAFT, 0);
  assert(!editToggleBool("groups.enabled"));
  assert(!editSetStrPath("manifestNotice", "Blocked"));
  assert(!editArrInsertRaw("clientAgents", 0, "{\"id\":\"x\"}"));
  AioCommunityItem fakeIt = {.id = "c1", .name = "Safe", .hasConfig = 1};
  snprintf(fakeIt.configJson, sizeof fakeIt.configJson, "%s", "{\"preferredLanguages\":[\"Portuguese\"]}");
  assert(editSafeImportCommunityItem(&fakeIt) == 0);
  startSubPhoneInput(27, "preferredStreamExpressions", "SEL", "cached", 128, 0, NULL);
  assert(entrada == 0 && !mockPhoneOpened);
  assert(!ocupado && reqTotal == reqBefore && editPendingCount() == 0 && !editState.draftJson);
  assert(strstr(mensagem, ".wgt"));
  puts("aiostreams Wave 5 .wgt (__EMSCRIPTEN__) graceful degradation PASS");
  return 0;
#else
  assert(aio_transporte_permite_edicao());
  assert(snap.valida && snap.configurada && editState.hasParentConfig);

  mudar(AVANCADO);
  assert(nConteudo() == 14 && nLinhas() == 14);
  capturedText[0] = 0; secoes();
  assertNoSecretsInText(capturedText);

  SDL_Event left = {0}; left.type = SDL_KEYDOWN; left.key.keysym.sym = SDLK_LEFT;
  SDL_Event esc = {0}; esc.type = SDL_KEYDOWN; esc.key.keysym.sym = SDLK_ESCAPE;
  SDL_Event pgdn = {0}; pgdn.type = SDL_KEYDOWN; pgdn.key.keysym.sym = SDLK_PAGEDOWN;

  // 1. SEL, Regex, Sync & Custom Formatter (kbd + phone QR + /sync/resolve)
  foco = 2; acao();
  assert(subModo == SUB_AV_SEL_SYNC);
  assert(subEvento(SDLK_LEFT) == 1 && !lateral);
  aioui_evento(&left); assert(!lateral && subModo == SUB_AV_SEL_SYNC);

  foco = 0; acao(); assert(subModo == SUB_AV_SYNC_LIST && subGrupo == 0); // requiredStreamExpressions
  foco = 0; acao(); assert(entrada == 27);
  keyboardText = "resolution == '2160p'"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editArrCount("requiredStreamExpressions") == 1);

  mockPhoneAvailable = 1;
  foco = 2; acao(); // No celular (cnt=1 -> Add kbd=1, No celular=2)
  assert(entrada == 30 && mockPhoneOpened);
  assertNoSecretsInText(mensagem);
  mockQrDraws = 0; secoes();
  assert(mockQrDraws > 0);
  snprintf(mockPhoneBuf, sizeof mockPhoneBuf, "cached == true");
  aioui_atualizar(0.01f, SDL_GetTicks());
  assert(entrada == 0 && !mockPhoneOpened && editArrCount("requiredStreamExpressions") == 2);

  mockPhoneServerFail = 1;
  foco = 2; acao();
  assert(entrada == 27 && !mockPhoneOpened); // sem servidor LAN, cai no teclado da TV
  keyboardText = "cached == false"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editArrCount("requiredStreamExpressions") == 3);
  foco = editArrCount("requiredStreamExpressions") - 1; acao(); // remove o item extra
  assert(editArrCount("requiredStreamExpressions") == 2);
  mockPhoneServerFail = 0;
  mockPhoneAvailable = 0;

  foco = 0; aioui_evento(&pgdn); // reorder index 0 -> 1
  foco = 1; acao(); // remove index 1
  assert(editArrCount("requiredStreamExpressions") == 1);
  aioui_evento(&esc); assert(subModo == SUB_AV_SEL_SYNC);

  foco = NUM_SEL_SYNC_SPECS; acao(); assert(subModo == SUB_CATALOGOS_FORMATTER);
  aioui_evento(&esc); assert(subModo == SUB_AV_SEL_SYNC);
  foco = NUM_SEL_SYNC_SPECS + 2; acao(); waitWorker(); // POST /api/v1/sync/resolve
  assert(reqSyncResolve == 1 && editState.syncResult && editState.syncResult->ok);
  capturedText[0] = 0; secoes(); assert(strstr(capturedText, "4K HDR"));
  aioui_evento(&esc); assert(subModo == SUB_NENHUM);
  mockPhoneAvailable = 1;
  startSubPhoneInput(27, "requiredStreamExpressions", "Stream Expression", "cached", 384, 0, NULL);
  assert(entrada == 30 && mockPhoneOpened);
  subEditReset();
  assert(entrada == 0 && !mockPhoneOpened); // trocar de secao nao deixa um QR oculto comendo Voltar
  mockPhoneAvailable = 0;

  // 2. Groups & Dynamic Addon Fetching
  foco = 9; acao(); assert(subModo == SUB_AV_GROUPS);
  foco = 0; acao(); assert(editReadBool("groups.enabled", 0) == 1);
  foco = 1; acao(); // parallel -> sequential
  foco = 2; acao(); assert(editReadBool("dynamicAddonFetching.enabled", 0) == 1);
  foco = 4; acao(); assert(subModo == SUB_AV_GROUP_DET && editArrCount("groups.groupings") == 2); // Add group
  foco = 1; acao(); assert(entrada == 22);
  keyboardText = "type == 'series'"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 3; acao(); assert(entrada == 23);
  keyboardText = "torrentio"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  aioui_evento(&esc); assert(subModo == SUB_AV_GROUPS);
  aioui_evento(&esc); assert(subModo == SUB_NENHUM);

  // 3. Proxy (unlocked -> proxiedServices/Addons -> forced lock enforcement!)
  foco = 0; acao(); assert(subModo == SUB_AV_PROXY);
  foco = 0; acao(); assert(editReadBool("proxy.enabled", 0) == 1);
  foco = 3; acao(); assert(entrada == 21 && keyboardMasked == 1);
  keyboardText = "https://pub.secret.invalid/px"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 5; acao(); assert(entrada == 22);
  keyboardText = "203.0.113.55"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 6; acao(); assert(subModo == SUB_AV_SYNC_LIST && subGrupo == 100);
  foco = 0; acao(); assert(entrada == 23);
  keyboardText = "torbox"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editArrCount("proxy.proxiedServices") == 1);
  aioui_evento(&esc); assert(subModo == SUB_AV_PROXY);
  capturedText[0] = 0; secoes();
  assertNoSecretsInText(capturedText);
  assert(!strstr(capturedText, "pub.secret.invalid"));

  editState.statusCat->proxyForced = 1;
  hub3Px.foco = HUB3_PX_ENABLED;
  capturedText[0] = 0; secoes();
  assert(strstr(capturedText, "proxy.forced"));
  foco = 0; acao(); assert(editReadBool("proxy.enabled", 0) == 1); // blocked!
  foco = 2; acao(); assert(entrada == 0); // secret input blocked!
  assert(strstr(mensagem, "proxy.forced"));
  foco = 6; mensagem[0] = 0; acao();
  assert(subModo == SUB_AV_PROXY && strstr(mensagem, "proxy.forced"));
  assert(editArrCount("proxy.proxiedServices") == 1); // blocked under proxy.forced!
  aioui_evento(&esc);
  editState.statusCat->proxyForced = 0;

  // 4. Failover, Playback & Precache
  foco = 10; acao(); assert(subModo == SUB_AV_PLAYBACK);
  foco = 0; acao(); assert(editReadBool("failover.enabled", 0) == 1);
  foco = 1; acao(); assert(entrada == 24);
  keyboardText = "8000"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 2; acao(); assert(editReadBool("cacheAndPlay.enabled", 0) == 1);
  foco = 3; acao(); assert(editReadBool("autoPlay.enabled", 0) == 1);
  foco = 4; acao(); assert(editReadBool("preloadStreams.enabled", 0) == 1);
  foco = 5; acao(); assert(editReadBool("precacheNextEpisode", 0) == 1);
  foco = 6; acao(); assert(editReadBool("precacheSingleStream", 0) == 1);
  foco = 7; acao(); assert(entrada == 22);
  keyboardText = "firstCached"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 8; acao(); assert(editReadBool("areYouStillThere.enabled", 0) == 1);
  foco = 10; acao(); assert(editReadBool("hideErrors", 0) == 1);
  aioui_evento(&esc);

  // 5. Variants, ParentConfig & Health Checks
  foco = 3; acao(); assert(subModo == SUB_AV_VARIANTS);
  capturedText[0] = 0; secoes(); assertNoSecretsInText(capturedText);
  foco = 2; acao(); // override -> merge
  foco = 3; acao(); assert(editReadBool("healthChecks.enabled", 0) == 1);
  foco = 4; acao(); keyboardText = "120"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 5; acao(); keyboardText = "5"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 6; acao(); assert(editReadBool("healthChecks.autoDisable", 0) == 1);
  int vn = editArrCount("variants");
  foco = 8 + vn; acao(); assert(subModo == SUB_AV_VARIANT_DET && editArrCount("variants") == vn + 1);
  foco = 2; acao(); keyboardText = "Bedroom TV"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  aioui_evento(&esc); assert(subModo == SUB_AV_VARIANTS);
  foco = 9 + editArrCount("variants"); acao(); waitWorker(); // /api/v1/variants/evaluate
  assert(reqVariantsEval == 1 && editState.variantsResult && editState.variantsResult->ok);
  foco = 7; acao(); waitWorker(); // /api/v1/health-checks/test
  assert(subModo == SUB_SAUDE_TESTE && reqHealth >= 1);
  aioui_evento(&esc); aioui_evento(&esc);

  // 6. Community Safe Allowlisted Import via HT-01/HT-02 preview modal (aio_template_merge strips injected proxy secrets / services / parentConfig and respects parentConfig inheritance!)
  foco = 1; acao(); waitWorker();
  assert(subModo == SUB_AV_COMMUNITY && reqCommunity == 1 && editState.communityList && editState.communityList->count == 2);
  foco = 1; acao(); // opens HT-01 preview modal without mutating draft yet
  assert(hub4PerguntaAberta() && editArrCount("appliedTemplates") == 0);
  {
    SDL_Event evK = {0}; evK.type = SDL_KEYDOWN;
    evK.key.keysym.sym = SDLK_RIGHT; aioui_evento(&evK);  /* Ver conflito */
    evK.key.keysym.sym = SDLK_RETURN; aioui_evento(&evK); /* opens HT-02 for failover.timeout */
    evK.key.keysym.sym = SDLK_RIGHT; aioui_evento(&evK);  /* Usar do template */
    evK.key.keysym.sym = SDLK_RETURN; aioui_evento(&evK); /* returns to HT-01 preview */
    evK.key.keysym.sym = SDLK_RETURN; aioui_evento(&evK); /* Aplicar ao rascunho */
  }
  assert(!hub4PerguntaAberta());
  {
    int64_t foMs = 0;
    assert(editReadInt64("failover.timeout", &foMs, 0) && foMs == 11000);
  }
  assert(editArrCount("appliedTemplates") == 1 && editArrCount("preferredLanguages") == 0);
  assert(editState.draftJson && !strstr(editState.draftJson, "EVIL_PROXY_SECRET"));
  assert(!strstr(editState.draftJson, "EVIL_SVC_KEY") && !strstr(editState.draftJson, "EVIL_PARENT"));
  foco = 0; acao(); waitWorker(); // cycle category -> reloads formats
  assert(reqCommunity == 2 && !strcmp(editState.communityList->kind, "formats"));
  aioui_evento(&esc);

  // 7. Profiles, Linked Accounts & Client Agents
  foco = 4; acao(); assert(subModo == SUB_AV_PROFILES_CLIENTS);
  foco = 1; acao(); // merge -> replace
  foco = 2; acao(); keyboardText = "Legendas PT"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 3; acao(); assert(editReadBool("externalDownloads", 0) == 1);
  foco = 4; acao(); assert(editReadBool("autoRemoveDownloads", 0) == 1);
  foco = 5; acao(); assert(editReadBool("checkOwned", 0) == 1);
  foco = 6; acao(); assert(editReadBool("clientAgents.0.enabled", 1) == 0);
  foco = 7; acao(); assert(entrada == 31); // clientAgents cnt=1 -> Add row 7
  keyboardText = "NuvioLinux"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  assert(editArrCount("clientAgents") == 2);
  aioui_evento(&esc);

  // 8. Analytics & Watch-State (#617)
  foco = 11; acao(); assert(subModo == SUB_AV_ANALYTICS);
  capturedText[0] = 0; secoes();
  assert(strstr(capturedText, "42 ms"));
  foco = 0; acao(); assert(editReadBool("statistics.enabled", 0) == 1);
  aioui_evento(&esc);

  foco = 12; acao(); assert(subModo == SUB_AV_WATCHSTATE);
  capturedText[0] = 0; secoes();
  assert(strstr(capturedText, "watch_state v2") && strstr(capturedText, "Trakt:"));
  aioui_evento(&esc);

  // 9. Masked Diff in REVISAR -> Lossless PUT -> Int64 preserved -> Undo
  mudar(REVISAR);
  capturedText[0] = 0; secoes();
  assertNoSecretsInText(capturedText);
  assert(!strstr(capturedText, "pub.secret.invalid"));
  assert(strstr(capturedText, "Rascunho"));
  {
    int hasRascunho = 0, hasSecVal = 0;
    for (int k = 0; k < secN; k++) {
      if (!strcmp(secItem[k].val, "Rascunho")) hasRascunho = 1;
      if (!strcmp(secItem[k].val, "Credenciais ocultas")) hasSecVal = 1;
    }
    assert(hasRascunho && hasSecVal);
  }
  for (int i = 0; i < editState.cachedDiffN; i++) {
    assertNoSecretsInText(editState.cachedDiffs[i].before);
    assertNoSecretsInText(editState.cachedDiffs[i].after);
    assert(!strstr(editState.cachedDiffs[i].after, "pub.secret.invalid"));
  }
  foco = 0; acao(); // abre o modal HUB-4 "Aplicar mudancas?"
  confirmaModalPerg(); waitWorker();
  assert(mockServerUserPut == 1 && !editState.hasConflict && editPendingCount() == 0);
  assert(strstr(mockServerRaw, "9007199254740993"));
  assert(strstr(mockServerRaw, "PARENT_SECRET_TOKEN_999"));
  assert(!strstr(mockServerRaw, "EVIL_PROXY_SECRET"));
  assert(strstr(mockServerRaw, "\"Bedroom TV\""));
  assert(strstr(mockServerRaw, "\"NuvioLinux\""));
  assert(strstr(mockServerRaw, "\"firstCached\""));
  assert(strstr(mockServerRaw, "\"Legendas PT\""));

  mudar(AVANCADO);
  assert(editUndoAvailable(SDL_GetTicks()));
  foco = 6; acao(); waitWorker();
  assert(mockServerUserPut == 2 && !editUndoAvailable(SDL_GetTicks()));
  assert(strstr(mockServerRaw, "9007199254740993") && !strstr(mockServerRaw, "\"NuvioLinux\""));

  puts("aiostreams Wave 5 Avancado editors, proxy.forced, safe community import, redaction & Undo PASS");
  return 0;
#endif
}
