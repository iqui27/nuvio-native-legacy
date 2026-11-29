// Headless unit test for Pilar D 18-screen guided setup bugs in src/srvsetup.c.
#include "srvsetup.h"
#include "srvprefs.h"
#include "servidores.h"
#include "escala.h"
#define NV_TXT_TELA
#include "tela21.h"
#include "gfx.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int forgotCalls[3];
static int connectedState[3];
static int stateCode[3];
static char stateDetail[3][160];
static char userNames[3][64];
static char serverNames[3][96];
static int settingsServersEnabled = -1;
static int adjustCallCount = 0;

static char capturedStrings[64][256];
static int nCaptured;
static void recordStr(const char *s) {
  if (s && s[0] && nCaptured < 64)
    snprintf(capturedStrings[nCaptured++], sizeof capturedStrings[0], "%s", s);
}
static int hasCaptured(const char *needle) {
  for (int i = 0; i < nCaptured; i++)
    if (strstr(capturedStrings[i], needle)) return 1;
  return 0;
}
static int hasCapturedExact(const char *exact) {
  for (int i = 0; i < nCaptured; i++)
    if (!strcmp(capturedStrings[i], exact)) return 1;
  return 0;
}

static void fakePxForgot(void) { forgotCalls[0]++; connectedState[0] = 0; }
static void fakeJfForgot(void) { forgotCalls[1]++; connectedState[1] = 0; }
static void fakeEmForgot(void) { forgotCalls[2]++; connectedState[2] = 0; }
static int fakePxConn(void) { return connectedState[0]; }
static int fakeJfConn(void) { return connectedState[1]; }
static int fakeEmConn(void) { return connectedState[2]; }
static const char *fakePxNome(void) { return serverNames[0]; }
static const char *fakeJfCurto(void) { return serverNames[1]; }
static const char *fakeEmCurto(void) { return serverNames[2]; }
static const char *fakePxUser(void) { return userNames[0]; }
static const char *fakeJfUser(void) { return userNames[1]; }
static const char *fakeEmUser(void) { return userNames[2]; }
static void fakeAjustesDefServidores(int on) { adjustCallCount++; settingsServersEnabled = on; }

static TxtLinha fakeTxtLinha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)r; (void)g; (void)b; (void)a;
  recordStr(s);
  return (TxtLinha){0};
}
static TxtLinha fakeTxtLinhaCorta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  (void)e; (void)r; (void)g; (void)b; (void)a; (void)w;
  recordStr(s);
  return (TxtLinha){0};
}
static float fakeTxtBloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float h, int l, int sp) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)h; (void)l; (void)sp;
  recordStr(s);
  return 0;
}
static void fakeTxtTracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float al, float sp) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)al; (void)sp;
  recordStr(s);
}

static PxEstado fakePxEstado(char *d, size_t n);
static JfEstado fakeJfEstado(char *d, size_t n);
static JfEstado fakeEmEstado(char *d, size_t n);
static int fakePxEntrar(void) { return 1; }
static void fakePxCancelar(void) {}
static int fakeJfQcEntrar(void) { return 1; }
static void fakeJfCancelar(void) {}
static void fakeEmCancelar(void) {}
static int fakePxSetupManual(PxConta *c, const char *u, RedeJob *j) { (void)c; (void)u; (void)j; return 0; }
static int fakePxLibs(const PxConta *c, RedeJob *j, PxBiblioteca *o, int max);
static int fakeJfLibs(const JfConta *c, RedeJob *j, JfBiblioteca *o, int max);

