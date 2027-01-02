// F11 Lote 2 (P3 + Sense D6 + Ambiente + M5) — teste unitario de contrato puro (sem GL/rede).
// Cobre:
//   1. Iniciais UTF-8 de 2 letras ("Yul Vazquez" -> "YV", multi-byte seguro).
//   2. Mapa espacial de foco M5: <-/-> presas nas 5 acoes, ^ das 3 primeiras -> Sense D6,
//      ^ de Cenas/Ambiente -> Comentario (>=2) ou Sense (<=1), -> de Sense -> Comentario,
//      <-/->/OK no Comentario nunca sai para Sense, v volta a acao exata, v das acoes
//      derruba P3 e aciona pausao_focar_barra_consumir().
//   3. Hook Sense D6 (PAUSAO_SENSE + pausao_sense_consumir()), mantendo P3 aberto.
//   4. Modo semIlha (P3-F10 / F11-08) suprimindo plrilha_pedir("Pausado").
//   5. Geometria P3: acoes de 60 px com rotulos persistentes, Linha Sense 728x52,
//      "Ver quadro" em P3-Amb.
//   6. Motion M5: fade linear 120 ms sem deslocamento em reduzido + invariancia a dt no normal.
//   7. TV: acetinado, tinta dinamica, alvos estaveis, ampliacao e clique em Ver quadro.
#include "pausao.h"
#include "pausacom.h"
#include "catalogo.h"
#include "anim.h"
#include "layout.h"
#include "nv_tokens.h"
#include "gfx.h"
#include "text.h"
#include "plrilha.h"
#include "plrui.h"
#include "notasui.h"
#include "extras.h"
#include "neste.h"
#include "ambiente.h"
#include "ponteiro.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- Stubs deterministicos das camadas de UI/rede para exercitar pausao.c sem GL ----
static int stReduzido = 0;
static int stVidro = 1;
static int stPausaOverlay = 1;
static int stPausaAmbiente = 1;
static int stPausaElenco = 1;
static int stPausaCom = 1;
static int stPausaNotas = 0;
static int stRelogioLigado = 1;
static int stTV, stCorClara, stGradientes, stAlvos, stEpTV;
static int stArtePronta = 1;
static float stEscala = 1.0f, stTintaRetomar;
static PonteiroAlvo stBotoes[5], stSetas[2], stSegundaFoto;
static GfxRect stSetasDesenho[2];

static CatItem stItem;
static int stIlhaPedidos = 0;
static char stIlhaTexto[64];
static int stViuContinuar = 0;
static int stViuRetomar = 0;
static int stViuSense = 0;
static int stViuVerQuadro = 0;
static int stViuIniciaisYV = 0;
static int stAcoes60, stRotulos, stIcones;
static int stViuSense728 = 0;
static int stViuVeuBase = 0;
static float stVeuBaseA = 0.0f;
static float stVeuBordaFim = 0.0f;
static float stVeuPonto, stVeuFim;

static void resetSpy(void) {
  stGradientes = stAlvos = stEpTV = 0;
  stSegundaFoto = (PonteiroAlvo){0};
  memset(stSetas, 0, sizeof stSetas);
  memset(stSetasDesenho, 0, sizeof stSetasDesenho);
  stTintaRetomar = -1.0f;
  stIlhaPedidos = 0;
  stIlhaTexto[0] = 0;
  stViuContinuar = 0;
  stViuRetomar = 0;
  stViuSense = 0;
  stViuVerQuadro = 0;
  stViuIniciaisYV = 0;
  stAcoes60 = stRotulos = stIcones = 0;
  stViuSense728 = 0;
  stViuVeuBase = 0;
  stVeuBaseA = 0.0f;
  stVeuBordaFim = 0.0f;
}

// catalogo.h
int cat_indice_vivo(int idx, const char *imdb) {
  (void)imdb;
  return idx == 0 ? 0 : -1;
}
const CatItem *cat_item(int idx) { return idx == 0 ? &stItem : NULL; }
int cat_n_episodios(int idx) { (void)idx; return 0; }
const CatEp *cat_episodio(int idx, int k) { (void)idx; (void)k; return NULL; }

