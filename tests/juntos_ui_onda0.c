// Pointer isolation, invite toast, code entry, F09 CAMADA_PEDIDO, and 15/12 UI label checks.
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
int gfx_vidro_sem_aro = 0;
int gfx_vidro_camada;
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
float (*stream_folha_sala_h)(void) = NULL;
void (*stream_folha_sala_desenhar)(float x, float y, float w, float a) = NULL;

static int fakeJuntosDisp = 1, fakeJuntosAtivo = 0, fakeJuntosNoPlayer = 0;
static int fakePlayerAberto = 0, fakeHost = 1, fakeCanCtrl = 1, fakeAguardaFonte = 0;
static int fakePreload = 1, fakeControles = 0;
static JsMotor fakeMotor;
static CatItem fakeCat = { .imdb = "tt1234567", .titulo = "Teste Filme", .tipo = "movie" };
static SvAmigo fakeAmigo = { .id = "friend-1", .nome = "Ana" };

static int toastCalls = 0, ilhaCalls = 0, codeEnters = 0;
#ifndef F09_C4_PEDIDO
static int acceptedOrder = -1, reactionCalls = 0;
#endif
static int velvetSeen = 0, salaHeaderSeen = 0, sessaoSeen = 0;
static int pauseReqCalls = 0, esperaValSet = 0, fakeClockRect = 0;
static int bgHits = 0, pedidoRendered = 0;
static GfxRect lastClipRect = {0};
static int hasLastClipRect = 0;

static void checkRenderedText(const char *s) {
  if (!s) return;
  if (strstr(s, "Velvet")) velvetSeen++;
  if (!strcmp(s, "Sala privada") || !strcmp(s, "Assistir juntos")) salaHeaderSeen++;
  if (strstr(s, "Sessão")) sessaoSeen++;
  if (strstr(s, "Quer entrar na sala")) pedidoRendered++;
}

int perftv_enabled = 0;
int perftv_uploads = 0;

int ajustes_animacoes_reduzidas_usuario(void) { return 1; }
int ajustes_tinta_foco(void) { return 0; }
int ajustes_relogio_ligado(void) { return 1; }
int ajustes_vidro(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.9f; *g = 0.4f; *b = 0.6f; }

const char *i18n(const char *s) { return s; }

int layout_modo_mobile(void) { return 0; }
float layout_vw(void) { return 1920.0f; }
float layout_vh(void) { return 1080.0f; }
void layout_janela_definir(int w, int h) { (void)w; (void)h; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float e) { (void)e; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
void gfx_transformar(float x, float y, float s, float dx, float dy) { (void)x; (void)y; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  lastClipRect = (GfxRect){ x, y, w, h };
  hasLastClipRect = 1;
  GfxRecorteAnt r = {0};
  return r;
}
void gfx_recorte_voltar(GfxRecorteAnt a) { (void)a; }
void gfx_sem_recorte(void) {}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; }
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
void gfx_vidro_folha(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
void gfx_vidro_ou_solido(GfxRect r, float raio, float fundo, float sr, float sg, float sb, float sa, float a) {
  (void)r; (void)raio; (void)fundo; (void)sr; (void)sg; (void)sb; (void)sa; (void)a;
}
void gfx_degrade_v(GfxRect r, float raio, float r0, float g0, float b0, float a0,
                   float r1, float g1, float b1, float a1) {
  (void)r; (void)raio; (void)r0; (void)g0; (void)b0; (void)a0; (void)r1; (void)g1; (void)b1; (void)a1;
}
void gfx_degrade(GfxRect r, float raioPx, int horizontal, int n,
                 const float *pos, const unsigned *cor) {
  (void)r; (void)raioPx; (void)horizontal; (void)n; (void)pos; (void)cor;
}
void gfx_sombra_caixa(GfxRect card, float raioPx, float dx, float dy, float blur,
                      unsigned cor) {
  (void)card; (void)raioPx; (void)dx; (void)dy; (void)blur; (void)cor;
}
void gfx_veu_base(GfxRect r, float raio, float frac, float a) { (void)r; (void)raio; (void)frac; (void)a; }
void gfx_veu_css(GfxRect r, int borda, float curva, float fim, float a) { (void)r; (void)borda; (void)curva; (void)fim; (void)a; }
void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio, float cr, float cg, float cb,
                    float ca, GfxRect painel, float raioPx, float alfaPainel) {
  (void)s; (void)foco; (void)parx; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
  (void)painel; (void)raioPx; (void)alfaPainel;
}
TxtEstilo txt_papel_vod(int corpo, int peso) {
  (void)peso;
  if (corpo == NV_TXT_DISPLAY_SIZE) return TXT_PAPEL_DISPLAY;
  if (corpo == NV_TXT_TITLE_SIZE) return TXT_VOD_28B;
  if (corpo == NV_TXT_CAPTION_SIZE) return TXT_VOD_16M;
  return TXT_VOD_21R;
}
float pessoas_botao_largura(const char *rotulo, const char *icone, float f) {
  return 2 * NV_SP_FLOW00_ROW + (icone ? NV_SP_BLOCKS + NV_SP_FLOW00_CAPTION : 0) +
         txt_largura(f > .5f ? TXT_VOD_22S : TXT_VOD_22M, rotulo);
}
void pessoas_botao(GfxRect r, const char *rotulo, const char *icone, float f, float a) {
  botao_pilula(r, rotulo, icone, f, f > .5f, 0, a);
}
int gfx_efeitos_minimos(void) { return 0; }
unsigned ajustes_tinta_sobre_acento(void) { return NV_C_ACCENT_INK >> 8; }
void gfx_degrade_radial(GfxRect r, float cx, float cy, float rx, float ry,
                        int n, const float *pos, const unsigned *cor) {
  (void)cx; (void)cy; (void)rx; (void)ry;
  gfx_degrade(r, 0, 0, n, pos, cor);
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
GLuint tex_obter_hero(const char *u) { (void)u; return 0; }
GLuint tex_obter_larg(const char *u, float larg) { (void)u; (void)larg; return 0; }
float tex_aspecto(const char *u) { (void)u; return 1.0f; }

int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)(strlen(s) * 10) : 0; }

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
  (void)a; (void)u; (void)nome; (void)id; (void)alpha;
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

