// F10 Lote 1 UI state machine, focus, N04 QR expiry, Companion, T28a/b, T38a/b, C-01..C-04 & D-01 T39 checks.
#define _GNU_SOURCE
#include "../src/juntosui.c"
#include "jsw.h"
#include "convite_player.inc"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// ---- UI & engine stubs ------------------------------------------------------------------------
float gfx_opacidade_grupo = 1.0f;
float gfx_tex_aspect_atual = 0.0f;
float gfx_hdr_ui = 1.0f;
float gfx_card_forcar_cover_atual = 0.0f;
int gfx_vidro_sem_aro = 0;
float (*stream_folha_sala_h)(void) = NULL;
void (*stream_folha_sala_desenhar)(float x, float y, float w, float a) = NULL;

int perftv_enabled = 0;
int perftv_uploads = 0;

static int fakeJuntosDisp = 1, fakeJuntosAtivo = 0, fakeJuntosNoPlayer = 0;
static int fakePlayerAberto = 0, fakeHost = 1, fakeCanCtrl = 1, fakeAguardaFonte = 0;
static int fakePreload = 1, fakeVidro = 1, fakeReduzidas = 0, fakeControles = 0;
static CompMotor fakeComp;
static char fakeCompChamado[64];
static int compChamarCalls = 0, compChamarOk = 1;
static int comecarCalls = 0, encerrarCalls = 0, sairCalls = 0, pedirCelularCalls = 0;
static int tentarReconCalls = 0, codeEnters = 0;
static char lastCodeEntered[16];
static char fakeUrlCelular[200];
static Uint32 fakeUrlCelularEm = 0;
static int aguardarCodigo, bilhetesEnviados;
static char bilheteSala[384];
static int fakeCaiu = 0, fakeReconectando = 0;
static Uint32 fakeClock = 1000;
static int fakeChild, playerOkCalls, reactionCalls, phraseCalls, moderationCalls, lastRemove;
static char lastTarget[JSP_ID], lastReaction[32], lastPhrase[32];
static JsMotor fakeMotor;
static CatItem fakeCats[2] = {
  { .imdb = "tt11280740", .titulo = "Severance", .tipo = "series", .poster = "poster1.jpg", .backdrop = "hero1.jpg" },
  { .imdb = "tt0944947", .titulo = "Game of Thrones", .tipo = "series", .poster = "poster2.jpg", .backdrop = "hero2.jpg" },
};
static ContaPerfil fakePerfilData;
static int fakeHasPerfil = 0;
static SvAmigo fakeAmigos[FOLHA_AMIGOS] = {
  { .id = "u-bia", .nome = "Bia" },
  { .id = "u-leo", .nome = "Leo" },
  { .id = "u-a2", .nome = "Caio" },
  { .id = "u-a3", .nome = "Dani" },
  { .id = "u-a4", .nome = "Eva" },
  { .id = "u-a5", .nome = "Fabi" },
  { .id = "u-a6", .nome = "Gabi" },
  { .id = "u-a7", .nome = "Hugo" },
};
static int fakeNAmigos = 2;

static char renderedTexts[256][160];
static int nRendered = 0;
static int rectDraws = 0, degradeDraws = 0, vidroFolhaDraws = 0, sombraDraws = 0;
static int txtBadAlpha = 0;

static void recordText(const char *s) {
  if (!s || !s[0]) return;
  if (nRendered < 256) snprintf(renderedTexts[nRendered++], 160, "%s", s);
}
static int hasTextExact(const char *exact) {
  for (int i = 0; i < nRendered; i++) if (!strcmp(renderedTexts[i], exact)) return 1;
  return 0;
}
static int hasText(const char *needle) {
  for (int i = 0; i < nRendered; i++) if (strstr(renderedTexts[i], needle)) return 1;
  return 0;
}

const char *i18n(const char *s) { return s; }
int ajustes_animacoes_reduzidas_usuario(void) { return fakeReduzidas; }
int ajustes_tinta_foco(void) { return 0; }
int ajustes_relogio_ligado(void) { return 1; }
int ajustes_vidro(void) { return fakeVidro; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.9f; *g = 0.4f; *b = 0.6f; }

float layout_vw(void) { return 1920.0f; }
float layout_vh(void) { return 1080.0f; }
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
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; rectDraws++; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float p0, float p1, float p2, float p3, float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)p0; (void)p1; (void)p2; (void)p3; (void)cr; (void)cg; (void)cb; (void)ca; rectDraws++;
}
void gfx_degrade(GfxRect r, float raioPx, int horiz, int n, const float *pos, const unsigned *cor) {
  (void)r; (void)raioPx; (void)horiz; (void)n; (void)pos; (void)cor; degradeDraws++;
}
void gfx_sombra_caixa(GfxRect r, float raioPx, float dx, float dy, float blur, unsigned cor) {
  (void)r; (void)raioPx; (void)dx; (void)dy; (void)blur; (void)cor; sombraDraws++;
}
void gfx_arte_cover(GfxRect r, GLuint tex, float asp, float raioPx, int soTopo, float a) {
  (void)r; (void)tex; (void)asp; (void)raioPx; (void)soTopo; (void)a;
}
void gfx_logo(GfxRect r, GLuint tex, float a) { (void)r; (void)tex; (void)a; }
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
void gfx_vidro_folha(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; vidroFolhaDraws++; }
void gfx_veu_base(GfxRect r, float raio, float frac, float a) { (void)r; (void)raio; (void)frac; (void)a; }
void gfx_veu_css(GfxRect r, int borda, float curva, float fim, float a) { (void)r; (void)borda; (void)curva; (void)fim; (void)a; }
void gfx_sombra_sob(GfxRect s, float f, float p, float ra, float cr, float cg, float cb, float ca, GfxRect pn, float rp, float ap) {
  (void)s; (void)f; (void)p; (void)ra; (void)cr; (void)cg; (void)cb; (void)ca; (void)pn; (void)rp; (void)ap;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alc, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alc; (void)cr; (void)cg; (void)cb; (void)ca;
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
GLuint tex_obter_hero(const char *u) { (void)u; return 0; }
GLuint tex_obter_larg(const char *u, float w) { (void)u; (void)w; return 0; }
float tex_aspecto(const char *u) { (void)u; return 16.0f / 9.0f; }

TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)r; (void)g; (void)b;
  if (a != 255) txtBadAlpha++;
  recordText(s);
  TxtLinha l = {0};
  l.w = s ? (int)strlen(s) * 10 : 10;
  l.h = 24;
  return l;
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  (void)maxW; return txt_linha(e, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
void txt_desenhar_rect(TxtLinha l, GfxRect r, float cr, float cg, float cb, float alpha) {
  (void)cr; (void)cg; (void)cb;
  txt_desenhar_alpha(l, r.x, r.y, alpha);
}
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float lh, float a, int maxL) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)lh; (void)a; (void)maxL;
  recordText(s);
  return lh;
}
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float a, float tr) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a; (void)tr;
  recordText(s);
  return 120.0f;
}

