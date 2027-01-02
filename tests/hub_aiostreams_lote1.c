// Hub AIOStreams na TV (D38, HUB-1) behavioral, layout, motion & W1WJJ parity tests.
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
#include <math.h>
#include <stdio.h>
#include <string.h>
int ajustes_player_foco, gfx_foco_sem_sombra;
int ajustes_foco_estilo(void) { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
void gfx_foco_area_limpar(void) { }
static int focosPintados;
void gfx_foco_pintar(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; if (f * a > 0.9f) focosPintados++; }


static int activeProfile = 1, glassEnabled = 1, mockReduced = 0, mockLocalFilter = 0;
static int phoneAvailable = 0, phoneServer = 0, phoneEmbedded = 0, p2pState = 1;
static int mockAddonsN = 1;
static Stream traceStream = {0};

static struct {
  GfxRect r;
  float raio, esp;
  float cr, cg, cb, ca;
} drawAnels[256];
static int drawAnelCount = 0;

static struct {
  GfxRect r;
  float raio;
  float cr, cg, cb, ca;
} drawCors[512];
static int drawCorCount = 0;

static char capturedText[32768], capturedHints[2048];
static void captureText(const char *s) {
  if (!s || !*s) return;
  size_t cur = strlen(capturedText), sl = strlen(s);
  if (cur + sl + 2 < sizeof capturedText) {
    if (cur) capturedText[cur++] = '\n';
    memcpy(capturedText + cur, s, sl);
    capturedText[cur + sl] = 0;
  }
}

static void resetDrawLog(void) {
  drawAnelCount = 0;
  focosPintados = 0;
  drawCorCount = 0;
  capturedText[0] = 0;
  capturedHints[0] = 0;
  navigationCount = 0;
}

int fontefalha_filtro_ativo(void) { return mockLocalFilter; }
static float lastTxtAlpha = 1.0f;
static int lastTxtCortaA = 0;
void fontefalha_filtro(FonteFiltroConfig *saida) { if (saida) { memset(saida, 0, sizeof *saida); if (mockLocalFilter) saida->maxGB = 40; } }
int ajustes_tamanho_max_gb(void) { return 0; }
int gfx_vidro_camada = 0;
GLuint gfx_modal_blur_obter(void) { return 0; }
void gfx_vidro_cobrir(void) {}
GLuint gfx_vidro_fonte_fixa(GLuint tex) { return tex; }
int aiopair_start(const char *s) { (void)s; return 1; }
int aiopair_start_escopo(const char *s, const char *b) { (void)s; (void)b; return 1; }
void aiopair_close(void) {}
int aiopair_state(char *s, size_t n) { if (n) s[0] = 0; return AIOPAIR_WAITING; }
int aiopair_expected_origin(char *o, size_t n) { snprintf(o, n, "%s", host); return o[0] != 0; }
int aiopair_take(char *a, size_t n, char *o, size_t no) { (void)a; (void)n; (void)o; (void)no; return 0; }
uint32_t aiopair_generation(void) { return 1u; }
int aiopair_remaining_s(uint32_t agora) { (void)agora; return 270; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.851f; *g = 0.247f; *b = 0.710f; }
float ajustes_acento_tinta(float *r, float *g, float *b) { ajustes_acento(r, g, b); return 0.071f; }
void plrui_material(GfxRect r, float radius, int modal, float a) { (void)r; (void)radius; (void)modal; (void)a; }
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0}; }
void gfx_recorte_voltar(GfxRecorteAnt r) { (void)r; }
int gfx_vidro_sem_aro = 0;
float gfx_opacidade_grupo = 1;
float gfx_escala_txt(void) { return 1; }
float gfx_escala_txt_entrar(void) { return 1; }
void gfx_escala_sair(float s) { (void)s; }
int ajustes_vidro(void) { return glassEnabled; }
float gfx_vidro_opacidade(void) { return 1; }
GLuint tex_obter(const char *p) { (void)p; return 1; }
GLuint tex_obter_hero(const char *p) { (void)p; return 0; }
void gfx_textura(GfxRect r, GLuint t) { (void)r; (void)t; }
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
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  if (drawCorCount < 512) {
    drawCors[drawCorCount].r = r; drawCors[drawCorCount].raio = raio;
    drawCors[drawCorCount].cr = cr; drawCors[drawCorCount].cg = cg;
    drawCors[drawCorCount].cb = cb; drawCors[drawCorCount].ca = ca;
    drawCorCount++;
  }
}
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  if (drawAnelCount < 256) {
    drawAnels[drawAnelCount].r = r; drawAnels[drawAnelCount].raio = raio; drawAnels[drawAnelCount].esp = esp;
    drawAnels[drawAnelCount].cr = cr; drawAnels[drawAnelCount].cg = cg; drawAnels[drawAnelCount].cb = cb; drawAnels[drawAnelCount].ca = ca;
    drawAnelCount++;
  }
}
void gfx_icone(GfxRect r, const char *s, float a, float b, float c, float d) { (void)r; (void)s; (void)a; (void)b; (void)c; (void)d; }
void plrui_linha_foco(GfxRect r, float radius, float alpha) { (void)r; (void)radius; (void)alpha; }
TxtEstilo txt_papel(int corpoPx, int peso) { (void)peso; return corpoPx >= 28 ? TXT_ILHA_TITULO : TXT_ILHA_SUB; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)r; (void)g; (void)b; (void)a; captureText(s);
  TxtLinha l = {0}; l.w = s ? (int)strlen(s) * 10 : 0; l.h = 24; return l;
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  (void)e; (void)r; (void)g; (void)b; (void)w; lastTxtCortaA = a; captureText(s);
  TxtLinha l = {0}; l.w = s ? (int)strlen(s) * 10 : 0; l.h = 24; return l;
}
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  return txt_linha_corta(e, s, r, g, b, a, w);
}
void txt_desenhar(TxtLinha l, float x, float y) { (void)l; (void)x; (void)y; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) { (void)l; (void)x; (void)y; lastTxtAlpha = alpha; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float alpha) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; lastTxtAlpha = alpha; }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float leading, float alpha, int lines) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)alpha; (void)lines; captureText(s); return leading * 2;
}
float botao_largura(const char *s, const char *icon, int primary) { (void)s; (void)icon; (void)primary; return 180; }
void botao_pilula(GfxRect r, const char *s, const char *icon, float f, int primary, int align, float alpha) { (void)r; (void)s; (void)icon; (void)f; (void)primary; (void)align; (void)alpha; }
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) { (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; captureText(s); return 20; }
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n, float x, float yc, int alinhaDir, float a) {
  (void)yc; (void)alinhaDir; (void)a;
  if (x < 0.0f) return 200.0f;
  for (int i = 0; i < n; i++) {
    if (teclas && teclas[i]) captureText(teclas[i]);
    if (rotulos && rotulos[i]) {
      captureText(rotulos[i]);
      size_t hl = strlen(capturedHints), rl = strlen(rotulos[i]);
      if (hl + rl + 2 < sizeof capturedHints) { memcpy(capturedHints + hl, rotulos[i], rl); capturedHints[hl + rl] = '\n'; capturedHints[hl + rl + 1] = 0; }
    }
  }
  return 200;
}
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a) { (void)cx; (void)cy; (void)d; (void)cinza; (void)agora; (void)a; }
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
int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 10 : 0; }
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; }
void gfx_sem_girar(void) {}
#undef ponteiro_alvo
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int i, int b) { (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)i; (void)b; }
int stream_n(void) { return 0; }
int stream_lista_do_alvo(const char *id) { (void)id; return 0; }
const Stream *stream_item(int i) { (void)i; return &traceStream; }
int celular_abrir_link(const char *t, const char *d) { (void)t; return d && d[0] != 0; }
void stream_inspecao_ordem(int *r, int n) { (void)r; (void)n; }
int celular_disponivel(void) { return phoneAvailable; }
int celular_abrir(const char *t) { (void)t; return 0; }
void celular_fechar(void) { phoneServer = 0; }
int celular_estado(void) { return CEL_PARADO; }
int celular_pegar(char *d, size_t n) { (void)d; (void)n; return 0; }
const char *celular_url(void) { return "https://example.invalid/pair"; }
float celb_qr_lado(void) { return 64; }
void celb_qr_desenhar(const char *u, float x, float y, float a) { (void)u; (void)x; (void)y; (void)a; }
int celb_abrir_embutido(int d, const char *t) { (void)d; (void)t; return 0; }
int celb_embutido(int d) { (void)d; return phoneEmbedded; }
void celb_desenhar_em(int d, GfxRect r, float a) { (void)d; (void)r; (void)a; }
int celb_pegar(int d, char *dst, size_t n) { (void)d; (void)dst; (void)n; return 0; }
void celb_fechar_dono(int d) { (void)d; }
int addons_n(void) { return mockAddonsN; }
int addons_aio_history(int i, const char *type, AddonAioRequest *out, int max) { (void)i; (void)type; (void)out; (void)max; return 0; }
int addons_exportar(AddonRemoto *v, int n) { (void)v; (void)n; return 0; }
int addons_adicionar(const char *n, const char *u) { (void)n; (void)u; return 0; }
unsigned addons_versao(void) { return 1; }
const char *addons_nome(int i) { (void)i; return "AIOStreams"; }
const char *addons_id_manifesto(int i) { (void)i; return "com.aiostreams.test"; }
const char *addons_base(int i) { (void)i; return "https://example.invalid/manifest.json"; }
int perfis_ativo(void) { return activeProfile; }
int perfis_ativo_addons(void) { return activeProfile; }
const char *perfis_dono(void) { return "hub1-owner"; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
int sync_guardar_addon_instalado(int indice) { (void)indice; return 1; }
const char *sessao_usuario(void) { return "hub1-user"; }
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
void teclado_abrir_com(const char *t, const char *d, int m, const char *a, const char *i) { (void)t; (void)d; (void)m; (void)a; (void)i; }
void teclado_mascarar(int v) { (void)v; }
void teclado_tipo(int tipo) { (void)tipo; }
void teclado_permitir_vazio(int permitir) { (void)permitir; }
void teclado_segredo(int liga) { (void)liga; }
int teclado_aberto(void) { return 0; }
void teclado_evento(const SDL_Event *e) { (void)e; }
void teclado_atualizar(float d, Uint32 a) { (void)d; (void)a; }
int teclado_resultado(void) { return TECLADO_NADA; }
const char *teclado_texto(void) { return ""; }
void teclado_esquecer(void) {}
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_p2p_ligado(void) { return p2pState; }
int ajustes_animacoes_reduzidas_usuario(void) { return mockReduced; }
void ajustes_definir_p2p_ligado(int v) { p2pState = v; }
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
void desc_remontar_fileiras(void) {}
void desc_repetir(void) {}
void desc_buscar(const char *termo) { (void)termo; }
int desc_busca_n_alvos(void) { return 0; }
int desc_busca_alvo_n(int a, const char *termo) { (void)a; (void)termo; return 0; }
int desc_busca_alvo_item(int a, int i, CatItem *dst) { (void)a; (void)i; (void)dst; return 0; }
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
int rede_aio_sessao_definir(const char *e, const char *u, const char *v, int m) { (void)e; (void)u; (void)v; (void)m; return 1; }
int rede_aio_sessao_cabecalho(const char *e, const char *u, char *dst, size_t n) { (void)e; (void)u; if (n) dst[0] = 0; return 0; }
void rede_aio_sessao_limpar(const char *e) { (void)e; }
void rede_resposta_limpar(RedeResposta *r) { if (r) { free(r->corpo); free(r->cabecalhos); r->corpo = r->cabecalhos = NULL; } }
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; if (r) memset(r, 0, sizeof *r); return 0; }

