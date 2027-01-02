// F10 Lote 1 headless regression tests for src/streams.c (F-06, F-07, F-09, F-13).
#define _GNU_SOURCE
#include "streams.h"
#include "gfx.h"
#include "nv_tokens.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

static uint64_t fakeNowMs = UINT64_C(1700000000000);
static uint64_t fixtureNow(void) { return fakeNowMs; }
#define streamfit_agora_ms fixtureNow
#define STREAMFIT_REDE_EXISTE 1
#include "stub_perfisessao.h"

static int fakeVidro = 1;
static int txtBadAlpha = 0;
static int stubSalaDraws = 0;
static char botaoCentral[64];

typedef struct { char txt[160]; int r, g, b, a; } TextDraw;
typedef struct { GfxRect r; float cr, cg, cb, ca; } RectDraw;
static TextDraw textDraws[512];
static int nTextDraws = 0;
static RectDraw rectDraws[512];
static int nRectDraws = 0;

static void recordTextDraw(const char *s, int r, int g, int b, int a) {
  if (a != 255) txtBadAlpha++;
  if (!s || !s[0] || nTextDraws >= 512) return;
  snprintf(textDraws[nTextDraws].txt, sizeof textDraws[0].txt, "%s", s);
  textDraws[nTextDraws].r = r;
  textDraws[nTextDraws].g = g;
  textDraws[nTextDraws].b = b;
  textDraws[nTextDraws].a = a;
  nTextDraws++;
}

static void resetDrawLogs(void) {
  nTextDraws = 0;
  nRectDraws = 0;
  stubSalaDraws = 0;
  botaoCentral[0] = 0;
  txtBadAlpha = 0;
}

static int hasTextSub(const char *needle) {
  for (int i = 0; i < nTextDraws; i++) if (strcasestr(textDraws[i].txt, needle)) return 1;
  return 0;
}

static int hasTextSubRGB(const char *needle, int r, int g, int b) {
  for (int i = 0; i < nTextDraws; i++) {
    if (strcasestr(textDraws[i].txt, needle) &&
        textDraws[i].r == r && textDraws[i].g == g && textDraws[i].b == b && textDraws[i].a == 255)
      return 1;
  }
  return 0;
}

static float stubSalaH(void) { return 200.0f; }
static void stubSalaDraw(float x, float y, float w, float a) {
  (void)x; (void)y; (void)w; (void)a;
  stubSalaDraws++;
}

#include "../src/streams.c"
#include "f10_farol_stub.h"
#include "f10_streams_stub.h"

// O teste do cabeçalho alterna o OSD sem abrir o menu de episódios.
int cat_n_episodios(int indiceItem) { return 0; }
const CatEp *cat_episodio(int indiceItem, int i) { return NULL; }
void ftv_abas(GfxRect r, const char *const *rot, int n, int sel, FtvMola *foco, int on, float dt, float a) {}
void ftv_chave(float x, float yc, float lig, float f, float a) {}

#ifdef __APPLE__
float f10_streams_sala_bloco_h(void) { return 0.0f; }
void f10_streams_sala_bloco_desenhar(float x, float y, float w, float a) {
  (void)x; (void)y; (void)w; (void)a;
}
void f10_streams_sala_retornar_foco(void) {}
void juntosui_desenhar_relogio(float x, float y, float a) { (void)x; (void)y; (void)a; }
#endif
static int salaCobreTela;
int juntosui_cobre_tela(void) { return salaCobreTela; }
#undef streamfit_agora_ms

// ---- Minimal subsystem stubs for headless streams.c ------------------------
float gfx_tex_aspect_atual = 0.0f;
float gfx_opacidade_grupo = 1.0f;
int gfx_vidro_sem_aro = 0;
float (*stream_folha_sala_h)(void) = NULL;
void (*stream_folha_sala_desenhar)(float x, float y, float w, float a) = NULL;

Uint32 SDL_GetTicks(void) { return (Uint32)fakeNowMs; }
const char *i18n(const char *s) { return s; }