float botao_largura(const char *rot, const char *ic, int prim) { (void)ic; (void)prim; recordText(rot); return rot ? (float)(strlen(rot) * 10 + 48) : 120.0f; }
void botao_pilula(GfxRect r, const char *rot, const char *ic, float f, int prim, int exp, float a) {
  (void)r; (void)ic; (void)f; (void)prim; (void)exp; (void)a; recordText(rot);
}
int botao_superficie(GfxRect r, float f, float a) { (void)r; (void)f; (void)a; return 245; }
void botao_disco(GfxRect r, const char *ic, float f, float a) { (void)r; (void)ic; (void)f; (void)a; }
void plrui_linha_foco(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
int logotitulo_desenhar(const CatItem *ci, const char *nome, TxtEstilo e, float x, float y, float maxW, float maxH, float lh, float a) {
  (void)ci; (void)e; (void)x; (void)y; (void)maxW; (void)maxH; (void)lh; (void)a;
  recordText(nome);
  return 0;
}
void rec_avatar(GfxRect a, const char *u, const char *nome, const char *id, float alpha) {
  (void)a; (void)u; (void)nome; (void)id; (void)alpha;
}
float badges_desenhar(uint64_t mask, float x, float y, float w, float h, float a) { (void)mask; (void)x; (void)y; (void)w; (void)h; (void)a; return 0; }
float marca_formato(FormatoMarca f, float x, float y, float h, float r, float g, float b, float a) { (void)f; (void)x; (void)y; (void)h; (void)r; (void)g; (void)b; (void)a; return 0; }
float marca_formato_largura(FormatoMarca f, float h) { (void)f; (void)h; return 24.0f; }
uint64_t badges_bit(const char *s) { (void)s; return 0; }
int badges_fonte_hdr_marca(uint64_t m) { (void)m; return -1; }

int cat_n(void) { return 2; }
const CatItem *cat_item(int i) { return (i >= 0 && i < 2) ? &fakeCats[i] : NULL; }
const ContaPerfil *perfis_item_ativo(void) { return fakeHasPerfil ? &fakePerfilData : NULL; }
int socialvis_n_amigos(void) { return fakeNAmigos; }
const SvAmigo *socialvis_amigo(int i) { return (i >= 0 && i < fakeNAmigos) ? &fakeAmigos[i] : NULL; }
int central_aberta(void) { return 0; }

int companion_celular_sala(const char *celId, CompDispositivo *out) {
  return celularSala(&fakeComp, celId, out);
}
int companion_chamar_celular(const char *celId, const char *acao) {
  assert(!strcmp(acao, "sala"));
  compChamarCalls++;
  snprintf(fakeCompChamado, sizeof fakeCompChamado, "%s", celId ? celId : "");
  return compChamarOk;
}

void ilha_avisar(const char *c, int t, const char *ic, const char *txt, unsigned ms, int m) { (void)c; (void)t; (void)ic; (void)txt; (void)ms; (void)m; }
const char *ilha_forte(char *dst, size_t tam, const char *s) { snprintf(dst, tam, "%s", s ? s : ""); return dst; }
void ilha_avisar_ex(const IlhaAvisoEx *e) { (void)e; }
void ilha_cartao(int q, const IlhaCartao *c) { (void)q; (void)c; }
void ilha_corpo(float w, float h, IlhaCorpo fn, void *u) { (void)w; (void)h; (void)fn; (void)u; }
void plrilha_pedir(const PlrIlhaPedido *p) { (void)p; }
void plrilha_esconder(void) {}
int plrilha_direita(void) { return 1; }
int plrilha_rect(GfxRect *r) { (void)r; return 0; }
void spainel_lateral(float e, const char *k, const char *t, SpLateralCorpo fn, void *u) { (void)e; (void)k; (void)t; (void)fn; (void)u; }
float spainel_lateral_secao(GfxRect a, float y, const char *r, float alpha, int p) { (void)a; (void)y; (void)r; (void)alpha; (void)p; return 48.0f; }
void spainel_lateral_linha(GfxRect a, float y, float h, float f, float alpha) { (void)a; (void)y; (void)h; (void)f; (void)alpha; }

int player_aberto(void) { return fakePlayerAberto; }
int player_controles_visiveis(void) { return fakeControles; }
void player_toast_ex(const char *s, unsigned ms, const char *ic, int a) { (void)s; (void)ms; (void)ic; (void)a; }
void player_evento(const SDL_Event *e) {
  if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_RETURN) playerOkCalls++;
}
void player_juntos_pausar(int pausado) { (void)pausado; }

int ponteiro_ativo(void) { return 1; }
void ponteiro_camada(void) {}
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int p0, int p1) {
  (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)p0; (void)p1;
}
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn f, PonteiroFn a, int p0, int p1) {
  (void)x; (void)y; (void)w; (void)h; (void)y0; (void)y1; (void)f; (void)a; (void)p0; (void)p1;
}

int juntos_disponivel(void) { return fakeJuntosDisp; }
int juntos_ativo(void) { return fakeJuntosAtivo; }
int juntos_no_player(void) { return fakeJuntosNoPlayer; }
const JsMotor *juntos_motor(void) { return &fakeMotor; }
const char *juntos_titulo(void) { return "Severance"; }
const char *juntos_id(void) { return "room-f10"; }
const char *juntos_codigo(void) { return "RPT24A"; }
int juntos_precisa_auth(void) { return 0; }
const char *juntos_url_celular(void) { return fakeUrlCelular; }
Uint32 juntos_url_celular_em(void) { return fakeUrlCelular[0] ? fakeUrlCelularEm : 0u; }
int juntos_conexao_caiu(void) { return fakeCaiu; }
int juntos_reconectando(void) { return fakeReconectando; }
void juntos_tentar_reconectar(void) { tentarReconCalls++; fakeCaiu = 0; fakeReconectando = 1; }
int juntos_sou_anfitriao(void) { return fakeHost; }
int juntos_pode_controlar(void) { return fakeCanCtrl; }
void juntos_preparar(const char *id, int t, int e, const char *tit, const char *pos, const char *const *c, int n, int so) {
  (void)id; (void)t; (void)e; (void)tit; (void)pos; (void)c; (void)n; (void)so;
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
}
static int fakeCreator = 1, fakeDelivery, inviteCalls;
int juntos_pode_convidar_amigos(void) { return fakeCreator; }
int juntos_convite_confirmado(const char *id) { return fakeDelivery && !strcmp(id, "u-leo"); }
int juntos_convidar(const char *const *c, int n) { (void)c; (void)n; inviteCalls++; return 1; }
void juntos_entrar_id(const char *id) { (void)id; }
void juntos_entrar_codigo(const char *cod) { codeEnters++; snprintf(lastCodeEntered, sizeof lastCodeEntered, "%s", cod ? cod : ""); }
void juntos_sair(void) { sairCalls++; fakeJuntosAtivo = fakeJuntosNoPlayer = 0; }
int juntos_precarregando(void) { return fakePreload; }
int juntos_comecar(void) { comecarCalls++; return 1; }
int juntos_encerrar(void) { encerrarCalls++; return 1; }
int juntos_controle_anfitriao(int so) { fakeMotor.sala.controleAnf = so; return 1; }
int juntos_definir_espera(int seg) { fakeMotor.sala.espera = seg; return 1; }
int juntos_pedir_pausa(void) { return 1; }
static char fakeDestino[COMP_ID_MAX];
const char *juntos_bilhete_celular(const char **celId) {
  *celId = fakeDestino[0] ? fakeDestino : NULL;
  return fakeUrlCelular;
}
void juntos_pedir_celular(void) {
  fakeDestino[0] = 0;
  pedirCelularCalls++;
  if (aguardarCodigo) {
    fakeUrlCelular[0] = 0;
    fakeUrlCelularEm = 0;
    return;
  }
  snprintf(fakeUrlCelular, sizeof fakeUrlCelular, "https://nuvio.app/j/%u", pedirCelularCalls);
  fakeUrlCelularEm = fakeClock ? fakeClock : 1u;
}
void juntos_pedir_celular_para(const char *celId) {
  juntos_pedir_celular();
  snprintf(fakeDestino, sizeof fakeDestino, "%s", celId);
}
int companion_enviar_bilhete_sala(const char *salaId, const char *codigoCel, const char *celId) {
  bilhetesEnviados++;
  return comp_motor_gerar_sala_bilhete_json(salaId, codigoCel, celId, bilheteSala, sizeof bilheteSala);
}
void juntos_recusar(const char *id) { (void)id; }
void juntos_silenciar(const char *de) { (void)de; }
static int alternarCalls, ultimoTocando;
int juntos_ao_alternar(int t) { alternarCalls++; ultimoTocando = t; return 1; }
int juntos_banner(void) { return 1; }
int juntos_aguarda_fonte(void) { return fakeAguardaFonte; }
void juntos_escolher_titulo(const char *id, int t, int e, const char *tit, const char *pos) { (void)id; (void)t; (void)e; (void)tit; (void)pos; }