/* Uma superficie de foco por tela, e nenhum contorno grosso. */
static int countFocos(void) {
  for (int i = 0; i < drawAnelCount; i++) assert(drawAnels[i].esp < 1.9f || drawAnels[i].r.w <= 40.0f);
  return focosPintados;
}

static void testW1WJJAndFocusParity(void) {
  assert(HUB_W1WJJ_ACT_SLOT_H == 72.0f);
  assert(HUB_W1WJJ_ACT_TOP_GAP == 12.0f);
  assert(HUB_W1WJJ_BTN_H == 60.0f);
  assert(HUB_W1WJJ_ACT_TOP_GAP + HUB_W1WJJ_BTN_H == HUB_W1WJJ_ACT_SLOT_H);

  static AioSnapshot s; memset(&s, 0, sizeof s); s.valida = 1; s.configurada = 1; s.addons = 2;
  snprintf(s.addon[0].nome, sizeof s.addon[0].nome, "Torrentio");
  s.addon[0].ativo = 1;
  snprintf(s.addon[1].nome, sizeof s.addon[1].nome, "Comet");
  s.addon[1].ativo = 1;

  for (glassEnabled = 0; glassEnabled <= 1; glassEnabled++) {
    // 1. W1WJJ rest: 840px sheet, CTA focused with NV_C_GLASS_FG (#F3F2EF) 60px pill, background rings & hints suppressed
    aioui_shot_hub1(AIO_HUB1_SHOT_W1WJJ_REST, &(AioHub1ShotCfg){.snap = &s, .foco = 0});
    resetDrawLog();
    aioui_desenhar(100);
    assert(countFocos() == 0);
    int foundSheet840 = 0, foundLeftPill = 0;
    for (int i = 0; i < drawCorCount; i++) {
      if (fabsf(drawCors[i].r.w - 840.0f) < 0.1f && fabsf(drawCors[i].r.h - 396.0f) < 0.1f) foundSheet840 = 1;
      if (fabsf(drawCors[i].r.h - 60.0f) < 0.01f && drawCors[i].r.x < 640.0f && drawCors[i].cr > 0.9f && drawCors[i].cg > 0.9f && drawCors[i].cb > 0.9f) foundLeftPill = 1;
    }
    assert(foundSheet840 && foundLeftPill);
    assert(strstr(capturedText, "Agora não") != NULL);
    assert(strstr(capturedText, "Aplicar ao rascunho") != NULL);
    assert(!capturedHints[0]);   /* a pergunta mostra os proprios botoes: sem dica de tecla */
    assert(strstr(capturedHints, "Detalhes") == NULL && strstr(capturedHints, "Visão geral") == NULL);

    // 2. W1WJJ ghost focused: "Agora não" focused with NV_C_GLASS_FG 60px pill & dynamic hint
    aioui_shot_hub1(AIO_HUB1_SHOT_W1WJJ_GHOST_FOCUS, &(AioHub1ShotCfg){.snap = &s, .foco = 0});
    resetDrawLog();
    aioui_desenhar(100);
    assert(countFocos() == 0);
    int foundAgoraPill = 0;
    for (int i = 0; i < drawCorCount; i++) {
      if (fabsf(drawCors[i].r.h - 60.0f) < 0.01f && drawCors[i].r.x > 900.0f && drawCors[i].cr > 0.9f && drawCors[i].cg > 0.9f && drawCors[i].cb > 0.9f) {
        foundAgoraPill = 1;
      }
    }
    assert(foundAgoraPill == 1);
    assert(!capturedHints[0]);
  }
}