int ajustes_vidro(void) { return fakeVidro; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.85f; *g = 0.25f; *b = 0.71f; }
int ajustes_animacoes_reduzidas(void) { return 1; }
int ajustes_audio_externo(void) { return 0; }
int ajustes_audio_externo_avisar_grande(void) { return 0; }
int ajustes_audio_externo_ocultar_fora_cache(void) { return 0; }
int ajustes_audio_externo_so_audio(void) { return 0; }
int ajustes_dolby_atmos(void) { return 0; }
int ajustes_dolby_vision(void) { return 0; }
int ajustes_dts_desligado(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
static int classica;
int ajustes_folha_classica(void) { return classica; }
int ajustes_fonte_carga_brilho_alto(void) { return 0; }
int ajustes_fonte_escopo(void) { return 0; }
int ajustes_fonte_hdr(void) { return 0; }
int ajustes_fonte_idioma_audio(void) { return 0; }
int ajustes_fonte_manual(void) { return 0; }
int ajustes_fonte_ocultar(int regra) { (void)regra; return 0; }
int ajustes_fonte_ordem_addon(void) { return 0; }
int ajustes_fonte_ordem_uso(void) { return 0; }
int ajustes_fonte_primeira(void) { return 0; }
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_fonte_regex_modo(void) { return 0; }
int ajustes_fonte_texto_addon(void) { return 0; }
int ajustes_fonte_texto_logo(void) { return 0; }
int ajustes_fonte_usar_outros(void) { return 0; }
int ajustes_idioma(void) { return 0; }
const char *ajustes_p2p_url(void) { return ""; }
const char *ajustes_qualidade(void) { return "Automatica"; }
int ajustes_relogio_12h(void) { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
int ajustes_selos_coloridos(void) { return 0; }
int ajustes_selos_embaixo(void) { return 0; }
int ajustes_tamanho_max_gb(void) { return 0; }
int ajustes_tamanho_min_gb(void) { return 0; }
int ajustes_tinta_foco(void) { return 0; }
void ajustes_ui_ilha_a(GfxRect r, float raioPx, int modal, float a) { (void)r; (void)raioPx; (void)modal; (void)a; }

int addons_ativo(int i) { (void)i; return 0; }
const char *addons_base(int i) { (void)i; return ""; }
int addons_chave_estatistica(int i, char chave[32]) { (void)i; chave[0] = 0; return 0; }
static AddEstado estadoTeste = ADD_PRONTO;
AddEstado addons_estado(void) { return estadoTeste; }
int addons_fornece(int i, int oque) { (void)i; (void)oque; return 0; }
int addons_isolado_s(int i) { (void)i; return 0; }
int addons_motivo_vazio(char *dst, unsigned n) { if (n) dst[0] = 0; return 0; }
int addons_n(void) { return 0; }
const char *addons_nome(int i) { (void)i; return ""; }
int addons_ocupado(void) { return 0; }
static int abaInconclusivaTeste;
static unsigned revisaoParcialTeste;
int addons_parcial_abas(AddonAba *out, int max) {
  if (!abaInconclusivaTeste || estadoTeste != ADD_BUSCANDO || max < 1) return 0;
  *out = (AddonAba){ .nome = "Exemplo", .chave = "exemplo", .ordem = 5, .estado = ADDON_ABA_INCONCLUSIVA };
  return 1;
}
unsigned addons_parcial_rev(void) { return revisaoParcialTeste; }

void aioui_abrir(int addon) { (void)addon; }
int aioui_detectar(int addon) { (void)addon; return 0; }
void aioui_inspecionar(const char *id, const char *tipo) { (void)id; (void)tipo; }

AddonModo addonmodo_get(uint64_t id) { (void)id; return AM_AUTO; }
int addonmodo_permite(uint64_t id, int direto, int debrid, int p2p) { (void)id; (void)direto; (void)debrid; (void)p2p; return 1; }

int audioext_alternar(const char *u, const char *c, const char *n) { (void)u; (void)c; (void)n; return -1; }
void audioext_alvo(const char *alvo) { (void)alvo; }
void audioext_definir_faixa(int s) { (void)s; }
void audioext_dopasuj_pedir(void) {}
void audioext_escolher(const char *u, const char *c, const char *n, const char *i) { (void)u; (void)c; (void)n; (void)i; }
const char *audioext_idioma_principal(void) { return "pt"; }
void audioext_idioma_principal_definir(const char *i) { (void)i; }
void audioext_lembrar_faixa_serie(const AudioExtFaixa *f) { (void)f; }
void audioext_lembrar_serie(const AudioExtIdent *id) { (void)id; }
int audioext_marcada(const char *u) { (void)u; return 0; }
void audioext_original(void) {}
int audioext_pedido(const char *u) { (void)u; return 0; }
void audioext_serie_achou(const char *u, const char *c, const char *n) { (void)u; (void)c; (void)n; }
int audioext_serie_procura(const char *a, AudioExtIdent *id) { (void)a; (void)id; return 0; }
void audioext_sonda_cancelar(void) {}
int audioext_sonda_disponivel(void) { return 0; }
int audioext_sonda_resultado(unsigned g, AudioExtFaixa *o, int m) { (void)g; (void)o; (void)m; return -1; }
unsigned audioext_sondar(const char *u, const char *c) { (void)u; (void)c; return 0; }
int audioext_tocando(void) { return 0; }
const char *audioinfo_canais(int c) { (void)c; return ""; }
int audioinfo_texto(const char *c, int ch, int a, char *o, size_t n) { (void)c; (void)ch; (void)a; if (n) o[0] = 0; return 0; }

void botao_luz(GfxRect r, float f, float a) { (void)r; (void)f; (void)a; }
int cat_id_stream(int i, int t, int e, char *d, unsigned n) { (void)i; (void)t; (void)e; if (n) d[0] = 0; return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
const char *logotitulo_url(const CatItem *ci, float maxW) { (void)ci; (void)maxW; return NULL; }

float ctx_menu_altura(int n) { (void)n; return 40.0f; }
void ctx_menu_desenhar(GfxRect m, const char *nome, const char *meta, float metaA,
                       const CtxLinha *l, int n, const float *focoL, float linhasA,
                       float a, void (*focar)(int, int), void (*ativar)(int, int)) {
  (void)m; (void)nome; (void)meta; (void)metaA; (void)l; (void)n; (void)focoL; (void)linhasA; (void)a; (void)focar; (void)ativar;
}
float ctx_menu_largura(const CtxLinha *l, int n) { (void)l; (void)n; return 200.0f; }
void ctx_menu_veu(float a) { (void)a; }
void ctxhold_cancelar(CtxHold *h) { if (h) memset(h, 0, sizeof *h); }
int ctxhold_evento(CtxHold *h, const SDL_Event *e, int c) { (void)h; (void)e; (void)c; return CTXH_NADA; }
int ctxhold_passo(CtxHold *h, Uint32 t, int f) { (void)h; (void)t; (void)f; return 0; }

int debrid_ativo(void) { return 0; }
int debrid_cache_lote(int q, const char (*h)[48], int n, signed char *r, unsigned t) {
  (void)q; (void)h; (void)t; for (int i = 0; i < n; i++) r[i] = -1; return -1;
}
void debrid_contexto_capturar(DebridContexto *c) { (void)c; }
void debrid_contexto_entrar(const DebridContexto *c) { (void)c; }
void debrid_contexto_sair(void) {}
void debrid_dica_fonte(const char *infoHash, int fileIdx, const char *arquivo, const char *fontes) {
  (void)infoHash; (void)fileIdx; (void)arquivo; (void)fontes;
}
int debrid_servico_disponivel(int q) { (void)q; return 0; }
int debrid_tb_disponivel(void) { return 0; }

int fonteauto_tentativas(int m, int p) { (void)m; (void)p; return 0; }
int fonteauto_fila_o(int m, int t, int p, const long *pts, const unsigned char *ac,
                     const unsigned char *ex, const signed char *g, const int *rk, int ou, int mx, int *f) {
  (void)m; (void)t; (void)p; (void)pts; (void)ac; (void)ex; (void)g; (void)rk; (void)ou; (void)mx; (void)f;
  return 0;
}

void fontefalha_addon_chave(const char *b, char *d, unsigned n) { snprintf(d, n, "%s", b ? b : ""); }
int fontefalha_addon_ao_vivo(const char *k) { (void)k; return 0; }
void fontefalha_config(FonteFalhaConfig *s) { if (s) memset(s, 0, sizeof *s); }
void fontefalha_filtro(FonteFiltroConfig *out) { if (out) memset(out, 0, sizeof *out); }
int fontefalha_filtro_ativo(void) { return 0; }
int fontefalha_filtro_definir(const FonteFiltroConfig *f) { (void)f; return 0; }

int fontepref_escolher(const char *id) { (void)id; return -1; }
int fontepref_escolher_manual(const char *id) { (void)id; return -1; }
unsigned fontepref_revisao(void) { return 0; }

int fonteregra_grupo(const FonteRegraCfg *c, const char *n, int p, const char *t) { (void)c; (void)n; (void)p; (void)t; return 0; }
int fonteregra_no_escopo(const FonteRegraCfg *c, int p) { (void)c; (void)p; return 1; }
int fonteregra_ordem_rank(const char *n) { (void)n; return 0; }
unsigned fonteregra_versao(void) { return 0; }

void fontescanais_atualizar(void) {}
int fontescanais_escolher(int indice, time_t agora) { (void)indice; (void)agora; return -1; }
const FontesCanais *fontescanais_estado(void) { return NULL; }
void fontescanais_limpar(void) {}

long fontesmortas_idade(const Stream *s) { (void)s; return -1; }
unsigned fontesmortas_versao(void) { return 0; }

void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)raio;
  if (nRectDraws < 512) {
    rectDraws[nRectDraws].r = r;
    rectDraws[nRectDraws].cr = cr;
    rectDraws[nRectDraws].cg = cg;
    rectDraws[nRectDraws].cb = cb;
    rectDraws[nRectDraws].ca = ca;
    nRectDraws++;
  }
}
int gfx_efeitos_minimos(void) { return 1; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_entrar(void) { return 1.0f; }
void gfx_escala_sair(float a) { (void)a; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
int gfx_foco_placa(GfxRect r, float raio, float foco, float a) { (void)r; (void)raio; (void)foco; (void)a; return 0; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {
  (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alc, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alc; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h;
  GfxRecorteAnt out = {0};
  return out;
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo m, float p0, float p1, float p2, float p3, float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)m; (void)p0; (void)p1; (void)p2; (void)p3; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_sombra_caixa(GfxRect card, float raioPx, float dx, float dy, float blur, unsigned cor) {
  (void)card; (void)raioPx; (void)dx; (void)dy; (void)blur; (void)cor;
}
void gfx_veu_css(GfxRect r, int b, float c, float f, float a) { (void)r; (void)b; (void)c; (void)f; (void)a; }
void gfx_vidro_chip(GfxRect r, float raio, float fundo, float a) { (void)r; (void)raio; (void)fundo; (void)a; }
void gfx_vidro_folha(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
void gfx_vidro_pilula_cheia(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; (void)f; (void)a; }

int ondever_abrir(const char *n) { (void)n; return ONDE_INFO; }
void ondever_apps_atualizar(void) {}
int ondever_estado(const char *n) { (void)n; return 0; }
int ondever_item(const char *id, int ix, OndeVer *o) { (void)id; (void)ix; (void)o; return 0; }
static int nOnde;
int ondever_n(const char *id) { (void)id; return nOnde; }
int ondever_status(const char *id) { (void)id; return ONDE_FALHOU; }

int p2p_ativo(void) { return 0; }
int naovideo_nome(const char *r, const char *d, int a, long mb) { (void)r; (void)d; (void)a; (void)mb; return 0; }
char nv_dobra_estilizada(unsigned long cp) { (void)cp; return 0; }
void streamfit_foto(StreamfitFoto *saida, uint64_t agoraMs) { (void)agoraMs; if (saida) memset(saida, 0, sizeof *saida); }
StreamfitClasse streamfit_classificar(const StreamfitFoto *foto, const char *url, uint64_t bytes, double duracaoSeg, StreamfitResultado *saida) {
  (void)foto; (void)url; (void)bytes; (void)duracaoSeg;
  if (saida) memset(saida, 0, sizeof *saida);
  return SF_ADEQUADA;
}
void streamfit_particionar(int *ordem, int n, const unsigned char *classes, int total, int *tmp) {
  (void)ordem; (void)n; (void)classes; (void)total; (void)tmp;
}
void vazao_fmt_mbps(char *dst, size_t n, int kbps, char sep) { (void)kbps; (void)sep; if (n) dst[0] = 0; }
int partes_airlock_estado(int *l, char *d, unsigned n) { (void)l; (void)d; (void)n; return -2; }
void partes_airlock_pedir(int u, int i, int l) { (void)u; (void)i; (void)l; }
void partes_aquecer(void) {}
int partes_arquivo_de(const char *alvo, PartesPonto *p) { (void)alvo; if (p) memset(p, 0, sizeof *p); return 0; }
void partes_cancelar(void) {}
int partes_disponivel(void) { return 0; }
int partes_hashes_texto(const char *s, char out[][41], int m) { (void)s; (void)out; (void)m; return 0; }
int partes_lista_copiar(PartesLista *d, const PartesLista *o) { (void)d; (void)o; return 0; }
void partes_lista_limpar(PartesLista *l) { if (l) memset(l, 0, sizeof *l); }
int partes_numero(const PartesLista *l, int k) { (void)l; (void)k; return -1; }
void partes_pedir(const Stream *s, const char *t) { (void)s; (void)t; }
void partes_pedir_cedo(const Stream *s, const char *t) { (void)s; (void)t; }
void partes_pedir_item(const Stream *s, int i) { (void)s; (void)i; }
int partes_resultado(PartesLista *l) { (void)l; return PARTES_VAZIO; }
int partes_sessao_indice(void) { return -1; }
const PartesLista *partes_sessao_lista(void) { return NULL; }

int player_aberto(void) { return 1; }
void player_episodio_atual(int *t, int *e) { if (t) *t = 2; if (e) *e = 4; }
const char *player_id_canal(void) { return ""; }
int player_indice(void) { return -1; }
unsigned player_recarregar_contexto(void) { return 0; }
int player_recarregar_fonte(unsigned c) { (void)c; return 0; }
void player_toast(const char *t, unsigned ms) { (void)t; (void)ms; }
void player_toast_ex(const char *t, unsigned ms, const char *ic, int tom) { (void)ic; (void)tom; player_toast(t, ms); }

int plrilha_direita(void) { return 1; }
static PlrIlhaPedido pedido;
void plrilha_pedir(const PlrIlhaPedido *p) {
  if (p && p->corpo) {
    pedido = *p;
    p->corpo((GfxRect){1112.0f, 95.0f, p->w, p->h}, 1.0f, p->u);
  }
}
int plrilha_rect(GfxRect *r) { (void)r; return 0; }

void plrui_anel(float cx, float cy, float d, int c, Uint32 ag, float a) { (void)cx; (void)cy; (void)d; (void)c; (void)ag; (void)a; }
void plrui_decimal(char *s) { (void)s; }
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  (void)x; (void)y; (void)r; (void)g; (void)b; (void)a;
  recordTextDraw(s, r, g, b, 255);
  return 100.0f;
}
void plrui_linha_foco(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; }
void plrui_material_s(GfxRect r, float raioPx, int m, float a, int ss) { (void)r; (void)raioPx; (void)m; (void)a; (void)ss; }
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed, float x, float y, float a) {
  (void)rotulos; (void)contagem; (void)n; (void)sel; (void)ed; (void)x; (void)y; (void)a;
  return 200.0f;
}

#undef ponteiro_alvo
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int p0, int p1) {
  (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)p0; (void)p1;
}
int ponteiro_ativo(void) { return 0; }
void ponteiro_camada(void) {}
void ilha_corpo(float w, float h, IlhaCorpo corpo, void *u) { (void)w; (void)h; (void)corpo; (void)u; }
GfxRect ilha_corpo_rect(void) { GfxRect r = {0}; return r; }
void ilha_corpo_sem_sombra(void) {}
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn f, PonteiroFn a, int p0, int p1) {
  (void)x; (void)y; (void)w; (void)h; (void)y0; (void)y1; (void)f; (void)a; (void)p0; (void)p1;
}

int selospacote_ativo(void) { return -1; }
int selospacote_casar(const char *const *p, int n, unsigned short *o, int m) { (void)p; (void)n; (void)o; (void)m; return 0; }
void selospacote_colorido(int c) { (void)c; }
int selospacote_embutidos_ok(void) { return 0; }
const SeloFiltro *selospacote_filtro(unsigned short id) { (void)id; return NULL; }
unsigned selospacote_versao(void) { return 1; }

float tex_aspecto(const char *c) { (void)c; return 16.0f / 9.0f; }
int tex_falhou(const char *c) { (void)c; return 0; }
int tex_marca_escura(const char *c) { (void)c; return 0; }
GLuint tex_obter_larg(const char *c, float w) { (void)c; (void)w; return 0; }
GLuint tex_obter_larg_qualquer(const char *c, float w) { (void)c; (void)w; return 0; }

float txt_addon_altura(TxtEstilo st, const char *s, float w, int ml) { (void)st; (void)s; (void)w; (void)ml; return 24.0f; }
float txt_addon_bloco(TxtEstilo st, const char *s, float x, float y, float w, int g, float a, int *l, float ct, float cb) {
  (void)st; (void)s; (void)x; (void)y; (void)w; (void)g; (void)a; (void)l; (void)ct; (void)cb; return 24.0f;
}
int plrilha_fim_atual(char *o, size_t n) { if (o && n) o[0] = 0; return 0; }
float modal21_botao_largura(const char *s, const char *ic) { (void)ic; return s ? (float)strlen(s) * 8.0f + 48.0f : 56.0f; }
float modal21_botao(GfxRect r, const char *s, const char *ic, int f, int e, float a) {
  (void)ic; (void)a;
  if (f && e == MODAL21_BTN_FOCO_BRANCO) snprintf(botaoCentral, sizeof botaoCentral, "%s", s);
  return r.w;
}
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float l, float a, int n) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; (void)n; return l;
}
float txt_bloco_centro_bruto(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float l, float a, int n) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; (void)n; return l;
}
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float l, float a, int n) {
  (void)e; (void)x; (void)y; (void)w; (void)a; (void)n;
  recordTextDraw(s, r, g, b, 255);
  return s && s[0] ? l : 0.0f;
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float cr, float cg, float cb, float a) { (void)l; (void)x; (void)y; (void)cr; (void)cg; (void)cb; (void)a; }
void txt_estilo_medidas(TxtEstilo e, int *c, int *p) { (void)e; if (c) *c = 20; if (p) *p = 500; }
TxtFamilia txt_fonte_interface(void) { return TXT_FAMILIA_INTER; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 8 : 0; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e;
  recordTextDraw(s, r, g, b, a);
  TxtLinha l = {0};
  l.w = s ? (int)strlen(s) * 8 : 0;
  l.h = 24;
  return l;
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  TxtLinha l = txt_linha(e, s, r, g, b, a);
  if (l.w > maxW) l.w = (int)maxW;
  return l;
}
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  return txt_linha(e, s, r, g, b, a);
}
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float maxW) {
  return txt_linha_corta(e, s, r, g, b, a, maxW);
}
TxtEstilo txt_papel_vod(int corpo, int peso) { (void)corpo; (void)peso; return TXT_BODY; }
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float a, float tr) {
  (void)e; (void)x; (void)y; (void)a; (void)tr;
  recordTextDraw(s, r, g, b, 255);
  return s ? (float)strlen(s) * 8.0f : 0.0f;
}