// ajustes.h
int ajustes_pausa_overlay(void) { return stPausaOverlay; }
int ajustes_pausa_notas(void) { return stPausaNotas; }
int ajustes_pausa_comentarios(void) { return stPausaCom; }
int ajustes_pausa_elenco(void) { return stPausaElenco; }
int ajustes_pausa_ambiente(void) { return stPausaAmbiente; }
int ajustes_idioma(void) { return 0; }
int ajustes_vidro(void) { return stVidro; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
float ajustes_acento_tinta(float *r, float *g, float *b) {
  float v = stCorClara ? 0.08f : 1.0f;
  if (r) *r = v;
  if (g) *g = v;
  if (b) *b = v;
  return v;
}
int ajustes_animacoes_reduzidas(void) { return stReduzido; }
int ajustes_nota_episodio(int f) { (void)f; return 0; }
int ajustes_nota_titulo(int f) { (void)f; return 0; }
int ajustes_mdblist_fonte(int f) { (void)f; return 0; }
int ajustes_relogio_ligado(void) { return stRelogioLigado; }

// idioma.h / idiomacod.h
const char *i18n(const char *s) { return s ? s : ""; }
const char *idioma_iso(int id) { (void)id; return "pt"; }

// extras / imdbnota / neste / artehero / tex_cache
void extras_resumo_pedir(const char *id, int s, int sn) { (void)id; (void)s; (void)sn; }
int  extras_resumo_obter(const char *id, ExResumo *r) { (void)id; (void)r; return 0; }
const char *extras_caminho_marca_nome(const char *nome) { (void)nome; return ""; }
int  imdbnota_obter(const char *id, int n, int s) { (void)id; (void)n; (void)s; return 0; }
void neste_pedir(const char *id, int t, int e) { (void)id; (void)t; (void)e; }
NesteEstado neste_estado(const char *id, int t, int e, NesteElenco *out) {
  (void)id; (void)t; (void)e; if (out) memset(out, 0, sizeof *out); return NESTE_NADA;
}
const char *artehero_url(const CatItem *c) { return c ? c->backdrop : ""; }
const char *artehero_logo_sessao(const CatItem *c) { (void)c; return NULL; }
GLuint tex_obter_hero(const char *u) { return (stArtePronta && u && u[0]) ? 1u : 0u; }
GLuint tex_obter_larg(const char *u, float l) { (void)u; (void)l; return 0u; }
GLuint tex_obter_larg_qualquer(const char *u, float l) { (void)u; (void)l; return 0u; }
float  tex_aspecto(const char *u) { (void)u; return 16.0f / 9.0f; }
int    tex_marca_escura(const char *u) { (void)u; return 0; }

// notasui / sinopse / agendaui
void  notasui_modo_icone(int m) { (void)m; }
void  notasui_planejar(NotasPlano *p, const int cru[EX_NFONTES], float disp, float h, const unsigned char *q) {
  (void)cru; (void)disp; (void)h; (void)q; if (p) memset(p, 0, sizeof *p);
}
float notasui_ladrilhos(const NotasPlano *p, float x, float y, float v, int desenha, float a) {
  (void)p; (void)x; (void)y; (void)v; (void)desenha; (void)a; return 0.0f;
}
float sinopse_bloco_corta(TxtEstilo e, const char *t, int r, int g, int b,
                          float x, float y, float w, float ld, float a, int ml) {
  (void)e; (void)t; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a;
  return (t && t[0]) ? ld * (float)(ml > 2 ? 2 : ml) : 0.0f;
}
float agendaui_sinopse(TxtEstilo e, const char *t, float x, float y, float w,
                       float ld, int ml, int r, int g, int b, float a) {
  (void)e; (void)t; (void)x; (void)y; (void)w; (void)ld; (void)ml; (void)r; (void)g; (void)b; (void)a;
  return 60.0f;
}

// plrilha / plrui / ponteiro
void plrilha_pedir(const PlrIlhaPedido *p) {
  stIlhaPedidos++;
  if (p && p->texto) snprintf(stIlhaTexto, sizeof stIlhaTexto, "%s", p->texto);
}
float plrui_apoio(float al) { return al; }
void plrui_barra(float x, float y, float w, float f, float b, int fo, const float *c, int nc, float a) {
  (void)x; (void)y; (void)w; (void)f; (void)b; (void)fo; (void)c; (void)nc; (void)a;
}
void plrui_barra_marcas(float x, float y, float w, int fo, const float *m, int nm, float a) {
  (void)x; (void)y; (void)w; (void)fo; (void)m; (void)nm; (void)a;
}
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  (void)s; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; return 80.0f;
}
void plrui_tempo(char *b, size_t n, double seg) {
  int t = seg > 0.0 ? (int)(seg + 0.5) : 0;
  snprintf(b, n, "%d:%02d", t / 60, t % 60);
}
void ponteiro_alvo(float x, float y, float w, float h, void (*f)(int, int), void (*a)(int, int), int p1, int p2) {
  if (stTV) {
    stAlvos++;
    assert(x >= 0 && y >= 0 && x + w <= 1920.0f / stEscala + 0.01f && y + h <= 1080.0f / stEscala + 0.01f);
    PonteiroAlvo alvo = {.x=x, .y=y, .w=w, .h=h, .focar=f, .ativar=a, .a=p1, .b=p2};
    // O ultimo alvo sobre o centro da foto vence o fundo Retomar.
    if (x <= 1264 && x + w > 1264 && y <= 776 && y + h > 776) stSegundaFoto = alvo;
    if (w == 60 && h == 48) stSetas[p1 > 0] = alvo;
    if (h == 60) {
      assert(stAcoes60 < 5 && fabsf(y - (1080.0f / stEscala - 136.0f)) < 0.01f);
      if (stAcoes60) assert(x >= stBotoes[stAcoes60 - 1].x + stBotoes[stAcoes60 - 1].w);
      stBotoes[stAcoes60++] = alvo;
    }
    return;
  }
  if (fabsf(h - 60.0f) < 0.5f && fabsf(y - 944.0f) < 0.5f && w > 100.0f && x + w <= 1824.5f) stAcoes60++;
  if (fabsf(w - 728.0f) < 0.5f && fabsf(h - 52.0f) < 0.5f) stViuSense728 = 1;
}