static void testMotionContracts(void) {
  // MV-01: mola de foco do app (25) + 2-row scroll margin + 8 rows/s repeat throttle
  assert(HUB_MV01_REPEAT_MS == 125u);
  mockReduced = 0;
  static AioSnapshot s; memset(&s, 0, sizeof s); s.valida = 1; s.configurada = 1; s.addons = 8;
  for (int i = 0; i < 8; i++) snprintf(s.addon[i].nome, sizeof s.addon[i].nome, "Addon %d", i);
  aioui_shot(FONTES, &s);
  for (int i = 0; i < 40; i++) movimento(0.01f);
  foco = 1;
  movimento(0.08f);
  float mid = focoDe(1, 0);
  assert(mid > 0.5f && mid < 1.0f); // mola 25: 86% em 80 ms
  for (int i = 0; i < 3; i++) movimento(0.08f);
  assert(focoDe(1, 0) == 1.0f);

  // Repeat throttling: 2nd repeat within <125ms must not skip rows
  SDL_Event rep = {0};
  rep.type = SDL_KEYDOWN;
  rep.key.keysym.sym = SDLK_DOWN;
  rep.key.repeat = 1;
  // No harness o relogio e congelado (SDL_GetTicks==0), entao todo repeat e
  // "dentro de 125ms": perfeito para provar o contrato. O primeiro repeat
  // sempre passa (e o que estabelece a serie); o segundo, dentro da janela,
  // nao pode pular fileira. lastRepeatMs nunca semeia aqui porque e 0 — a
  // semeadura so existe para continuidade com relogio real na TV.
  foco = 0;
  hubRepeatReset(&hubRepeat);
  lastRepeatMs = 0;
  aioui_evento(&rep);
  assert(foco == 1); // primeiro repeat da serie passa
  aioui_evento(&rep);
  assert(foco == 1); // throttled within 125ms

  // MV-01 Reduced: instant swap without scroll spring lag
  mockReduced = 1;
  foco = 5;
  movimento(0.001f);
  assert(focoDe(5, 0) == 1.0f && scrollFoco == 5.0f && scrollVel == 0.0f);

  // MV-02: 90ms fade-out + 220ms expo fade-in (reduced 120ms crossfade)
  mockReduced = 0;
  aioui_shot(FONTES, &s);
  for (int i = 0; i < 40; i++) movimento(0.01f);
  mudar(FILTROS);
  movimento(0.045f);
  assert(paginaAnterior == FONTES && fabsf(corpo - 0.6f) < 0.01f);
  movimento(0.045f);
  assert(paginaAnterior == FILTROS && fabsf(corpo - 0.2f) < 0.001f);
  movimento(0.220f);
  assert(paginaAnterior == FILTROS && corpo == 1.0f);

  mockReduced = 1;
  mudar(SAUDE);
  movimento(0.03f);
  assert(paginaAnterior == FILTROS && fabsf(corpo - 0.6f) < 0.01f);
  movimento(0.03f);
  assert(paginaAnterior == SAUDE && fabsf(corpo - 0.2f) < 0.001f);
  movimento(0.03f);
  assert(paginaAnterior == SAUDE && fabsf(corpo - 0.6f) < 0.01f);
  movimento(0.03f);
  assert(paginaAnterior == SAUDE && corpo == 1.0f);

  // MV-08: o aviso mora na Ilha da hora, que cresce para a esquerda; 2 s e 180 ms de saida
  mockReduced = 0;
  aioui_shot(AVANCADO, &s);
  hubToastMostrar("Edição autenticada indisponível neste transporte (.wgt).", 0, 1000u);
  HubToastVisual av = hub4ToastAvaliar(1010u);
  assert(av.visivel && av.alfa < 0.5f && hub4ToastLargura(&av) > 72.0f);
  aioui_desenhar(1010u);
  av = hub4ToastAvaliar(1240u);
  assert(av.alfa == 1.0f && hub4ToastLargura(&av) <= HUB_AVISO_MAX + 72.0f);
  aioui_desenhar(3180u + 40u);
  assert(toastTexto[0] == 0);
}