void video_forcar_sdr(void) {}
int video_pode_forcar_sdr(void) { return 0; }
const char *video_url_atual(void) { return ""; }
void vtregenvio_resultado(int r, int t) { (void)r; (void)t; }
void vtui_estado_ponto(int estado, float x, float y, float a) { (void)estado; (void)x; (void)y; (void)a; }

// ---- Tests -------------------------------------------------------------------
static void seedTestStreams(int withServer) {
  Stream s[2];
  memset(s, 0, sizeof s);
  snprintf(s[0].rotulo, sizeof s[0].rotulo, "Ruptura · S2:E4");
  snprintf(s[0].arquivo, sizeof s[0].arquivo, "Severance.S02E04.1080p.Remux.mkv");
  snprintf(s[0].provedor, sizeof s[0].provedor, "Torrentio");
  snprintf(s[0].addonChave, sizeof s[0].addonChave, "torrentio");
  snprintf(s[0].url, sizeof s[0].url, "http://fixture.invalid/remux.mkv");
  s[0].altura = 1080; s[0].tamanhoMB = 1843; s[0].conferencia = FA_OK;
  s[0].badges = badges_detectar("remux dts dd 5.1");
  snprintf(s[0].audioIdiomas, sizeof s[0].audioIdiomas, "pt,en");
  if (withServer) snprintf(s[0].bingeGroup, sizeof s[0].bingeGroup, "plex|srv");

  snprintf(s[1].rotulo, sizeof s[1].rotulo, "Ruptura · S2:E4");
  snprintf(s[1].arquivo, sizeof s[1].arquivo, "Severance.S02E04.1080p.WEB-DL.mkv");
  snprintf(s[1].provedor, sizeof s[1].provedor, "Comet");
  snprintf(s[1].addonChave, sizeof s[1].addonChave, "comet");
  snprintf(s[1].url, sizeof s[1].url, "http://fixture.invalid/web.mkv");
  s[1].altura = 1080; s[1].tamanhoMB = 1200; s[1].conferencia = FA_OK;
  stream_definir_alvo("tt11280740:2:4");
  stream_definir_lista(s, 2);
}