int companion_conectado_n(void) { return 0; }
int companion_dispositivos(CompDispositivo *out, int max) { (void)out; (void)max; return 0; }
int companion_chamar_celular(const char *celId, const char *acao) { (void)celId; (void)acao; return 1; }

void ilha_avisar(const char *c, int t, const char *ic, const char *txt, unsigned ms, int m) {
  (void)c; (void)t; (void)ic; (void)txt; (void)ms; (void)m;
}
void ilha_avisar_ex(const IlhaAvisoEx *e) { (void)e; ilhaCalls++; }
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
void plrilha_sala(float w, PlrIlhaSala fn) { if (fn) fn(1380, 63, w, 1); }
void plrilha_esconder(void) {}
int plrilha_direita(void) { return 1; }
int plrilha_rect(GfxRect *r) {
  if (!fakeClockRect) return 0;
  if (r) *r = (GfxRect){ 1420.0f, 32.0f, 436.0f, 60.0f };
  return 1;
}


int player_aberto(void) { return fakePlayerAberto; }
// O linker Mach-O não resolve sozinho as referências weak desses módulos.
int player_opcoes_aberta(void) { return 0; }
int travaui_aberta(void) { return 0; }
int travaui_abrir_espera(int idxCat, int t, int e) {
  (void)idxCat; (void)t; (void)e;
  return 0;
}
int player_controles_visiveis(void) { return fakeControles; }
void player_toast_ex(const char *s, unsigned ms, const char *ic, int a) {
  (void)s; (void)ms; (void)ic; (void)a; toastCalls++;
}
void player_evento(const SDL_Event *e) { (void)e; }
void player_juntos_pausar(int pausado) { (void)pausado; }