// text.h
static void espionarTexto(const char *s) {
  if (!s) return;
  if (!strcmp(s, "Continuar")) stViuContinuar = 1;
  if (!strcmp(s, "Retomar")) stViuRetomar = 1;
  if (!strcmp(s, "Nuvio Sense")) stViuSense = 1;
  if (!strcmp(s, "Ver quadro")) stViuVerQuadro = 1;
  if (!strcmp(s, "T1 E4 · O Voce Que Voce E")) stEpTV = 1;
  if (!strcmp(s, "YV")) stViuIniciaisYV = 1;
}
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  TxtLinha l;
  (void)e; (void)r; (void)g; (void)b; (void)a;
  espionarTexto(s);
  memset(&l, 0, sizeof l);
  if (stTV && s && !strcmp(s, "Retomar")) {
    assert(r == 255 && g == 255 && b == 255 && a == 255);
    l.tex = 1;
  }
  l.w = s ? (int)strlen(s) * 10 : 0;
  l.h = 24;
  return l;
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float mw) {
  TxtLinha l = txt_linha(e, s, r, g, b, a);
  if ((float)l.w > mw && mw > 0.0f) l.w = (int)mw;
  return l;
}
int txt_largura(TxtEstilo e, const char *s) {
  (void)e;
  espionarTexto(s);
  return s ? (int)strlen(s) * 10 : 0;
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a);
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) {
  (void)g; (void)b;
  if (stTV && l.tex == 1 && a > 0.5f) stTintaRetomar = r;
  txt_desenhar_alpha(l, x, y, a);
}
void txt_desenhar_rect(TxtLinha l, GfxRect q, float r, float g, float b, float a) {
  (void)r; (void)g; (void)b;
  txt_desenhar_alpha(l, q.x, q.y, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) {
  if (fabsf(y + l.h * 0.5f - 974.0f) < 0.5f && x < 1500.0f && l.w > 20 && a > 0.6f) stRotulos++;
}

// gfx.h
float gfx_tex_aspect_atual = 0.0f;
float gfx_card_forcar_cover_atual = 0.0f;
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return stEscala; }
float gfx_escala_entrar(void) { return 1.0f; }
void  gfx_escala_sair(float ant) { (void)ant; }
void  gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void  gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void  gfx_rect(GfxRect r, GLuint t, GfxModo m, float fo, float px, float py, float ra,
               float cr, float cg, float cb, float ca) {
  (void)r; (void)t; (void)m; (void)fo; (void)px; (void)py; (void)ra;
  (void)cr; (void)cg; (void)cb; (void)ca;
}
void  gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {
  (void)n; (void)cr; (void)cg; (void)cb;
  if (stTV && ca > 0.5f && r.w == 22 && n) {
    if (!strcmp(n, "pl_chevron-left")) stSetasDesenho[0] = r;
    if (!strcmp(n, "pl_chevron-right")) stSetasDesenho[1] = r;
  }
  if (fabsf(r.y + r.h * 0.5f - 974.0f) < 0.5f && r.w >= 18 && ca > 0.5f) stIcones++;
}
void  gfx_luz_canto(GfxRect r, float ra, float cx, float cy, float alc,
                    float cr, float cg, float cb, float ca) {
  (void)r; (void)ra; (void)cx; (void)cy; (void)alc; (void)cr; (void)cg; (void)cb; (void)ca;
}
void  gfx_vidro_painel(GfxRect r, float ra, float d, float a) { (void)r; (void)ra; (void)d; (void)a; }
void gfx_degrade_radial(GfxRect r, float cx, float cy, float rx, float ry, int n, const float *pos, const unsigned *cor) {
  assert(r.w > 0 && r.h > 0 && cx == 0.5f && cy == 0.5f && rx == 0.5f && ry == 0.5f);
  assert(n == 3 && pos[2] == 1 && (cor[2] & 255u) == 0);
}
// 0 = as tres passadas: as asserts de cima e de gfx_degrade conferem a geometria delas.
int gfx_veu_leitura(float w, float h, const float pos[3], const unsigned cor[3], const GfxVeuElipse el[2],
                    const unsigned corEl[3], const float forca[2]) {
  assert(w > 0 && h > 0 && pos[0] < pos[1] && pos[1] < pos[2] && pos[2] == 1 && !(cor[0] >> 8));
  assert(el[0].r.w > 0 && el[1].r.w > 0 && (corEl[2] & 255u) == 0 && forca[0] > 0 && forca[0] <= 1 && forca[1] <= forca[0]);
  return 0;
}
void gfx_arte_cover(GfxRect r, GLuint tex, float asp, float raio, int topo, float a) {
  (void)r; (void)tex; (void)asp; (void)raio; (void)topo; (void)a;
}
void gfx_degrade(GfxRect r, float raio, int horizontal, int n, const float *pos, const unsigned *cor) {
  if (stTV) {
    if (n == 2) {
      assert(!horizontal && raio == r.h * 0.5f && pos[0] == 0 && pos[1] == 1 && cor[0] != cor[1]);
      if (stReduzido) assert(r.h == 60 && r.y == 1080.0f / stEscala - 136.0f);
      stGradientes++;
    } else assert(n == 4 && !raio && !horizontal && r.h > 0);
    return;
  }
  if (horizontal) {   // a luz da Linha Nuvio Sense (F11-07): nasce azul na ponta esquerda e apaga
    assert(r.h >= 52.0f && r.h < 54.0f && fabsf(raio - r.h * 0.5f) < 0.01f && n == 4);
    assert(pos[0] == 0 && pos[1] < pos[2] && pos[2] < pos[3] && pos[3] == 1);
    assert((cor[0] & 255u) > (cor[1] & 255u) && (cor[1] & 255u) >= (cor[2] & 255u));
    return;
  }
  assert(r.h > 0 && !raio && !horizontal && n == 3);
  assert(pos[0] < pos[1] && pos[1] < pos[2] && pos[2] == 1);
  stVeuPonto = (pos[1] - pos[0]) / (1 - pos[0]);
  stVeuFim = cor[2] / 255.0f;
  assert(cor[0] <= cor[1] && cor[1] <= cor[2] && cor[2] <= 255);
  stViuVeuBase = 1;
  stVeuBaseA = cor[0] / 255.0f;
  stVeuBordaFim = 1 - pos[0];
}
void  gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h;
  return (GfxRecorteAnt){ 0 };
}
void  gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
int   gfx_efeitos_leves(void) { return 0; }
void  gfx_sombra_caixa(GfxRect card, float raioPx, float dx, float dy, float blur, unsigned cor) {
  (void)card; (void)raioPx; (void)dx; (void)dy; (void)blur; (void)cor;
}
void  gfx_sem_recorte(void) {}