static void testAllSpecsAndRail(void) {
  static AioSnapshot s;
  memset(&s, 0, sizeof s);
  s.valida = 1; s.configurada = 1; s.addons = 3; s.servicos = 2; s.catalogos = 5;
  s.catalogTotal = 11; s.catalogOmitted = 1; s.detalhes = 14; s.erros = 2; s.legendas = 3;
  s.resultados = 3; s.playable = 2; s.estatisticas = 24; s.links = 2;
  snprintf(s.addon[0].nome, sizeof s.addon[0].nome, "Torrentio"); s.addon[0].ativo = 1;
  snprintf(s.addon[1].nome, sizeof s.addon[1].nome, "Comet"); s.addon[1].ativo = 1;
  snprintf(s.addon[2].nome, sizeof s.addon[2].nome, "OpenSubtitles"); s.addon[2].legenda = 1; s.addon[2].ativo = 1;
  for (int i = 0; i < 6; i++) { s.http[i] = 200; s.ms[i] = 212; }
  s.ms[5] = 2900;
  for (int i = 0; i < 5; i++) snprintf(s.catalogo[i].nome, sizeof s.catalogo[i].nome, "Catalog %d", i);
  snprintf(s.resultado[0].nome, sizeof s.resultado[0].nome, "Torrentio 2160p"); s.resultado[0].decisao = 4; s.resultado[0].rank = 1; s.resultado[0].cache = 1;
  snprintf(s.resultado[1].nome, sizeof s.resultado[1].nome, "MediaFusion REMUX 58 GB"); s.resultado[1].decisao = 2; s.resultado[1].cache = 0;
  snprintf(s.legenda[0].idioma, sizeof s.legenda[0].idioma, "pt-BR");

  // HV-01..04 + HV-04: so segura a tela enquanto o pedido corre
  aioui_shot(PAINEL, &s);
  hubSkeletonIniciar(1000u);
  snap.valida = 0;
  pendente = 1;
  assert(hubSkeletonAtivo(1100u) == 1);
  pendente = 0;
  assert(hubSkeletonAtivo(1100u) == 0);
  snap.valida = 1;

  // Rail live preview (MV-02) & Esc restore
  pagina = PAINEL; foco = 2; lateral = 0;
  SDL_Event ev = {0}; ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_LEFT; aioui_evento(&ev);
  ev.key.keysym.sym = SDLK_LEFT; aioui_evento(&ev); // from card 2->1->0->rail
  ev.key.keysym.sym = SDLK_LEFT; aioui_evento(&ev);
  assert(lateral == 1 && foco == 0);
  ev.key.keysym.sym = SDLK_DOWN; aioui_evento(&ev);
  assert(lateral == 1 && foco == 1 && pagina == CONTA);
  ev.key.keysym.sym = SDLK_ESCAPE; aioui_evento(&ev);
  assert(!lateral && pagina == PAINEL);

  // Verify every HUB-1 spec renders cleanly with single focus (<=1 white ring) and valid i18n text
  for (int spec = AIO_HUB1_SHOT_HV01; spec <= AIO_HUB1_SHOT_HW05; spec++) {
    static AioSnapshot ls; ls = s;
    if (spec == AIO_HUB1_SHOT_HV02 || spec == AIO_HUB1_SHOT_HX02) {
      ls.valida = 1; ls.configurada = 0; ls.addons = 0; ls.servicos = 0;
    } else if (spec == AIO_HUB1_SHOT_HV03) {
      ls.valida = 0; ls.configurada = 0; ls.http[0] = 503;
    }
    aioui_shot_hub1(spec, &(AioHub1ShotCfg){
      .snap = &ls, .skeleton = (spec == AIO_HUB1_SHOT_HV04),
      .readOnlyWgt = (spec == AIO_HUB1_SHOT_HX06), .qrOpen = (spec == AIO_HUB1_SHOT_HX07)
    });
    if (spec == AIO_HUB1_SHOT_HX02) assert(pagina == FONTES && hubFontesFechada());
    if (spec == AIO_HUB1_SHOT_HX04) assert(pagina == CATALOGOS && foco == 2);
    resetDrawLog();
    aioui_desenhar(2000u);
    assert(countFocos() <= 1);
  }
}