static void test_f07_modo_sala_isolation_and_server_note(void) {
  seedTestStreams(1);
  stream_folha_sala_h = stubSalaH;
  stream_folha_sala_desenhar = stubSalaDraw;
  stream_folha_abrir();
  stream_folha_atualizar(0.016f, 1000);
  assert(modoSalaF10() == 1 && folhaSala > 0.0f);
  // Na sala o player pode carregar por baixo da folha de fontes.
  assert(!folhaNaSala());
  salaCobreTela = 1;
  assert(folhaNaSala() && !modoFolhaVod());
  salaCobreTela = 0;
  assert(!folhaNaSala());

  anim = 1.0f; folhaEntrada = 1.0f;
  resetDrawLogs();
  stream_folha_desenhar(1000);
  assert(stubSalaDraws == 1);
  assert(!hasTextSub("A cópia do seu servidor"));

  // Clearing hook immediately disables modoSalaF10() even before folhaGeometria() re-runs
  stream_folha_sala_h = NULL;
  stream_folha_sala_desenhar = NULL;
  assert(modoSalaF10() == 0);

  // Closing sheet resets sticky folhaSala once faded out
  aberta = 0; anim = 0.001f;
  stream_folha_atualizar(0.016f, 1016);
  assert(folhaSala == 0.0f);

  // Outside F10, temServidor() footer note renders normally
  stream_folha_abrir();
  anim = 1.0f; folhaEntrada = 1.0f;
  resetDrawLogs();
  stream_folha_desenhar(1032);
  assert(hasTextSub("A cópia do seu servidor"));
  puts("PASS: test_f07_modo_sala_isolation_and_server_note");
}