// Stubs exigidos por pausacom.c (rede/trakt nunca disparados nos testes locais)
int trakt_cabecalhos(const char *cab[4], char *aut, size_t na, char *ch, size_t nc) {
  (void)cab; (void)aut; (void)na; (void)ch; (void)nc; return 0;
}
int trakt_cabecalhos_publicos(const char *cab[4], char *ch, size_t nc) {
  (void)cab; (void)ch; (void)nc; return 0;
}
char *rede_baixar_com(const char *u, int t, const char *const *c) {
  (void)u; (void)t; (void)c; return NULL;
}

static SDL_Event tecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  return e;
}

static void montarCatalogo(void) {
  memset(&stItem, 0, sizeof stItem);
  snprintf(stItem.imdb, sizeof stItem.imdb, "tt11280740");
  snprintf(stItem.tipo, sizeof stItem.tipo, "series");
  snprintf(stItem.titulo, sizeof stItem.titulo, "Severance");
  snprintf(stItem.backdrop, sizeof stItem.backdrop, "backdrop.jpg");
  snprintf(stItem.meta, sizeof stItem.meta, "2022 \xc2\xb7 Suspense");
  snprintf(stItem.sinopse, sizeof stItem.sinopse,
           "O lado de fora de Mark descobre mais sobre Petey.");
  snprintf(stItem.elenco[0].nome, sizeof stItem.elenco[0].nome, "Adam Scott");
  snprintf(stItem.elenco[1].nome, sizeof stItem.elenco[1].nome, "Britt Lower");
  snprintf(stItem.elenco[2].nome, sizeof stItem.elenco[2].nome, "Zach Cherry");
  snprintf(stItem.elenco[3].nome, sizeof stItem.elenco[3].nome, "John Turturro");
  snprintf(stItem.elenco[4].nome, sizeof stItem.elenco[4].nome, "Yul Vazquez");
  snprintf(stItem.elenco[4].papel, sizeof stItem.elenco[4].papel, "Participacao especial");
  stItem.nElenco = 5;
}

static void subirPainel(Uint32 t0, int nCom) {
  PcComentario cs[3];
  int i;
  pausao_fechar();
  memset(cs, 0, sizeof cs);
  for (i = 0; i < 3; i++) {
    snprintf(cs[i].texto, sizeof cs[i].texto, "Comentario de teste numero %d muito bom no episodio.", i + 1);
    snprintf(cs[i].autor, sizeof cs[i].autor, "user%d", i + 1);
    cs[i].nota = 9;
    cs[i].curtidas = 100 + i;
    snprintf(cs[i].lingua, sizeof cs[i].lingua, "pt");
  }
  pausacom_definir_teste(nCom > 0 ? cs : NULL, nCom);
  pausao_atualizar(1.0f / 60.0f, t0, 1, 0, "tt11280740", 1, 4,
                   "T1:E4 \xc2\xb7 O Voce Que Voce E", "");
  assert(!pausao_visivel());
  pausao_atualizar(1.0f / 60.0f, t0 + 4000u, 1, 0, "tt11280740", 1, 4,
                   "T1:E4 \xc2\xb7 O Voce Que Voce E", "");
  assert(pausao_visivel());
  pausao_preparar_acoes_teste(1, 1, 3, 1, nCom);
}

// 1. Iniciais UTF-8 de 2 letras
static void testarIniciais(void) {
  char b[16];
  pausao_iniciais("Yul Vazquez", b, sizeof b);       assert(!strcmp(b, "YV"));
  pausao_iniciais("Adam Scott", b, sizeof b);        assert(!strcmp(b, "AS"));
  pausao_iniciais("Maria da Silva", b, sizeof b);    assert(!strcmp(b, "MS"));
  pausao_iniciais("Madonna", b, sizeof b);           assert(!strcmp(b, "M"));
  pausao_iniciais("  jorge   costa  ", b, sizeof b); assert(!strcmp(b, "JC"));
  pausao_iniciais("\xc3\x81lex \xc3\x89rico", b, sizeof b);
  assert(!strcmp(b, "\xc3\x81\xc3\x89"));
  pausao_iniciais("", b, sizeof b);                  assert(!strcmp(b, ""));
  pausao_iniciais("   ", b, sizeof b);               assert(!strcmp(b, ""));
}