const JsMembro *jsm_membro(const JsMotor *m, const char *id) {
  if (!m || !id) return NULL;
  for (int i = 0; i < m->sala.n; i++) if (!strcmp(m->sala.m[i].id, id)) return &m->sala.m[i];
  return NULL;
}
double jsr_local(const JsRelogio *r, double tServ) { (void)r; return tServ; }
double jsr_servidor(const JsRelogio *r, double a) { (void)r; return a; }
double jsm_pos_alvo(const JsMotor *m, double a) { (void)m; (void)a; return 0.0; }
int jsm_aceitar(JsMotor *m, const char *id, int sim) { (void)m; (void)id; (void)sim; return 1; }
int perfil_infantil_ativo(void) { return fakeChild; }
int juntosui_opcoes_visiveis(void) { return 0; }
int juntosui_player_ocupado(void) { return player_controles_visiveis(); }
void plrilha_suprimir_quadro(void) {}
void gfx_material_tv(GfxRect r, float raio, int papel, float a) {
  (void)r; (void)raio; (void)papel; (void)a;
}
int jsm_moderar(JsMotor *m, const char *quem, int remover) {
  (void)m;
  moderationCalls++;
  lastRemove = remover;
  snprintf(lastTarget, sizeof lastTarget, "%s", quem);
  return 1;
}
int jsm_reacao(JsMotor *m, const char *k) {
  (void)m;
  reactionCalls++;
  snprintf(lastReaction, sizeof lastReaction, "%s", k);
  return 1;
}
int jsm_frase(JsMotor *m, const char *k) {
  (void)m;
  phraseCalls++;
  snprintf(lastPhrase, sizeof lastPhrase, "%s", k);
  return 1;
}

int stream_folha_aberta(void) { return 0; }
int stream_lista_do_alvo(const char *a) { (void)a; return 0; }
const Stream *stream_item(int i) { (void)i; return NULL; }
int stream_atual(void) { return -1; }

void glGenTextures(GLsizei n, GLuint *t) { for (GLsizei i = 0; i < n; i++) t[i] = (GLuint)(i + 10); }
void glBindTexture(GLenum t, GLuint id) { (void)t; (void)id; }
void glPixelStorei(GLenum p, GLint v) { (void)p; (void)v; }
#undef glTexImage2D
void glTexImage2D(GLenum t, GLint l, GLint i, GLsizei w, GLsizei h, GLint b, GLenum f, GLenum ty, const void *d) {
  (void)t; (void)l; (void)i; (void)w; (void)h; (void)b; (void)f; (void)ty; (void)d;
}
void glTexParameteri(GLenum t, GLenum p, GLint v) { (void)t; (void)p; (void)v; }
void glFinish(void) {}

// Override SDL_GetTicks in test build? Wait: SDL_GetTicks is linked from libSDL2.
// So for N04 expiry we advance urlCelularEm cleanly (e.g. fakeUrlCelularEm = realTicks - 600005)!

static void keyPress(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  juntosui_evento_sdl(&e);
  e.type = SDL_KEYUP;
  juntosui_evento_sdl(&e);
}

static void stepFrames(int n, Uint32 dtMs) {
  for (int i = 0; i < n; i++) {
    fakeClock += dtMs;
    nRendered = 0;
    juntosui_atualizar(fakeClock);
    juntosui_desenhar(fakeClock);
  }
}

static void resetFixture(void) {
  juntosui_shot_reset();
  fakeControles = 0;
  fakeChild = playerOkCalls = reactionCalls = phraseCalls = moderationCalls = lastRemove = 0;
  lastTarget[0] = lastReaction[0] = lastPhrase[0] = 0;
  fakeJuntosDisp = 1; fakeJuntosAtivo = 0; fakeJuntosNoPlayer = 0;
  fakePlayerAberto = 1; fakeHost = 1; fakeCanCtrl = 1; fakeAguardaFonte = 0;
  fakeVidro = 1; fakeReduzidas = 0; compChamarCalls = 0;
  comecarCalls = 0; encerrarCalls = 0; sairCalls = 0; pedirCelularCalls = 0;
  tentarReconCalls = 0; codeEnters = 0; fakeCaiu = 0; fakeReconectando = 0;
  fakeUrlCelular[0] = 0; fakeUrlCelularEm = 0;
  fakeDestino[0] = fakeCompChamado[0] = compUltSalaUrl[0] = 0;
  fakeComp = (CompMotor){ .temEnv = 1, .estado.perfil = 2 };
  aguardarCodigo = bilhetesEnviados = 0;
  bilheteSala[0] = 0;
  fakeHasPerfil = 0; memset(&fakePerfilData, 0, sizeof fakePerfilData);
  fakeNAmigos = 2; fakeClock = 1000; txtBadAlpha = 0;
  memset(&fakeMotor, 0, sizeof fakeMotor);
  fakeMotor.temSala = 1;
  fakeMotor.conectado = 1;
  snprintf(fakeMotor.eu, sizeof fakeMotor.eu, "u-eu");
  snprintf(fakeMotor.sala.titulo, sizeof fakeMotor.sala.titulo, "Severance");
  snprintf(fakeMotor.sala.ep, sizeof fakeMotor.sala.ep, "tt11280740:2:4");
  snprintf(fakeMotor.sala.codigo, sizeof fakeMotor.sala.codigo, "RPT24A");
  fakeMotor.sala.espera = 20;
  fakeMotor.sala.n = 2;
  snprintf(fakeMotor.sala.m[0].id, sizeof fakeMotor.sala.m[0].id, "u-eu");
  snprintf(fakeMotor.sala.m[0].nome, sizeof fakeMotor.sala.m[0].nome, "Andre");
  snprintf(fakeMotor.sala.m[0].st, sizeof fakeMotor.sala.m[0].st, "pronto");
  snprintf(fakeMotor.sala.m[0].fonte, sizeof fakeMotor.sala.m[0].fonte, "mesma");
  snprintf(fakeMotor.sala.m[0].plat, sizeof fakeMotor.sala.m[0].plat, "lg");
  fakeMotor.sala.m[0].anf = 1; fakeMotor.sala.m[0].on = 1;
  snprintf(fakeMotor.sala.m[1].id, sizeof fakeMotor.sala.m[1].id, "u-bia");
  snprintf(fakeMotor.sala.m[1].nome, sizeof fakeMotor.sala.m[1].nome, "Bia");
  snprintf(fakeMotor.sala.m[1].st, sizeof fakeMotor.sala.m[1].st, "carregando");
  snprintf(fakeMotor.sala.m[1].plat, sizeof fakeMotor.sala.m[1].plat, "wgt");
  fakeMotor.sala.m[1].pct = 62; fakeMotor.sala.m[1].on = 1;
}