int juntos_disponivel(void) { return fakeJuntosDisp; }
int juntos_ativo(void) { return fakeJuntosAtivo; }
int juntos_no_player(void) { return fakeJuntosNoPlayer; }
const JsMotor *juntos_motor(void) { return &fakeMotor; }
const char *juntos_titulo(void) { return "Teste Filme"; }
const char *juntos_id(void) { return "room1"; }
const char *juntos_codigo(void) { return "ABC123"; }
int juntos_precisa_auth(void) { return 0; }
const char *juntos_url_celular(void) { return "https://nuvio.app/j/ABC123"; }
Uint32 juntos_url_celular_em(void) { return 1000u; }
void juntos_invalidar_qr(void) {}
unsigned juntos_qr_gen(void) { return 1u; }
const char *juntos_alvo_celular_nome(void) { return ""; }
int juntos_pedir_celular_para(const char *a, const char *b) { (void)a; (void)b; return 1; }
int juntos_conexao_caiu(void) { return 0; }
int juntos_reconectando(void) { return 0; }
int juntos_reconectar_em_voo(void) { return 0; }
int juntos_consumir_reconectado(void) { return 0; }
void juntos_tentar_reconectar(void) {}
int juntos_sou_anfitriao(void) { return fakeHost; }
int juntos_pode_controlar(void) { return fakeCanCtrl; }
int juntos_perfil_infantil(void) { return 0; }
int juntos_remover_membro(const char *q) { (void)q; return 1; }
int juntos_passar_controle(const char *q) { (void)q; return 1; }
int juntos_sucessor_confirmado(char *dst, size_t cap) { if (dst && cap) dst[0] = 0; return 0; }
int juntos_n05_estado(uint64_t a, uint64_t *s, char *id, size_t ic, char *nm, size_t nc) {
  (void)a; if (s) *s = 0; if (id && ic) id[0] = 0; if (nm && nc) nm[0] = 0; return 0;
}
int juntos_n02_estado(uint64_t a, uint64_t *s, char *h, size_t hc, int *pm) {
  (void)a; if (s) *s = 0; if (h && hc) h[0] = 0; if (pm) *pm = 0; return 0;
}
int juntos_n02_posse_confirmada(void) { return 0; }
int juntos_comecar_sem_esperar(void) { return 1; }
int juntos_celular_enviado_confirmado(char *dst, size_t cap) { if (dst && cap) dst[0] = 0; return 0; }
void juntos_limpar_envio_celular(void) {}
int juntos_trava_bloqueado(char *imdb, size_t ni, int *t, int *e, char *dono, size_t nd) {
  (void)t; (void)e; if (imdb && ni) imdb[0] = 0; if (dono && nd) dono[0] = 0; return 0;
}
void juntos_trava_pedir_licenca(void) {}
int juntos_trava_pode_reproduzir(void) { return 0; }
void juntos_trava_limpar(void) {}
void juntos_preparar(const char *id, int t, int e, const char *tit, const char *pos, const char *const *c, int n, int so) {
  (void)id; (void)t; (void)e; (void)tit; (void)pos; (void)c; (void)n; (void)so;
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
}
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
int juntos_ao_alternar(int t) { (void)t; return 1; }
int juntos_escolher_titulo(const char *id, int t, int e, const char *tit, const char *pos) {
  (void)id; (void)t; (void)e; (void)tit; (void)pos;
  return 0;
}
int juntos_banner(void) { return 1; }

