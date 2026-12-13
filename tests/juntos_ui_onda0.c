// Pointer isolation, invite toast, code entry, and UI label checks for Bloco 09 Wave 0.
#define _GNU_SOURCE
#include "../src/juntosui.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// ---- UI & engine stubs for headless pointer/state testing -------------------------------------
float gfx_opacidade_grupo = 1.0f;
float gfx_tex_aspect_atual = 0.0f;
float gfx_hdr_ui = 1.0f;
float gfx_card_forcar_cover_atual = 0.0f;
float (*stream_folha_sala_h)(void) = NULL;
void (*stream_folha_sala_desenhar)(float x, float y, float w, float a) = NULL;

static int fakeJuntosDisp = 1, fakeJuntosAtivo = 0, fakeJuntosNoPlayer = 0;
static int fakePlayerAberto = 0, fakeHost = 1, fakeCanCtrl = 1, fakeAguardaFonte = 0;
static int fakePreload = 1;
static JsMotor fakeMotor;
static CatItem fakeCat = { .imdb = "tt1234567", .titulo = "Teste Filme", .tipo = "movie" };
static SvAmigo fakeAmigo = { .id = "friend-1", .nome = "Ana" };

static int toastCalls = 0, ilhaCalls = 0, codeEnters = 0;
static int velvetSeen = 0, sessionHeaderSeen = 0, windowsPlatSeen = 0, sessaoSeen = 0;
static int pauseReqCalls = 0, esperaValSet = 0, fakeControles = 0, fakeClockRect = 0;
static float avatarXs[8], avatarWs[8], avatarYs[8], avatarHs[8];
static int avatarCount = 0;
static char lastIlhaKey[64], lastIlhaB0[40], lastIlhaB1[40], lastIlhaText[160];
static int lastIlhaNB = 0;
static int pauseTitle, pauseChoice, continueChoice, pauseAction, pauseRequest, panelMembers;
static int exitTitle, lobbyHeaderSeen;
static int bgHits = 0;

static void checkRenderedText(const char *s) {
  if (!s) return;
  if (!strcmp(s, "Sair da sala?")) exitTitle++;
  if (!strcmp(s, "Ana pediu uma pausa")) pauseTitle++;
  if (!strcmp(s, "Pausar")) pauseChoice++;
  if (!strcmp(s, "Continuar")) continueChoice++;
  if (!strcmp(s, "Pedir pausa")) pauseRequest++;
  if (camada == CAMADA_PAINEL && !strcmp(s, "Sala")) sessionHeaderSeen++;
  if (!strcmp(s, "Na sala · 2 de 5")) panelMembers++;
  if (!strcmp(s, "Sua sala privada · 2 de 5 lugares")) lobbyHeaderSeen++;
  if (camada == CAMADA_SAIR) assert(!strstr(s, "Sessão") && !strstr(s, "sessão"));
  if (strstr(s, "Velvet")) velvetSeen++;
  if (!strcmp(s, "Sala em andamento")) sessionHeaderSeen++;
  if (camada != CAMADA_SAIR && (strstr(s, "Sessão") || strstr(s, "sessão"))) sessaoSeen++;
  if (strstr(s, "Windows")) windowsPlatSeen++;
}

int perftv_enabled = 0;
int perftv_uploads = 0;

int ajustes_animacoes_reduzidas_usuario(void) { return 1; }
int ajustes_tinta_foco(void) { return 0; }
int ajustes_relogio_ligado(void) { return 1; }
int ajustes_vidro(void) { return 0; }

const char *i18n(const char *s) { return s; }