static void test_d90_lobby_and_seats(void) {
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  assert(juntos_ativo() && camada == CAMADA_SALA);
  int b[BT_N], nb = botoesSala(b);
  assert(nb == 4);
  assert(b[0] == BT_COMECAR && b[1] == BT_CONVIDAR && b[2] == BT_AJUSTES && b[3] == BT_SAIR);

  // Move UP into seat row (L-05) then RIGHT then DOWN back to actions
  stepFrames(30, 16);
  assert(juntosui_cobre_tela() == 1);
  assert(hasText("Começar agora"));
  keyPress(SDLK_UP);
  assert(foco == -1);
  keyPress(SDLK_RIGHT);
  assert(foco == -2);
  keyPress(SDLK_RIGHT);
  assert(foco == -3); // empty free seat -> OK opens invite
  keyPress(SDLK_DOWN);
  assert(foco == 0 && focoAcao == 0);

  // Ready state switches label to "Começar juntos"
  snprintf(fakeMotor.sala.m[1].st, sizeof fakeMotor.sala.m[1].st, "pronto");
  stepFrames(5, 16);
  assert(hasText("Começar juntos"));
  keyPress(SDLK_RETURN);
  assert(comecarCalls == 1);
  puts("PASS: test_d90_lobby_and_seats");
}

static void test_ajustes_and_sair_entrar(void) {
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(30, 16);

  // Open Ajustes da sala (Vidro = 1 -> 5th row "Arte do título no fundo" non-focusable)
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RIGHT);
  assert(foco == 2);
  keyPress(SDLK_RETURN);
  assert(camada == CAMADA_AJUSTES && focoAjustes == 0);
  for (int i = 0; i < 6; i++) keyPress(SDLK_DOWN);
  assert(focoAjustes == 4); // clamps at "Entrar com código" in Vidro!

  // Cycle Controle (row 3) and Espera (row 2)
  keyPress(SDLK_UP); // 3: Controle
  assert(focoAjustes == 3 && fakeMotor.sala.controleAnf == 0);
  keyPress(SDLK_RETURN);
  assert(fakeMotor.sala.controleAnf == 1);
  keyPress(SDLK_UP); // 2: Espera
  assert(focoAjustes == 2 && fakeMotor.sala.espera == 20);
  keyPress(SDLK_RETURN);
  assert(fakeMotor.sala.espera == 60);

  // Solid mode (L-03): row 5 is focusable and toggles M14 art background
  fakeVidro = 0;
  keyPress(SDLK_DOWN);
  keyPress(SDLK_DOWN);
  keyPress(SDLK_DOWN);
  assert(focoAjustes == 5);
  assert(juntosui_shot_arte_fundo_atual() == 0);
  keyPress(SDLK_RETURN);
  assert(juntosui_shot_arte_fundo_atual() == 1);

  // Row 4 ("Entrar com código") opens L-04 Pergunta "Sair desta sala para entrar em outra?"
  keyPress(SDLK_UP);
  assert(focoAjustes == 4);
  keyPress(SDLK_RETURN);
  assert(camada == CAMADA_SAIR_ENTRAR && foco == 0); // safe default: rb0 = "Ficar nesta sala"
  stepFrames(20, 16);
  assert(hasText("Sair desta sala para entrar em outra?"));
  assert(hasText("Ficar nesta sala"));
  // ESC returns to Ajustes
  keyPress(SDLK_ESCAPE);
  assert(camada == CAMADA_AJUSTES);
  // Re-open Pergunta -> RIGHT -> OK on "Sair e entrar" (rb1) -> exits & opens CAMADA_CODIGO
  keyPress(SDLK_RETURN);
  assert(camada == CAMADA_SAIR_ENTRAR);
  keyPress(SDLK_RIGHT);
  assert(foco == 1);
  keyPress(SDLK_RETURN);
  assert(sairCalls == 1 && camada == CAMADA_CODIGO);
  assert(juntosui_pediu_fechar_player() == 1);

  // Also test pointer activation of "Sair e entrar" (rb1)
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(20, 16);
  juntosui_shot_pergunta_entrar(0);
  pontAtivarPergunta(1, 0);
  assert(camada == CAMADA_CODIGO && pediuFecharPlayer == 1);
  assert(juntosui_pediu_fechar_player() == 1);
  puts("PASS: test_ajustes_and_sair_entrar");
}

static void test_invite_player(void) {
  resetFixture();
  juntosui_sala_fechou();
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
  fakeMotor.sala.rel.estado = JSE_TOCANDO;
  fakeComp.nDisps = 2;
  fakeComp.disps[0] = (CompDispositivo){ .celId = "cel-1", .nome = "Ana", .online = 1, .escopoCasa = 1 };
  fakeComp.disps[1] = (CompDispositivo){ .celId = "cel-2", .nome = "Bruno", .online = 1, .escopoCasa = 1 };
  aguardarCodigo = 1;
  assert(!juntos_url_celular()[0]);
  juntosui_abrir_convidar_player();
  assert(compChamarCalls == 1 && camada == CAMADA_NADA && !mostrarQr && !qrPendente);
  assert(pedirCelularCalls == 1 && !strcmp(fakeCompChamado, "cel-1"));
  assert(!strcmp(avisoEvento.chave, "celular"));
  assert(!strcmp(avisoEvento.texto, "Enviado para o celular de Ana"));
  assert(avisoEvento.ate == agoraUlt + 3500u);

  // The room responds after the drawer has closed. Forward the ticket just once.
  compPassoSala(fakeClock);
  assert(!bilhetesEnviados);
  snprintf(fakeUrlCelular, sizeof fakeUrlCelular, "https://nuvio.app/j/room-f10ABCD1234");
  fakeUrlCelularEm = fakeClock;
  juntosui_evento(&(JsEvento){ .tipo = JSV_CELULAR, .k = "ABCD1234" });
  for (int i = 0; i < 2; i++) {
    stepFrames(1, 16);
    compPassoSala(fakeClock);
    assert(!juntosui_aberta() && !mostrarQr && !qrPendente);
  }
  assert(bilhetesEnviados == 1 && pedirCelularCalls == 1);
  assert(strstr(bilheteSala, "\"codigoCel\":\"ABCD1234\""));
  printf("BILHETE %s\n", bilheteSala);
  fflush(stdout);
  assert(strstr(bilheteSala, "\"celId\":\"cel-1\""));
  aguardarCodigo = 0;

  avisoEvento = (AvisoSala){0};
  compChamarOk = 0;
  juntosui_abrir_convidar_player();
  assert(compChamarCalls == 2 && camada == CAMADA_SALA && mostrarQr && conviteSobrePlayer);
  assert(!avisoEvento.chave[0] && convModoAtual() == 0);
  keyPress(SDLK_ESCAPE);
  compChamarOk = 1;
  fakeComp.nDisps = 0;
  juntosui_abrir_convidar_player();
  assert(compChamarCalls == 2 && camada == CAMADA_SALA && mostrarQr && conviteSobrePlayer);
  assert(!avisoEvento.chave[0]);
  keyPress(SDLK_ESCAPE);
  puts("PASS: test_invite_player");
}