#ifndef F09_C4_PEDIDO
const JsMembro *jsm_membro(const JsMotor *m, const char *id) {
  if (!m || !id) return NULL;
  for (int i = 0; i < m->sala.n; i++) if (!strcmp(m->sala.m[i].id, id)) return &m->sala.m[i];
  return NULL;
}
int jsm_sou_anfitriao(const JsMotor *m) { (void)m; return fakeHost; }
int jsm_pode_controlar(const JsMotor *m) { (void)m; return fakeCanCtrl; }
int jsm_sou_infantil(const JsMotor *m) { (void)m; return 0; }
int jsm_sucessor_confirmado(const JsMotor *m, char *dst, size_t cap) { (void)m; if (dst && cap) dst[0] = 0; return 0; }
int jsm_n05_ativo(const JsMotor *m, uint64_t a, uint64_t *s, char *id, size_t ic, char *nm, size_t nc) {
  (void)m; (void)a; if (s) *s = 0; if (id && ic) id[0] = 0; if (nm && nc) nm[0] = 0; return 0;
}
int jsm_n02_ativo(const JsMotor *m, uint64_t a, uint64_t *s, char *h, size_t hc, int *pm) {
  (void)m; (void)a; if (s) *s = 0; if (h && hc) h[0] = 0; if (pm) *pm = 0; return 0;
}
int jsm_n02_posse_confirmada(const JsMotor *m) { (void)m; return 0; }
double jsr_local(const JsRelogio *r, double tServ) { (void)r; return tServ; }
int jsm_aceitar(JsMotor *m, const char *id, int sim) { (void)m; (void)id; acceptedOrder = sim; return 1; }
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
static Uint32 uiClockHook(void) { return uiClock; }
static void renderFrame(void) {
  uiClock += 16;
  pedIlhaFn = NULL;
  hasPedPlr = 0;
  ponteiro_quadro(uiClock);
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
  ponteiro_teste_relogio(uiClockHook);
  mouseMove(100, 100);

  // 1. Invite toast works while player_aberto() == 1 even when juntos_no_player() == 0.
  JuntosConvite inv = { .id = "c1", .ep = "tt1", .titulo = "Film", .deId = "f1", .deNome = "Ana" };
  fakeJuntosAtivo = fakeJuntosNoPlayer = 0;
  fakePlayerAberto = 0;
  juntosui_convite(&inv);
  assert(ilhaCalls == 1 && toastCalls == 0);
  fakePlayerAberto = 1;
  juntosui_convite(&inv);
  assert(ilhaCalls == 2 && toastCalls == 1);

  // 2. Direct code entry from MENU_JUNTOS returns cleanly to F10_CAM_NADA on Back.
  fakePlayerAberto = 0;
  juntosui_abrir_codigo();
  assert(f10.camada == F10_CAM_CODIGO);
  keyPress(SDLK_ESCAPE);
  assert(f10.camada == F10_CAM_NADA);

  // S-37: código direto na TV sem corpo de Ilha. A escolha em grupo
  // restitui foco, letras e rota de Voltar, sem ativar o plano de fundo.
  juntosui_abrir_codigo();
  for (const char *k = "k7q2m9"; *k; ++k) keyPress(*k);
  assert(!strcmp(cod, "K7Q2M9") && juntosui_codigo_tela());
  renderFrame();
  assert(!pedIlhaFn && !hasPedPlr);
  mouseClick(220, 558);
  assert(bgHits == 0 && juntosui_pediu_escolher_grupo() && !juntosui_pediu_escolher_grupo());
  juntosui_voltar_grupo();
  assert(juntosui_codigo_tela() && codPos == 7 && !strcmp(cod, "K7Q2M9"));
  keyPress(SDLK_ESCAPE);
  assert(!juntosui_codigo_tela() && f10.camada == F10_CAM_NADA);

  // 3. Pointer isolation & button interaction on F10_CAM_FOLHA and F10_CAM_CODIGO.
  juntosui_abrir_folha_amigos(0, 0, 0, NULL, 0);
  foco = 0;
  renderFrame();
  mouseClick(100, 100); // Outside sheet: closes F10_CAM_FOLHA without hitting bgCallback!
  assert(bgHits == 0 && f10.camada == F10_CAM_NADA);

  juntosui_abrir_folha_amigos(0, 0, 0, NULL, 0);
  foco = 0;
  renderFrame();
  mouseClick(600, 420); // Inside card whitespace: never leaks to bgCallback.
  assert(bgHits == 0 && f10.camada == F10_CAM_FOLHA);
  foco = f10.nAmigos + 2; // "Entrar com código"
  keyPress(SDLK_RETURN);
  assert(f10.camada == F10_CAM_CODIGO);
  renderFrame();
  mouseClick(700, 320); // Inside code modal: does not dismiss or leak.
  assert(bgHits == 0 && f10.camada == F10_CAM_CODIGO);
  keyPress(SDLK_DOWN);
  keyPress(SDLK_RETURN); // Click/activate "Entrar"
  assert(bgHits == 0 && codeEnters == 1 && f10.camada == F10_CAM_NADA);

  // Back from F10_CAM_FOLHA -> F10_CAM_CODIGO -> ESC restores F10_CAM_FOLHA.
  juntosui_abrir_folha_amigos(0, 0, 0, NULL, 0);
  foco = f10.nAmigos + 2;
  keyPress(SDLK_RETURN);
  assert(f10.camada == F10_CAM_CODIGO);
  keyPress(SDLK_ESCAPE);
  assert(f10.camada == F10_CAM_FOLHA);
  keyPress(SDLK_ESCAPE);
  assert(f10.camada == F10_CAM_NADA);

  // 4. Active room lobby (15/12 geometry 1112,31 · 760x497): no Velvet, Windows label, pointer shield.
  memset(&fakeMotor, 0, sizeof fakeMotor);
  snprintf(fakeMotor.eu, sizeof fakeMotor.eu, "me");
  snprintf(fakeMotor.sala.titulo, sizeof fakeMotor.sala.titulo, "Teste Filme");
  snprintf(fakeMotor.sala.codigo, sizeof fakeMotor.sala.codigo, "ABC123");
  fakeMotor.temSala = 1;
  fakeMotor.conectado = 1;
  fakeMotor.sala.rel.estado = JSE_LOBBY;
  fakeMotor.sala.espera = 20;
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

  assert(!strcmp(f10s_plataforma_texto(&fakeMotor.sala.m[0]), "Windows"));
  fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
  fakePlayerAberto = 1;
  juntosui_sala_abriu();
  for (int i = 0; i < 25; i++) renderFrame();
  assert(velvetSeen == 0 && salaHeaderSeen > 0);
  mouseClick(100, 200); // Lobby shield blocks background click.
  assert(bgHits == 0 && f10.camada == F10_CAM_SALA);

  // [Codex P1-3] Real ponteiro.c click on "Ajustes da sala" pill opens F10_CAM_AJUSTES!
  mouseClick(1492, 462);
  assert(bgHits == 0 && f10.camada == F10_CAM_AJUSTES);
  // Open-guard protection: clicking row 0 immediately after opening must NOT activate it.
  renderFrame();
  mouseClick(1450, 130);
  assert(f10.camada == F10_CAM_AJUSTES && !f10.escolhendoFilme);
  for (int i = 0; i < 25; i++) renderFrame();
  // Ajustes drawer -> wait selector 20 -> 60 -> 10 -> 20.
  assert(f10.camada == F10_CAM_AJUSTES);
  keyPress(SDLK_DOWN); // Escolher fonte
  keyPress(SDLK_DOWN); // Espera na chegada
  keyPress(SDLK_RETURN);
  assert(esperaValSet == 60);
  keyPress(SDLK_RETURN);
  assert(esperaValSet == 10);
  keyPress(SDLK_RETURN);
  assert(esperaValSet == 20);
  // Click "Entrar com código" row (row 4 in Ajustes) -> opens L-04 Pergunta, then click "Ficar nesta sala"
  mouseClick(1450, 396);
  assert(f10.camada == F10_CAM_SAIR_ENTRAR);
  for (int i = 0; i < 25; i++) renderFrame();
  mouseClick(750, 612); // Left button "Ficar nesta sala"
  assert(f10.camada == F10_CAM_AJUSTES);
  keyPress(SDLK_ESCAPE);
  assert(f10.camada == F10_CAM_SALA);
  for (int i = 0; i < 25; i++) renderFrame();

  // Click Convidar seat (slot 2) in Sala via real ponteiro.c -> opens Convidar sheet
  mouseClick(1724, 210);
  assert(f10.camada == F10_CAM_SALA && f10.mostrarConvite == 1);
  for (int i = 0; i < 25; i++) renderFrame();
  keyPress(SDLK_ESCAPE);
  assert(!f10.mostrarConvite);
  for (int i = 0; i < 25; i++) renderFrame();

  // Exit dialog & F09 Join request modal (CAMADA_PEDIDO) pointer isolation + safe focus 1.
  juntosui_perguntar_sair();
  for (int i = 0; i < 25; i++) renderFrame();
  assert(f10.camada == F10_CAM_SAIR);
  mouseClick(700, 420); // Inside modal: no leak.
  assert(bgHits == 0 && f10.camada == F10_CAM_SAIR);
  keyPress(SDLK_ESCAPE);
  assert(f10.camada == F10_CAM_SALA);

  {
    JsEvento req = { .tipo = JSV_PEDIDO };
    snprintf(req.quem, sizeof req.quem, "guest-req");
    snprintf(req.txt, sizeof req.txt, "Beto");
    juntosui_evento(&req);
  }
  assert(f10.camada == F10_CAM_PEDIDO && foco == 1); // F09 safe focus on "Recusar"!
  assert(juntosui_suprime_plrilha_player() == 1);
  pedidoRendered = 0;
  renderFrame();
  // [Codex P1-4] F09 CAMADA_PEDIDO renders directly above Sala even when plrilha is suppressed!
  assert(pedidoRendered > 0);
  mouseClick(100, 100); // Outside F10_CAM_PEDIDO must NOT accept/decline or leak.
  assert(bgHits == 0 && f10.camada == F10_CAM_PEDIDO && acceptedOrder == -1);
  // Click "Deixar entrar" button inside frontal modal (y = 399 + 188 + 30 = 617, x = 588 + 160 = 748).
  mouseClick(748, 617);
  assert(bgHits == 0 && acceptedOrder == 1 && f10.camada == F10_CAM_SALA);

  // Player M8 reactions rail & Panel pointer isolation + [Codex P1-3] real pointer click on reaction & modal!
  f10.lobbyAberto = 0;
  f10.camada = F10_CAM_NADA;
  juntosui_abrir_regua_player();
  for (int i = 0; i < 25; i++) renderFrame();
  assert(f10.camada == F10_CAM_REACOES);
  mouseClick(100, 100); // Outside click closes regua without leaking to bgCallback!
  assert(bgHits == 0 && f10.camada == F10_CAM_NADA);
  juntosui_abrir_regua_player();
  for (int i = 0; i < 25; i++) renderFrame();
  assert(f10.camada == F10_CAM_REACOES);
  // Reacordar o ponteiro no alvo: os 25 quadros de animacao excedem o sono do cursor.
  mouseMove(740, 71);
  renderFrame();
  // Click reaction item 0 (heart pill at x=684..772, y=43..99) via real ponteiro.c!
  mouseClick(740, 71);
  assert(reactionCalls == 1);
  // Click "Ficar" on P-05 modal via real ponteiro.c!
  juntosui_perguntar_sair();
  for (int i = 0; i < 25; i++) renderFrame();
  assert(f10.camada == F10_CAM_SAIR);
  mouseMove(750, 612);
  renderFrame();
  mouseClick(750, 612);
  assert(bgHits == 0 && f10.camada == F10_CAM_NADA);

  // Host receives JSV_PEDIR_PAUSA in player -> opens F10_CAM_PAUSA_PEDIDA modal.
  {
    JsEvento pauseEv = { .tipo = JSV_PEDIR_PAUSA };
    snprintf(pauseEv.quem, sizeof pauseEv.quem, "f1");
    snprintf(pauseEv.txt, sizeof pauseEv.txt, "Ana");
    juntosui_evento(&pauseEv);
    assert(f10.camada == F10_CAM_PAUSA_PEDIDA);
    keyPress(SDLK_ESCAPE);
    assert(f10.camada == F10_CAM_NADA);
  }

  // Guest (!juntos_pode_controlar()) opens Panel, tests backdrop dismiss + card shield + "Pedir pausa".
  fakeHost = 0; fakeCanCtrl = 0; pauseReqCalls = 0;
  f10_player_abrir_painel(&f10, f10AgoraMs(), 0);
  for (int i = 0; i < 25; i++) renderFrame();
  assert(f10.camada == F10_CAM_PAINEL);
  mouseClick(100, 200); // Outside click dismisses Panel without leaking to bgCallback!
  assert(bgHits == 0 && f10.camada == F10_CAM_NADA);
  f10_player_abrir_painel(&f10, f10AgoraMs(), 0);
  for (int i = 0; i < 25; i++) renderFrame();
  mouseClick(1160, 70); // Inside Panel header whitespace: no dismiss, no leak.
  assert(bgHits == 0 && f10.camada == F10_CAM_PAINEL);
  // Navigate to F10_ACT_PEDIR_PAUSA inside panel and press OK.
  f10.focoPainel.valid = 1;
  f10.focoPainel.kind = F10_FK_ACTION;
  f10.focoPainel.action_id = F10_ACT_PEDIR_PAUSA;
  keyPress(SDLK_RETURN);
  assert(pauseReqCalls == 1);
  fakeHost = 1; fakeCanCtrl = 1;

  // [Codex R3 P2-2] Full player panel (host + 5 members + 3 chat messages + moderation sub-row):
  // "Sair da sala" must remain 100% inside visible clipRect <= panelBottom, clicking (1200, 880)
  // outside the panel must NOT open F10_CAM_SAIR, and clicking visible "Sair da sala" works!
  {
    static const char *const mIds[5] = { "me", "f1", "f2", "f3", "f4" };
    static const char *const mNomes[5] = { "Henrique", "Rafa", "Bia", "Caio", "Dani" };
    F10FocusItem pItems[F10P_PAINEL_MAX_ITENS];
    const PonteiroAlvo *alvos = NULL;
    PonteiroAlvo sairAlvo = {0};
    F10Rect pr = f10_rect_painel();
    float panelBottom = (float)(pr.y + pr.h);
    float clipBottom;
    int pN, idxSair = -1, nAlvos, achouSair = 0, achouPass = 0, achouRem = 0, k;

    fakeHost = 1; fakeCanCtrl = 1;
    fakeJuntosAtivo = fakeJuntosNoPlayer = 1;
    fakePlayerAberto = 1;
    f10.lobbyAberto = 0;
    f10.camada = F10_CAM_NADA;
    memset(&fakeMotor, 0, sizeof fakeMotor);
    snprintf(fakeMotor.eu, sizeof fakeMotor.eu, "me");
    snprintf(fakeMotor.sala.titulo, sizeof fakeMotor.sala.titulo, "Ruptura");
    snprintf(fakeMotor.sala.codigo, sizeof fakeMotor.sala.codigo, "ABC123");
    fakeMotor.temSala = 1;
    fakeMotor.conectado = 1;
    fakeMotor.sala.rel.estado = JSE_TOCANDO;
    fakeMotor.sala.espera = 20;
    fakeMotor.sala.max = 5;
    fakeMotor.sala.n = 5;
    for (k = 0; k < 5; k++) {
      snprintf(fakeMotor.sala.m[k].id, sizeof fakeMotor.sala.m[k].id, "%s", mIds[k]);
      snprintf(fakeMotor.sala.m[k].nome, sizeof fakeMotor.sala.m[k].nome, "%s", mNomes[k]);
      snprintf(fakeMotor.sala.m[k].st, sizeof fakeMotor.sala.m[k].st, "tocando");
      snprintf(fakeMotor.sala.m[k].fonte, sizeof fakeMotor.sala.m[k].fonte, "mesma");
      fakeMotor.sala.m[k].anf = (k == 0);
      fakeMotor.sala.m[k].on = 1;
    }

    f10.chatHistN = 0;
    for (k = 1; k <= 3; k++) {
      JsEvento msg = { .tipo = JSV_CHAT };
      snprintf(msg.quem, sizeof msg.quem, "%s", mIds[k]);
      snprintf(msg.nome, sizeof msg.nome, "%s", mNomes[k]);
      snprintf(msg.txt, sizeof msg.txt, "Mensagem %d no painel cheio", k);
      juntosui_evento(&msg);
    }
    assert(f10.chatHistN == 3);

    f10_player_abrir_painel(&f10, f10AgoraMs(), 0);
    for (k = 0; k < 25; k++) renderFrame();
    assert(f10.camada == F10_CAM_PAINEL);
    // Move focus to member 1 ("f1" Rafa) so moderation sub-row ("Passar o controle" / "Remover da sala") is visible.
    keyPress(SDLK_DOWN);
    assert(f10.focoPainel.kind == F10_FK_MEMBER && !strcmp(f10.focoPainel.member_id, "f1"));

    hasLastClipRect = 0;
    renderFrame();
    assert(hasLastClipRect == 1);
    clipBottom = lastClipRect.y + lastClipRect.h;
    assert(fabsf(clipBottom - 859.0f) < 0.5f && clipBottom <= panelBottom);

    pN = f10p_painel_itens(&f10, &fakeMotor, pItems);
    for (k = 0; k < pN; k++) {
      if (pItems[k].kind == F10_FK_ACTION && pItems[k].action_id == F10_ACT_SAIR_SALA) idxSair = k;
    }
    assert(idxSair >= 0);

    nAlvos = ponteiro_teste_lista(&alvos);
    assert(nAlvos > 0 && alvos != NULL);
    for (k = 0; k < nAlvos; k++) {
      if (alvos[k].ativar == f10p_ptr_ativar_painel || alvos[k].ativar == f10p_ptr_reacao_painel) {
        assert(alvos[k].x >= lastClipRect.x - 0.01f);
        assert(alvos[k].y >= lastClipRect.y - 0.01f);
        assert(alvos[k].x + alvos[k].w <= lastClipRect.x + lastClipRect.w + 0.01f);
        assert(alvos[k].y + alvos[k].h <= clipBottom + 0.01f);
        assert(alvos[k].y + alvos[k].h <= panelBottom + 0.01f);
        if (alvos[k].ativar == f10p_ptr_ativar_painel && alvos[k].a == idxSair) {
          sairAlvo = alvos[k];
          achouSair = 1;
        }
        if (alvos[k].ativar == f10p_ptr_ativar_painel && alvos[k].a == 1 && alvos[k].b == 1) achouPass = 1;
        if (alvos[k].ativar == f10p_ptr_ativar_painel && alvos[k].a == 1 && alvos[k].b == 2) achouRem = 1;
      }
    }
    assert(achouPass == 1 && achouRem == 1 && achouSair == 1);
    assert(fabsf(sairAlvo.h - 54.0f) < 0.5f);
    assert(sairAlvo.y >= lastClipRect.y && sairAlvo.y + sairAlvo.h <= clipBottom && clipBottom <= panelBottom);

    // Click at (1200, 880) outside the visible panel must NOT open F10_CAM_SAIR!
    mouseClick(1200, 880);
    assert(bgHits == 0 && f10.camada != F10_CAM_SAIR && f10.camada == F10_CAM_NADA);

    // Re-open same full panel (5 members + 3 messages + moderation), verify margin click & visible button click.
    f10_player_abrir_painel(&f10, f10AgoraMs(), 0);
    for (k = 0; k < 25; k++) renderFrame();
    keyPress(SDLK_DOWN);
    renderFrame();
    mouseClick(1200, 865); // Bottom panel margin below clipBottom=859, inside panelBottom=873: absorbed by panel shield.
    assert(bgHits == 0 && f10.camada == F10_CAM_PAINEL);
    mouseClick((int)(sairAlvo.x + sairAlvo.w * 0.5f), (int)(sairAlvo.y + sairAlvo.h * 0.5f));
    assert(bgHits == 0 && f10.camada == F10_CAM_SAIR);
    keyPress(SDLK_ESCAPE);
    assert(f10.camada == F10_CAM_NADA);

    // P-11 (modoQueda) with 5 members + 3 messages + frozen moderation also fits 100% inside clipRect <= panelBottom.
    {
      F10Rect prErr = f10_rect_painel_erro();
      float errBottom = (float)(prErr.y + prErr.h);
      int achouTen = 0, achouSairErr = 0;
      f10_player_abrir_painel(&f10, f10AgoraMs(), 1);
      for (k = 0; k < 25; k++) renderFrame();
      hasLastClipRect = 0;
      renderFrame();
      assert(hasLastClipRect == 1);
      clipBottom = lastClipRect.y + lastClipRect.h;
      assert(fabsf(clipBottom - 896.0f) < 0.5f && clipBottom <= errBottom);
      nAlvos = ponteiro_teste_lista(&alvos);
      for (k = 0; k < nAlvos; k++) {
        if (alvos[k].ativar == f10p_ptr_ativar_painel) {
          assert(alvos[k].y >= lastClipRect.y - 0.01f);
          assert(alvos[k].y + alvos[k].h <= clipBottom + 0.01f);
          assert(alvos[k].y + alvos[k].h <= errBottom + 0.01f);
          if (alvos[k].a == 0) { achouTen = 1; assert(fabsf(alvos[k].h - 60.0f) < 0.5f); }
          if (alvos[k].a == 1) { achouSairErr = 1; assert(fabsf(alvos[k].h - 60.0f) < 0.5f); }
        }
      }
      assert(achouTen == 1 && achouSairErr == 1);
      mouseClick(1200, 920); // Outside P-11 panel: closes without triggering Sair da sala!
      assert(bgHits == 0 && f10.camada == F10_CAM_NADA && fakeJuntosAtivo == 1 && f10.pediuFecharPlayer == 0);
    }

    // Direct unit check on f10p_alvo_recortado: clamps partial overlap and discards targets outside clip.
    {
      GfxRect testClip = { 1124.0f, 97.0f, 736.0f, 762.0f };
      const PonteiroAlvo *lst = NULL;
      int cnt;
      uiClock += 16;
      ponteiro_quadro(uiClock);
      f10p_alvo_recortado(&f10, (GfxRect){ 1144.0f, 845.0f, 210.0f, 54.0f }, testClip, NULL, f10p_ptr_sem_acao, 7, 0);
      f10p_alvo_recortado(&f10, (GfxRect){ 1144.0f, 860.0f, 210.0f, 54.0f }, testClip, NULL, f10p_ptr_sem_acao, 8, 0);
      ponteiro_desenhar();
      cnt = ponteiro_teste_lista(&lst);
      assert(cnt == 1 && lst[0].a == 7);
      assert(fabsf(lst[0].y - 845.0f) < 0.01f && fabsf(lst[0].h - 14.0f) < 0.01f);
    }
  }

  // In-player "Convidar" opens invite drawer over playing video without covering screen.
  f10.lobbyAberto = 0;
  juntosui_abrir_convidar_player();
  renderFrame();
  assert(f10.camada == F10_CAM_SALA && f10.mostrarConvite == 1 && !juntosui_cobre_tela());
  keyPress(SDLK_ESCAPE);
  assert(!f10.mostrarConvite && f10.camada == F10_CAM_NADA);

  // Trava -> Watch Together sheet pre-selects specified friends.
  fakeJuntosAtivo = fakeJuntosNoPlayer = 0;
  {
    char preAmigos[1][96];
    snprintf(preAmigos[0], sizeof preAmigos[0], "friend-1");
    juntosui_abrir_folha_amigos(0, 1, 2, preAmigos, 1);
    assert(f10.camada == F10_CAM_FOLHA && f10.amigos[0].marcado == 1);
  }

  assert(sessaoSeen == 0);
  puts("PASS: juntos_ui_onda0 (convite player toast, abrir_codigo, Windows/no-Velvet, F09 pedido, 15/12 layers & ponteiro_camada)");
  return 0;
}
#endif