static void test_f06_f09_contrast_and_solid_focus(void) {
  stream_folha_sala_h = stubSalaH;
  stream_folha_sala_desenhar = stubSalaDraw;
  seedTestStreams(0);
  for (int m = 0; m < 2; m++) {
    fakeVidro = (m == 0);
    stream_folha_abrir();
    anim = 1.0f; abreFoco = 1.0f; folhaEntrada = 1.0f;
    resetDrawLogs();
    stream_folha_desenhar(2000 + (Uint32)m * 16u);

    int foundFocusFill = 0;
    for (int i = 0; i < nRectDraws; i++) {
      if (rectDraws[i].r.w > 600.0f && rectDraws[i].r.h > 80.0f &&
          fabsf(rectDraws[i].cr - 242.0f / 255.0f) < 0.01f &&
          fabsf(rectDraws[i].cg - 247.0f / 255.0f) < 0.01f &&
          fabsf(rectDraws[i].cb - 252.0f / 255.0f) < 0.01f &&
          rectDraws[i].ca >= 0.95f) {
        foundFocusFill = 1;
        break;
      }
    }
    /* P1-03: foco do card L-13 em #F2F7FC (NV_C_FOCUS_ROW_BG) + texto escuro #101C28/#405267 */
    assert(foundFocusFill == 1);
    assert(hasTextSubRGB("Severance.S02E04.1080p.Remux.mkv", 64, 82, 103));
    assert(hasTextSubRGB("GB", 64, 82, 103));
    assert(hasTextSubRGB("Torrentio", 64, 82, 103));
    assert(hasTextSubRGB("Áudio:", 64, 82, 103));
    assert(hasTextSubRGB("Melhor para esta TV", 64, 82, 103));
    assert(txtBadAlpha == 0);
  }
  stream_folha_sala_h = NULL;
  stream_folha_sala_desenhar = NULL;
  puts("PASS: test_f06_f09_contrast_and_solid_focus");
}