static int convitePerfil(int segundoOnline, int casa) {
  resetFixture();
  juntosui_sala_fechou();
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
  fakeMotor.sala.rel.estado = JSE_TOCANDO;
  snprintf(fakeMotor.sala.m[0].nome, sizeof fakeMotor.sala.m[0].nome, "Bruno");
  fakeComp.nDisps = 2;
  fakeComp.disps[0] = (CompDispositivo){ .celId = "cel-1", .nome = "Ana", .online = 1, .perfilDono = 1 };
  fakeComp.disps[1] = (CompDispositivo){ .celId = "cel-2", .nome = "Bruno", .online = segundoOnline,
                                   .perfilDono = casa ? 1 : 2, .escopoCasa = casa };
  aguardarCodigo = 1;
  juntosui_abrir_convidar_player();
  assert(pedirCelularCalls == 1);
  snprintf(fakeUrlCelular, sizeof fakeUrlCelular, "https://nuvio.app/j/room-f10ABCD1234");
  fakeUrlCelularEm = fakeClock;
  juntosui_evento(&(JsEvento){ .tipo = JSV_CELULAR, .k = "ABCD1234" });
  stepFrames(2, 16);
  compPassoSala(fakeClock);
  char chamada[256];
  if (compChamarCalls) assert(comp_motor_gerar_chamar_json(fakeCompChamado, "sala", chamada, sizeof chamada));
  int qr = camada == CAMADA_SALA && mostrarQr && !qrPendente && convModoAtual() == 0;
  int aviso = !strcmp(avisoEvento.chave, "celular");
  printf("CONVITE {\"chamada\":%s,\"bilhete\":%s,\"qr\":%d,\"aviso\":%d}\n",
         compChamarCalls ? chamada : "null", bilhetesEnviados ? bilheteSala : "null", qr, aviso);
  fflush(stdout);
  if (!segundoOnline)
    return !compChamarCalls && !bilhetesEnviados && qr && !aviso && !temLinhaCelularConvite();
  return compChamarCalls == 1 && !strcmp(fakeCompChamado, "cel-2") && bilhetesEnviados == 1 &&
         strstr(bilheteSala, "\"celId\":\"cel-2\"") && camada == CAMADA_NADA && !mostrarQr && aviso;
}

static void test_invite_profile(void) {
  int casa = convitePerfil(1, 1);
  int bruno = convitePerfil(1, 0);
  int somenteAna = convitePerfil(0, 0);
  assert(casa && bruno && somenteAna);

  // A fifth eligible phone must provide both the label and the actual destination.
  resetFixture();
  juntosui_sala_fechou();
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
  fakeComp.nDisps = 5;
  for (int i = 0; i < 4; i++) {
    fakeComp.disps[i] = (CompDispositivo){ .nome = "Ana", .online = 1, .perfilDono = 1 };
    snprintf(fakeComp.disps[i].celId, COMP_ID_MAX, "ana-%d", i);
  }
  fakeComp.disps[4] = (CompDispositivo){ .celId = "cel-5", .nome = "Bruno", .online = 1, .perfilDono = 2 };
  assert(nomeCelularAtual() && !strcmp(nomeCelularAtual(), "Bruno"));
  juntosui_abrir_convidar_player();
  assert(!strcmp(fakeCompChamado, "cel-5") && !strcmp(fakeDestino, "cel-5"));
  assert(!strcmp(avisoEvento.texto, "Enviado para o celular de Bruno"));
}

static void test_invite_delivery(void) {
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  juntosui_abrir_convidar_player();
  assert(nAmigos == 2 && !strcmp(amigoId[1], "u-leo"));
  convidarAmigo(1);
  stepFrames(30, 16);
  assert(!hasText("Convidado"));
  assert(inviteCalls == 1);
  fakeDelivery = 1;
  stepFrames(2, 16);
  assert(hasText("Convidado"));
  convidarAmigo(1);
  assert(inviteCalls == 1);
  fakeDelivery = 0;
  fakeCreator = 0; // Promoted to live host, but the REST room belongs to another profile.
  assert(juntos_sou_anfitriao());
  juntosui_abrir_convidar_player();
  stepFrames(2, 16);
  assert(mostrarQr && nAmigos == 0 && !hasText("Amigos"));
  convidarAmigo(1);
  assert(inviteCalls == 1);
  fakeCreator = 1;
}

static void test_convidar_companion_and_n04_expiry(void) {
  resetFixture();
  fakeComp.nDisps = 1;
  fakeComp.disps[0] = (CompDispositivo){ .celId = "cel-1", .nome = "Henrique", .online = 1, .perfilDono = 2 };

  juntosui_abrir_folha(0, 2, 4);
  stepFrames(30, 16);
  keyPress(SDLK_RIGHT); // BT_CONVIDAR
  assert(foco == 1);
  keyPress(SDLK_RETURN);
  assert(mostrarQr == 1 && juntosui_shot_conv_modo_atual() == 2); // Companion
  assert(compChamarCalls == 1 && !strcmp(fakeCompChamado, "cel-1"));
  assert(juntosui_shot_foco_conv_atual() == 1); // first non-room friend (Leo; Bia at index 0 is in room)
  stepFrames(5, 16);
  assert(hasText("Enviado para o celular de"));

  // Up twice -> "Usar QR" (-1) -> OK switches to QR mode (forcarQr = 1 -> convModoAtual == 0)
  keyPress(SDLK_UP);
  keyPress(SDLK_UP);
  assert(juntosui_shot_foco_conv_atual() == -1);
  keyPress(SDLK_RETURN);
  assert(juntosui_shot_conv_modo_atual() == 0);
  assert(pedirCelularCalls >= 1);

  // Force N04 10-minute expiry using agoraUlt delta >= QR_VALIDADE_MS
  fakeClock = QR_VALIDADE_MS + 5000u;
  stepFrames(1, 16);
  fakeUrlCelularEm = agoraUlt - QR_VALIDADE_MS - 100u;
  assert(juntosui_shot_conv_modo_atual() == 1);
  stepFrames(5, 16);
  assert(hasText("O QR venceu. O código continua valendo."));
  // Focus "Gerar outro" (-2) and press OK -> calls juntos_pedir_celular()
  focoConv = -2;
  pedirCelularCalls = 0;
  keyPress(SDLK_RETURN);
  assert(pedirCelularCalls == 1);

  // F-04: without paired Companion and without NV_SHOT_HOOKS cell override, no "Ana" phone row
  resetFixture();
  fakeComp.nDisps = 0;
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(10, 16);
  assert(nomeCelularAtual() == NULL && !temLinhaCelularConvite());
  juntos_pedir_celular();
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(mostrarQr == 1);
  stepFrames(5, 16);
  assert(!hasText("Enviar para o celular de Ana"));

  // F-08: underflow protection (em > agoraUlt), boundary at QR_VALIDADE_MS - 1 / QR_VALIDADE_MS, and Uint32 wrap
  agoraUlt = 5000u;
  fakeUrlCelularEm = 5001u; // 1ms ahead of agoraUlt
  assert(convModoAtual() == 0);
  fakeUrlCelularEm = agoraUlt - (QR_VALIDADE_MS - 1u);
  assert(convModoAtual() == 0);
  fakeUrlCelularEm = agoraUlt - QR_VALIDADE_MS;
  assert(convModoAtual() == 1);
  fakeClock = 0xFFFFFFF0u;
  stepFrames(1, 16); // wraps past 0 -> fakeClock = 0xFFFFFFF0 + 16 = 0, then next step = 16
  fakeClock = 0xFFFFFFF0u;
  juntosui_atualizar(fakeClock);
  juntos_pedir_celular();
  assert(fakeUrlCelularEm == 0xFFFFFFF0u);
  juntosui_atualizar(0x00000100u);
  assert(convModoAtual() == 0);
  puts("PASS: test_convidar_companion_and_n04_expiry");
}

