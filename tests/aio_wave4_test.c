// Wave 4 comprehensive UI + lossless editor + redaction + D-pad trap test (ASan+UBSan).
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


static int keyboardResult, keyboardMasked, keyboardType, p2p, activeProfile = 1, mockLocalFilterActive;
static char lastKeyboardTitle[128], lastKeyboardInitial[256];
static const char *keyboardText = "";
static char capturedText[32768], lastFmtReq[8192], lastCatReq[8192], lastHealthReq[8192];
static char mockServerRaw[16384], mockCookie[256];
static int mockServerUserPut, mockServerUserDelete, reqCatalogs, reqFormat, reqHealth, reqStatus;
static AddonRemoto mockAddons[4];
static int mockAddonsN;
static Stream traceStream;

int fontefalha_filtro_ativo(void) { return mockLocalFilterActive; }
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
int addons_aio_history(int i, const char *type, AddonAioRequest *out, int max) { (void)i; (void)type; (void)out; (void)max; return 0; }
int addons_exportar(AddonRemoto *v, int n) {
  int k = mockAddonsN < n ? mockAddonsN : n;
  for (int i = 0; i < k; i++) v[i] = mockAddons[i];
  return k;
}
int perfis_ativo_addons(void) { return activeProfile; }
const char *perfis_dono(void) { return "user-w4"; }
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
const char *sessao_usuario(void) { return "w4-user"; }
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
int celular_disponivel(void) { return 0; }
int celular_abrir(const char *t) { (void)t; return 0; }
void celular_fechar(void) { }
int celular_estado(void) { return CEL_PARADO; }
int celular_pegar(char *d, size_t n) { (void)d; (void)n; return 0; }
const char *celular_url(void) { return ""; }
float celb_qr_lado(void) { return 64; }
void celb_qr_desenhar(const char *u, float x, float y, float a) { (void)u; (void)x; (void)y; (void)a; }
static int mockPhoneOpen;
int celb_abrir_embutido(int d, const char *t) { (void)d; (void)t; mockPhoneOpen = 1; return 1; }
int celb_embutido(int d) { (void)d; return mockPhoneOpen; }
void celb_desenhar_em(int d, GfxRect r, float a) { (void)d; (void)r; (void)a; }
int celb_pegar(int d, char *dst, size_t n) { (void)d; (void)dst; (void)n; return 0; }
void celb_fechar_dono(int d) { (void)d; mockPhoneOpen = 0; }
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
  memset(r, 0, sizeof *r);
  r->status = 200;
  r->erro = REDE_OK;
  if (strstr(p->url, "manifest.json")) {
    r->corpo = strdup("{\"id\":\"aiostreams.w4\",\"name\":\"AIO Mock\",\"version\":\"2.38.1\",\"resources\":[\"stream\",\"catalog\"],\"catalogs\":[]}");
  } else if (strstr(p->url, "/api/v1/status")) {
    reqStatus++;
    r->corpo = strdup(
      "{\"success\":true,\"data\":{\"version\":\"2.38.1\",\"channel\":\"stable\","
      "\"settings\":{\"searchApiDisabled\":false,\"allowP2P\":true,\"proxy\":{\"enabled\":true,\"forced\":false}},"
      "\"limits\":{\"maxAddons\":25,\"maxSize\":10485760,\"maxFilters\":120,\"maxCatalogs\":40,\"maxMergedCatalogs\":12},"
      "\"services\":[{\"id\":\"realdebrid\",\"name\":\"Real-Debrid\",\"credentials\":[{\"id\":\"apiKey\",\"name\":\"API Key\",\"type\":\"password\",\"secret\":true}]}],"
      "\"presets\":[{\"type\":\"torrentio\",\"name\":\"Torrentio\",\"description\":\"Public torrent\",\"category\":\"Debrid\",\"builtin\":true,"
      "\"options\":[{\"id\":\"showStats\",\"name\":\"Show Stats\",\"type\":\"boolean\",\"default\":\"false\"},"
      "{\"id\":\"mode\",\"name\":\"Mode\",\"type\":\"select\",\"default\":\"fast\",\"options\":[\"fast\",\"full\"]},"
      "{\"id\":\"maxHits\",\"name\":\"Max Hits\",\"type\":\"number\",\"default\":\"8\"},"
      "{\"id\":\"vault\",\"name\":\"Secret Key\",\"type\":\"password\",\"secret\":true}]},"
      "{\"type\":\"comet\",\"name\":\"Comet\",\"description\":\"Debrid scraper\",\"category\":\"Debrid\",\"builtin\":true,"
      "\"supportedResources\":[\"catalog\",\"meta\",\"subtitles\",\"addon_catalog\"],\"options\":[]}]}}");
  } else if (strstr(p->url, "/api/v1/user/session")) {
    if (p->metodo && !strcmp(p->metodo, "DELETE")) { mockServerUserDelete++; mockCookie[0] = 0; r->corpo = strdup("{\"success\":true}"); }
    else { r->cabecalhos = strdup("Set-Cookie: aiostreams.config-session=w4sess; HttpOnly\r\n"); r->corpo = strdup("{\"success\":true}"); }
  } else if (strstr(p->url, "/api/v1/user") && !strstr(p->url, "/api/v1/user/variants/evaluate") && !strstr(p->url, "/api/v1/user/health-checks/test")) {
    if (p->metodo && !strcmp(p->metodo, "PUT")) {
      mockServerUserPut++;
      if (p->corpo && p->n_corpo > 11) {
        const char *c = (const char *)p->corpo, *cfg = strstr(c, "\"config\":");
        if (cfg) {
          cfg += 9;
          size_t rem = p->n_corpo - (size_t)(cfg - c);
          while (rem > 0 && cfg[rem - 1] != '}') rem--;
          if (rem > 0) rem--;
          snprintf(mockServerRaw, sizeof mockServerRaw, "{\"success\":true,\"data\":{\"userData\":%.*s}}", (int)rem, cfg);
        }
      }
      r->corpo = strdup("{\"success\":true}");
    } else {
      r->corpo = strdup(mockServerRaw);
    }
  } else if (strstr(p->url, "/api/v1/catalogs")) {
    reqCatalogs++;
    if (p->corpo) snprintf(lastCatReq, sizeof lastCatReq, "%.*s", (int)(p->n_corpo < sizeof lastCatReq - 1 ? p->n_corpo : sizeof lastCatReq - 1), (const char *)p->corpo);
    r->corpo = strdup("{\"success\":true,\"data\":[{\"id\":\"tmdb.top\",\"type\":\"movie\",\"name\":\"TMDB Top\",\"addonName\":\"TMDB\",\"enabled\":true,\"hideable\":true}]}");
  } else if (strstr(p->url, "/api/v1/format")) {
    reqFormat++;
    if (p->corpo) snprintf(lastFmtReq, sizeof lastFmtReq, "%.*s", (int)(p->n_corpo < sizeof lastFmtReq - 1 ? p->n_corpo : sizeof lastFmtReq - 1), (const char *)p->corpo);
    r->corpo = strdup("{\"success\":true,\"data\":{\"name\":\"[custom] 2160p\",\"description\":\"Line1\\nTorBox · 12.0 GB\"}}");
  } else if ((strstr(p->url, "/api/v1/health-checks/test") || strstr(p->url, "/api/v1/user/health-checks/test"))) {
    reqHealth++;
    if (p->corpo) snprintf(lastHealthReq, sizeof lastHealthReq, "%.*s", (int)(p->n_corpo < sizeof lastHealthReq - 1 ? p->n_corpo : sizeof lastHealthReq - 1), (const char *)p->corpo);
    r->corpo = strdup("{\"success\":true,\"data\":{\"results\":[{\"name\":\"Torrentio\",\"ok\":true,\"status\":\"ok\",\"elapsedMs\":44,\"message\":\"Healthy\"},{\"name\":\"DeadAddon\",\"ok\":false,\"status\":\"error\",\"elapsedMs\":201,\"message\":\"Timeout\"}]}}");
  } else {
    r->corpo = strdup("{}");
  }
  return 0;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); free(r->cabecalhos); }