void layout_janela_definir(int w, int h) { (void)w; (void)h; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float e) { (void)e; }
float gfx_escala_ui(void) { return 1.0f; }
void gfx_transformar(float x, float y, float s, float dx, float dy) { (void)x; (void)y; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; GfxRecorteAnt r = {0}; return r; }
void gfx_recorte_voltar(GfxRecorteAnt a) { (void)a; }
void gfx_sem_recorte(void) {}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_degrade(GfxRect r, float raio, int horiz, int n, const float *pos, const unsigned *cor) {
  (void)r; (void)raio; (void)horiz; (void)n; (void)pos; (void)cor;
}
void gfx_sombra_caixa(GfxRect r, float raio, float dx, float dy, float blur, unsigned cor) {
  (void)r; (void)raio; (void)dx; (void)dy; (void)blur; (void)cor;
}
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float p0, float p1, float p2, float p3, float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)p0; (void)p1; (void)p2; (void)p3; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {
  (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel_fora(GfxRect r, float raio, float folga, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)folga; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_arco(GfxRect r, float esp, float ini, float frac, float cr, float cg, float cb, float ca) {
  (void)r; (void)esp; (void)ini; (void)frac; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_vidro_painel(GfxRect r, float raio, float fundo, float a) { (void)r; (void)raio; (void)fundo; (void)a; }
void gfx_veu_base(GfxRect r, float raio, float frac, float a) { (void)r; (void)raio; (void)frac; (void)a; }
void gfx_veu_css(GfxRect r, int borda, float curva, float fim, float a) { (void)r; (void)borda; (void)curva; (void)fim; (void)a; }
void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb,
                    float ca, GfxRect painel, float raioPx, float alfaPainel) {
  (void)s; (void)foco; (void)parx; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
  (void)painel; (void)raioPx; (void)alfaPainel;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance,
                   float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alcance; (void)cr; (void)cg; (void)cb; (void)ca;
}
float gfx_px_por_unidade(void) { return 1.0f; }
int gfx_mini_alvo(GfxMini *m, int w, int h) { (void)m; (void)w; (void)h; return 0; }
void gfx_mini_comecar(GfxMini *m, float x0, float y0, float esc) { (void)m; (void)x0; (void)y0; (void)esc; }
void gfx_mini_terminar(void) {}
int gfx_mini_ativo(void) { return 0; }
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raioPx, float a) { (void)m; (void)r; (void)raioPx; (void)a; }
void gfx_mini_liberar(GfxMini *m) { (void)m; }
void gfx_tex_esquecer(GLuint t) { (void)t; }
GLuint tex_obter(const char *u) { (void)u; return 0; }
GLuint tex_obter_larg(const char *u, float w) { (void)u; (void)w; return 0; }
GLuint tex_obter_hero(const char *u) { (void)u; return 0; }
float tex_aspecto(const char *u) { (void)u; return 1.0f; }

TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)r; (void)g; (void)b; (void)a;
  checkRenderedText(s);
  TxtLinha l = {0};
  l.w = s ? (int)strlen(s) * 10 : 10;
  l.h = 24;
  return l;
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  (void)maxW;
  return txt_linha(e, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
void txt_desenhar_rect(TxtLinha l, GfxRect r, float cr, float cg, float cb, float alpha) {
  (void)cr; (void)cg; (void)cb;
  txt_desenhar_alpha(l, r.x, r.y, alpha);
}
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float lh, float a, int maxL) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)lh; (void)a; (void)maxL;
  checkRenderedText(s);
  return lh;
}
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float a, float tr) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a; (void)tr;
  checkRenderedText(s);
  return 100.0f;
}

float botao_largura(const char *rotulo, const char *icone, int prim) {
  (void)icone; (void)prim;
  checkRenderedText(rotulo);
  return rotulo ? (float)(strlen(rotulo) * 10 + 48) : 120.0f;
}
void botao_pilula(GfxRect r, const char *rot, const char *ic, float f, int prim, int exp, float a) {
  (void)r; (void)ic; (void)f; (void)prim; (void)exp; (void)a;
  checkRenderedText(rot);
}
int botao_superficie(GfxRect r, float f, float a) { (void)r; (void)f; (void)a; return 245; }
void botao_disco(GfxRect r, const char *ic, float f, float a) { (void)r; (void)ic; (void)f; (void)a; }