static void keyEv(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  stream_folha_evento(&e);
}

static void test_f13_dpad_fallback_order(void) {
  seedTestStreams(0);
  // In modoSalaF10, anim < 0.5 avoids navigationTarget population -> exercises fallback
  stream_folha_sala_h = stubSalaH;
  stream_folha_abrir();
  navigationCount = 0; anim = 0.2f;
  grupo = 1; foco = 0;
  keyEv(SDLK_UP);
  assert(grupo == -1);
  keyEv(SDLK_UP);
  assert(grupo == 0);
  keyEv(SDLK_DOWN);
  assert(grupo == -1);
  keyEv(SDLK_DOWN);
  assert(grupo == 1 && foco == 0);

  classica = 0;
  stream_folha_sala_h = NULL;
  stream_folha_abrir();
  folhaGeometria();
  assert(!modoSalaF10() && modoPlayerF11() && folhaIlha());
  assert(FOLHA_W == 760 && FOLHA_TOPO == 245 && folhaBase == NV_TELA_H - 137);
  navigationCount = 0; anim = .2f; grupo = 1; foco = 0;
  keyEv(SDLK_UP);
  assert(grupo == -1);
  keyEv(SDLK_UP);
  assert(grupo == 0);
  stream_folha_nome("Severance");
  char nome[96], ep[64];
  tituloConteudo(&lista[0], nome, sizeof nome, ep, sizeof ep);
  assert(!strcmp(ep, "T2:E4") && strstr(lista[0].arquivo, "S02E04"));

  // In the classic sheet, legacy -1 <-> 0 <-> 1 order holds
  // Classic keeps the legacy -1 <-> 0 <-> 1 order.
  classica = 1;
  stream_folha_abrir();
  navigationCount = 0; anim = 0.2f;
  grupo = -1; foco = 0;
  keyEv(SDLK_DOWN);
  assert(grupo == 0);
  keyEv(SDLK_DOWN);
  assert(grupo == 1 && foco == 0);
  keyEv(SDLK_UP);
  assert(grupo == 0);
  keyEv(SDLK_UP);
  assert(grupo == -1);
  classica = 0;
  puts("PASS: test_f13_dpad_fallback_order");
}

static void desenharF11(float h) {
  resetDrawLogs();
  anim = folhaEntrada = 1.0f;
  pedido = (PlrIlhaPedido){0};
  stream_folha_desenhar(2000);
  assert(pedido.w == 760 && pedido.h + 64 == h);
  assert(pedido.insetEsq == 32 && pedido.semFim && pedido.semDivisor);
  // O corpo F11 já desenha o título. A ilha não deve desenhá-lo de novo.
  assert(!pedido.direita && hasTextSub("Fontes"));
}

static void test_f11_fontes_player(void) {
  seedTestStreams(0);
  stream_folha_abrir();
  assert(modoFontesF11() && modoVodCompacto());
  grupo = 1; foco = 0; navigationCount = 0;
  keyEv(SDLK_UP); assert(grupo == -1);
  keyEv(SDLK_UP); assert(grupo == 0);
  keyEv(SDLK_DOWN); assert(grupo == -1);
  keyEv(SDLK_DOWN); assert(grupo == 1);
  desenharF11(1001);
  assert(FOLHA_TOPO == 245 && areaLista() == 698);
  assert(hasTextSub("Fontes") && hasTextSub("Todos"));
  assert(linhaH[0] == VOD_LINHA_H || linhaH[0] == VOD_LINHA_H + VOD_MARCA_H);
  grupo = -1; foco = nBotoes() - 1;
  assert(botaoDe(foco) == BT_RECARREGAR);
  desenharF11(1001);
  int achou = 0;
  for (int i = 0; i < navigationCount; i++) {
    if (navigation[i].group != -1 || navigation[i].id != foco) continue;
    GfxRect r = navigation[i].rect;
    assert(r.w > 56 && r.x + r.w == 1840);
    achou++;
  }
  assert(achou == 1);
  recarregarFonteContexto = 1;
  grupo = -1; foco = nBotoes() - 1;
  desenharF11(1001);
  assert(hasTextSub("Recarregar"));
  recarregarFonteContexto = 0;
  grupo = 1; foco = 0;
  keyEv(SDLK_i);
  assert(detAberto);
  detAnim = 1;
  desenharF11(646);
  assert(hasTextSub("Detalhes da fonte") && !hasTextSub("Todos"));
  assert(navigationCount == 0);
  keyEv(SDLK_ESCAPE);
  assert(!detAberto && aberta);
  desenharF11(1001);
  assert(!hasTextSub("Detalhes da fonte") && hasTextSub("Todos"));

  ParteArq arquivos[9] = {0};
  ptL = (PartesLista){0};
  ptL.arq = arquivos; ptL.estado = PARTES_PRONTO; ptL.n = 9; ptL.exato = 1;
  ptAberto = 1; ptAnim = 1; ptFoco = 0; ptAba = 0;
  ptMontar();
  assert(ptNLinhas == 9 && ptLinhas[0].h == 62 && ptJanela() == 372);
  desenharF11(624);
  assert(hasTextSub("Arquivos desta fonte") && !hasTextSub("Todos"));
  assert(navigationCount == 0);
  keyEv(SDLK_ESCAPE);
  assert(!ptAberto && aberta);
  ptL = (PartesLista){0};

  nOnde = 3;
  ponteiroFolhaFiltro(-1, 0);
  desenharF11(565);
  assert(nOrdem == 3 && areaLista() >= 226 && areaLista() < alturaTotal);
  assert(hasTextSub("Disponibilidade:"));
  for (int i = 0; i < navigationCount; i++) if (navigation[i].group == 1) {
    GfxRect r = navigation[i].rect;
    assert(r.y >= FOLHA_TOPO && r.y + r.h <= folhaBase);
  }
  ponteiroFolhaFiltro(0, 0);
  nOnde = 0;
  desenharF11(1001);
  assert(hasTextSub("Todos"));
  puts("PASS: test_f11_fontes_player");
}