// 2. Mapa espacial de foco M5 + Linha Sense D6 + Comentario Trakt
static void testarMapaFoco(void) {
  SDL_Event ev;
  stReduzido = 0;
  subirPainel(10000u, 3);
  assert(pausao_foco_zona() == PAUSAO_FOCO_ACOES && pausao_foco_acao_idx() == 0);

  // <- presa na extremidade esquerda (nao derruba nem envolve)
  ev = tecla(SDLK_LEFT);
  assert(pausao_evento(&ev) == PAUSAO_INTERNO);
  assert(pausao_visivel() && pausao_foco_acao_idx() == 0);

  // -> anda pelas 5 acoes e prende na extremidade direita (indice 4)
  for (int i = 1; i <= 6; i++) {
    ev = tecla(SDLK_RIGHT);
    assert(pausao_evento(&ev) == PAUSAO_INTERNO);
    assert(pausao_foco_acao_idx() == (i < 5 ? i : 4));
  }

  // ^ de Ambiente (idx 4) -> Comentario Trakt (com >= 2 comentarios)
  ev = tecla(SDLK_UP);
  assert(pausao_evento(&ev) == PAUSAO_INTERNO);
  assert(pausao_foco_zona() == PAUSAO_FOCO_COM);
  int c0 = pausao_com_indice();
  // -> / OK avanca comentario; <- volta comentario (nunca sai para Sense!)
  ev = tecla(SDLK_RIGHT);
  assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_COM);
  assert(pausao_com_indice() == (c0 + 1) % 3);
  ev = tecla(SDLK_LEFT);
  assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_COM);
  assert(pausao_com_indice() == c0);
  // v do Comentario volta exatamente para Ambiente (idx 4)
  ev = tecla(SDLK_DOWN);
  assert(pausao_evento(&ev) == PAUSAO_INTERNO);
  assert(pausao_foco_zona() == PAUSAO_FOCO_ACOES && pausao_foco_acao_idx() == 4);

  // Cenas (idx 3): ^ tambem vai ao Comentario Trakt
  ev = tecla(SDLK_LEFT); assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_acao_idx() == 3);
  ev = tecla(SDLK_UP);   assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_COM);
  ev = tecla(SDLK_DOWN); assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_acao_idx() == 3);

  // Primeiras 3 acoes (0, 1, 2): ^ vai para Linha Nuvio Sense D6
  for (int alvo = 2; alvo >= 0; alvo--) {
    ev = tecla(SDLK_LEFT);
    assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_acao_idx() == alvo);
    ev = tecla(SDLK_UP);
    assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_SENSE);
    // <- e ^ ficam em Sense
    ev = tecla(SDLK_LEFT); assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_SENSE);
    ev = tecla(SDLK_UP);   assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_SENSE);
    // -> de Sense vai ao Comentario Trakt quando ha >= 2
    ev = tecla(SDLK_RIGHT); assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_COM);
    // v volta para a acao de origem
    ev = tecla(SDLK_DOWN); assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_ACOES);
    assert(pausao_foco_acao_idx() == alvo);
  }

  // OK em Sense dispara PAUSAO_SENSE + pausao_sense_consumir() mantendo P3 aberto
  ev = tecla(SDLK_UP);     assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_SENSE);
  ev = tecla(SDLK_RETURN); assert(pausao_evento(&ev) == PAUSAO_SENSE);
  assert(pausao_visivel() && pausao_foco_zona() == PAUSAO_FOCO_SENSE);
  assert(pausao_sense_consumir() == 1);
  assert(pausao_sense_consumir() == 0); // one-shot

  // v volta as acoes; v nas acoes derruba P3 e aciona pausao_focar_barra_consumir()
  ev = tecla(SDLK_DOWN); assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_ACOES);
  ev = tecla(SDLK_DOWN); assert(pausao_evento(&ev) == PAUSAO_CONSUMIU && !pausao_visivel());
  assert(pausao_focar_barra_consumir() == 1);
  assert(pausao_focar_barra_consumir() == 0);

  // Com apenas 1 comentario: ^ de Cenas/Ambiente cai em Sense; -> em Sense fica em Sense
  subirPainel(20000u, 1);
  for (int i = 0; i < 4; i++) { ev = tecla(SDLK_RIGHT); assert(pausao_evento(&ev) == PAUSAO_INTERNO); }
  assert(pausao_foco_acao_idx() == 4);
  ev = tecla(SDLK_UP);    assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_SENSE);
  ev = tecla(SDLK_RIGHT); assert(pausao_evento(&ev) == PAUSAO_INTERNO && pausao_foco_zona() == PAUSAO_FOCO_SENSE);

  // Espaco sempre retoma mesmo com foco em Sense
  ev = tecla(SDLK_SPACE);
  assert(pausao_evento(&ev) == PAUSAO_RETOMAR && !pausao_visivel());
}