#define plex_esquecer fakePxForgot
#define jellyfin_esquecer fakeJfForgot
#define emby_esquecer fakeEmForgot
#define plex_conectado fakePxConn
#define jellyfin_conectado fakeJfConn
#define emby_conectado fakeEmConn
#define plex_servidor_nome fakePxNome
#define jellyfin_servidor_curto fakeJfCurto
#define emby_servidor_curto fakeEmCurto
#define plex_usuario fakePxUser
#define jellyfin_usuario fakeJfUser
#define emby_usuario fakeEmUser
#define ajustes_definir_servidores fakeAjustesDefServidores
#define plex_estado fakePxEstado
#define jellyfin_estado fakeJfEstado
#define emby_estado fakeEmEstado
#define plex_entrar fakePxEntrar
#define plex_cancelar_entrada fakePxCancelar
#define jellyfin_entrar_quick_connect fakeJfQcEntrar
#define jellyfin_cancelar_entrada fakeJfCancelar
#define emby_cancelar_entrada fakeEmCancelar
#define plex_proximo_servidor fakePxNext
#define px_setup_manual fakePxSetupManual
#define px_bibliotecas fakePxLibs
#define jf_bibliotecas fakeJfLibs
#define txt_linha fakeTxtLinha
#define txt_linha_corta fakeTxtLinhaCorta
#define txt_bloco fakeTxtBloco
#define txt_tracking fakeTxtTracking

#include "../src/srvsetup.c"

#undef plex_estado
#undef jellyfin_estado
#undef emby_estado
#undef plex_entrar
#undef plex_cancelar_entrada
#undef jellyfin_entrar_quick_connect
#undef jellyfin_cancelar_entrada
#undef emby_cancelar_entrada
#undef plex_proximo_servidor
#undef px_setup_manual
#undef px_bibliotecas
#undef jf_bibliotecas
#undef txt_linha
#undef txt_linha_corta
#undef txt_bloco
#undef txt_tracking
#undef plex_esquecer
#undef jellyfin_esquecer
#undef emby_esquecer
#undef plex_conectado
#undef jellyfin_conectado
#undef emby_conectado
#undef plex_servidor_nome
#undef jellyfin_servidor_curto
#undef emby_servidor_curto
#undef plex_usuario
#undef jellyfin_usuario
#undef emby_usuario
#undef ajustes_definir_servidores

static PxEstado fakePxEstado(char *d, size_t n) {
  if (d && n) snprintf(d, n, "%s", stateDetail[0]);
  return (PxEstado)stateCode[0];
}
static JfEstado fakeJfEstado(char *d, size_t n) {
  if (d && n) snprintf(d, n, "%s", stateDetail[1]);
  return (JfEstado)stateCode[1];
}
static JfEstado fakeEmEstado(char *d, size_t n) {
  if (d && n) snprintf(d, n, "%s", stateDetail[2]);
  return (JfEstado)stateCode[2];
}
static int fakePxLibs(const PxConta *c, RedeJob *j, PxBiblioteca *o, int max) {
  (void)c; (void)j;
  if (max <= 0) return 0;
  strcpy(o[0].id, "1"); strcpy(o[0].nome, "Filmes"); strcpy(o[0].tipo, "movie");
  return 1;
}
static int fakeJfLibs(const JfConta *c, RedeJob *j, JfBiblioteca *o, int max) {
  (void)c; (void)j;
  if (max <= 0) return 0;
  strcpy(o[0].id, "11"); strcpy(o[0].nome, "Filmes"); strcpy(o[0].tipo, "movie");
  return 1;
}