static void test_f11_acao_vazia(void) {
  stream_definir_lista(NULL, 0);
  motivoTeste = "Limite atingido";
  dicaTeste = "Tente novamente mais tarde";
  stream_folha_abrir();
  assert(vazioF11() == FV_SEM && grupo == 1);
  diagnosticosTeste = 0;
  estadoTeste = ADD_BUSCANDO;
  desenharF11(FONTES_F11_VAZIO_H);
  assert(!botaoCentral[0] && !diagnosticosTeste);
  keyEv(SDLK_RETURN);
  assert(stream_folha_aberta() && !stream_folha_recarregar());
  estadoTeste = ADD_PRONTO;
  desenharF11(FONTES_F11_VAZIO_H);
  assert(!strcmp(botaoCentral, "Voltar") && diagnosticosTeste == 1);
  keyEv(SDLK_RETURN);
  assert(!stream_folha_aberta() && !stream_folha_recarregar());

  // Cabeçalho e atalho continuam sendo pedidos explícitos do usuário.
  stream_folha_abrir();
  keyEv(SDLK_UP);
  assert(grupo == -1);
  foco = nBotoes() - 1;
  assert(botaoDe(foco) == BT_RECARREGAR);
  keyEv(SDLK_RETURN);
  assert(stream_folha_aberta() && stream_folha_recarregar() && !stream_folha_recarregar());
  keyEv(SDLK_r);
  assert(stream_folha_aberta() && stream_folha_recarregar() && !stream_folha_recarregar());
  keyEv(SDLK_DOWN);
  assert(grupo == 1);

  // Descartes locais têm precedência mesmo com um diagnóstico do provedor.
  descartadosSemDebrid = 1;
  for (int motor = 0; motor <= 1; motor++) {
    atomic_store(&motorP2pParaDica, motor);
    assert(stream_torrents_para_p2p() == motor);
    diagnosticosTeste = 0;
    desenharF11(FONTES_F11_VAZIO_H);
    assert(!strcmp(botaoCentral, "Recarregar") && !diagnosticosTeste);
    keyEv(SDLK_RETURN);
    assert(stream_folha_aberta() && stream_folha_recarregar() && !diagnosticosTeste);
  }
  descartadosSemDebrid = 0;
  atomic_store(&motorP2pParaDica, 0);

  // O OK consulta o resultado atual, inclusive se a causa mudar entre quadros.
  motivoTeste = "Exemplo não respondeu";
  dicaTeste = NULL;
  desenharF11(FONTES_F11_VAZIO_H);
  assert(!strcmp(botaoCentral, "Recarregar"));
  keyEv(SDLK_RETURN);
  assert(stream_folha_aberta() && stream_folha_recarregar() && !stream_folha_recarregar());
  motivoTeste = "O provedor recusou (HTTP 403)";
  dicaTeste = "Confira a conta ou a chave em Ajustes › Fontes e addons.";
  keyEv(SDLK_KP_ENTER);
  assert(!stream_folha_aberta() && !stream_folha_recarregar());
  // O aviso antigo não troca a ação de uma lista apenas filtrada.
  seedTestStreams(0);
  stream_folha_abrir();
  soMp4 = 1;
  scanInvalidar();
  diagnosticosTeste = 0;
  assert(vazioF11() == FV_FILTRO);
  desenharF11(FONTES_F11_VAZIO_H);
  assert(!strcmp(botaoCentral, "Mostrar todas") && !diagnosticosTeste);
  keyEv(SDLK_RETURN);
  assert(stream_folha_aberta() && !stream_folha_recarregar() && !soMp4 && nFiltrados() == 2);
  motivoTeste = dicaTeste = NULL;
  puts("PASS: test_f11_acao_vazia");
}

static void desenharRecarga(float altura) {
  if (!classica) { desenharF11(altura); return; }
  resetDrawLogs();
  anim = folhaEntrada = 1.0f;
  stream_folha_desenhar(2000);
}