// 3. Desenho: semIlha (P3-F10), 60 px "Continuar", Sense 728x52, YV, veus e Ambiente "Ver quadro"
static void testarDesenhoESemIlha(void) {
  PausaoCena cena;
  SDL_Event ev;
  memset(&cena, 0, sizeof cena);
  cena.pos = 1122.0f; cena.dur = 3430.0f;
  cena.temPerdi = 1; cena.temMarcar = 1; cena.nCenas = 3;

  stReduzido = 0; stVidro = 1;
  subirPainel(30000u, 2);
  pausao_definir_sense("A reproducao travou 3 vezes em 2 minutos", 1);
  for (int i = 0; i < 40; i++)
    pausao_atualizar(1.0f / 60.0f, 34000u + (Uint32)i * 16u, 1, 0, "tt11280740", 1, 4,
                     "T1:E4 \xc2\xb7 O Voce Que Voce E", "");

  // Com Ilha ativa: pede "Pausado" + desenha Continuar (nunca Retomar), Sense 728x52, acoes 60 px, YV
  resetSpy();
  pausao_definir_sem_ilha(0);
  pausao_desenhar(35000u, &cena);
  assert(stIlhaPedidos == 1 && !strcmp(stIlhaTexto, "Pausado"));
  assert(stViuContinuar && !stViuRetomar);
  assert(stViuSense && stViuSense728);
  assert(stAcoes60 == 5 && stRotulos == 5 && stIcones == 5 && stViuIniciaisYV);
  assert(stViuVeuBase && fabsf(stVeuBaseA - GFX_TOK_A(NV_C_VEU_TELA_VIDRO)) < 0.02f);
  assert(fabsf(stVeuBordaFim - (520.0f / 1080.0f)) < 0.02f);
  assert(fabsf(stVeuPonto - 0.45f) < 0.001f);

  // Modo Solido: veu de tela 42% (NV_C_VEU_TELA_SOLIDO)
  stVidro = 0;
  resetSpy();
  pausao_desenhar(35016u, &cena);
  assert(stAcoes60 == 5 && stRotulos == 5 && stIcones == 5);
  assert(stViuVeuBase && fabsf(stVeuBaseA - GFX_TOK_A(NV_C_VEU_TELA_SOLIDO)) < 0.02f);

  // Modo P3-F10 (semIlha): suprime plrilha_pedir("Pausado")
  resetSpy();
  pausao_definir_sem_ilha(1);
  assert(pausao_sem_ilha() == 1);
  pausao_desenhar(35032u, &cena);
  assert(stIlhaPedidos == 0);
  pausao_definir_sem_ilha(0);

  // Relogio desligado (!ajustes_relogio_ligado()): tambem suprime plrilha_pedir("Pausado")
  resetSpy();
  stRelogioLigado = 0;
  pausao_desenhar(35048u, &cena);
  assert(stIlhaPedidos == 0);
  stRelogioLigado = 1;

  // Codex P2-3 (UBSan): parser S..E.. rejeita overflow sem UB em normalizarLinhaEp
  pausao_atualizar(1.0f / 60.0f, 35064u, 1, 0, "tt11280740", 1, 4, "S2147483648E1", "");
  pausao_atualizar(1.0f / 60.0f, 35080u, 1, 0, "tt11280740", 1, 4, "S1E2147483648", "");
  pausao_atualizar(1.0f / 60.0f, 35096u, 1, 0, "tt11280740", 1, 4, "S01E04 \xc2\xb7 O Voce Que Voce E", "");

  // Modo Ambiente (F11-09): acionar acao Ambiente (idx 4) exibe "Ver quadro" e OK volta ao P3
  for (int i = 0; i < 4; i++) { ev = tecla(SDLK_RIGHT); pausao_evento(&ev); }
  ev = tecla(SDLK_RETURN);
  assert(pausao_evento(&ev) == PAUSAO_INTERNO);
  for (int i = 0; i < 40; i++)
    pausao_atualizar(1.0f / 60.0f, 36000u + (Uint32)i * 16u, 1, 0, "tt11280740", 1, 4,
                     "T1:E4 \xc2\xb7 O Voce Que Voce E", "");
  assert(pausao_ambiente_ativo());
  resetSpy();
  pausao_desenhar(37000u, &cena);
  assert(stViuVerQuadro && stAcoes60 == 1);
  assert(stViuVeuBase && fabsf(stVeuPonto - 0.55f) < 0.001f && fabsf(stVeuFim - 0.85f) < 0.01f);
  ev = tecla(SDLK_RETURN);
  assert(pausao_evento(&ev) == PAUSAO_INTERNO);
  for (int i = 0; i < 40; i++)
    pausao_atualizar(1.0f / 60.0f, 38000u + (Uint32)i * 16u, 1, 0, "tt11280740", 1, 4,
                     "T1:E4 \xc2\xb7 O Voce Que Voce E", "");
  assert(!pausao_ambiente_ativo());
}