static void test_t28_t38_countdown_cinema_t39(void) {
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(30, 16);

  // T28a reconnecting island
  fakeReconectando = 1;
  stepFrames(20, 16);
  assert(t28aAtivo() == 1 && juntosui_shot_ilha_aviso_tipo() == 1);
  assert(hasText("Reconectando à sala"));

  // T28b frozen lobby (92-achados #5)
  fakeReconectando = 0; fakeCaiu = 1;
  stepFrames(20, 16);
  assert(t28bAtivo() == 1 && juntosui_shot_t28b_ativo() == 1);
  assert(hasText("Tentar de novo") && hasText("A conexão com a sala caiu"));
  assert(foco == 0);
  keyPress(SDLK_RETURN); // BT_TENTAR
  assert(tentarReconCalls == 1 && t28bAtivo() == 0);

  // T38a / T38b: no source found disables "Começar agora" and shows amber warning
  fakeReconectando = 0;
  snprintf(fakeMotor.sala.m[0].st, sizeof fakeMotor.sala.m[0].st, "semfonte");
  juntosui_fonte_diferente(JSF_NENHUMA, 0);
  stepFrames(20, 16);
  assert(t38NenhumaFonte == 1 && comecarDesabilitado() == 1);
  assert(juntosui_shot_ilha_aviso_tipo() == 3);
  assert(foco != 0); // auto-moved off disabled BT_COMECAR

  // Clear T38 -> Countdown C-01..C-03
  snprintf(fakeMotor.sala.m[0].st, sizeof fakeMotor.sala.m[0].st, "pronto");
  juntosui_fonte_diferente(JSF_DIFERENTE, 0);
  assert(t38NenhumaFonte == 0);
  juntosui_shot_contagem(3);
  stepFrames(5, 16);
  assert(hasText("Começando juntos") && hasText("As luzes se apagam. Juntos."));
  juntosui_shot_contagem(0);

  // Cinema mode C-04
  fakeMotor.sala.rel.estado = JSE_TOCANDO;
  cinema = 1; cinemaAnim = 1.0f; foco = 0;
  stepFrames(5, 16);
  assert(hasText("O título começou") && hasText("Assistir"));

  // D-01 T39 Sala descartada
  cinema = 0;
  fakeJuntosAtivo = fakeJuntosNoPlayer = 0;
  juntosui_sala_fechou();
  juntosui_sala_descartada();
  assert(t39Ativo == 1 && juntosui_cobre_ilha() == 1);
  stepFrames(5, 16);
  assert(hasText("Sala descartada"));

  // Reduced motion snaps instantly
  fakeReduzidas = 1;
  resetFixture();
  fakeReduzidas = 1;
  juntosui_abrir_folha(0, 2, 4);
  juntosui_atualizar(fakeClock + 16);
  assert(entrada == 1.0f && focoDe(0) == 1.0f);
  puts("PASS: test_t28_t38_countdown_cinema_t39");
}

static void test_l13_sala_bloco(void) {
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(5, 16);
  assert(stream_folha_sala_h != NULL && stream_folha_sala_desenhar != NULL);
  float h2 = stream_folha_sala_h();
  assert(h2 > 180.0f && h2 < 210.0f);
  nRendered = 0;
  stream_folha_sala_desenhar(1144.0f, 750.0f, 696.0f, 1.0f);
  assert(hasText("Escolha uma fonte para começar"));
  assert(hasText("mesma fonte"));
  assert(hasText("Samsung · Tizen"));
  snprintf(fakeMotor.sala.m[0].st, sizeof fakeMotor.sala.m[0].st, "semfonte");
  nRendered = 0;
  stream_folha_sala_desenhar(1144.0f, 750.0f, 696.0f, 1.0f);
  assert(hasText("LG · webOS"));
  assert(hasText("Sem fonte"));
  puts("PASS: test_l13_sala_bloco");
}

static void test_regressions_p1_p2(void) {
  // F-01: Focus animation covers all seats -1..-5 and CAMADA_AJUSTES rows 0..5
  resetFixture();
  fakeReduzidas = 1;
  fakeMotor.sala.n = 4;
  for (int i = 2; i < 4; i++) {
    snprintf(fakeMotor.sala.m[i].id, sizeof fakeMotor.sala.m[i].id, "u-%d", i);
    snprintf(fakeMotor.sala.m[i].nome, sizeof fakeMotor.sala.m[i].nome, "Membro%d", i);
    snprintf(fakeMotor.sala.m[i].st, sizeof fakeMotor.sala.m[i].st, "pronto");
    fakeMotor.sala.m[i].on = 1;
  }
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(5, 16);
  keyPress(SDLK_UP);
  assert(foco == -1);
  stepFrames(2, 16);
  assert(focoDe(-1) == 1.0f);
  for (int s = 2; s <= 5; s++) {
    keyPress(SDLK_RIGHT);
    assert(foco == -s);
    stepFrames(2, 16);
    assert(focoDe(-s) == 1.0f);
  }
  keyPress(SDLK_DOWN);
  assert(foco >= 0);

  // CAMADA_AJUSTES focus index check
  fakeVidro = 0;
  juntosui_shot_ajustes(5);
  stepFrames(2, 16);
  assert(focoAnim[CAMADA_AJUSTES][5 + FOCO_ANIM_OFF] == 1.0f);

  // F-04: non-"A" user initial ("Henrique" -> "H") across clock, L-13, countdown
  resetFixture();
  fakeHasPerfil = 1;
  snprintf(fakePerfilData.nome, sizeof fakePerfilData.nome, "Henrique");
  snprintf(fakeMotor.sala.m[0].nome, sizeof fakeMotor.sala.m[0].nome, "Henrique");
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(2, 16);
  nRendered = 0;
  juntosui_desenhar_relogio(1850.0f, 43.0f, 1.0f);
  assert(hasTextExact("H") && !hasTextExact("A"));
  nRendered = 0;
  stream_folha_sala_desenhar(1144.0f, 750.0f, 696.0f, 1.0f);
  assert(hasTextExact("H") && !hasTextExact("A"));
  juntosui_shot_contagem(3);
  stepFrames(3, 16);
  assert(hasTextExact("H") && !hasTextExact("A"));
  juntosui_shot_contagem(0);

  // F-05: guest sees "Você" (not "Você · anfitrião"), host sees "<nome> · anfitrião"
  resetFixture();
  fakeHost = 0;
  fakeMotor.sala.m[0].anf = 0;
  fakeMotor.sala.m[1].anf = 1;
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(5, 16);
  assert(hasText("Você") && !hasText("Você · anfitrião"));
  assert(hasText("Bia · anfitrião"));

  // F-12: juntosui_sala_fechou clears all static leakage & abrirPainel reloads friends
  arteFundoSolido = 1; forcarQr = 1; nAmigos = 2; congeladoS = 9; convScroll = 42.0f; foco = 3;
  juntosui_sala_fechou();
  assert(arteFundoSolido == 0 && forcarQr == 0 && nAmigos == 0 && congeladoS == -1);
  assert(convScroll == 0.0f && foco == 0);
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
  abrirPainel();
  assert(nAmigos == 2 && camada == CAMADA_PAINEL);

  // F-14(1): Back via NV_SCANCODE_BACK even when sym == SDLK_UNKNOWN
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(5, 16);
  juntosui_shot_ajustes(1);
  {
    SDL_Event ev = {0};
    ev.type = SDL_KEYDOWN;
    ev.key.keysym.sym = SDLK_UNKNOWN;
    ev.key.keysym.scancode = NV_SCANCODE_BACK;
    assert(juntosui_evento_sdl(&ev) == 1 && camada == CAMADA_SALA);
  }

  // F-14(2): seat focus clamps when member leaves & F-14(3) DOWN skips disabled BT_COMECAR
  fakeMotor.sala.n = 4;
  stepFrames(5, 16);
  foco = -5;
  fakeMotor.sala.n = 2;
  stepFrames(2, 16);
  assert(foco == -3);
  t38SemFonteLocal = 1;
  foco = -2; focoAcao = 0;
  keyPress(SDLK_DOWN);
  assert(foco == 1); // skipped disabled BT_COMECAR (0)

  // F-14(4): Companion "Usar QR" with nAmigos == 0 keeps valid focus
  resetFixture();
  fakeNAmigos = 0;
  fakeComp.nDisps = 1;
  fakeComp.disps[0] = (CompDispositivo){ .celId = "cel-1", .nome = "Henrique", .online = 1, .perfilDono = 2 };
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(5, 16);
  abrirConvite(0);
  assert(focoConv == -1);
  pontAtivarConvite(-1, 0);
  assert(convModoAtual() == 0 && convItemValido(focoConv, 0));

  // F-14(5): nAmigos == 8 with paired phone QR sheet scrolls convScroll when focusing bottom friend
  resetFixture();
  fakeReduzidas = 1;
  fakeNAmigos = 8;
  fakeComp.nDisps = 1;
  fakeComp.disps[0] = (CompDispositivo){ .celId = "cel-1", .nome = "Henrique", .online = 1, .perfilDono = 2 };
  juntosui_abrir_folha(0, 2, 4);
  juntos_pedir_celular();
  stepFrames(5, 16);
  abrirConvite(0);
  for (int i = 0; i < 8; i++) keyPress(SDLK_UP);
  assert(focoConv == -1);
  keyPress(SDLK_RETURN); // switch Companion -> QR sheet (shows "Enviar para o celular de Henrique")
  assert(convModoAtual() == 0);
  for (int i = 0; i < 9; i++) keyPress(SDLK_DOWN);
  assert(focoConv == 7);
  stepFrames(3, 16);
  assert(convScroll > 0.0f);

  // F-14(6): desenharCinema skips m->eu even at m[1] and summarizes 3+ members
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(3, 16);
  fakeMotor.sala.n = 3;
  snprintf(fakeMotor.sala.m[0].id, sizeof fakeMotor.sala.m[0].id, "u-rafa");
  snprintf(fakeMotor.sala.m[0].nome, sizeof fakeMotor.sala.m[0].nome, "Rafa");
  snprintf(fakeMotor.sala.m[1].id, sizeof fakeMotor.sala.m[1].id, "u-eu");
  snprintf(fakeMotor.sala.m[1].nome, sizeof fakeMotor.sala.m[1].nome, "Andre");
  snprintf(fakeMotor.sala.m[2].id, sizeof fakeMotor.sala.m[2].id, "u-bia");
  snprintf(fakeMotor.sala.m[2].nome, sizeof fakeMotor.sala.m[2].nome, "Bia");
  fakeMotor.sala.rel.estado = JSE_TOCANDO;
  cinema = 1; cinemaAnim = 1.0f;
  stepFrames(3, 16);
  assert(hasText("Você, Rafa e mais 1") && !hasText("Você e Andre"));
  assert(txtBadAlpha == 0);
  puts("PASS: test_regressions_p1_p2");
}