void plrui_material_plano(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
void plrui_linha_foco(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
void plrui_pilula_foco(GfxRect r, float a) { (void)r; (void)a; }
int logotitulo_desenhar(const CatItem *ci, const char *nome, TxtEstilo e, float x, float y, float maxW, float maxH, float lh, float a) {
  (void)ci; (void)nome; (void)e; (void)x; (void)y; (void)maxW; (void)maxH; (void)lh; (void)a; return 0;
}
void rec_avatar(GfxRect a, const char *u, const char *nome, const char *id, float alpha) {
  (void)u; (void)nome; (void)id; (void)alpha;
  if (avatarCount < 8) { avatarXs[avatarCount] = a.x; avatarYs[avatarCount] = a.y; avatarWs[avatarCount] = a.w; avatarHs[avatarCount] = a.h; avatarCount++; }
}
float badges_desenhar(uint64_t mask, float x, float y, float w, float h, float a) {
  (void)mask; (void)x; (void)y; (void)w; (void)h; (void)a; return 0;
}
float marca_formato(FormatoMarca f, float x, float y, float altura, float r, float g, float b, float a) {
  (void)f; (void)x; (void)y; (void)altura; (void)r; (void)g; (void)b; (void)a; return 0;
}
float marca_formato_largura(FormatoMarca f, float altura) { (void)f; (void)altura; return 0; }
uint64_t badges_detectar(const char *m) { (void)m; return 0; }
int qr_gerar(Qr *q, const char *t) { (void)q; (void)t; return 0; }

int cat_n(void) { return 1; }
const CatItem *cat_item(int i) { return i == 0 ? &fakeCat : NULL; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
int socialvis_n_amigos(void) { return 1; }
const SvAmigo *socialvis_amigo(int i) { return i == 0 ? &fakeAmigo : NULL; }
int central_aberta(void) { return 0; }

void ilha_avisar(const char *c, int t, const char *ic, const char *txt, unsigned ms, int m) {
  (void)c; (void)t; (void)ic; (void)txt; (void)ms; (void)m;
}
void ilha_avisar_ex(const IlhaAvisoEx *e) {
  ilhaCalls++;
  if (!e) return;
  snprintf(lastIlhaKey, sizeof lastIlhaKey, "%s", e->chave ? e->chave : "");
  snprintf(lastIlhaText, sizeof lastIlhaText, "%s", e->texto ? e->texto : "");
  lastIlhaNB = e->modal ? e->modal->nBotoes : 0;
  snprintf(lastIlhaB0, sizeof lastIlhaB0, "%s", (e->modal && e->modal->nBotoes > 0) ? e->modal->botao[0] : "");
  snprintf(lastIlhaB1, sizeof lastIlhaB1, "%s", (e->modal && e->modal->nBotoes > 1) ? e->modal->botao[1] : "");
}
const char *ilha_forte(char *dst, size_t tam, const char *s) { snprintf(dst, tam, "%s", s ? s : ""); return dst; }
void ilha_cartao(int qual, const IlhaCartao *c) { (void)qual; (void)c; }

static IlhaCorpo pedIlhaFn = NULL;
static void *pedIlhaU = NULL;
static float pedIlhaW = 0, pedIlhaH = 0;
void ilha_corpo(float w, float h, IlhaCorpo fn, void *u) {
  pedIlhaW = w; pedIlhaH = h; pedIlhaFn = fn; pedIlhaU = u;
}

static PlrIlhaPedido pedPlr = {0};
static int hasPedPlr = 0;
void plrilha_pedir(const PlrIlhaPedido *p) { pedPlr = *p; hasPedPlr = 1; }
void plrilha_esconder(void) {}
int plrilha_direita(void) { return 1; }
int plrilha_rect(GfxRect *r) {
  if (!fakeClockRect) return 0;
  if (r) *r = (GfxRect){ 1420.0f, 32.0f, 436.0f, 60.0f };
  return 1;
}

void spainel_lateral(float e, const char *kick, const char *tit, SpLateralCorpo fn, void *u) {
  (void)e; (void)kick; (void)tit;
  if (fn) fn((GfxRect){ 1168, 217, 664, 783 }, 1.0f, u);
}
float spainel_lateral_secao(GfxRect a, float y, const char *r, float alpha, int p) {
  (void)a; (void)y; (void)r; (void)alpha; (void)p; return 48.0f;
}
void spainel_lateral_linha(GfxRect a, float y, float h, float f, float alpha) {
  (void)a; (void)y; (void)h; (void)f; (void)alpha;
}

int player_aberto(void) { return fakePlayerAberto; }
void player_juntos_pausar(int pausado) { (void)pausado; }
static int celularOnline, envioOk, chamadasCelular;
int companion_conectado_n(void) { return celularOnline; }
int companion_dispositivos(CompDispositivo *out, int max) {
  if (!celularOnline || max < 1) return 0;
  out[0] = (CompDispositivo){ .celId = "cel-1", .nome = "Ana", .online = 1 };
  return 1;
}
int companion_chamar_celular(const char *id, const char *acao) {
  assert(!strcmp(id, "cel-1") && !strcmp(acao, "sala"));
  chamadasCelular++;
  return envioOk;
}
int player_controles_visiveis(void) { return fakeControles; }
void player_toast_ex(const char *s, unsigned ms, const char *ic, int a) {
  (void)s; (void)ms; (void)ic; (void)a; toastCalls++;
}
void player_evento(const SDL_Event *e) { (void)e; }

int perfil_infantil_ativo(void) { return 0; }
int juntosui_opcoes_visiveis(void) { return 0; }
int juntosui_player_ocupado(void) { return player_controles_visiveis(); }
void plrilha_suprimir_quadro(void) {}
void gfx_material_tv(GfxRect r, float raio, int papel, float a) {
  (void)r; (void)raio; (void)papel; (void)a;
}

int juntos_disponivel(void) { return fakeJuntosDisp; }
int juntos_ativo(void) { return fakeJuntosAtivo; }
int juntos_no_player(void) { return fakeJuntosNoPlayer; }
const JsMotor *juntos_motor(void) { return &fakeMotor; }
const char *juntos_titulo(void) { return "Teste Filme"; }
const char *juntos_id(void) { return "room1"; }
const char *juntos_codigo(void) { return "ABC123"; }
int juntos_precisa_auth(void) { return 0; }
const char *juntos_url_celular(void) { return ""; }
Uint32 juntos_url_celular_em(void) { return 0; }
int juntos_conexao_caiu(void) { return 0; }
int juntos_reconectando(void) { return 0; }
void juntos_tentar_reconectar(void) {}
int juntos_sou_anfitriao(void) { return fakeHost; }
int juntos_pode_controlar(void) { return fakeCanCtrl; }
void juntos_preparar(const char *id, int t, int e, const char *tit, const char *pos, const char *const *c, int n, int so) {
  (void)id; (void)t; (void)e; (void)tit; (void)pos; (void)c; (void)n; (void)so;
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
}
int juntos_pode_convidar_amigos(void) { return 1; }
int juntos_convite_confirmado(const char *id) { (void)id; return 0; }
int juntos_convidar(const char *const *c, int n) { (void)c; (void)n; return 1; }
void juntos_entrar_id(const char *id) { (void)id; }
void juntos_entrar_codigo(const char *cod) { (void)cod; codeEnters++; }
void juntos_sair(void) { fakeJuntosAtivo = fakeJuntosNoPlayer = 0; }
int juntos_precarregando(void) { return fakePreload; }
int juntos_comecar(void) { return 1; }
int juntos_encerrar(void) { return 1; }
int juntos_controle_anfitriao(int so) { fakeMotor.sala.controleAnf = so; return 1; }
int juntos_definir_espera(int seg) { fakeMotor.sala.espera = seg; esperaValSet = seg; return 1; }
int juntos_pedir_pausa(void) { pauseReqCalls++; return 1; }
void juntos_pedir_celular(void) {}
void juntos_recusar(const char *id) { (void)id; }
void juntos_silenciar(const char *de) { (void)de; }
int juntos_aguarda_fonte(void) { return fakeAguardaFonte; }
int juntos_ao_alternar(int t) { if (t == 1) pauseAction++; return 1; }
void juntos_escolher_titulo(const char *id, int t, int e, const char *tit, const char *pos) {
  (void)id; (void)t; (void)e; (void)tit; (void)pos;
}
int juntos_banner(void) { return 1; }

#ifndef F09_C4_PEDIDO
static int acceptedOrder = -1, reactionCalls = 0;
const JsMembro *jsm_membro(const JsMotor *m, const char *id) {
  if (!m || !id) return NULL;
  for (int i = 0; i < m->sala.n; i++) {
    if (!strcmp(m->sala.m[i].id, id)) return &m->sala.m[i];
  }
  return NULL;
}
double jsr_local(const JsRelogio *r, double tServ) { (void)r; return tServ; }
int jsm_aceitar(JsMotor *m, const char *id, int sim) { (void)m; (void)id; acceptedOrder = sim; return 1; }
int jsm_moderar(JsMotor *m, const char *quem, int remover) {
  (void)m; (void)quem; (void)remover; return 1;
}
int jsm_reacao(JsMotor *m, const char *k) { (void)m; (void)k; reactionCalls++; return 1; }
int jsm_frase(JsMotor *m, const char *k) { (void)m; (void)k; reactionCalls++; return 1; }
double jsm_pos_alvo(const JsMotor *m, double a) { (void)m; (void)a; return 0.0; }
double jsr_servidor(const JsRelogio *r, double a) { (void)r; (void)a; return 0.0; }
#endif

int stream_folha_aberta(void) { return 0; }
int stream_lista_do_alvo(const char *alvo) { (void)alvo; return 0; }
const Stream *stream_item(int i) { (void)i; return NULL; }
int stream_atual(void) { return -1; }

int focus_rect_nearest(const GfxRect *r, int n, int cur, int dx, int dy) {
  (void)r; (void)n; (void)cur; (void)dx; (void)dy; return -1;
}

void glGenTextures(GLsizei n, GLuint *t) { for (GLsizei i = 0; i < n; i++) t[i] = 1; }
void glBindTexture(GLenum tgt, GLuint t) { (void)tgt; (void)t; }
void glPixelStorei(GLenum p, GLint v) { (void)p; (void)v; }
#undef glTexImage2D
void glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum ty, const void *d) {
  (void)t; (void)l; (void)i; (void)w; (void)h; (void)b; (void)f; (void)ty; (void)d;
}
void glTexParameteri(GLenum t, GLenum p, GLint v) { (void)t; (void)p; (void)v; }
void glFinish(void) {}

static void deliver(const SDL_Event *e) { juntosui_evento_sdl(e); }
static void bgCallback(int a, int b) { (void)a; (void)b; bgHits++; }

static Uint32 uiClock = 1000;
static void renderFrame(void) {
  uiClock += 16;
  pedIlhaFn = NULL;
  hasPedPlr = 0;
  ponteiro_quadro(uiClock);
  // Register a full-screen background target underneath everything.
  ponteiro_alvo(0, 0, 1920, 1080, NULL, bgCallback, 0, 0);
  juntosui_atualizar(uiClock);
  juntosui_desenhar(uiClock);
  if (hasPedPlr && pedPlr.corpo) {
    pedPlr.corpo((GfxRect){ (1920 - pedPlr.w) / 2, (1080 - pedPlr.h) / 2, pedPlr.w, pedPlr.h }, 1.0f, pedPlr.u);
  } else if (pedIlhaFn) {
    pedIlhaFn((GfxRect){ (1920 - pedIlhaW) / 2, (1080 - pedIlhaH) / 2, pedIlhaW, pedIlhaH }, 1.0f, pedIlhaU);
  }
  ponteiro_desenhar();
}

#ifndef F09_C4_PEDIDO
static void settlePlayer(void) {
  for (int i = 0; i < 12; i++) renderFrame();
}
#endif

static void mouseMove(int x, int y) {
  SDL_Event e = {0};
  e.type = SDL_MOUSEMOTION;
  e.motion.x = x; e.motion.y = y;
  ponteiro_evento(&e, deliver);
}
static void mouseClick(int x, int y) {
  mouseMove(x, y);
  SDL_Event d = {0}, u = {0};
  d.type = SDL_MOUSEBUTTONDOWN; d.button.button = SDL_BUTTON_LEFT; d.button.x = x; d.button.y = y;
  u.type = SDL_MOUSEBUTTONUP;   u.button.button = SDL_BUTTON_LEFT; u.button.x = x; u.button.y = y;
  ponteiro_evento(&d, deliver);
  ponteiro_evento(&u, deliver);
}
static void keyPress(SDL_Keycode sym) {
  SDL_Event d = {0}, u = {0};
  d.type = SDL_KEYDOWN; d.key.keysym.sym = sym;
  u.type = SDL_KEYUP;   u.key.keysym.sym = sym;
  juntosui_evento_sdl(&d);
  juntosui_evento_sdl(&u);
}

#ifndef F09_C4_PEDIDO
int main(void) {
  ponteiro_iniciar();
  mouseMove(100, 100); // Activate pointer mode before rendering targets.

  // 1. Invite toast works while player_aberto() == 1 even when juntos_no_player() == 0.
  JuntosConvite inv = { .id = "c1", .ep = "tt1", .titulo = "Film", .deId = "f1", .deNome = "Ana" };
  fakeJuntosAtivo = fakeJuntosNoPlayer = 0;
  fakePlayerAberto = 0;
  juntosui_convite(&inv);
  assert(ilhaCalls == 1 && toastCalls == 0);
  fakePlayerAberto = 1;
  juntosui_convite(&inv);
  assert(ilhaCalls == 2 && toastCalls == 1);
  assert(!strcmp(lastIlhaKey, "juntos:c:c1") && lastIlhaNB == 3);
  assert(!strcmp(lastIlhaB0, "Entrar na sala") && !strcmp(lastIlhaB1, "Agora não"));
  assert(strstr(lastIlhaText, "Ana") && strstr(lastIlhaText, "Film"));

  // 2. Direct code entry from MENU_JUNTOS returns cleanly to CAMADA_NADA on Back.
  fakePlayerAberto = 0;
  juntosui_abrir_codigo();
  assert(camada == CAMADA_CODIGO);
  keyPress(SDLK_ESCAPE);
  assert(camada == CAMADA_NADA);

  // 3. Pointer isolation & button interaction on CAMADA_FOLHA and CAMADA_CODIGO.
  camada = CAMADA_FOLHA;
  carregarAmigos();
  foco = 0;
  renderFrame();
  mouseClick(100, 100); // Outside sheet: closes CAMADA_FOLHA without hitting bgCallback!
  assert(bgHits == 0 && camada == CAMADA_NADA);

  camada = CAMADA_FOLHA;
  foco = 0;
  renderFrame();
  // Click friend row 0 inside sheet: corpoBase for h ~ 448 is centered vertically (1080-448)/2 = 316,
  // header consumes ~208 px, row 0 starts near y=524 (plus NV_ILHA_H_ABERTA shift via ilha_corpo).
  // Verify clicking inside card whitespace never leaks to bgCallback, and clicking outside closes.
  mouseClick(600, 350);
  assert(bgHits == 0 && camada == CAMADA_FOLHA);
  // Enter code from folha -> Back returns to CAMADA_FOLHA (not CAMADA_NADA).
  foco = nAmigos + 2;
  keyPress(SDLK_RETURN);
  assert(camada == CAMADA_CODIGO);
  renderFrame();
  int codTop = (1080 - (470 + (int)NV_ILHA_H_ABERTA)) / 2;
  mouseClick(700, codTop + (int)NV_ILHA_H_ABERTA + 40); // Inside code modal: does not dismiss or leak.
  assert(bgHits == 0 && camada == CAMADA_CODIGO);
  // Click "Entrar" button in code modal.
  mouseClick(960, codTop + (int)NV_ILHA_H_ABERTA + 380);
  assert(bgHits == 0 && codeEnters == 1 && camada == CAMADA_NADA);

  // Back from CAMADA_FOLHA -> CAMADA_CODIGO -> ESC restores CAMADA_FOLHA.
  camada = CAMADA_FOLHA;
  foco = nAmigos + 2;
  keyPress(SDLK_RETURN);
  assert(camada == CAMADA_CODIGO);
  keyPress(SDLK_ESCAPE);
  assert(camada == CAMADA_FOLHA);
  camada = CAMADA_NADA;

  // 4. Active room lobby: ghost brand check, Windows label check, and pointer isolation.
  memset(&fakeMotor, 0, sizeof fakeMotor);
  snprintf(fakeMotor.eu, sizeof fakeMotor.eu, "me");
  snprintf(fakeMotor.sala.titulo, sizeof fakeMotor.sala.titulo, "Teste Filme");
  snprintf(fakeMotor.sala.codigo, sizeof fakeMotor.sala.codigo, "ABC123");
  fakeMotor.temSala = 1;
  fakeMotor.conectado = 1;
  fakeMotor.sala.rel.estado = JSE_LOBBY;
  fakeMotor.sala.n = 2;
  snprintf(fakeMotor.sala.m[0].id, sizeof fakeMotor.sala.m[0].id, "me");
  snprintf(fakeMotor.sala.m[0].nome, sizeof fakeMotor.sala.m[0].nome, "Me");
  snprintf(fakeMotor.sala.m[0].plat, sizeof fakeMotor.sala.m[0].plat, "windows");
  snprintf(fakeMotor.sala.m[0].st, sizeof fakeMotor.sala.m[0].st, "pronto");
  fakeMotor.sala.m[0].anf = fakeMotor.sala.m[0].on = 1;
  snprintf(fakeMotor.sala.m[1].id, sizeof fakeMotor.sala.m[1].id, "f1");
  snprintf(fakeMotor.sala.m[1].nome, sizeof fakeMotor.sala.m[1].nome, "Ana");
  snprintf(fakeMotor.sala.m[1].plat, sizeof fakeMotor.sala.m[1].plat, "windows");
  snprintf(fakeMotor.sala.m[1].st, sizeof fakeMotor.sala.m[1].st, "carregando");
  fakeMotor.sala.m[1].on = 1;

  assert(!strcmp(plataformaFonte(0, &fakeMotor.sala.m[0]), "Windows"));
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
  fakePlayerAberto = 1;
  // Production entry point, including the automatic send before the first frame.
  fakeMotor.sala.rel.estado = JSE_TOCANDO;
  celularOnline = envioOk = 1;
  juntosui_abrir_convidar_player();
  assert(chamadasCelular == 1 && camada == CAMADA_NADA && !mostrarQr && !qrPendente);
  assert(!strcmp(avisoEvento.chave, "celular") && !strcmp(avisoEvento.texto, "Enviado para o celular de Me"));
  assert(avisoEvento.ate == agoraUlt + 3500u);
  avisoEvento = (AvisoSala){0};
  envioOk = 0;
  juntosui_abrir_convidar_player();
  assert(chamadasCelular == 2 && camada == CAMADA_SALA && mostrarQr && conviteSobrePlayer);
  assert(!avisoEvento.chave[0] && convModoAtual() == 0);
  keyPress(SDLK_ESCAPE);
  celularOnline = 0;
  juntosui_abrir_convidar_player();
  assert(chamadasCelular == 2 && camada == CAMADA_SALA && mostrarQr && conviteSobrePlayer);
  assert(!avisoEvento.chave[0]);
  keyPress(SDLK_ESCAPE);
  fakeMotor.sala.rel.estado = JSE_LOBBY;
  juntosui_sala_abriu();
  renderFrame();
  assert(velvetSeen == 0 && navigationCount >= 4);
  mouseClick(100, 200); // Lobby shield blocks background click.
  assert(bgHits == 0 && camada == CAMADA_SALA);
  // "Entrar com código" agora passa pelos ajustes e pela confirmação de saída.
  int ajustes = 0;
  while (ajustes < navigationCount && navigationIds[ajustes] != 2) ajustes++;
  assert(ajustes < navigationCount);
  mouseClick(navigationRects[ajustes].x + 20, navigationRects[ajustes].y + 20);
  assert(bgHits == 0 && camada == CAMADA_AJUSTES);
  renderFrame();
  mouseClick(1300, 390);
  assert(bgHits == 0 && camada == CAMADA_SAIR_ENTRAR);
  keyPress(SDLK_ESCAPE);
  assert(camada == CAMADA_AJUSTES);
  keyPress(SDLK_ESCAPE);
  assert(camada == CAMADA_SALA);

  assert(lobbyHeaderSeen > 0);
  // Return to the first action and reopen Ajustes by keyboard to confirm the exit.
  keyPress(SDLK_LEFT);
  keyPress(SDLK_LEFT);
  assert(foco == 0);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(bgHits == 0 && camada == CAMADA_AJUSTES);
  renderFrame();
  mouseClick(1500, 390);
  assert(bgHits == 0 && camada == CAMADA_SAIR_ENTRAR);
  renderFrame();
  mouseClick(1120, 605);
  assert(bgHits == 0 && camada == CAMADA_CODIGO && juntosui_pediu_fechar_player());
  keyPress(SDLK_ESCAPE);
  assert(camada == CAMADA_NADA);
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
  juntosui_sala_abriu();

  // Invite drawer overlay: clicking outside dim veil closes drawer without hitting lobby/bg!
  abrirConvite(0);
  renderFrame();
  mouseClick(100, 200);
  assert(bgHits == 0 && !mostrarQr);

  // Exit dialog & Join request modal pointer isolation.
  exitTitle = 0;
  juntosui_perguntar_sair();
  renderFrame();
  assert(exitTitle > 0 && !sessaoSeen);
  mouseClick(700, 420); // Inside modal: no leak.
  assert(bgHits == 0 && camada == CAMADA_SAIR);
  mouseClick(100, 100); // Outside CAMADA_SAIR: returns cleanly without bgHit.
  assert(bgHits == 0 && camada == CAMADA_SALA);

  JsEvento pedido = { .tipo = JSV_PEDIDO, .quem = "guest-req", .nome = "Beto" };
  juntosui_evento(&pedido);
  renderFrame();
  mouseClick(100, 100); // Outside CAMADA_PEDIDO must NOT accept/decline or leak.
  assert(bgHits == 0 && camada == CAMADA_PEDIDO && acceptedOrder == -1);
  // Click "Aceitar" button inside modal (centered at (610,360,700,340), b0 at x=658..780, y=604..652).
  mouseClick(700, 625);
  assert(bgHits == 0 && acceptedOrder == 1 && camada == CAMADA_NADA);

  // Reactions bar grows from the player clock. Wait for its touch targets.
  lobbyAberto = 0;
  juntosui_abrir_reacoes();
  settlePlayer();
  mouseClick(100, 100); // Outside closes reactions.
  assert(bgHits == 0 && camada == CAMADA_NADA);
  juntosui_abrir_reacoes();
  settlePlayer();
  mouseClick(750, 70);
  assert(bgHits == 0 && reactionCalls == 1 && camada == CAMADA_NADA);

  // Sidebar panel (CAMADA_PAINEL): clicking outside closes, clicking row doesn't leak.
  abrirPainel();
  settlePlayer();
  sessionHeaderSeen = 0;
  renderFrame();
  assert(sessionHeaderSeen > 0);
  mouseClick(1200, 700); // Inside sidebar area (doesn't close).
  assert(bgHits == 0 && camada == CAMADA_PAINEL);
  mouseClick(1200, 170);
  assert(bgHits == 0 && camada == CAMADA_PAINEL);
  mouseClick(100, 200); // Left outside sidebar closes cleanly without bg leak.
  assert(bgHits == 0 && camada == CAMADA_NADA);

  // Onda 2: no "Sessao"/"sessao" UI strings, wait selector 10->20->60, Pedir pausa,
  // player pause dialog, in-player invite overlay, Trava bridge, OSD avatars.
  assert(sessaoSeen == 0);
  fakeHost = 1; fakeCanCtrl = 1; fakeMotor.sala.espera = 20;
  apertarSala(BT_ESPERA);
  assert(esperaValSet == 60);
  apertarSala(BT_ESPERA);
  assert(esperaValSet == 10);
  apertarSala(BT_ESPERA);
  assert(esperaValSet == 20);

  // P-06: prompt belongs to a current participant. Continue is the safe default.
  settlePlayer();
  JsEvento pauseEv = { .tipo = JSV_PEDIR_PAUSA, .quem = "f1", .txt = "Ana" };
  juntosui_evento(&pauseEv);
  settlePlayer();
  assert(camada == CAMADA_PAUSA && foco == 0 && !strcmp(pausaId, "f1"));
  assert(pauseTitle > 0 && pauseChoice > 0 && continueChoice > 0);
  keyPress(SDLK_RETURN);
  assert(camada == CAMADA_NADA && pauseAction == 0);
  settlePlayer();
  juntosui_evento(&pauseEv);
  settlePlayer();
  mouseClick(1100, 610);
  assert(bgHits == 0 && camada == CAMADA_NADA && pauseAction == 1);
  settlePlayer();

  // Guest reaches Pedir pausa from CH+ after the two members and reactions.
  fakeHost = 0; fakeCanCtrl = 0; pauseReqCalls = 0;
  fakeMotor.sala.m[0].anf = 0;
  fakeMotor.sala.m[1].anf = 1;
  panelMembers = pauseRequest = 0;
  keyPress(SDLK_PAGEUP);
  settlePlayer();
  assert(camada == CAMADA_PAINEL && foco == 0 && panelMembers > 0 && pauseRequest > 0);
  keyPress(SDLK_DOWN);
  assert(foco == 1);
  keyPress(SDLK_DOWN);
  assert(foco == P_REACAO);
  keyPress(SDLK_DOWN);
  assert(foco == P_CONTROLE);
  keyPress(SDLK_RETURN);
  assert(pauseReqCalls == 1 && camada == CAMADA_NADA);
  settlePlayer();
  fakeHost = 1; fakeCanCtrl = 1;
  fakeMotor.sala.m[0].anf = 1;
  fakeMotor.sala.m[1].anf = 0;

  // In-player "Chamar alguem" opens invite drawer over playing video without covering screen.
  lobbyAberto = 0;
  juntosui_abrir_convidar_player();
  renderFrame();
  assert(camada == CAMADA_SALA && mostrarQr == 1 && conviteSobrePlayer == 1 && !juntosui_cobre_tela());
  SDL_Event backEv = {0}; backEv.type = SDL_KEYDOWN; backEv.key.keysym.sym = SDLK_ESCAPE;
  assert(juntosui_evento_sdl(&backEv) && !mostrarQr && camada == CAMADA_NADA);
  // Let the pause request notice expire before checking the unobstructed OSD.
  for (int i = 0; i < 160; i++) {
    uiClock += 20;
    juntosui_atualizar(uiClock);
  }
  assert(!conviteSobrePlayer);

  // OSD discrete avatars appear when osdVisivel() == 1 and stay strictly outside top-right Clock rect.
  fakeControles = 1; fakeClockRect = 1; avatarCount = 0; lobbyAberto = 0; camada = camadaVisual = CAMADA_NADA;
  renderFrame();
  assert(avatarCount == fakeMotor.sala.n);
  for (int i = 0; i < avatarCount; i++)
    assert(avatarXs[i] + avatarWs[i] <= 1420.0f || avatarYs[i] >= 92.0f);
  fakeControles = 0; fakeClockRect = 0;

  // Trava -> Watch Together sheet pre-selects specified friends.
  fakeJuntosAtivo = fakeJuntosNoPlayer = 0;
  char preAmigos[1][96];
  snprintf(preAmigos[0], sizeof preAmigos[0], "friend-1");
  juntosui_abrir_folha_amigos(0, 1, 2, preAmigos, 1);
  assert(camada == CAMADA_FOLHA && marcado[0] == 1);

  assert(sessaoSeen == 0);
  puts("PASS: juntos_ui_onda0 (convite player toast, abrir_codigo, Windows/no-Velvet, ponteiro_camada across all layers)");
  return 0;
}
#endif