// 4. Motion M5: reduzido = fade linear 120 ms sem deslocamento; normal = dt-invariante
static void testarMotionM5(void) {
  // Reduzido: nunca corte seco, fade 120 ms entrada e saida, deslocamento 0 px
  stReduzido = 1;
  anim_politica_reduzida = 1;
  pausao_fechar();
  pausao_atualizar(0.016f, 50000u, 1, 0, "tt11280740", 1, 4, "", "");
  assert(!pausao_visivel() && pausao_anim_alfa() == 0.0f);
  // Sobe aos 4000 ms com dt=60 ms -> exatamente metade (0.5), deslocamento 0
  pausao_atualizar(0.060f, 54000u, 1, 0, "tt11280740", 1, 4, "", "");
  assert(pausao_visivel());
  assert(fabsf(pausao_anim_alfa() - 0.5f) < 0.02f);
  assert(pausao_anim_desloc() == 0.0f);
  // Mais 60 ms -> 1.0 completo
  pausao_atualizar(0.060f, 54060u, 1, 0, "tt11280740", 1, 4, "", "");
  assert(fabsf(pausao_anim_alfa() - 1.0f) < 0.01f);
  assert(pausao_anim_desloc() == 0.0f);
  // Saida em reduzido: 60 ms -> 0.5 (nunca corte seco!), mais 60 ms -> 0.0
  pausao_dispensar();
  pausao_atualizar(0.060f, 54120u, 0, 0, "tt11280740", 1, 4, "", "");
  assert(fabsf(pausao_anim_alfa() - 0.5f) < 0.02f);
  assert(pausao_anim_desloc() == 0.0f);
  pausao_atualizar(0.060f, 54180u, 0, 0, "tt11280740", 1, 4, "", "");
  assert(pausao_anim_alfa() == 0.0f);

  // Normal: dt-invariante entre 60 fps e 120 fps em 160 ms
  stReduzido = 0;
  anim_politica_reduzida = 0;
  float a60, a120;
  pausao_fechar();
  pausao_atualizar(1.0f / 60.0f, 60000u, 1, 0, "tt11280740", 1, 4, "", "");
  for (int i = 0; i < 10; i++)
    pausao_atualizar(0.016f, 64000u + (Uint32)i * 16u, 1, 0, "tt11280740", 1, 4, "", "");
  a60 = pausao_anim_alfa();
  // M5: expo-out de 320 ms; na metade do tempo a curva vale 1 - 2^-5.
  assert(fabsf(a60 - 0.969f) < 0.02f && pausao_anim_desloc() > 0.0f);

  pausao_fechar();
  pausao_atualizar(1.0f / 120.0f, 70000u, 1, 0, "tt11280740", 1, 4, "", "");
  for (int i = 0; i < 20; i++)
    pausao_atualizar(0.008f, 74000u + (Uint32)i * 8u, 1, 0, "tt11280740", 1, 4, "", "");
  a120 = pausao_anim_alfa();
  assert(fabsf(a60 - a120) < 0.01f);
}