static void test_contexto_apos_recarga(int modoClassico) {
  classica = modoClassico;
  const char *episodio = "T2:E4 · O encontro";
  stream_definir_lista(NULL, 0);
  stream_folha_contexto(episodio);
  stream_folha_abrir();
  motivoTeste = "O provedor recusou (HTTP 403)";
  dicaTeste = "Confira a conta ou a chave em Ajustes › Fontes e addons.";
  desenharRecarga(FONTES_F11_VAZIO_H);
  assert(hasTextSub(episodio) && hasTextSub("Confira a conta"));

  // A recarga explícita substitui a orientação, sem reabrir a folha.
  keyEv(SDLK_r);
  assert(stream_folha_recarregar() && stream_folha_aberta());
  estadoTeste = ADD_BUSCANDO;
  desenharRecarga(FONTES_F11_VAZIO_H);
  assert(hasTextSub(episodio) && !hasTextSub("Confira a conta"));
  estadoTeste = ADD_PRONTO;
  motivoTeste = "Limite atingido";
  dicaTeste = "Tente novamente mais tarde";
  desenharRecarga(FONTES_F11_VAZIO_H);
  assert(hasTextSub(episodio) && hasTextSub(dicaTeste) && !hasTextSub("Confira a conta"));

  keyEv(SDLK_r);
  assert(stream_folha_recarregar() && stream_folha_aberta());
  motivoTeste = "Erro HTTP 503";
  desenharRecarga(FONTES_F11_VAZIO_H);
  assert(hasTextSub("Erro HTTP 503") && hasTextSub(dicaTeste));
  keyEv(SDLK_r);
  assert(stream_folha_recarregar() && stream_folha_aberta());
  seedTestStreams(0);
  desenharRecarga(1001);
  assert(nFiltrados() == 2 && hasTextSub(episodio) && !botaoCentral[0]);
  assert(!hasTextSub(dicaTeste) && !hasTextSub("Erro HTTP") && !hasTextSub("Confira a conta"));
  motivoTeste = dicaTeste = NULL;
  classica = 0;
  puts(modoClassico ? "PASS: test_contexto_apos_recarga_classica" : "PASS: test_contexto_apos_recarga_f11");
}

static void test_aba_inconclusiva(void) {
  seedTestStreams(0);
  abaInconclusivaTeste = 1;
  revisaoParcialTeste++;
  estadoTeste = ADD_BUSCANDO;
  stream_folha_abrir();
  int aba = 1;
  while (aba < nProvedores && provEstado[aba] != ADDON_ABA_INCONCLUSIVA) aba++;
  assert(aba < nProvedores);
  ponteiroFolhaFiltro(aba, 0);
  desenharF11(FONTES_F11_VAZIO_H);
  assert(vazioF11() == FV_BUSCANDO && !botaoCentral[0]);
  keyEv(SDLK_RETURN);
  assert(stream_folha_aberta() && !stream_folha_recarregar());

  // A busca terminou sem publicar outra lista. A mesma revisão mantém
  // a aba parcial até a próxima atualização da folha.
  estadoTeste = ADD_PRONTO;
  abaInconclusivaTeste = 0;
  desenharF11(FONTES_F11_VAZIO_H);
  assert(n == 2 && filtro == aba && vazioF11() == FV_SEM);
  const char *frase = fraseVazioAba(aba);
  assert(frase && strstr(frase, "Exemplo") && strstr(frase, "Não foi possível verificar"));
  assert(!strcasestr(frase, "não respondeu") && !strcasestr(frase, "recarregar"));
  assert(!strcmp(contagemProvedorAba(aba), "0"));
  assert(!strcmp(botaoCentral, "Voltar"));
  keyEv(SDLK_RETURN);
  assert(!stream_folha_aberta() && !stream_folha_recarregar());

  provEstado[aba] = ADDON_ABA_FALHOU;
  assert(strstr(fraseVazioAba(aba), "não respondeu"));
  revisaoParcialTeste++;
  folhaDados();
  assert(filtro == 0 && nFiltrados() == 2);
  puts("PASS: test_aba_inconclusiva");
}

static void test_fontes_osd_novo(void) {
  seedTestStreams(0);
  osdNovoTeste = 1;
  classica = 0;
  stream_folha_sala_h = NULL;
  stream_folha_abrir();
  assert(fonTv() && !modoFontesF11());
  anim = folhaEntrada = 1.0f;
  pedido = (PlrIlhaPedido){0};
  stream_folha_desenhar(2000);
  assert(pedido.cabFontes && pedido.direita && strstr(pedido.direita, "Fontes"));
  osdNovoTeste = 0;
  puts("PASS: test_fontes_osd_novo");
}

// Mesmo Stream publicado pelo worker de addons_alvo_publicado, sem reconstruir
// a fonte na folha. Os dois executáveis isolam os dublês de rede e de desenho.
static void selecionarPublicada(const char *caminho) {
  Stream fonte;
  FILE *f = fopen(caminho, "rb");
  assert(f && fread(&fonte, sizeof fonte, 1, f) == 1);
  assert(fgetc(f) == EOF && !ferror(f));
  fclose(f);
  stream_definir_alvo("tt6100432");
  stream_definir_lista(&fonte, 1);
  stream_folha_abrir();
  stream_folha_atualizar(0.016f, 1000);
  assert(stream_folha_aberta() && nFiltrados() == 1);
  keyEv(SDLK_RETURN);
  SDL_Event soltar = {0};
  soltar.type = SDL_KEYUP;
  soltar.key.keysym.sym = SDLK_RETURN;
  stream_folha_evento(&soltar);
  int indice = -1;
  assert(stream_folha_escolheu(&indice) && indice == 0);
  assert(!stream_folha_escolheu(NULL) && !stream_folha_aberta());
  const Stream *s = stream_item(indice);
  assert(s && !strcmp(s->url, "https://host1.test/filme.mkv"));
  assert(!strcmp(s->provedor, "Add-on 1") && s->altura == 1080);
  assert(!strcmp(s->addonChave, fonte.addonChave));
  printf("PASS: HTTP 403 + OK na folha -> %s, %dp, %s\n", s->provedor, s->altura, s->url);
  stream_definir_lista(NULL, 0);
}

int main(int argc, char **argv) {
  if (argc == 2) {
    selecionarPublicada(argv[1]);
    return 0;
  }
  test_f10_orientacao_vazia();
  test_f07_modo_sala_isolation_and_server_note();
  test_f06_f09_contrast_and_solid_focus();
  test_f13_dpad_fallback_order();
  test_f11_fontes_player();
  test_f11_acao_vazia();
  test_contexto_apos_recarga(0);
  test_contexto_apos_recarga(1);
  test_aba_inconclusiva();
  test_fontes_osd_novo();
  puts("ALL PASS: f10_lote1_streams_core");
  return 0;
}