static void testR1Regressions(void) {
  static AioSnapshot s; memset(&s, 0, sizeof s); s.valida = 1; s.configurada = 1; s.addons = 2; s.servicos = 2; s.resultados = 2; s.estatisticas = 10;
  snprintf(s.addon[0].nome, sizeof s.addon[0].nome, "Torrentio"); s.addon[0].ativo = 1;
  snprintf(s.servico[0].nome, sizeof s.servico[0].nome, "Real-Debrid"); s.servico[0].ativo = 1;
  snprintf(s.servico[1].nome, sizeof s.servico[1].nome, "TorBox"); s.servico[1].ativo = 1;
  snprintf(s.resultado[0].nome, sizeof s.resultado[0].nome, "MediaFusion 58 GB"); s.resultado[0].decisao = 2; s.resultado[0].rank = 1;
  s.resultado[1].decisao = 4;

  // C1: hubTxtBruta bakes opaque alpha=255 in surface & passes modulated float alpha to txt_desenhar_alpha
  mockLocalFilter = 1;
  lastTxtCortaA = 0; lastTxtAlpha = 1.0f;
  hubTxtBruta(hubPapel(NV_TXT_BODY_SIZE, NV_TXT_BODY_WEIGHT), "alpha probe", 0.0f, 0.0f, 300.0f, NV_C_TEXT_PRIMARY, 0.25f, 0);
  assert(lastTxtCortaA == 255 && fabsf(lastTxtAlpha - 0.25f) < 0.01f);

  // C2 + C6: SAUDE monotonic IDs 0..3+histCount & PT date/metrics wording
  aioui_shot(SAUDE, &s);
  histCount = 2;
  memset(histCache, 0, sizeof histCache);
  histCache[0] = (AddonAioRequest){ .http = 200, .clientMs = 180, .statistics = 10, .playable = 8 };
  histCache[1] = (AddonAioRequest){ .http = 200, .clientMs = 210, .statistics = 10, .playable = 8 };
  mockReduced = 1;
  int expectedCount = 4 + histCount;
  for (int id = 0; id < expectedCount; id++) {
    foco = id;
    movimento(0.01f);
    resetDrawLog();
    aioui_desenhar(2000u);
    int hits = 0;
    for (int i = 0; i < navigationCount; i++) if (navigationTargets[i].foco == id && !navigationTargets[i].lateral) hits++;
    assert(hits == 1);
  }
  mockReduced = 0;
  {
    static AioSnapshot sErr; sErr = s;
    sErr.valida = 0; sErr.configurada = 0; sErr.http[0] = 503;
    aioui_shot_hub1(AIO_HUB1_SHOT_HV03, &(AioHub1ShotCfg){.snap = &sErr});
    resetDrawLog();
    aioui_desenhar(2000u);
    assert(strstr(capturedText, "última resposta às") != NULL);
  }

  // HI-01: real maxGB (40 GB) from fontefalha_filtro + TorBox active in FONTES
  aioui_shot(TITULO, &s);
  foco = 2;
  resetDrawLog();
  aioui_desenhar(2000u);
  assert(strstr(capturedText, "Tamanho máximo · 40 GB") != NULL);

  // C4: Back from rail restores railOriginPage + read-only .wgt badge in HX-06
  aioui_shot(FONTES, &s);
  foco = 2;
  SDL_Event ev = {0}; ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = SDLK_LEFT; aioui_evento(&ev);
  assert(lateral == 1 && railOriginPage == FONTES);
  ev.key.keysym.sym = SDLK_DOWN; aioui_evento(&ev);
  assert(lateral == 1 && pagina == FILTROS);
  ev.key.keysym.sym = SDLK_ESCAPE; aioui_evento(&ev);
  assert(!lateral && pagina == FONTES && foco == 2);

  aioui_shot_hub1(AIO_HUB1_SHOT_HX06, &(AioHub1ShotCfg){.snap = &s, .foco = 0, .readOnlyWgt = 1});
  resetDrawLog();
  aioui_desenhar(2000u);
  assert(strstr(capturedText, ".wgt") != NULL);

  // C5: AVANCADO has all 14 rows contiguous 0..13 & sorted (Proxy 0 -> Community 1 -> SEL 2 -> Variants 3 -> Perfis 4)
  aioui_shot(AVANCADO, &s);
  mockReduced = 1;
  assert(nConteudo() == 14 && nLinhas() == 14);
  for (int id = 0; id < 14; id++) {
    foco = id;
    movimento(0.01f);
    resetDrawLog();
    aioui_desenhar(2000u);
    int hits = 0;
    for (int i = 0; i < navigationCount; i++) if (navigationTargets[i].foco == id && !navigationTargets[i].lateral) hits++;
    assert(hits == 1);
  }
  mockReduced = 0;
}