static void waitWorker(void) {
  aioui_atualizar(0.01f, SDL_GetTicks());
  for (;;) {
    pthread_mutex_lock(&trava);
    int done = !ocupado;
    pthread_mutex_unlock(&trava);
    if (done) break;
    SDL_Delay(1);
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

static void assertNoSecretsInText(const char *haystack) {
  assert(!strstr(haystack, "SECRET_PROXY_123"));
  assert(!strstr(haystack, "SECRET_RPDB_999"));
  assert(!strstr(haystack, "SECRET_TOP_777"));
  assert(!strstr(haystack, "SECRET_RD_555"));
  assert(!strstr(haystack, "SECRET_PASS"));
  assert(!strstr(haystack, "NEW_SECRET_CREDS_XYZ"));
  assert(!strstr(haystack, "NEW_RPDB_KEY_ABC"));
}

int main(void) {
  snprintf(mockServerRaw, sizeof mockServerRaw,
    "{\"success\":true,\"data\":{\"userData\":{"
    "\"parentConfig\":\"locked-parent-uuid\",\"variants\":[{\"name\":\"TV\",\"enabled\":true}],"
    "\"services\":[{\"id\":\"realdebrid\",\"enabled\":true,\"credentials\":{\"apiKey\":\"SECRET_RD_555\"}}],"
    "\"presets\":[{\"type\":\"torrentio\",\"instanceId\":\"0\",\"enabled\":true,\"options\":{\"name\":\"Torrentio\",\"timeout\":15000,\"resources\":[\"stream\"],\"url\":\"https://user:SECRET_PASS@priv.example/stremio\"}}],"
    "\"rpdbApiKey\":\"SECRET_RPDB_999\",\"topPosterApiKey\":\"SECRET_TOP_777\",\"posterService\":\"none\","
    "\"proxy\":{\"enabled\":true,\"id\":\"mediaflow\",\"credentials\":\"SECRET_PROXY_123\",\"url\":\"https://proxy.priv.invalid:SECRET_PASS\"},"
    "\"sortCriteria\":{\"global\":[{\"key\":\"cached\",\"direction\":\"desc\"},{\"key\":\"resolution\",\"direction\":\"desc\"}],\"movies\":[{\"key\":\"size\",\"direction\":\"asc\"}]},"
    "\"formatter\":{\"id\":\"gdrive\"},\"catalogModifications\":[],\"mergedCatalogs\":[],"
    "\"healthChecks\":[{\"id\":\"check1\",\"url\":\"https://addon.invalid/manifest.json\"}],"
    "\"customFutureKey\":{\"bigInt\":9007199254740993,\"keep\":true}"
    "}}}");

  addons_adicionar("AIOStreams", "https://aio.example.invalid/stremio/u1/t1");
  aioui_abrir(0);
  waitWorker();
  assert(editState.r0Json && editState.statusCat && editState.statusCat->loaded);
  assert(editState.hasParentConfig && editState.hasVariants);

  // 1. CONTA card: Status & Masked Export redact every secret and keep D-pad SDLK_LEFT trapped.
  mudar(CONTA);
  foco = 7; acao(); assert(subModo == SUB_CONTA_STATUS);
  SDL_Event left = {0}; left.type = SDL_KEYDOWN; left.key.keysym.sym = SDLK_LEFT;
  aioui_evento(&left); assert(!lateral && subModo == SUB_CONTA_STATUS);
  capturedText[0] = 0; secoes();
  assert(strstr(capturedText, "2.38.1") && strstr(capturedText, "add-ons:25"));
  assertNoSecretsInText(capturedText);
  SDL_Event esc = {0}; esc.type = SDL_KEYDOWN; esc.key.keysym.sym = SDLK_ESCAPE;
  aioui_evento(&esc); assert(subModo == SUB_NENHUM && foco == 7);

  foco = 8; acao(); assert(subModo == SUB_CONTA_EXPORT);
  capturedText[0] = 0; secoes();
  assert(strstr(capturedText, "parentConfig") && strstr(capturedText, "Credenciais ocultas"));
  assertNoSecretsInText(capturedText);
  aioui_evento(&esc); assert(subModo == SUB_NENHUM);

  // 2. FONTES card: Service credentials masked, Poster provider + masked key, Marketplace preset + typed options.
  mudar(FONTES);
  foco = 4; acao(); assert(subModo == SUB_FONTES_SERVICOS);
  foco = 0; acao(); assert(subModo == SUB_FONTES_SERVICO_DET);
  capturedText[0] = 0; secoes(); assertNoSecretsInText(capturedText);
  foco = 4; acao(); assert(entrada == 20 && keyboardMasked && keyboardType == TECLADO_TIPO_SENHA && !lastKeyboardInitial[0]);
  keyboardText = "NEW_SECRET_CREDS_XYZ"; keyboardResult = TECLADO_PRONTO;
  aioui_atualizar(0.01f, SDL_GetTicks());
  aioui_evento(&esc); aioui_evento(&esc); assert(subModo == SUB_NENHUM);
  editState.statusCat->nServices = 0;
  assert(serviceAddCount() == 16);
  editState.statusCat->nServices = 1;

  // Posters editor
  foco = 5; acao(); assert(subModo == SUB_FONTES_POSTERS);
  foco = 0; acao(); // cycle none -> rpdb
  foco = 1; acao(); assert(entrada == 21 && keyboardMasked && keyboardType == TECLADO_TIPO_SENHA);
  keyboardText = "NEW_RPDB_KEY_ABC"; keyboardResult = TECLADO_PRONTO;
  aioui_atualizar(0.01f, SDL_GetTicks());
  capturedText[0] = 0; secoes(); assertNoSecretsInText(capturedText);
  aioui_evento(&esc); assert(subModo == SUB_NENHUM);

  // Marketplace add & typed options
  foco = 7; acao(); assert(subModo == SUB_FONTES_MARKETPLACE);
  foco = 1; acao(); // Comet
  assert(subModo == SUB_FONTES_PRESET_DET && editArrCount("presets") == 2);
  assert(strstr(editState.draftJson, "\"resources\":[\"catalog\",\"meta\",\"subtitles\",\"addon_catalog\"]"));
  aioui_evento(&esc); assert(subModo == SUB_FONTES_PRESETS);
  foco = 2; acao(); assert(subModo == SUB_FONTES_MARKETPLACE);
  foco = 2; acao(); assert(entrada == 25 && keyboardMasked);
  keyboardText = "https://custom.example/addon/manifest.json"; keyboardResult = TECLADO_PRONTO;
  aioui_atualizar(0.01f, SDL_GetTicks());
  assert(strstr(editState.draftJson, "\"type\":\"custom\"") &&
         strstr(editState.draftJson, "\"url\":\"https://custom.example/addon/manifest.json\""));
  aioui_evento(&esc); assert(subModo == SUB_FONTES_PRESETS);
  foco = 0; acao(); assert(subModo == SUB_FONTES_PRESET_DET && subIdx == 0); // Torrentio with 4 options
  foco = 8; acao(); // showStats boolean toggle
  foco = 9; acao(); // mode select cycle
  foco = 10; acao(); assert(entrada == 26); // maxHits number
  keyboardText = "12"; keyboardResult = TECLADO_PRONTO;
  aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 11; acao(); assert(entrada == 26 && keyboardMasked && keyboardType == TECLADO_TIPO_SENHA);
  keyboardText = "ADDON_OPT_SECRET"; keyboardResult = TECLADO_PRONTO;
  aioui_atualizar(0.01f, SDL_GetTicks());
  aioui_evento(&esc); aioui_evento(&esc); assert(subModo == SUB_NENHUM);

  // 3. FILTROS card: local filter warning banner, tri-state excludeUncached, list bucket, limits, sortCriteria reorder+inherit!
  mockLocalFilterActive = 1;
  mudar(FILTROS);
  capturedText[0] = 0; secoes();
  assert(strstr(capturedText, "Filtro local do Nuvio ativo"));
  foco = 0; acao(); assert(editState.cachedExcludeUncached == 0); // unreported (-1) -> false
  foco = 0; acao(); assert(editState.cachedExcludeUncached == 1); // false -> true
  foco = 0; acao(); assert(editState.cachedExcludeUncached == -1); // true -> deleted/unreported!
  openSub(SUB_FILTROS_LISTAS, 0, 1);
  foco = 0; acao(); assert(subModo == SUB_FILTROS_BUCKET);
  foco = 1; acao(); // requiredResolutions += 2160p
  foco = 0; acao(); assert(subBucket == 1); // switch to includedResolutions
  foco = 3; acao(); // includedResolutions += 1080p
  aioui_evento(&esc); aioui_evento(&esc); assert(subModo == SUB_NENHUM);

  openSub(SUB_FILTROS_LIMITES, 0, 2);
  foco = 2; acao(); assert(entrada == 24);
  keyboardText = "15"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 11; acao(); assert(entrada == 29); // size.global.movies min pair
  keyboardText = "2"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  aioui_evento(&esc);

  openSub(SUB_FILTROS_ORDEM, 0, 7);
  assert(editArrMoveIdx("sortCriteria.global", 0, 1));
  foco = 2; acao(); // invert direction on sortCriteria.global.0
  foco = 0; acao(); assert(subScopeIdx == 1); // switch to cached
  subScopeIdx = 3; // movies
  int mCnt = editArrCount("sortCriteria.movies"); assert(mCnt == 1);
  foco = 3 + mCnt; acao(); // Inherit global -> deletes sortCriteria.movies
  assert(editArrCount("sortCriteria.movies") == 0);
  aioui_evento(&esc);

  // 4. CATALOGOS card: POST /api/v1/catalogs, catalogModifications, mergedCatalogs, POST /api/v1/format live preview!
  mudar(CATALOGOS);
  foco = snap.catalogos + 1; acao(); waitWorker();
  assert(subModo == SUB_CATALOGOS_REMOTOS && reqCatalogs == 1 && editState.remoteCats && editState.remoteCats->count == 1);
  foco = 0; acao(); assert(subModo == SUB_CATALOGOS_MOD_DET && editArrCount("catalogModifications") == 1);
  foco = 8; acao(); // toggle shuffle on mod 0
  aioui_evento(&esc); assert(subModo == SUB_CATALOGOS_MODS);
  int modCnt = editArrCount("catalogModifications");
  foco = modCnt + 1; acao(); assert(subModo == SUB_CATALOGOS_MERGED);
  foco = 0; acao(); assert(subModo == SUB_CATALOGOS_MERGED_DET && editArrCount("mergedCatalogs") == 1);
  aioui_evento(&esc); aioui_evento(&esc); aioui_evento(&esc);
  assert(subModo == SUB_NENHUM);

  foco = snap.catalogos + 3; acao(); assert(subModo == SUB_CATALOGOS_FORMATTER);
  for (int i = 0; i < 6; i++) { foco = 0; acao(); } // cycle to custom
  foco = 1; acao(); assert(entrada == 22);
  keyboardText = "[Custom] {stream.name}"; keyboardResult = TECLADO_PRONTO; aioui_atualizar(0.01f, SDL_GetTicks());
  foco = 3; acao(); waitWorker();
  assert(reqFormat == 1 && editState.hasFormatPreview && strstr(editState.formatPreview.name, "[custom]"));
  capturedText[0] = 0; secoes(); assert(strstr(capturedText, "[custom] 2160p"));
  aioui_evento(&esc);

  // 5. SAUDE card: HF-05 no auto-fire on open, then OK runs POST /api/v1/health-checks/test + TITULO multi-point paging (> 6 points)!
  mudar(SAUDE);
  foco = 1; acao();
  assert(subModo == SUB_SAUDE_TESTE && reqHealth == 0);
  {
    SDL_Event ok = {0}; ok.type = SDL_KEYDOWN; ok.key.keysym.sym = SDLK_RETURN;
    aioui_evento(&ok);
  }
  waitWorker();
  assert(subModo == SUB_SAUDE_TESTE && reqHealth == 1 && editState.healthResult && editState.healthResult->count == 2);
  capturedText[0] = 0; secoes();
  assert(strstr(capturedText, "Torrentio") && strstr(capturedText, "DeadAddon"));
  aioui_evento(&esc);

  snap.evidencias = 1;
  memset(&snap.evidencia[0], 0, sizeof snap.evidencia[0]);
  snprintf(snap.evidencia[0].provider, sizeof snap.evidencia[0].provider, "Torrentio");
  snap.evidencia[0].points = 8;
  for (int p = 0; p < 8; p++) {
    snprintf(snap.evidencia[0].point[p].label, sizeof snap.evidencia[0].point[p].label, "Stage%d", p);
    snap.evidencia[0].point[p].unclassified = -1;
  }
  mudar(TITULO); evidenciaSelecionada = 1;
  capturedText[0] = 0; tituloDesenhar();
  assert(strstr(capturedText, "Stage0") && !strstr(capturedText, "Stage7"));
  foco = 2; acao(); // Page to 6..7
  capturedText[0] = 0; tituloDesenhar();
  assert(strstr(capturedText, "Stage7") && strstr(capturedText, "7-8/8"));
  evidenciaSelecionada = 0;

  // 6. Verify Diff masks all edited secrets + apply PUT preserves unknown bigInt 9007199254740993 losslessly!
  mudar(REVISAR);
  capturedText[0] = 0; secoes();
  assertNoSecretsInText(capturedText);
  assert(!strstr(capturedText, "ADDON_OPT_SECRET"));
  for (int i = 0; i < editState.cachedDiffN; i++) {
    assertNoSecretsInText(editState.cachedDiffs[i].before);
    assertNoSecretsInText(editState.cachedDiffs[i].after);
    assert(!strstr(editState.cachedDiffs[i].after, "ADDON_OPT_SECRET"));
  }
  foco = 0; acao(); // abre o modal HUB-4 "Aplicar mudancas?"
  confirmaModalPerg(); waitWorker();
  assert(mockServerUserPut == 1 && !editState.hasConflict && editPendingCount() == 0);
  assert(strstr(mockServerRaw, "9007199254740993"));
  assert(strstr(mockServerRaw, "\"posterService\":\"rpdb\""));
  assert(strstr(mockServerRaw, "\"NEW_RPDB_KEY_ABC\""));
  assert(strstr(mockServerRaw, "\"NEW_SECRET_CREDS_XYZ\""));
  assert(strstr(mockServerRaw, "\"2160p\""));
  assert(strstr(mockServerRaw, "\"tmdb.top\""));
  assert(strstr(mockServerRaw, "\"showStats\":true"));

  puts("aiostreams Wave 4 UI editors, redaction, D-pad traps and lossless round-trip PASS");
  return 0;
}