static void playerFixture(void) {
  juntosui_sala_fechou();
  resetFixture();
  juntosui_shot_player(1);
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
  fakeMotor.sala.rel.estado = JSE_TOCANDO;
  stepFrames(1, 16);
}

static void okEvent(Uint32 type, int repeat) {
  SDL_Event e = {0};
  e.type = type;
  e.key.keysym.sym = SDLK_RETURN;
  e.key.repeat = repeat;
  assert(juntosui_evento_sdl(&e));
}

static void test_player_hold(void) {
  playerFixture();
  okEvent(SDL_KEYDOWN, 0);
  stepFrames(1, 499);
  assert(camada == CAMADA_NADA && playerOkCalls == 0);
  okEvent(SDL_KEYUP, 0);
  assert(camada == CAMADA_NADA && playerOkCalls == 1);
  assert(reactionCalls == 0 && phraseCalls == 0);

  playerFixture();
  okEvent(SDL_KEYDOWN, 0);
  stepFrames(1, 350);
  okEvent(SDL_KEYDOWN, 1);
  stepFrames(1, 150);
  assert(camada == CAMADA_REACOES && foco == 0);
  stepFrames(40, 16);
  okEvent(SDL_KEYUP, 0);
  assert(playerOkCalls == 0 && reactionCalls == 0 && phraseCalls == 0);
  assert(camada == CAMADA_REACOES);
  keyPress(SDLK_RETURN);
  assert(reactionCalls == 1 && !strcmp(lastReaction, "coracao"));
  assert(camada == CAMADA_NADA && playerOkCalls == 0);
  playerFixture();
  fakeControles = 1;
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = SDLK_RETURN;
  assert(!juntosui_evento_sdl(&e));
  stepFrames(1, 501);
  e.key.keysym.sym = SDLK_ESCAPE;
  assert(!juntosui_evento_sdl(&e));
  assert(camada == CAMADA_NADA && !okSegurando && !playerOkCalls);
  puts("PASS: test_player_hold");
}

static void test_player_panel_identity(void) {
  playerFixture();
  JsMembro *members = fakeMotor.sala.m;
  members[2] = (JsMembro){.id = "u-leo", .nome = "Leo", .on = 1};
  fakeMotor.sala.n = 3;
  keyPress(SDLK_PAGEUP);
  stepFrames(40, 16);
  assert(camada == CAMADA_PAINEL && foco == 0);
  keyPress(SDLK_DOWN);
  assert(foco == 1);
  JsMembro bia = members[1];
  members[1] = members[2];
  members[2] = bia;
  stepFrames(1, 16);
  assert(foco == 2);
  keyPress(SDLK_RIGHT);
  assert(foco == P_PASSAR);
  members[2] = members[1];
  members[1] = bia;
  keyPress(SDLK_RETURN); // A new snapshot may arrive between input and the next frame.
  assert(moderationCalls == 1 && !lastRemove && !strcmp(lastTarget, "u-bia"));
  keyPress(SDLK_RIGHT);
  assert(foco == P_REMOVER);
  members[1] = members[2];
  fakeMotor.sala.n = 2;
  keyPress(SDLK_RETURN);
  assert(moderationCalls == 1 && foco == 0 && camada == CAMADA_PAINEL);
  keyPress(SDLK_DOWN);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RIGHT);
  keyPress(SDLK_RETURN);
  assert(moderationCalls == 2 && lastRemove && !strcmp(lastTarget, "u-leo"));
  // Pointer activation must address the row visible at the time of the click.
  playerFixture();
  keyPress(SDLK_PAGEUP);
  stepFrames(40, 16);
  assert(foco == 0 && !strcmp(alvoDesenhado, "u-bia"));
  pontAtivarPainel(P_PASSAR, 0);
  assert(moderationCalls == 1 && !lastRemove && !strcmp(lastTarget, "u-bia"));
  members[1] = (JsMembro){.id = "u-leo", .nome = "Leo", .on = 1};
  pontAtivarPainel(P_REMOVER, 0);
  assert(moderationCalls == 1 && foco == 0);
  puts("PASS: test_player_panel_identity");
}