const char *i18n(const char *s) { return s ? s : ""; }
Uint32 SDL_GetTicks(void) { return 1000; }
int perfis_ativo(void) { return 1; }
int ajustes_animacoes_reduzidas(void) { return 1; }
int ajustes_animacoes_reduzidas_usuario(void) { return 1; }
int ajustes_vidro(void) { return 0; }
int ajustes_tinta_foco(void) { return 255; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
void ajustes_area_conteudo(float pe, float pd, float *x, float *w) { (void)pe; (void)pd; *x = 0; *w = 1920; }
int gfx_vidro_sem_aro = 0;
int gfx_desenhar_linha(void) { return 0; }
void gfx_cor(GfxRect r, float rad, float a, float b, float c, float d) { (void)r; (void)rad; (void)a; (void)b; (void)c; (void)d; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float parx, float pary, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)foco; (void)parx; (void)pary; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_sombra_sob(GfxRect r, float a, float b, float c, float d, float e, float f, float g, GfxRect s, float h, float i) {
  (void)r; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)s; (void)h; (void)i;
}
void gfx_luz_canto(GfxRect r, float rad, float x, float y, float rad2, float c1, float c2, float c3, float c4) {
  (void)r; (void)rad; (void)x; (void)y; (void)rad2; (void)c1; (void)c2; (void)c3; (void)c4;
}
void gfx_vidro_cobrir(void) {}
void gfx_transformar(float x, float y, float z, float dx, float dy) { (void)x; (void)y; (void)z; (void)dx; (void)dy; }
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
void gfx_recorte_fim(void) {}
float gfx_escala(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_tela_txt(void) { return 1.0f; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
void gfx_escala_sair(float prev) { (void)prev; }
void gfx_icone(GfxRect r, const char *n, float a, float b, float c, float d) { (void)r; (void)n; (void)a; (void)b; (void)c; (void)d; }
int gfx_mini_alvo(GfxMini *m, int w, int h) { (void)m; (void)w; (void)h; return 0; }
int gfx_mini_ativo(void) { return 0; }
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raioPx, float a) { (void)m; (void)r; (void)raioPx; (void)a; }
void gfx_mini_liberar(GfxMini *m) { (void)m; }
GLuint tex_obter_larg(const char *c, float w) { (void)c; (void)w; return 0; }
float tex_aspecto(const char *c) { (void)c; return 1.0f; }
float gfx_opacidade_grupo = 1.0f;
void txt_desenhar(TxtLinha l, float x, float y) { (void)l; (void)x; (void)y; }
void txt_inicio(void) {}
void txt_fim(void) {}
void t21_marca_chip(float x, float y, float s, const char *id, const char *n, float f, float a, int k) {
  (void)x; (void)y; (void)s; (void)id; (void)n; (void)f; (void)a; (void)k;
}
void plrui_material(GfxRect r, float rad, int m, float a) { (void)r; (void)rad; (void)m; (void)a; }
void plrui_botao_repouso(GfxRect r, float a) { (void)r; (void)a; }
void plrui_pilula_foco(GfxRect r, float a) { (void)r; (void)a; }
int plrui_tinta(void) { return 255; }
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) { (void)s; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; return 100.0f; }
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed, float x, float y, float a) {
  (void)rotulos; (void)contagem; (void)n; (void)sel; (void)ed; (void)x; (void)y; (void)a; return 400.0f;
}
void plrui_trilho(GfxRect r, float v, float a, float b, float c, float d) { (void)r; (void)v; (void)a; (void)b; (void)c; (void)d; }
void plrui_linha_foco(GfxRect r, float rad, float f) { (void)r; (void)rad; (void)f; }
float plrui_botao(float x, float y, const char *l, const char *ic, float f, float a) { (void)x; (void)y; (void)ic; (void)f; (void)a; recordStr(l); return 140; }
float plrui_botao_largura(const char *l, const char *ic) { (void)l; (void)ic; return 140; }
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n, float x, float yc, int alinhaDir, float a) {
  (void)teclas; (void)rotulos; (void)n; (void)x; (void)yc; (void)alinhaDir; (void)a; return 100.0f;
}
void plrui_aviso_rodape(const char *s, float y, float a) { (void)s; (void)y; (void)a; }
typedef struct { int id; PonteiroFn focar, ativar; } PtRec;
static PtRec ptTargets[64];
static int nPtTargets;
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int id, int u) {
  (void)x; (void)y; (void)w; (void)h; (void)u;
  if (nPtTargets < 64) ptTargets[nPtTargets++] = (PtRec){ id, f, a };
}
static void sendKey(SDL_Keycode sym) {
  SDL_Event ev = {0};
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = sym;
  srvsetup_evento(&ev);
}
static void pointerHoverAndClick(int hoverId, int clickId) {
  nPtTargets = 0; srvsetup_desenhar(1000);
  for (int i = 0; i < nPtTargets; i++)
    if (ptTargets[i].id == hoverId && ptTargets[i].focar) ptTargets[i].focar(hoverId, 0);
  for (int i = 0; i < nPtTargets; i++)
    if (ptTargets[i].id == clickId && ptTargets[i].focar && ptTargets[i].ativar) {
      ptTargets[i].focar(clickId, 0);
      ptTargets[i].ativar(clickId, 0);
      return;
    }
  assert(0 && "pointer target missing");
}
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn f, PonteiroFn a, int id, int u) {
  (void)y0; (void)y1;
  ponteiro_alvo(x, y, w, h, f, a, id, u);
}
void teclado_abrir_tipo(const char *t, const char *d, const char *s, int tipo, int p) { (void)t; (void)d; (void)s; (void)tipo; (void)p; }
void teclado_abrir_com(const char *t, const char *d, int m, const char *a, const char *i) { (void)t; (void)d; (void)m; (void)a; (void)i; }
void teclado_tipo(int t) { (void)t; }
void teclado_contexto(const char *k) { (void)k; }
void teclado_apresentacao(int m) { (void)m; }
void teclado_atualizar(float dt, Uint32 now) { (void)dt; (void)now; }
int teclado_aberto(void) { return 0; }
int teclado_resultado(void) { return 0; }
const char *teclado_texto(void) { return ""; }
void teclado_esquecer(void) {}
int qr_gerar(Qr *q, const char *u) { (void)u; memset(q, 0, sizeof *q); return 1; }
int cat_indice_por_imdb(const char *id) { (void)id; return -1; }
int cat_acrescentar_lote(const CatItem *it, int n, int *saidaIdx) { (void)it; (void)n; (void)saidaIdx; return 0; }
unsigned cat_revisao_itens(void) { return 1; }
void desc_repetir_silencioso(void) {}
void fil_registrar(const char *k, const char *t, const char *o, const char *tp, int n) { (void)k; (void)t; (void)o; (void)tp; (void)n; }
void fil_gravar_registro(void) {}
int fil_n(void) { return 0; }
const char *fil_chave(int i) { (void)i; return ""; }
int fil_estilos(const char *k, int *tp, const char **r, int m) { (void)k; (void)tp; (void)r; (void)m; return 0; }
int fil_tipo(const char *k) { (void)k; return 0; }
int fil_definir_tipo(const char *k, int t) { (void)k; (void)t; return 0; }
int fil_adicionar(int i, int *st) { (void)i; (void)st; return 0; }
int fil_servidor_ordem(const char *k) { (void)k; return 0; }
int fil_servidor_ocultar_vistos(const char *k) { (void)k; return 0; }
int fil_definir_servidor(const char *k, int o, int h) { (void)k; (void)o; (void)h; return 1; }
void biblioteca_alternar_lista(int v) { (void)v; }
void biblioteca_servidor_filtrar(int p) { (void)p; }
RedeGrupo *rede_grupo_criar(void) { return NULL; }
RedeJob *rede_job_criar(RedeGrupo *g) { (void)g; return NULL; }
void rede_job_cancelar(RedeJob *j) { (void)j; }
void rede_job_soltar(RedeJob *j) { (void)j; }
RedeErro rede_job_estado(RedeJob *j) { (void)j; return REDE_OK; }
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; memset(r, 0, sizeof *r); return 0; }
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
int px_itens(const PxConta *c, RedeJob *j, const char *s, int i, int l, CatItem *o, int m, int *t) { (void)c;(void)j;(void)s;(void)i;(void)l;(void)o;(void)m; if(t)*t=0; return 0; }
int jf_itens(const JfConta *c, RedeJob *j, const char *id, int i, int l, CatItem *o, int m, int *t) { (void)c;(void)j;(void)id;(void)i;(void)l;(void)o;(void)m; if(t)*t=0; return 0; }
static int pxHasAcctToken;
unsigned px_setup_conta(PxConta *o, int *p) {
  memset(o, 0, sizeof *o);
  if (pxHasAcctToken) strcpy(o->tokenConta, "acct-tok");
  if (p) *p = 1;
  return 1;
}
unsigned jf_setup_conta(int e, JfConta *o, int *p) { (void)e; memset(o, 0, sizeof *o); if (p) *p = 1; return 1; }
int px_setup_aceitar(const PxConta *c, int p, unsigned g) { (void)c; (void)p; (void)g; return 1; }
int jf_setup_aceitar(int e, const JfConta *c, int p, unsigned g) { (void)e; (void)c; (void)p; (void)g; return 1; }
int px_pin_criar(const PxConta *c, RedeJob *j, char *id, size_t ni, char *cod, size_t nc, int *exp) { (void)c;(void)j;(void)id;(void)ni;(void)cod;(void)nc;(void)exp; return -1; }
int px_pin_conferir(const PxConta *c, RedeJob *j, const char *id, char *tok, size_t nt) { (void)c;(void)j;(void)id;(void)tok;(void)nt; return -1; }
int px_recursos(const PxConta *c, RedeJob *j, PxServidor *o, int m) { (void)c;(void)j;(void)o;(void)m; return 0; }
int px_escolher(PxConta *c, RedeJob *j, const PxServidor *s) { (void)c;(void)j;(void)s; return -1; }
int jf_playback_hls(int e) { (void)e; return 0; }
int jellyfin_definir_servidor(const char *u) { (void)u; return 1; }
int emby_definir_servidor(const char *u) { (void)u; return 1; }
int jellyfin_entrar_senha(const char *u, char *s) { (void)u; (void)s; return 1; }
int emby_entrar_senha(const char *u, char *s) { (void)u; (void)s; return 1; }
void jellyfin_recarregar_bibliotecas(void) {}
void emby_recarregar_bibliotecas(void) {}
void plex_recarregar_bibliotecas(void) {}
const char *jf_prefixo(const JfConta *c) { return c && c->tipo == JF_TIPO_EMBY ? "/emby" : ""; }
void jf_cabecalho_auth(const JfConta *c, char *dst, size_t tam) { (void)c; if (dst && tam) dst[0] = 0; }
int jf_publico(const char *base, RedeJob *job, JfConta *c) { (void)base; (void)job; (void)c; return -1; }
int jf_url_normalizar_tipo(int tipo, const char *e, char *dst, size_t tam) { (void)tipo; snprintf(dst, tam, "%s", e ? e : ""); return 1; }
long long servidores_cache_instante(int p, int pr, const char *s) { (void)p; (void)pr; (void)s; return 0; }
void servidores_cache_apagar(int p, int pr) { (void)p; (void)pr; }
int jellyfin_qc_url(char *dst, size_t tam) { if (dst && tam) dst[0] = 0; return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
void gfx_sem_recorte(void) {}
void gfx_sem_transformar(void) {}
const char *fil_estilo_rotulo(const char *k, int t) { (void)k; (void)t; return ""; }
JfBackend jellyfin_backend(void) { return JF_BACKEND_HOST; }
int jf_capacidades(JfBackend b, const char **c, const char **v, const char **a) {
  (void)b; if (c) *c = "mp4"; if (v) *v = "h264"; if (a) *a = "aac"; return 1;
}
unsigned servidores_fileiras_versao(void) { return 1; }
int servidores_fileiras_copiar(CatItem *it, int mi, CatFileira *f, int mf, int *ni) {
  (void)it; (void)mi; (void)mf;
  if (ni) *ni = 5;
  if (f && mf > 0) {
    memset(f, 0, sizeof *f);
    strcpy(f[0].chave, "jellyfin_11");
    strcpy(f[0].titulo, "Movies · Jellyfin");
    strcpy(f[0].tipo, "movie");
    f[0].n = 42;
  }
  return 1;
}
int servidores_bibliotecas(CatFileira *f, int mf) { (void)f; (void)mf; return 0; }
int servidores_pagina(const char *k, int i, int l, CatItem *o, int m, int *tot, int *raw) { (void)k; (void)i; (void)l; (void)o; (void)m; if (tot) *tot = 0; if (raw) *raw = 0; return 0; }
int servidores_cache_gravar(int p, int pr, const char *s, const CatItem *it, int n) { (void)p; (void)pr; (void)s; (void)it; (void)n; return 1; }
int servidores_cache_ler(int p, int pr, const char *s, CatItem *it, int m) { (void)p; (void)pr; (void)s; (void)it; (void)m; return 0; }

int main(void) {
  adjustCallCount = 0;
  srvsetup_abrir(-2);
  assert(opened == 1 && screen == MANAGE && adjustCallCount == 0);
  srvsetup_fechar();

  connectedState[1] = 0;
  srvsetup_abrir_servidor(1);
  assert(opened == 1 && provider == 1 && screen == DISCOVER);
  srvsetup_fechar();

  pxHasAcctToken = 0;
  srvsetup_abrir_servidor(0);
  assert(opened == 1 && provider == 0 && screen == CODE);
  srvsetup_fechar();
  pxHasAcctToken = 1;
  srvsetup_abrir_servidor(0);
  assert(opened == 1 && provider == 0 && screen == PLEX_SERVERS);
  srvsetup_fechar();
  pxHasAcctToken = 0;

  connectedState[0] = 1; strcpy(serverNames[0], "Home Plex"); strcpy(userNames[0], "alex");
  srvsetup_abrir(0);
  assert(opened == 1 && provider == 0 && screen == LIBRARIES);
  nCaptured = 0; srvsetup_desenhar(10000);
  assert(hasCaptured("alex") && !hasCaptured("Marina"));
  replaceScreen(READY);
  nCaptured = 0; srvsetup_desenhar(10000);
  assert(hasCaptured("Home Plex conectado"));
  srvsetup_fechar();

  // Scenario {1, 1, 0} (Plex + Jellyfin connected, Emby disconnected): D-pad DOWN/UP/RIGHT/RETURN and pointer
  connectedState[0] = 1; connectedState[1] = 1; connectedState[2] = 0;
  strcpy(serverNames[0], "PlexBox"); strcpy(serverNames[1], "JfBox"); serverNames[2][0] = 0;
  memset(forgotCalls, 0, sizeof forgotCalls);
  srvsetup_abrir(-2);
  assert(screen == MANAGE && selected == 0 && targets() == 7);
  srvsetup_desenhar(1000);
  sendKey(SDLK_DOWN);   // Jellyfin row (1)
  sendKey(SDLK_DOWN);   // Emby row (2, disconnected)
  sendKey(SDLK_UP);     // back to Jellyfin row (1)
  sendKey(SDLK_RIGHT);  // Jellyfin Remover button (5)
  assert(selected == 5);
  sendKey(SDLK_RETURN);
  assert(screen == REMOVE && provider == 1);
  srvsetup_desenhar(1000);
  sendKey(SDLK_RIGHT); sendKey(SDLK_RETURN);
  assert(forgotCalls[1] == 1 && forgotCalls[0] == 0 && forgotCalls[2] == 0);
  assert(screen == MANAGE && connectedState[1] == 0);
  // Pointer hover across row 2 then click Plex Remover (4) -> must remove Plex (0)
  pointerHoverAndClick(2, 4);
  assert(screen == REMOVE && provider == 0);
  srvsetup_desenhar(1000);
  sendKey(SDLK_RIGHT); sendKey(SDLK_RETURN);
  assert(forgotCalls[0] == 1 && connectedState[0] == 0);
  srvsetup_fechar();

  // Scenario {1, 1, 1} (all three connected): D-pad removes Plex (0), Jellyfin (1), and Emby (2) independently
  connectedState[0] = 1; connectedState[1] = 1; connectedState[2] = 1;
  strcpy(serverNames[0], "PlexBox"); strcpy(serverNames[1], "JfBox"); strcpy(serverNames[2], "EmBox");
  memset(forgotCalls, 0, sizeof forgotCalls);
  srvsetup_abrir(-2);
  srvsetup_desenhar(1000);
  sendKey(SDLK_DOWN); sendKey(SDLK_DOWN); sendKey(SDLK_RIGHT); // Emby (2) -> Remover (6)
  assert(selected == 6);
  sendKey(SDLK_RETURN);
  assert(screen == REMOVE && provider == 2);
  srvsetup_desenhar(1000);
  sendKey(SDLK_RIGHT); sendKey(SDLK_RETURN);
  assert(forgotCalls[2] == 1 && forgotCalls[0] == 0 && forgotCalls[1] == 0);
  assert(screen == MANAGE && selected == 2);
  srvsetup_desenhar(1000);
  sendKey(SDLK_UP); sendKey(SDLK_UP); sendKey(SDLK_RIGHT); // Emby (2) -> Plex (0) -> Remover (4)
  assert(selected == 4);
  sendKey(SDLK_RETURN);
  assert(screen == REMOVE && provider == 0);
  srvsetup_desenhar(1000);
  sendKey(SDLK_RIGHT); sendKey(SDLK_RETURN);
  assert(forgotCalls[0] == 1 && forgotCalls[1] == 0 && screen == MANAGE && selected == 0);
  srvsetup_desenhar(1000);
  sendKey(SDLK_DOWN); sendKey(SDLK_RIGHT); // Jellyfin (1) -> Remover (5)
  assert(selected == 5);
  sendKey(SDLK_RETURN);
  assert(screen == REMOVE && provider == 1);
  srvsetup_desenhar(1000);
  sendKey(SDLK_RIGHT); sendKey(SDLK_RETURN);
  assert(forgotCalls[1] == 1 && !connectedState[0] && !connectedState[1] && !connectedState[2]);
  assert(screen == MANAGE && selected == 1);
  // Footer "+ Conectar um servidor" (3) stays reachable via DOWN from row 1 -> 2 -> 3
  srvsetup_desenhar(1000);
  sendKey(SDLK_DOWN); sendKey(SDLK_DOWN);
  assert(selected == 3);
  sendKey(SDLK_RETURN);
  assert(screen == CHOOSE);
  srvsetup_fechar();

  connectedState[1] = 0;
  srvsetup_abrir_servidor(1);
  nDiscovered = 2; nUsers = 3; nPlexServers = 4; nConnectServers = 5;
  assert(listCount(DISCOVER) == 2 && listCount(LOGIN) == 3 && listCount(PLEX_SERVERS) == 4 && listCount(CONNECT_SERVERS) == 5);
  change(LOGIN);
  nUsers = 3; worker.n = 3;
  assert(listCount(LOGIN) == 3);
  back();
  assert(screen == DISCOVER && listCount(DISCOVER) == 2);
  srvsetup_fechar();

  opened = 1; provider = 1; screen = LOGIN; authReturned = 0;
  stateCode[1] = JF_EST_VERIFICANDO;
  worker.alive = 0; worker.kind = 0; nUsers = 0;
  srvsetup_atualizar(1000);
  assert(!worker.alive && worker.kind != JOB_USERS);

  opened = 1; provider = 1; screen = LOGIN;
  nCaptured = 0; srvsetup_desenhar(2000);
  for (int i = 0; i < nCaptured; i++) assert(!strstr(capturedStrings[i], "Emby Connect"));
  provider = 0; screen = CODE; codeSince = 1000; strcpy(code, "WXYZ");
  nCaptured = 0; srvsetup_desenhar(1000);
  assert(hasCaptured("15:00"));

  // MANAGE label must never duplicate "Plex · Plex" / "Jellyfin · Jellyfin" when empty or equal
  connectedState[0] = 0; connectedState[1] = 1; connectedState[2] = 1;
  serverNames[0][0] = 0; strcpy(serverNames[1], "Jellyfin"); strcpy(serverNames[2], "Casa");
  srvsetup_abrir(-2);
  nCaptured = 0; srvsetup_desenhar(1000);
  assert(hasCapturedExact("Plex") && !hasCaptured("Plex · Plex"));
  assert(hasCapturedExact("Jellyfin") && !hasCaptured("Jellyfin · Jellyfin"));
  assert(hasCapturedExact("Emby · Casa"));
  strcpy(serverNames[0], "Plex");
  nCaptured = 0; srvsetup_desenhar(1000);
  assert(hasCapturedExact("Plex") && !hasCaptured("Plex · Plex"));
  srvsetup_fechar();

  puts("srvsetup_pilar_d: all 18-screen guided setup bug checks PASS");
  return 0;
}