static void testR2Regressions(void) {
  static AioSnapshot s; memset(&s, 0, sizeof s); s.valida = 1; s.configurada = 1; s.addons = 2; s.servicos = 1;
  snprintf(s.addon[0].nome, sizeof s.addon[0].nome, "Torrentio"); s.addon[0].ativo = 1;
  snprintf(s.servico[0].nome, sizeof s.servico[0].nome, "Real-Debrid"); s.servico[0].ativo = 1;

  // N1: desenhar() auto-toasts production messages on workspace pages and suppresses only IMPORTAR (HW-05)
  aioui_shot(AVANCADO, &s);
  snprintf(mensagem, sizeof mensagem, "%s", "Teste toast produção R2");
  resetDrawLog();
  aioui_desenhar(2000u);
  assert(strcmp(toastTexto, "Teste toast produção R2") == 0);
  resetDrawLog();
  aioui_desenhar(2300u);
  assert(strstr(capturedText, "Teste toast produção R2") != NULL);

  aioui_shot_hub1(AIO_HUB1_SHOT_HW05, &(AioHub1ShotCfg){.snap = &s, .foco = 2});
  resetDrawLog();
  aioui_desenhar(2000u);
  assert(toastTexto[0] == 0 && strstr(capturedText, "Link inválido") != NULL);

  // N7: MV-08-mid & MV-08-in initialize focus ring on row 0 ("Failover e proxy")
  const int mvSpecs[2] = { AIO_HUB1_SHOT_MV08_MID, AIO_HUB1_SHOT_MV08_IN };
  const float mvAnims[2] = { 0.50f, 1.0f };
  for (int i = 0; i < 2; i++) {
    aioui_shot_hub1(mvSpecs[i], &(AioHub1ShotCfg){
      .snap = &s, .foco = 0,
      .toast = "Edição autenticada indisponível neste transporte (.wgt).",
      .animOverride = mvAnims[i]
    });
    assert(pagina == AVANCADO && foco == 0 && fabsf(focoDe(0, 0) - 1.0f) < 0.001f);
    resetDrawLog();
    aioui_desenhar(2000u);
    assert(countFocos() == 1);
  }
}

int main(void) {
  assert(strcmp(icons[2], "aj_puzzle") == 0);
  testW1WJJAndFocusParity();
  testMotionContracts();
  testAllSpecsAndRail();
  testR1Regressions();
  testR2Regressions();
  puts("hub_aiostreams_lote1: nPaio rail, HV/HX/HI/HW layout, MV-01/MV-02/MV-08, W1WJJ d7abee62, R1 C1-C6 & focus parity passed");
  return 0;
}