static void test_player_child_profile(void) {
  JsEvento phrase = {.tipo = JSV_FRASE, .quem = "u-bia", .k = "que_cena"};
  JsEvento chat = {.tipo = JSV_CHAT, .quem = "u-bia", .txt = "Mensagem de teste"};
  JsEvento reaction = {.tipo = JSV_REACAO, .quem = "u-bia", .k = "festa"};
  playerFixture();
  juntosui_evento(&phrase);
  juntosui_evento(&chat);
  assert(!strcmp(bolha[0].txt, chat.txt) && !strcmp(bolha[1].txt, "Que cena!"));
  juntosui_abrir_reacoes();
  stepFrames(40, 16);
  for (int i = 0; i < 5; i++) keyPress(SDLK_RIGHT);
  assert(foco == 5);
  keyPress(SDLK_RETURN);
  assert(phraseCalls == 1 && !strcmp(lastPhrase, "que_cena"));

  playerFixture();
  fakeMotor.sala.m[0].infantil = 1;
  juntosui_evento(&phrase);
  juntosui_evento(&chat);
  assert(!bolha[0].quem[0]);
  juntosui_evento(&reaction);
  assert(!strcmp(bolha[0].icone, "jt_festa") && !strcmp(bolha[0].quem, "u-bia"));
  juntosui_abrir_reacoes();
  stepFrames(40, 16);
  for (int i = 0; i < 7; i++) keyPress(SDLK_RIGHT);
  assert(foco == 4);
  keyPress(SDLK_RETURN);
  assert(phraseCalls == 0 && reactionCalls == 1 && !strcmp(lastReaction, "curtir"));

  playerFixture();
  fakeChild = 1;
  juntosui_evento(&phrase);
  juntosui_evento(&chat);
  assert(!bolha[0].quem[0]);
  keyPress(SDLK_PAGEUP);
  stepFrames(40, 16);
  keyPress(SDLK_DOWN);
  keyPress(SDLK_DOWN);
  for (int i = 0; i < 5; i++) keyPress(SDLK_RIGHT);
  assert(foco == P_REACAO + 4);
  keyPress(SDLK_RETURN);
  assert(camada == CAMADA_PAINEL && reactionCalls == 1 && phraseCalls == 0);
  puts("PASS: test_player_child_profile");
}

static void test_player_reconnect(void) {
  playerFixture();
  keyPress(SDLK_PAGEUP);
  stepFrames(40, 16);
  keyPress(SDLK_DOWN);
  keyPress(SDLK_RIGHT);
  assert(foco == P_PASSAR);
  fakeReconectando = 1;
  stepFrames(1, 16);
  keyPress(SDLK_RIGHT);
  assert(foco == 0 && !strcmp(painelId, "u-eu") && moderationCalls == 0);
  keyPress(SDLK_DOWN);
  assert(foco == 1);
  keyPress(SDLK_DOWN);
  assert(foco == P_SAIR);
  keyPress(SDLK_UP);
  assert(foco == 1);
  fakeReconectando = 0;
  fakeCaiu = 1;
  stepFrames(40, 16);
  assert(camada == CAMADA_PAINEL && foco == P_TENTAR);
  keyPress(SDLK_RIGHT);
  assert(foco == P_SAIR);
  keyPress(SDLK_LEFT);
  keyPress(SDLK_RETURN);
  assert(tentarReconCalls == 1 && !sairCalls && !moderationCalls);
  fakeReconectando = 0;
  stepFrames(40, 16);
  assert(!t28aAtivo() && !t28bAtivo() && foco != P_TENTAR);

  // Outside the panel, show recovery once, then return to the normal clock.
  playerFixture();
  fakeMotor.conectado = 0;
  fakeReconectando = 1;
  stepFrames(24, 16);
  assert(hasText("Reconectando à sala"));
  fakeMotor.conectado = 1;
  fakeReconectando = 0;
  stepFrames(24, 16);
  assert(hasTextExact("Reconectado"));
  stepFrames(32, 100);
  assert(!hasTextExact("Reconectado"));
  playerFixture();
  fakeHost = 0;
  snprintf(fakeMotor.eu, sizeof fakeMotor.eu, "u-bia");
  keyPress(SDLK_PAGEUP);
  stepFrames(40, 16);
  assert(foco == 1);
  keyPress(SDLK_UP);
  assert(foco == 0);
  fakeReconectando = 1;
  stepFrames(1, 16);
  assert(foco == 1 && !strcmp(painelId, "u-bia"));
  puts("PASS: test_player_reconnect");
}

static void test_player_comecar_sem(void) {
  playerFixture();
  alternarCalls = 0;
  JsSala *sala = &fakeMotor.sala;
  JsMembro *bia = &sala->m[1];
  sala->rel.estado = JSE_ESPERANDO;
  sala->nEsperando = 1;
  snprintf(sala->esperando[0], sizeof sala->esperando[0], "%s", bia->id);
  sala->prazo = nv_ticks64() + 20000;
  assert(juntosui_esperando(NULL) == bia);
  fakeHost = 0;
  juntosui_comecar_sem();
  assert(alternarCalls == 0);
  fakeHost = 1;
  juntosui_comecar_sem();
  assert(alternarCalls == 1 && ultimoTocando == 0);
  sala->prazo = nv_ticks64();
  juntosui_comecar_sem();
  assert(alternarCalls == 1);

  // Estado recebido da sala após o play e ao fim da recuperação.
  sala->rel.estado = JSE_TOCANDO;
  sala->nEsperando = 0;
  bia->alc = 1;
  assert(!juntosui_esperando(NULL) && !strcmp(estadoTexto(bia), "alcançando"));
  snprintf(bia->st, sizeof bia->st, "tocando");
  assert(!strcmp(estadoTexto(bia), "alcançando"));
  bia->alc = 0;
  assert(!strcmp(estadoTexto(bia), "assistindo"));
  puts("PASS: test_player_comecar_sem");
}

static void test_player_motion(void) {
  for (int red = 0; red < 2; red++) {
    playerFixture();
    fakeReduzidas = red;
    keyPress(SDLK_PAGEUP);
    stepFrames(1, 16);
    assert(forma.origem == 173 && !formaInterativa());
    stepFrames(1, red ? 50 : 100);
    keyPress(SDLK_DOWN);
    assert(foco == 0 && !formaInterativa());
    stepFrames(1, 17);
    keyPress(SDLK_DOWN);
    assert(foco == 1 && formaInterativa());
  }
  playerFixture();
  JsEvento reaction = {.tipo = JSV_REACAO, .quem = "u-bia", .k = "festa"};
  juntosui_evento(&reaction);
  stepFrames(12, 16);
  assert(rostosSala == 1 && larguraRepouso(rostosSala) == 217);
  stepFrames(180, 16);
  assert(!desenhaIlhaSala && larguraRepouso(rostosSala) == 173);
  JsEvento pause = {.tipo = JSV_PEDIR_PAUSA, .quem = "u-bia"};
  juntosui_evento(&pause);
  stepFrames(1, 16);
  assert(camada == CAMADA_PAUSA);
  stepFrames(120, 100);
  assert(camada == CAMADA_NADA && !pausaId[0]);
  puts("PASS: test_player_motion");
}

int main(void) {
  test_d90_lobby_and_seats();
  test_ajustes_and_sair_entrar();
  test_invite_player();
  test_invite_profile();
  test_invite_delivery();
  test_convidar_companion_and_n04_expiry();
  test_t28_t38_countdown_cinema_t39();
  test_l13_sala_bloco();
  test_regressions_p1_p2();
  test_player_hold();
  test_player_panel_identity();
  test_player_child_profile();
  test_player_reconnect();
  test_player_motion();
  test_player_comecar_sem();
  puts("ALL PASS: f10_lote1_core (UI)");
  return 0;
}