int layout_modo_mobile(void) { return !stTV; }
void gfx_veu_css(GfxRect r, int d, float a, float b, float c) { (void)r; (void)d; (void)a; (void)b; (void)c; }
float notasui_plano_largura(const NotasPlano *p, float v) { (void)p; (void)v; return 0; }
float notasui_desenhar_linha_vao(const NotasPlano *p, float x, float y, float v, float a) { (void)p; (void)x; (void)y; (void)v; (void)a; return 0; }
void plrui_foco_cinza(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
void plrui_foco_claro(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }

static void testarDesenhoTV(void) {
  PausaoCena cena = {.temPerdi = 1, .temMarcar = 1, .nCenas = 2};
  const char *linha = "T1:E4 · O Voce Que Voce E";
  stTV = stVidro = 1;
  subirPainel(80000u, 2);
  pausao_atualizar(0.35f, 84350u, 1, 0, "tt11280740", 1, 4, linha, "");
  resetSpy();
  pausao_desenhar(84350u, &cena);
  assert(stAcoes60 == 5 && stViuRetomar && stViuSense && stEpTV && stIlhaPedidos == 1);
  assert(stGradientes == 1 && stTintaRetomar > 0.95f);
  PonteiroAlvo alvo = stBotoes[1];
  stCorClara = 1;
  resetSpy();
  pausao_desenhar(84366u, &cena);
  assert(stTintaRetomar >= 0 && stTintaRetomar < 0.2f);
  alvo.focar(alvo.a, alvo.b);
  resetSpy();
  pausao_desenhar(84382u, &cena);
  assert(stGradientes == 2 && stTintaRetomar > 0.2f && stTintaRetomar < 0.95f);
  assert(stBotoes[1].x == alvo.x && stBotoes[1].y == alvo.y && stBotoes[1].w == alvo.w);

  // Reduzido pelo ajuste local, sem depender da politica global.
  stReduzido = cena.semIlha = 1; stVidro = 0; stEscala = 1.25f;
  resetSpy();
  pausao_desenhar(84400u, &cena);
  assert(!stIlhaPedidos && stGradientes == 1 && stAcoes60 == 5);
  alvo = stBotoes[4];
  alvo.ativar(alvo.a, alvo.b);
  pausao_activity(); // movimento do ponteiro no mesmo quadro do clique
  pausao_atualizar(0.060f, 84460u, 1, 0, "tt11280740", 1, 4, linha, "");
  assert(fabsf(pausao_alfa_barra() - 0.5f) < 0.01f);
  pausao_atualizar(0.060f, 84520u, 1, 0, "tt11280740", 1, 4, linha, "");
  resetSpy();
  pausao_desenhar(84520u, &cena);
  assert(pausao_ambiente_ativo() && stViuVerQuadro && stGradientes == 1);
  assert(stAlvos == 2 && stAcoes60 == 1); // fundo e Ver quadro
  alvo = stBotoes[0];
  alvo.ativar(alvo.a, alvo.b);
  assert(!pausao_consumir_acao() && pausao_visivel() && pausao_foco_acao_idx() == 4);
  pausao_atualizar(0.060f, 84580u, 1, 0, "tt11280740", 1, 4, linha, "");
  assert(fabsf(pausao_alfa_barra() - 0.5f) < 0.01f);
  pausao_atualizar(0.060f, 84640u, 1, 0, "tt11280740", 1, 4, linha, "");
  assert(!pausao_ambiente_ativo() && pausao_visivel());
  // Uma seta enquanto se le o painel adia Ambiente. Depois de inativo,
  // ele continua entrando sozinho e Voltar deixa o filme pausado.
  subirPainel(90000u, 0);
  pausao_activity();
  pausao_atualizar(0.120f, 103000u, 1, 0, "tt11280740", 1, 4, linha, "");
  pausao_atualizar(0.120f, 105000u, 1, 0, "tt11280740", 1, 4, linha, "");
  pausao_atualizar(0.120f, 109000u, 1, 0, "tt11280740", 1, 4, linha, "");
  assert(!pausao_ambiente_ativo());
  pausao_atualizar(0.120f, 113000u, 1, 0, "tt11280740", 1, 4, linha, "");
  pausao_atualizar(0.120f, 113120u, 1, 0, "tt11280740", 1, 4, linha, "");
  assert(pausao_ambiente_ativo() && pausao_voltar() && pausao_visivel());
  stTV = stReduzido = stCorClara = 0;
  stEscala = 1.0f;
}

static void testarFotosEComentariosTV(void) {
  PausaoCena cena = {.temPerdi = 1, .temMarcar = 1, .nCenas = 2};
  SDL_Event cima = tecla(SDLK_UP), direita = tecla(SDLK_RIGHT), ok = tecla(SDLK_RETURN);
  stTV = stReduzido = 1;
  stItem.elenco[1].nome[0] = 0; // o terceiro nome e a segunda foto
  subirPainel(120000u, 3);
  pausao_atualizar(0.120f, 124120u, 1, 0, "tt11280740", 1, 4, "", "");
  resetSpy();
  pausao_desenhar(124120u, &cena);
  assert(!*pausao_pessoa_focada());
  assert(pausao_evento(&cima) == PAUSAO_INTERNO && pausao_evento(&direita) == PAUSAO_INTERNO);
  assert(!strcmp(pausao_pessoa_focada(), "Adam Scott"));
  assert(pausao_evento(&direita) == PAUSAO_INTERNO && pausao_evento(&ok) == PAUSAO_NESTE);
  assert(!strcmp(pausao_pessoa_focada(), "Zach Cherry"));
  assert(stSetas[0].focar);
  stSetas[0].focar(-1, 0);
  assert(!*pausao_pessoa_focada() && pausao_foco_zona() == PAUSAO_FOCO_COM);
  resetSpy();
  pausao_desenhar(124136u, &cena);
  for (int i = 0; i < 2; i++) {
    GfxRect ic = stSetasDesenho[i];
    PonteiroAlvo p = stSetas[i];
    assert(p.ativar && ic.w > 0 && p.a == (i ? 1 : -1));
    assert(ic.x + ic.w * 0.5f == p.x + p.w * 0.5f && ic.y + ic.h * 0.5f == p.y + p.h * 0.5f);
    p.ativar(p.a, p.b);
    assert(pausao_com_indice() == (i ? 0 : 2));
  }
  PonteiroAlvo foto = stSegundaFoto;
  assert(foto.focar && foto.ativar);
  foto.ativar(foto.a, foto.b);
  assert(pausao_consumir_acao() == PAUSAO_NESTE && !strcmp(pausao_pessoa_focada(), "Zach Cherry"));
  pausao_dispensar();
  assert(!*pausao_pessoa_focada());

  // Filme sem folha de elenco. A foto existe e absorve o clique sem OK.
  pausao_fechar();
  snprintf(stItem.tipo, sizeof stItem.tipo, "movie");
  stPausaCom = 0;
  pausao_atualizar(0.016f, 130000u, 1, 0, "tt11280740", 0, 0, "", "");
  pausao_atualizar(0.120f, 134000u, 1, 0, "tt11280740", 0, 0, "", "");
  resetSpy();
  pausao_desenhar(134000u, &cena);
  assert(stViuIniciaisYV && stSegundaFoto.w > 0 && !stSegundaFoto.focar && !stSegundaFoto.ativar);
  assert(pausao_evento(&cima) == PAUSAO_INTERNO && pausao_evento(&direita) == PAUSAO_INTERNO);
  assert(pausao_foco_zona() == PAUSAO_FOCO_SENSE && !*pausao_pessoa_focada());
  foto.ativar(foto.a, foto.b); // callback antigo nao reabre Neste episodio
  assert(!pausao_consumir_acao() && pausao_visivel());

  // A arte nao chegou. O controle e o ponteiro continuam na ficha.
  stArtePronta = 0;
  stBotoes[4].ativar(4, 0);
  pausao_atualizar(0.120f, 134120u, 1, 0, "tt11280740", 0, 0, "", "");
  resetSpy();
  pausao_desenhar(134120u, &cena);
  assert(stAcoes60 == 5 && !stViuVerQuadro && !pausao_voltar());
  pausao_activity();
  SDL_Event esquerda = tecla(SDLK_LEFT);
  assert(pausao_evento(&esquerda) == PAUSAO_INTERNO && pausao_foco_acao_idx() == 3);
  stArtePronta = stPausaCom = 1;
  pausao_atualizar(0.120f, 134240u, 1, 0, "tt11280740", 0, 0, "", "");
  assert(!pausao_ambiente_ativo());
  stTV = stReduzido = 0;
}

int main(void) {
  assert(PAUSAO_ACOES_H_PX == 60.0f);
  assert(PAUSAO_SENSE_W_PX == 728.0f);
  assert(PAUSAO_SENSE_H_PX == 52.0f);
  montarCatalogo();
  testarIniciais();
  testarMapaFoco();
  testarDesenhoESemIlha();
  testarMotionM5();
  testarDesenhoTV();
  testarFotosEComentariosTV();
  pausao_fechar();
  puts("PASS: f11_lote2_core: Sense, foco, iniciais, semIlha, TV acetinado, escala, Ambiente e M5 120ms");
  return 0;
}
