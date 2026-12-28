/* Testes do Fluxo 06 · Onda 1B (B8 Ver Tudo + painel lateral B8-M1).
 * Cobre geometria 5 colunas (206x309 -> 222x334), clamp de grade parcial,
 * painel06 normal/reduzido + redirecionamento + descarte de download antigo,
 * acoes Play/Details/+, ausencia de "COLECAO" indevido em fileiras e retorno. */
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>

/* Relogio deterministico para SDL_GetTicks(). */
static Uint32 fake_ticks = 1000u;
#define SDL_GetTicks fake_sdl_get_ticks
static Uint32 fake_sdl_get_ticks(void) { return fake_ticks; }

#include "../src/vertudo.c"

/* --- Estado dos dubles / espioes de renderizacao, catalogo e acoes --- */
float gfx_tex_aspect_atual = 0.0f;
float gfx_card_forcar_cover_atual = 0.0f;
float nv_cor_fundo_viva[3] = { 0.03f, 0.03f, 0.04f };
int perftv_enabled = 0;

static int stub_reduzido = 0;
static int stub_vidro = 1;
static int stub_abas_estilo = 0;
static int stub_colecao_exibicao = 0;
static int stub_desc_fim = 1;
static int stub_desc_carregando = 0;
static int stub_desc_erro = 0;
static unsigned stub_desc_rev = 1u;
#define TESTE_ITENS_MAX 256
static int stub_desc_n = 0;
static CatItem stub_desc_itens[TESTE_ITENS_MAX];

static int stub_cat_n = 0;
static CatItem stub_cat_itens[TESTE_ITENS_MAX];
static unsigned stub_cat_rev = 1u;

static int stub_salvos_n = 0;
static char stub_salvos_imdb[32][64];
static unsigned char stub_vistos[TESTE_ITENS_MAX];
static int stub_salvos_chamadas = 0;
static int stub_cat_lista_chamadas = 0;
static int stub_gen_n = 0;
static char stub_gen_ops[8][128];
static int stub_logo_tex_disponivel = 1;

typedef struct {
  GfxRect r;
  GLuint tex;
  float alpha;
  int soTopo;
} SpyArte;

typedef struct {
  GfxRect r;
  float dx, dy, blur;
  unsigned cor;
  float alfa;
} SpySombra;

typedef struct {
  GfxRect r;
  int horiz;
} SpyDegrade;

typedef struct {
  GfxRect r;
  char nome[32];
} SpyIcone;

typedef struct {
  GfxRect r;
  PonteiroFn focar;
  PonteiroFn ativar;
  int a, b;
} SpyAlvo;

static SpyArte spy_artes[128];
static int spy_artes_n = 0;
static SpySombra spy_sombras[64];
static int spy_sombras_n = 0;
static SpyDegrade spy_degrades[32];
static int spy_degrades_n = 0;
static SpyIcone spy_icones[64];
static int spy_icones_n = 0;
static GfxRect spy_recortes[32];
static int spy_recortes_n = 0;
static char spy_textos[256][192];
static int spy_textos_n = 0;
static SpyAlvo spy_alvos[128];
static int spy_alvos_n = 0;

static void spy_limpar(void) {
  spy_artes_n = 0;
  spy_sombras_n = 0;
  spy_degrades_n = 0;
  spy_icones_n = 0;
  spy_recortes_n = 0;
  spy_textos_n = 0;
  spy_alvos_n = 0;
}

static void spy_texto_registrar(const char *s) {
  if (!s || !s[0] || spy_textos_n >= 256) return;
  snprintf(spy_textos[spy_textos_n++], 192, "%s", s);
}

static int spy_texto_contem(const char *sub) {
  for (int i = 0; i < spy_textos_n; i++) {
    if (strstr(spy_textos[i], sub)) return 1;
  }
  return 0;
}

static int spy_icone_tem(const char *nome) {
  for (int i = 0; i < spy_icones_n; i++) {
    if (!strcmp(spy_icones[i].nome, nome)) return 1;
  }
  return 0;
}

static int approx(float a, float b, float eps) {
  return fabsf(a - b) <= eps;
}

/* --- Implementacao dos dubles requeridos por src/vertudo.c --- */
const char *i18n(const char *s) { return s ? s : ""; }
int ajustes_abas_estilo(void) { return stub_abas_estilo; }
void ajustes_definir_abas_estilo(int estilo) { stub_abas_estilo = estilo; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.25f; *g = 0.55f; *b = 1.0f; }
void ajustes_acento_marca(float *r, float *g, float *b) { *r = 0.25f; *g = 0.55f; *b = 1.0f; }
int ajustes_animacoes_reduzidas(void) { return stub_reduzido; }
int ajustes_colecao_exibicao(void) { return stub_colecao_exibicao; }
float ajustes_conteudo_x(void) { return 120.0f; }
int ajustes_idioma(void) { return 0; }
int ajustes_jellyfin_ligado(void) { return 0; }
int ajustes_menu_topo(void) { return 0; }
int ajustes_mural_titulos(void) { return 0; }
int ajustes_ocultar_filmes_vistos(void) { return 0; }
float ajustes_rail_largura_fixa(void) { return 0.0f; }
float ajustes_raio_poster_px(void) { return 12.0f; }
int ajustes_selo_visto(void) { return 1; }
int ajustes_tinta_foco(void) { return 12; }
int ajustes_tinta_foco2(void) { return 240; }
int ajustes_vidro(void) { return stub_vidro; }

int addons_base_desligada(const char *base) { (void)base; return 0; }
int addons_base_por_id_copiar(const char *id, char *base, unsigned tam) {
  (void)id; if (base && tam) base[0] = 0; return 0;
}
AddonIdentidadeEstado addons_identidade_estado(const char *id) { (void)id; return ADD_IDENTIDADE_PRONTA; }

float badge_desenhar(float x, float y, const char *texto, BadgeEstilo estilo, float a) {
  (void)x; (void)y; (void)texto; (void)estilo; (void)a; return 0.0f;
}
float badge_imdb(float x, float y, int nota, int escuro, float a) {
  (void)x; (void)y; (void)nota; (void)escuro; (void)a; return 0.0f;
}
void badge_nota_texto(char *dst, size_t n, int nota) {
  snprintf(dst, n, "%.1f", (double)nota / 10.0);
}
float badges_check_cartao(GfxRect card, int redondo, float a) {
  (void)card; (void)redondo; (void)a; return 0.0f;
}
void badges_check_disco(float cx, float cy, float d, float a) {
  (void)cx; (void)cy; (void)d; (void)a;
}
float badges_desenhar(uint64_t mask, float x, float y, float maxW, float height, float alpha) {
  (void)mask; (void)x; (void)y; (void)maxW; (void)height; (void)alpha; return 0.0f;
}
void badges_progresso(GfxRect card, float frac, float a) {
  (void)card; (void)frac; (void)a;
}
uint64_t badges_provedor(const char *name) { (void)name; return 0u; }

int cat_indice_por_imdb(const char *imdb) {
  if (!imdb || !imdb[0]) return -1;
  for (int i = 0; i < stub_cat_n; i++) {
    if (!strcmp(stub_cat_itens[i].imdb, imdb)) return i;
  }
  return -1;
}
int cat_acrescentar(const CatItem *item) {
  if (!item || stub_cat_n >= TESTE_ITENS_MAX) return -1;
  stub_cat_itens[stub_cat_n] = *item;
  stub_cat_rev++;
  return stub_cat_n++;
}
void cat_atualizar_item(int indice, const CatItem *novo) {
  if (indice < 0 || indice >= stub_cat_n || !novo) return;
  stub_cat_itens[indice] = *novo;
  stub_cat_rev++;
}
int cat_definir_na_lista_imdb(const char *imdb, int naLista) {
  stub_cat_lista_chamadas++;
  int idx = cat_indice_por_imdb(imdb);
  if (idx >= 0) stub_cat_itens[idx].naLista = naLista;
  for (int i = 0; i < stub_desc_n; i++) {
    if (!strcmp(stub_desc_itens[i].imdb, imdb)) stub_desc_itens[i].naLista = naLista;
  }
  return idx >= 0;
}
const CatItem *cat_item(int indice) {
  return (indice >= 0 && indice < stub_cat_n) ? &stub_cat_itens[indice] : NULL;
}
unsigned cat_revisao_itens(void) { return stub_cat_rev; }
static int stub_visto_item(const CatItem *c) {
  if (!c || strncmp(c->imdb, "tt", 2)) return 0;
  int i = atoi(c->imdb + 2) - 1;
  return i >= 0 && i < TESTE_ITENS_MAX && stub_vistos[i];
}
int cat_visto(const CatItem *c) { return stub_visto_item(c); }
static void stub_marcar_visto(const char *imdb) {
  if (!imdb || strncmp(imdb, "tt", 2)) return;
  int i = atoi(imdb + 2) - 1;
  if (i >= 0 && i < TESTE_ITENS_MAX) stub_vistos[i] = 1;
  stub_cat_rev++;
}

const char *col_banner(const ColFolder *f) { (void)f; return ""; }
const char *col_capa(const ColFolder *f) { (void)f; return ""; }
int layout_modo_mobile(void) { return 0; }
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float a, float tracking) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a; return (float)strlen(s) * (10.0f + tracking);
}
void diretor_pedir(const char *n) { (void)n; }
const char *diretor_foto(const char *n) { (void)n; return ""; }
const char *diretor_hero(const char *n) { (void)n; return ""; }
const char *diretor_meta(const char *n) { (void)n; return ""; }
const char *diretor_conhecido(const char *n) { (void)n; return ""; }
void col_chave_pasta(const ColFolder *pasta, char *dst, unsigned n) {
  snprintf(dst, n, "%s", pasta ? pasta->title : "");
}
void col_cor(const ColFolder *f, float *r, float *g, float *b) {
  (void)f; *r = 0.25f; *g = 0.55f; *b = 1.0f;
}
const ColFolder *col_folder(int i) { (void)i; return NULL; }
int col_n(void) { return 0; }
void col_nome_fonte(const ColSource *s, const char *manifesto, char *dst, unsigned n) {
  if (s && s->title[0]) snprintf(dst, n, "%s", s->title);
  else if (manifesto && manifesto[0]) snprintf(dst, n, "%s", manifesto);
  else if (dst && n) dst[0] = 0;
}
const ColFolder *col_por_catalogo(const char *base, const char *type, const char *id) {
  (void)base; (void)type; (void)id; return NULL;
}
unsigned col_revisao(void) { return 1u; }
int corviva_paleta(const char *chave, CorvivaPaleta *p) { (void)chave; (void)p; return 0; }

void ctxhold_cancelar(CtxHold *h) { if (h) memset(h, 0, sizeof *h); }
int ctxhold_evento(CtxHold *h, const SDL_Event *e, int celulaAceita) {
  (void)h; (void)e; (void)celulaAceita;
  return CTXH_NADA;
}
int ctxhold_passo(CtxHold *h, Uint32 agora, int feedback) {
  (void)h; (void)agora; (void)feedback; return 0;
}
int ctxlista_abrir(int idx, GfxRect r, const char *arte) {
  (void)idx; (void)r; (void)arte; return 0;
}
int ctxlista_indice(const char *imdb, long tmdb) {
  (void)tmdb; return cat_indice_por_imdb(imdb);
}

int cwo_data_curta(long long estreiaMs, long long agoraMs, int idioma, int maiusc,
                   char *dst, size_t cap) {
  (void)estreiaMs; (void)agoraMs; (void)idioma; (void)maiusc;
  if (dst && cap) dst[0] = 0;
  return 0;
}
char *dados_caminho(char *dst, unsigned tam, const char *nome) {
  (void)nome; if (dst && tam) dst[0] = 0; return NULL;
}
int dados_gravar(const char *nome, const char *conteudo) {
  (void)nome; (void)conteudo; return 0;
}

const char *desc_chave_tmdb(void) { return ""; }
int desc_colecao_inicial(const ColSource *fonte, const char *base, NvPerfilSessao sessao,
                         CatItem *itens, int limite, DescColecaoResultado *resultado) {
  (void)fonte; (void)base; (void)sessao; (void)itens; (void)limite;
  if (resultado) memset(resultado, 0, sizeof *resultado);
  return 1;
}
int desc_filme_visto(const CatItem *item) { return stub_visto_item(item); }
int desc_genero_obrigatorio(const char *base, const char *tipo, const char *id) {
  (void)base; (void)tipo; (void)id; return 0;
}
int desc_genero_opcoes(const char *base, const char *tipo, const char *id,
                       char (*out)[128], int max) {
  (void)base; (void)tipo; (void)id;
  int n = stub_gen_n < max ? stub_gen_n : max;
  for (int i = 0; i < n; i++) memcpy(out[i], stub_gen_ops[i], 128);
  return n;
}
const char *desc_genero_pt(const char *g) { return g ? g : ""; }
const char *desc_nome_catalogo(const char *base, const char *tipo, const char *id) {
  (void)base; (void)tipo; (void)id; return "";
}
static uint64_t stub_sessao = 1u;
static int stub_tmdb_pedidos = 0;
static long stub_tmdb_ultimo_id = 0;
static char stub_tmdb_ultimo_tipo[16];
uint64_t perfis_sessao_geracao(void) { return stub_sessao; }
int perfis_sessao_atual(uint64_t g) { return g == stub_sessao; }
void desc_pedir_titulo_tmdb(long tmdbId, const char *tipo) {
  stub_tmdb_pedidos++;
  stub_tmdb_ultimo_id = tmdbId;
  snprintf(stub_tmdb_ultimo_tipo, sizeof stub_tmdb_ultimo_tipo, "%s", tipo ? tipo : "");
}
int desc_vertudo_carregando(void) { return stub_desc_carregando; }
int desc_vertudo_erro(void) { return stub_desc_erro; }
static int stub_filtros;            /* pedidos de catalogo e o genero do ultimo */
static char stub_filtro_genero[128];
void desc_vertudo_filtro_desde(const char *base, const char *tipo, const char *catId,
                               const char *genre, int pagina) {
  (void)base; (void)tipo; (void)catId; (void)pagina;
  stub_filtros++;
  snprintf(stub_filtro_genero, sizeof stub_filtro_genero, "%s", genre ? genre : "");
}
int desc_vertudo_fim(void) { return stub_desc_fim; }
void desc_vertudo_fonte_desde(const ColSource *s, int pagina) { (void)s; (void)pagina; }
int desc_vertudo_item(int i, CatItem *dst) {
  if (i < 0 || i >= stub_desc_n || !dst) return 0;
  *dst = stub_desc_itens[i];
  return 1;
}
int desc_vertudo_item_bruto(int i, CatItem *dst) { return desc_vertudo_item(i, dst); }
static int stub_desc_pedidos;
void desc_vertudo_mais(void) { stub_desc_pedidos++; }
int desc_vertudo_n(void) { return stub_desc_n; }
int desc_vertudo_n_bruto(void) { return stub_desc_n; }
int desc_vertudo_pagina(void) { return 0; }
unsigned desc_vertudo_revisao(void) { return stub_desc_rev; }
int desc_vertudo_servidor_total(void) { return 0; }
int extras_mdblist_tem_chave(void) { return 0; }
int fil_tipo(const char *chave) { (void)chave; return 0; }
void fundo_desenhar_modo(int modo, GfxRect area, float raioPx, const char *arteUrl, float a) {
  (void)modo; (void)area; (void)raioPx; (void)arteUrl; (void)a;
}
int fundo_modo(void) { return 0; }

void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_arte_cover(GfxRect r, GLuint tex, float texAsp, float raioPx, int soTopo, float a) {
  (void)texAsp; (void)raioPx;
  if (spy_artes_n < 128) spy_artes[spy_artes_n++] = (SpyArte){ r, tex, a, soTopo };
}
void gfx_brilho_topo(GfxRect r, float raio, float alcance,
                     float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)alcance; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_esqueleto(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_degrade(GfxRect r, float raioPx, int horizontal, int n,
                 const float *pos, const unsigned *cor) {
  (void)raioPx; (void)n; (void)pos; (void)cor;
  if (spy_degrades_n < 32) spy_degrades[spy_degrades_n++] = (SpyDegrade){ r, horizontal };
}
GLuint gfx_desfocado(GLuint src, const char *chave) { (void)chave; return src; }
int gfx_efeitos_leves(void) { return 0; }
int gfx_efeitos_minimos(void) { return 0; }
void gfx_transformar(float ox, float oy, float s, float dx, float dy) { (void)ox; (void)oy; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
int gfx_transformado(void) { return 0; }
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alcance; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_sombra_caixa(GfxRect card, float raioPx, float dx, float dy, float blur, unsigned cor) {
  (void)raioPx;
  if (spy_sombras_n < 64) spy_sombras[spy_sombras_n++] = (SpySombra){ card, dx, dy, blur, cor, 1.0f };
}
void gfx_vidro_chip(GfxRect r, float raio, float fundo, float a) { (void)r; (void)raio; (void)fundo; (void)a; }
int desc_estudio_total(long tmdbId, int rede, int serie) { (void)tmdbId; (void)rede; (void)serie; return 0; }
int tex_cor_fundo(const char *caminho, float *r, float *g, float *b) { (void)caminho; (void)r; (void)g; (void)b; return 0; }
int tex_falhou(const char *caminho) { (void)caminho; return 0; }
float txt_bloco_centro_bruto(TxtEstilo estilo, const char *s, int r, int g, int b, float x, float y, float larg,
                             float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg; (void)alpha; (void)maxLinhas;
  return leading;
}
float gfx_escala(void) { return 1.0f; }
void gfx_escala_sair(float anterior) { (void)anterior; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)cr; (void)cg; (void)cb; (void)ca;
  if (spy_icones_n < 64) {
    spy_icones[spy_icones_n].r = r;
    snprintf(spy_icones[spy_icones_n].nome, sizeof spy_icones[spy_icones_n].nome,
             "%s", nome ? nome : "");
    spy_icones_n++;
  }
}
void gfx_logo(GfxRect r, GLuint tex, float a) { (void)r; (void)tex; (void)a; }
void gfx_recorte(float x, float y, float w, float h) {
  if (spy_recortes_n < 32) spy_recortes[spy_recortes_n++] = (GfxRect){ x, y, w, h };
}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  GfxRecorteAnt ant = { 0 };
  if (spy_recortes_n < 32) spy_recortes[spy_recortes_n++] = (GfxRect){ x, y, w, h };
  return ant;
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float focoArg, float parx, float pary,
              float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)focoArg; (void)parx; (void)pary;
  (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_sem_recorte(void) {}
void gfx_sombra_caixa_sob(GfxRect card, float raioPx, float dx, float dy, float blur,
                          unsigned cor, float alfaCartao) {
  (void)raioPx;
  if (spy_sombras_n < 64)
    spy_sombras[spy_sombras_n++] = (SpySombra){ card, dx, dy, blur, cor, alfaCartao };
}
void gfx_veu_base(GfxRect card, float raio, float fracao, float alfa) {
  (void)card; (void)raio; (void)fracao; (void)alfa;
}
void gfx_veu_css(GfxRect r, int borda, float curva, float fim, float a) {
  (void)r; (void)borda; (void)curva; (void)fim; (void)a;
}
void gfx_vidro_elevacao(GfxRect r, float focoArg, float a) {
  (void)r; (void)focoArg; (void)a;
}
void gfx_vidro_folha(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
void gfx_vidro_material(GfxRect r, float raio, float dens, float a) {
  (void)r; (void)raio; (void)dens; (void)a;
}
void gfx_vidro_painel(GfxRect r, float raio, float fundo, float a) {
  (void)r; (void)raio; (void)fundo; (void)a;
}
void gfx_vidro_pilula_cheia(GfxRect r, float raio, float focoArg, float a) {
  (void)r; (void)raio; (void)focoArg; (void)a;
}
int gfx_vidro_tinta(float focoArg) { (void)focoArg; return 255; }

int home_vitrine_arte(const CatItem *ci, float alfa) { (void)ci; (void)alfa; return 0; }
int home_vitrine_arte_pronta(const CatItem *ci) { (void)ci; return 0; }
void home_vitrine_cartao(const CatItem *ci, GfxRect base, GfxRect card,
                         float alfa, int redonda, float focoArg) {
  (void)ci; (void)base; (void)card; (void)alfa; (void)redonda; (void)focoArg;
}
int home_vitrine_layout(void) { return 0; }
void home_vitrine_medida(float *w, float *h, float *passo, float *rotH, int redonda) {
  (void)redonda;
  if (w) *w = 206.0f;
  if (h) *h = 309.0f;
  if (passo) *passo = 232.0f;
  if (rotH) *rotH = 44.0f;
}
float home_vitrine_texto(const CatItem *ci, float topo, float teto, float alfa) {
  (void)ci; (void)topo; (void)teto; (void)alfa; return 0.0f;
}
float home_vitrine_topo(float filH) { (void)filH; return 400.0f; }

int imdbnota_obter(const char *identity, int catalogRating, int series) {
  (void)identity; (void)series; return catalogRating;
}
const char *marca_stream_logo(const MarcaStream *m) { (void)m; return ""; }
static const char *stub_trakt = "";
const char *nuvem_trakt_cliente(void) { return stub_trakt; }

void ponteiro_alvo(float x, float y, float w, float h,
                   PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (spy_alvos_n < 128)
    spy_alvos[spy_alvos_n++] = (SpyAlvo){ { x, y, w, h }, focar, ativar, a, b };
}
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1,
                         PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  (void)y0; (void)y1;
  ponteiro_alvo(x, y, w, h, focar, ativar, a, b);
}
int ponteiro_mouse(void) { return 0; }

const char *posterprov_card_addon(const char *origem, const char *imdb, long tmdb,
                                  const char *tipo, const char *orig) {
  (void)origem; (void)imdb; (void)tmdb; (void)tipo; return orig ? orig : "";
}
const char *posterprov_card_formato(const char *origem, const char *imdb, long tmdb,
                                    const char *tipo, const char *orig, int landscape) {
  (void)origem; (void)imdb; (void)tmdb; (void)tipo; (void)landscape; return orig ? orig : "";
}
void prog_chave(char *dst, unsigned n, const char *contentId, int temporada, int episodio) {
  snprintf(dst, n, "%s:%d:%d", contentId ? contentId : "", temporada, episodio);
}
int prog_por_chave(const char *chave, ProgRegistro *saida) {
  (void)chave; (void)saida; return 0;
}
int ptv_gpu_fraca_atual(void) { return 0; }

int salvos_perfil_atual(void) { return 0; }
int salvos_tem(const char *imdb) {
  if (!imdb || !imdb[0]) return 0;
  for (int i = 0; i < stub_salvos_n; i++) {
    if (!strcmp(stub_salvos_imdb[i], imdb)) return 1;
  }
  return 0;
}
int salvos_definir(const CatItem *ci, int salvo) {
  stub_salvos_chamadas++;
  if (!ci || !ci->imdb[0]) return 0;
  for (int i = 0; i < stub_salvos_n; i++) {
    if (!strcmp(stub_salvos_imdb[i], ci->imdb)) {
      if (!salvo) {
        stub_salvos_imdb[i][0] = 0;
        if (i + 1 < stub_salvos_n)
          memmove(stub_salvos_imdb[i], stub_salvos_imdb[i + 1],
                  (size_t)(stub_salvos_n - i - 1) * sizeof stub_salvos_imdb[0]);
        stub_salvos_n--;
      }
      return 1;
    }
  }
  if (salvo && stub_salvos_n < 32) {
    snprintf(stub_salvos_imdb[stub_salvos_n++], sizeof stub_salvos_imdb[0], "%s", ci->imdb);
    return 1;
  }
  return 0;
}

int servidores_conectado(void) { return 0; }
int servidores_info(const char *id, const char *tipo, SrvAchado *info) {
  (void)id; (void)tipo; (void)info; return 0;
}
int servidores_bibliotecas(CatFileira *fils, int max) { (void)fils; (void)max; return 0; }

TxtEstilo sinopse_estilo(TxtEstilo original) { return original; }
float sinopse_entrelinha(TxtEstilo original, float leading) { (void)original; return leading; }
float sinopse_bloco_corta(TxtEstilo original, const char *texto, int r, int g, int b,
                          float x, float y, float larg, float leading,
                          float alpha, int maxLinhas) {
  (void)original; (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg; (void)alpha;
  spy_texto_registrar(texto);
  return leading * (float)(maxLinhas > 0 ? maxLinhas : 1);
}

static GLuint tex_id_por_url(const char *caminho) {
  if (!caminho || !caminho[0]) return 0u;
  unsigned h = 5381u;
  for (const unsigned char *p = (const unsigned char *)caminho; *p; p++)
    h = ((h << 5) + h) + *p;
  return (GLuint)((h & 0x7FFFu) + 1u);
}
float tex_aspecto(const char *caminho) {
  if (!caminho || !caminho[0]) return 0.0f;
  if (strstr(caminho, "logo")) return 2.8f;
  if (strstr(caminho, "backdrop")) return 16.0f / 9.0f;
  return 2.0f / 3.0f;
}
int tex_marca_escura(const char *caminho) { (void)caminho; return 0; }
int tex_logo_tom_unico(const char *caminho) { (void)caminho; return 1; }
int tex_luminancia(const char *caminho) { (void)caminho; return 0; }
GLuint tex_obter_hero(const char *caminho) { return tex_id_por_url(caminho); }
GLuint tex_obter_larg(const char *caminho, float largLayout) {
  (void)largLayout;
  return tex_id_por_url(caminho);
}
GLuint tex_obter_logo_larg(const char *caminho, float largLayout) {
  (void)largLayout;
  if (!stub_logo_tex_disponivel) return 0u;
  return tex_id_por_url(caminho);
}
void tex_orcamento_info(int *mb, long *memTotal, int *fixo, int *slots) {
  if (mb) *mb = 256;
  if (memTotal) *memTotal = 2048;
  if (fixo) *fixo = 0;
  if (slots) *slots = 512;
}

static TxtLinha txt_medir(const char *s, float maxW) {
  TxtLinha l = { .h = 26, .ph = 26 };
  int len = s ? (int)strlen(s) : 0;
  int w = len * 11;
  if (maxW > 0.0f && (float)w > maxW) w = (int)maxW;
  l.w = w;
  l.pw = w;
  return l;
}
TxtEstilo txt_papel(int corpo, int peso) { (void)corpo; (void)peso; return TXT_HERO_META; }
int txt_largura(TxtEstilo estilo, const char *s) { (void)estilo; return (int)txt_medir(s, 0.0f).w; }
TxtLinha txt_linha(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  spy_texto_registrar(s);
  return txt_medir(s, 0.0f);
}
TxtLinha txt_linha_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  return txt_linha(estilo, s, r, g, b, a);
}
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                         int a, float maxW) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  spy_texto_registrar(s);
  return txt_medir(s, maxW);
}
TxtLinha txt_linha_corta_bruta(TxtEstilo estilo, const char *s, int r, int g, int b,
                               int a, float maxW) {
  return txt_linha_corta(estilo, s, r, g, b, a, maxW);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) {
  (void)l; (void)x; (void)y; (void)alpha;
}
void txt_desenhar_tom(TxtLinha l, float x, float y, float cr, float cg, float cb, float alpha) {
  (void)l; (void)x; (void)y; (void)cr; (void)cg; (void)cb; (void)alpha;
}
void txt_desenhar_rect(TxtLinha l, GfxRect r, float cr, float cg, float cb, float alpha) {
  (void)l; (void)r; (void)cr; (void)cg; (void)cb; (void)alpha;
}
float txt_bloco(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg;
  if (alpha > 0.0f) spy_texto_registrar(s);
  int linhas = maxLinhas > 0 ? maxLinhas : 2;
  return leading * (float)linhas;
}
float txt_bloco_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  return txt_bloco(estilo, s, r, g, b, x, y, larg, leading, alpha, maxLinhas);
}
float txt_bloco_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  return txt_bloco(estilo, s, r, g, b, x, y, larg, leading, alpha, maxLinhas);
}
float txt_bloco_corta_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                            float x, float y, float larg, float leading, float alpha,
                            int maxLinhas) {
  return txt_bloco(estilo, s, r, g, b, x, y, larg, leading, alpha, maxLinhas);
}
int vistocont_contar(const VcEntrada *e, int n, int *vistos) {
  (void)e; (void)n; if (vistos) *vistos = 0; return 0;
}

/* --- Helpers de fixture --- */
static void montar_itens_teste(int n, const char *tipo) {
  stub_desc_n = n;
  stub_desc_rev++;
  for (int i = 0; i < n; i++) {
    CatItem *it = &stub_desc_itens[i];
    memset(it, 0, sizeof *it);
    snprintf(it->imdb, sizeof it->imdb, "tt%07d", i + 1);
    snprintf(it->tipo, sizeof it->tipo, "%s", tipo);
    snprintf(it->titulo, sizeof it->titulo, "Titulo %d", i + 1);
    snprintf(it->meta, sizeof it->meta, "%d · 2h", 2020 + (i % 5));
    snprintf(it->genero, sizeof it->genero, "Drama, Ação");
    snprintf(it->sinopse, sizeof it->sinopse, "Sinopse original do titulo %d.", i + 1);
    snprintf(it->poster, sizeof it->poster, "https://img.example/poster_%d.jpg", i + 1);
    snprintf(it->backdrop, sizeof it->backdrop, "https://img.example/backdrop_%d.jpg", i + 1);
    snprintf(it->logo, sizeof it->logo, "https://img.example/logo_%d.png", i + 1);
    it->nota = 81 + (i % 9);
  }
}

static void enviar_tecla(SDL_Keycode sym) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = sym;
  vertudo_evento(&e);
}

static void resetar_fixtures(void) {
  stub_reduzido = 0;
  stub_vidro = 1;
  stub_abas_estilo = 0;
  stub_colecao_exibicao = 0;
  stub_desc_fim = 1;
  stub_desc_carregando = 0;
  stub_desc_erro = 0;
  stub_cat_n = 0;
  stub_cat_rev = 1u;
  memset(stub_vistos, 0, sizeof stub_vistos);
  stub_salvos_n = 0;
  stub_salvos_chamadas = 0;
  stub_cat_lista_chamadas = 0;
  stub_gen_n = 0;
  stub_logo_tex_disponivel = 1;
  fake_ticks = 1000u;
  spy_limpar();
}

/* 1. Geometria 5 colunas (206x309 -> 222x334), chips, recorte y=1032, fade e clamp parcial. */
static void teste_geometria_e_clamp_parcial(void) {
  resetar_fixtures();
  montar_itens_teste(7, "series"); /* 5 na linha 0 + 2 na linha 1 (grade parcial) */
  stub_gen_n = 3;
  snprintf(stub_gen_ops[0], 128, "Action");
  snprintf(stub_gen_ops[1], 128, "Comedy");
  snprintf(stub_gen_ops[2], 128, "Drama");

  vertudo_abrir("https://cinemeta.example", "series", "top", "Top rated");
  assert(vertudo_aberta());
  assert(vtB8Ativo());
  assert(vtB8Cols() == 5);
  assert(atualizarGrade() == 7);

  /* Chips (120, 140) 1160x56 e Painel (1320, 140) 552x892. */
  GfxRect chips = vtB8ChipsRect();
  assert(approx(chips.x, 120.0f, 0.01f));
  assert(approx(chips.y, 140.0f, 0.01f));
  assert(approx(chips.w, 1160.0f, 0.01f));
  assert(approx(chips.h, 56.0f, 0.01f));

  GfxRect pan = vtB8PanRect();
  assert(approx(pan.x, 1320.0f, 0.01f));
  assert(approx(pan.y, 140.0f, 0.01f));
  assert(approx(pan.w, 552.0f, 0.01f));
  assert(approx(pan.h, 892.0f, 0.01f));

  /* Grade 5 colunas: x=120+232c, y=236+396r, cartaz 206x309. */
  assert(approx(vtB8X0(), 120.0f, 0.01f));
  assert(approx(vtB8GradeY(), 236.0f, 0.01f));
  for (int i = 0; i < 7; i++) {
    int c = i % 5, r = i / 5;
    assert(celCol[i] == c && celLin[i] == r);
    assert(approx(celX[i], 232.0f * (float)c, 0.01f));
    assert(approx(celY[i], 396.0f * (float)r, 0.01f));
    assert(approx(celW[i], 206.0f, 0.01f));
    assert(approx(celH[i], 309.0f, 0.01f));
  }

  /* Cartaz em foco: 206x309 -> 222x334 (1.08x), sem cortar 1a ou ultima coluna. */
  GfxRect col0 = { 120.0f, 236.0f, 206.0f, 309.0f };
  GfxRect col0F = vtB8CartazFocoRect(col0, 1.0f, 0);
  assert(approx(col0F.w, 222.0f, 0.01f));
  assert(approx(col0F.h, 334.0f, 0.01f));
  assert(col0F.x >= 0.0f); /* 112 >= 0, nao corta na esquerda */

  GfxRect col4 = { 120.0f + 4.0f * 232.0f, 236.0f, 206.0f, 309.0f };
  GfxRect col4F = vtB8CartazFocoRect(col4, 1.0f, 0);
  assert(approx(col4F.w, 222.0f, 0.01f));
  assert(approx(col4F.h, 334.0f, 0.01f));
  assert(col4F.x + col4F.w <= VT_B8_CORTE_W); /* 1262 <= 1300 */
  assert(col4F.x + col4F.w < pan.x);          /* nao invade painel em 1320 */

  /* Movimento reduzido: mantem 1.0x (206x309) usando peso para contraste. */
  GfxRect col0Red = vtB8CartazFocoRect(col0, 1.0f, 1);
  assert(approx(col0Red.x, col0.x, 0.01f));
  assert(approx(col0Red.y, col0.y, 0.01f));
  assert(approx(col0Red.w, 206.0f, 0.01f));
  assert(approx(col0Red.h, 309.0f, 0.01f));

  /* Progressao Faixa06 do foco: 160ms normal (ENTRA06), 120ms reduzido (LINEAR06). */
  vtFocoFaixasLimpar();
  float p0 = vtFocoFaixaPeso(&stub_desc_itens[0], 1000u, 0, 0);
  assert(approx(p0, 0.0f, 0.001f));
  float pMid = vtFocoFaixaPeso(&stub_desc_itens[0], 1080u, 1, 0);
  assert(approx(pMid, 0.0f, 0.001f)); /* alvo06 inicia no 1o frame em foco */
  float pHalf = vtFocoFaixaPeso(&stub_desc_itens[0], 1160u, 1, 0);
  assert(pHalf > 0.5f && pHalf < 1.0f);
  float pDone = vtFocoFaixaPeso(&stub_desc_itens[0], 1240u, 1, 0);
  assert(approx(pDone, 1.0f, 0.001f));

  vtFocoFaixasLimpar();
  (void)vtFocoFaixaPeso(&stub_desc_itens[1], 2000u, 0, 1);
  (void)vtFocoFaixaPeso(&stub_desc_itens[1], 2000u, 1, 1);
  float pr60 = vtFocoFaixaPeso(&stub_desc_itens[1], 2060u, 1, 1);
  assert(approx(pr60, 0.5f, 0.01f));
  float pr120 = vtFocoFaixaPeso(&stub_desc_itens[1], 2120u, 1, 1);
  assert(approx(pr120, 1.0f, 0.001f));

  /* Desenho real verifica recorte em y=1032, ausencia de fade sem overflow,
   * cartaz focado desenhado em 222x334 e sombras de foco sem alterar passo da grade. */
  anim = 1.0f;
  vertudo_atualizar(0.016f, 2500u);
  vertudo_desenhar(2500u);
  spy_limpar();
  vertudo_desenhar(2660u); /* 160ms depois: foco assentado em peso=1.0 */
  assert(spy_recortes_n > 0);
  assert(approx(spy_recortes[0].y + spy_recortes[0].h, 1032.0f, 0.5f));
  /* B8-01 (yRxT0, 22/12): profundidade 0,30 blur 50 e halo claro blur 44 no
   * cartaz focado; o painel nao tem sombra. */
  assert(spy_sombras_n == 2);
  {
    int fundo = 0, halo = 0;
    for (int i = 0; i < spy_sombras_n; i++) {
      if (!approx(spy_sombras[i].r.w, 222.0f, 0.5f)) continue;
      if (approx(spy_sombras[i].dy, 30.0f, 0.1f) && approx(spy_sombras[i].blur, 50.0f, 0.1f)) fundo++;
      if (approx(spy_sombras[i].dy, 0.0f, 0.1f) && approx(spy_sombras[i].blur, 44.0f, 0.1f)) halo++;
    }
    assert(fundo == 1 && halo == 1);
  }
  {
    int achouCartaz222 = 0;
    for (int i = 0; i < spy_artes_n; i++) {
      if (!spy_artes[i].soTopo && approx(spy_artes[i].r.w, 222.0f, 0.5f) &&
          approx(spy_artes[i].r.h, 334.0f, 0.5f))
        achouCartaz222 = 1;
    }
    assert(achouCartaz222);
  }
  /* 2 linhas (236 + 705 + 56 = 997 <= 1032) e fim=1 -> sem fade inferior na grade. */
  int teveFadeInferior = 0;
  for (int i = 0; i < spy_degrades_n; i++) {
    if (!spy_degrades[i].horiz && approx(spy_degrades[i].r.y, 992.0f, 0.5f))
      teveFadeInferior = 1;
  }
  assert(!teveFadeInferior);

  /* Com mais linhas abaixo de y=1032 (15 itens = 3 linhas), o fade 992..1032 aparece. */
  montar_itens_teste(15, "series");
  atualizarGrade();
  spy_limpar();
  vertudo_desenhar(2600u);
  for (int i = 0; i < spy_degrades_n; i++) {
    if (!spy_degrades[i].horiz && approx(spy_degrades[i].r.y, 992.0f, 0.5f) &&
        approx(spy_degrades[i].r.h, 40.0f, 0.5f))
      teveFadeInferior = 1;
  }
  assert(teveFadeInferior);

  /* Voltar para grade parcial de 7 itens e validar clamp de navegacao. */
  montar_itens_teste(7, "series");
  vertudo_abrir("https://cinemeta.example", "series", "top", "Top rated");
  assert(atualizarGrade() == 7 && foco == 0);

  /* LEFT na col 0 abre barra lateral. */
  (void)vertudo_pediu_menu();
  enviar_tecla(SDLK_LEFT);
  assert(vertudo_pediu_menu() == 1);
  assert(foco == 0);

  /* Caminhar ate col 4 (indice 4). */
  for (int k = 0; k < 4; k++) enviar_tecla(SDLK_RIGHT);
  assert(foco == 4 && !panAcaoFoco);

  /* RIGHT na ultima coluna entra nas acoes do painel (sem saltar para linha 1). */
  enviar_tecla(SDLK_RIGHT);
  assert(panAcaoFoco == 1 && panAcao == VT_PAN_ACAO_PLAY && foco == 4);

  /* LEFT no Play devolve foco exato ao cartaz 4. */
  enviar_tecla(SDLK_LEFT);
  assert(panAcaoFoco == 0 && foco == 4);

  /* DOWN da col 4 para linha parcial (indices 5..6) faz clamp na ultima coluna existente (6). */
  enviar_tecla(SDLK_DOWN);
  assert(foco == 6 && celLin[foco] == 1 && celCol[foco] == 1);

  /* RIGHT no ultimo item da linha parcial entra nas acoes do painel. */
  enviar_tecla(SDLK_RIGHT);
  assert(panAcaoFoco == 1 && panAcao == VT_PAN_ACAO_PLAY && foco == 6);
  enviar_tecla(SDLK_LEFT);
  assert(panAcaoFoco == 0 && foco == 6);

  /* LEFT para indice 5 e DOWN na ultima linha permanece em 5 (sem salto lateral). */
  enviar_tecla(SDLK_LEFT);
  assert(foco == 5);
  enviar_tecla(SDLK_DOWN);
  assert(foco == 5);

  /* LEFT na col 0 da linha 1 abre barra lateral. */
  enviar_tecla(SDLK_LEFT);
  assert(vertudo_pediu_menu() == 1);
}

/* 2. B8-M1: painel06 normal/reduzido, redirecionamento no meio e descarte de download antigo. */
static void teste_b8_m1_e_descarte_download(void) {
  resetar_fixtures();
  montar_itens_teste(7, "movie");
  vertudo_abrir("https://cinemeta.example", "movie", "popular", "Popular");
  anim = 1.0f;

  /* --- Modo normal (160ms): A -> B --- */
  stub_reduzido = 0;
  vtPainelZerar();
  vtPainelSelecionar(&stub_desc_itens[0], 0, 1000u, 0);
  assert(panB8.valido && !panB8.emTransicao);
  assert(approx(panB8.alphaNovoArte, 1.0f, 0.001f));
  assert(approx(panB8.escalaVisivel, 1.08f, 0.001f));
  assert(panB8.textoItem == &panB8.novoItem && !strcmp(panB8.textoItem->imdb, "tt0000001"));

  foco = 0;
  vertudo_desenhar(1000u);   // A assentado na tela

  uint32_t seqA = panB8.pedidoSeq;
  vtPainelSelecionar(&stub_desc_itens[1], 1, 2000u, 0);
  assert(panB8.emTransicao && panB8.pedidoSeq != seqA);
  assert(approx(panB8.alphaAntArte, 1.0f, 0.001f));
  assert(approx(panB8.alphaNovoArte, 0.0f, 0.001f));
  assert(approx(panB8.antEscala, 1.08f, 0.001f));
  assert(approx(panB8.escalaVisivel, 1.0f, 0.001f));
  assert(approx(panB8.amostra.alphaTexto, 1.0f, 0.001f));
  assert(panB8.amostra.textoNovo == 0);
  assert(!strcmp(panB8.textoItem->imdb, "tt0000001"));

  /* dt = 40ms: texto antigo saindo (0.5), arte 25%. */
  vtPainelAmostra(2040u, 0);
  assert(approx(panB8.alphaNovoArte, 0.25f, 0.005f));
  assert(approx(panB8.alphaAntArte, 0.75f, 0.005f));
  assert(approx(panB8.amostra.alphaTexto, 0.5f, 0.005f));
  assert(panB8.amostra.textoNovo == 0);
  assert(!strcmp(panB8.textoItem->imdb, "tt0000001"));

  /* Verificar no desenho real: a arte antiga segue inteira por baixo, a nova sobe por
   * cima (180 ms) e a pilula ainda esta em "1 de 7". */
  foco = 1;
  spy_limpar();
  anim_dt_quadro = 0.045f;
  vertudo_desenhar(2040u);
  anim_dt_quadro = 0.0f;
  assert(spy_texto_contem("1 de 7") && !spy_texto_contem("2 de 7"));
  {
    int achouAnt = 0, achouNovo = 0;
    GLuint texA = tex_id_por_url(stub_desc_itens[0].backdrop);
    GLuint texB = tex_id_por_url(stub_desc_itens[1].backdrop);
    for (int i = 0; i < spy_artes_n; i++) {
      if (spy_artes[i].soTopo && spy_artes[i].tex == texA && approx(spy_artes[i].alpha, 1.0f, 0.02f))
        achouAnt = 1;
      if (spy_artes[i].soTopo && spy_artes[i].tex == texB && approx(spy_artes[i].alpha, 0.25f, 0.02f))
        achouNovo = 1;
    }
    assert(achouAnt && achouNovo);
  }

  /* dt = 80ms: ponto exato de troca p.textoNovo = 1 com alphaTexto = 0. */
  vtPainelAmostra(2080u, 0);
  assert(approx(panB8.alphaNovoArte, 0.5f, 0.005f));
  assert(approx(panB8.amostra.alphaTexto, 0.0f, 0.005f));
  assert(panB8.amostra.textoNovo == 1);
  assert(!strcmp(panB8.textoItem->imdb, "tt0000002"));

  /* dt = 120ms: texto novo entrando (0.5), desenho mostra "2 de 7". */
  spy_limpar();
  vertudo_desenhar(2120u);
  assert(panB8.amostra.textoNovo == 1);
  assert(approx(panB8.amostra.alphaTexto, 0.5f, 0.005f));
  assert(spy_texto_contem("2 de 7") && !spy_texto_contem("1 de 7"));

  /* dt = 160ms: concluido em B com escala 1.08. */
  vtPainelAmostra(2160u, 0);
  assert(!panB8.emTransicao);
  assert(approx(panB8.alphaNovoArte, 1.0f, 0.001f));
  assert(approx(panB8.escalaVisivel, 1.08f, 0.001f));
  assert(approx(panB8.amostra.alphaTexto, 1.0f, 0.001f));
  assert(!strcmp(panB8.textoItem->imdb, "tt0000002"));

  /* --- Modo reduzido (120ms, sem zoom/escala = 1.0) --- */
  stub_reduzido = 1;
  vtPainelSelecionar(&stub_desc_itens[2], 2, 3000u, 1);
  assert(panB8.emTransicao);
  assert(approx(panB8.escalaVisivel, 1.0f, 0.001f));
  assert(approx(panB8.antEscala, 1.0f, 0.001f));
  vtPainelAmostra(3030u, 1);
  assert(approx(panB8.alphaNovoArte, 0.25f, 0.005f));
  assert(approx(panB8.amostra.alphaTexto, 0.5f, 0.005f));
  assert(panB8.amostra.textoNovo == 0);
  assert(approx(panB8.escalaVisivel, 1.0f, 0.001f));
  vtPainelAmostra(3060u, 1);
  assert(approx(panB8.alphaNovoArte, 0.5f, 0.005f));
  assert(approx(panB8.amostra.alphaTexto, 0.0f, 0.005f));
  assert(panB8.amostra.textoNovo == 1);
  assert(approx(panB8.escalaVisivel, 1.0f, 0.001f));
  vtPainelAmostra(3120u, 1);
  assert(!panB8.emTransicao);
  assert(approx(panB8.alphaNovoArte, 1.0f, 0.001f));
  assert(approx(panB8.escalaVisivel, 1.0f, 0.001f));

  /* --- Redirecionamento 1: A -> B interrompido antes da metade (dt=50ms) para C --- */
  stub_reduzido = 0;
  vtPainelZerar();
  vtPainelSelecionar(&stub_desc_itens[0], 0, 4000u, 0);
  vtPainelSelecionar(&stub_desc_itens[1], 1, 4100u, 0);
  uint32_t seqB = panB8.pedidoSeq;
  vtPainelAmostra(4150u, 0);
  float textoAntes = panB8.amostra.alphaTexto; /* 0.375 */
  assert(approx(textoAntes, 0.375f, 0.01f) && panB8.amostra.textoNovo == 0);

  vtPainelSelecionar(&stub_desc_itens[2], 2, 4150u, 0);
  assert(panB8.emTransicao && panB8.redirecionado && !panB8.textoMesmo);
  assert(panB8.pedidoSeq != seqB);
  /* Sem salto: continua a saida de A exatamente de 0.375 -> 0. */
  assert(!strcmp(panB8.textoItem->imdb, "tt0000001"));
  assert(approx(panB8.amostra.alphaTexto, textoAntes, 0.01f));
  vtPainelAmostra(4230u, 0); /* dt=80ms: troca para C em alpha 0 */
  assert(panB8.amostra.textoNovo == 1 && !strcmp(panB8.textoItem->imdb, "tt0000003"));
  assert(approx(panB8.amostra.alphaTexto, 0.0f, 0.005f));
  vtPainelAmostra(4310u, 0); /* dt=160ms: assentado em C */
  assert(!panB8.emTransicao && !strcmp(panB8.textoItem->imdb, "tt0000003"));
  assert(approx(panB8.escalaVisivel, 1.08f, 0.001f));

  /* --- Redirecionamento 2: A -> B interrompido antes da metade (dt=50ms) voltando para A --- */
  vtPainelZerar();
  vtPainelSelecionar(&stub_desc_itens[0], 0, 5000u, 0);
  vtPainelSelecionar(&stub_desc_itens[1], 1, 5100u, 0);
  vtPainelAmostra(5150u, 0);
  float alphaArteA = panB8.alphaAntArte; /* 0.6875 */
  float alphaTxtA = panB8.amostra.alphaTexto; /* 0.375 */
  vtPainelSelecionar(&stub_desc_itens[0], 0, 5150u, 0);
  assert(panB8.redirecionado && panB8.textoMesmo == 1);
  assert(!strcmp(panB8.textoItem->imdb, "tt0000001")); /* nunca pisca texto de B */
  assert(approx(panB8.amostra.alphaTexto, alphaTxtA, 0.01f));
  assert(approx(panB8.alphaNovoArte, alphaArteA, 0.01f));
  vtPainelAmostra(5230u, 0);
  assert(!strcmp(panB8.textoItem->imdb, "tt0000001") && panB8.amostra.alphaTexto > alphaTxtA);
  vtPainelAmostra(5310u, 0);
  assert(!panB8.emTransicao && approx(panB8.alphaNovoArte, 1.0f, 0.001f));

  /* --- Redirecionamento 3: A -> B interrompido depois da metade (dt=110ms) para C --- */
  vtPainelZerar();
  vtPainelSelecionar(&stub_desc_itens[0], 0, 6000u, 0);
  vtPainelSelecionar(&stub_desc_itens[1], 1, 6100u, 0);
  vtPainelAmostra(6210u, 0);
  float alphaTxtB = panB8.amostra.alphaTexto; /* 0.375 */
  float escB = panB8.escalaVisivel;
  assert(panB8.amostra.textoNovo == 1 && !strcmp(panB8.textoItem->imdb, "tt0000002"));
  vtPainelSelecionar(&stub_desc_itens[2], 2, 6210u, 0);
  assert(panB8.redirecionado && !panB8.textoMesmo);
  assert(!strcmp(panB8.textoItem->imdb, "tt0000002")); /* preserva B visivel sem salto */
  assert(approx(panB8.amostra.alphaTexto, alphaTxtB, 0.01f));
  assert(approx(panB8.antEscala, escB, 0.005f));
  vtPainelAmostra(6370u, 0);
  assert(!panB8.emTransicao && !strcmp(panB8.textoItem->imdb, "tt0000003"));

  /* --- Wraparound uint32_t do relogio --- */
  vtPainelZerar();
  vtPainelSelecionar(&stub_desc_itens[0], 0, UINT32_MAX - 100u, 0);
  vtPainelSelecionar(&stub_desc_itens[1], 1, UINT32_MAX - 40u, 0);
  vtPainelAmostra(40u, 0); /* dt = 81ms apos wrap */
  assert(panB8.amostra.textoNovo == 1);
  vtPainelAmostra(120u, 0); /* dt = 161ms apos wrap */
  assert(!panB8.emTransicao && !strcmp(panB8.textoItem->imdb, "tt0000002"));

  /* --- Descarte de download antigo ao mudar foco --- */
  vtPainelZerar();
  foco = 0;
  vtPainelSincronizar(7000u);
  uint32_t pedItem0 = panB8.pedidoSeq;

  /* Usuario pressiona seta direita -> invalida pedido imediatamente no evento. */
  enviar_tecla(SDLK_RIGHT);
  assert(foco == 1);
  assert(panB8.pedidoSeq != pedItem0);

  CatItem atrasado0 = stub_desc_itens[0];
  snprintf(atrasado0.sinopse, sizeof atrasado0.sinopse, "SINOPSE_VELHA_DO_ITEM_0");
  assert(vtPainelAplicarDados(pedItem0, &atrasado0) == 0);

  /* Sincroniza para item 1 e tenta aplicar dados velhos de 0 (com seq velho E com seq atual). */
  vtPainelSincronizar(7020u);
  uint32_t pedItem1 = panB8.pedidoSeq;
  assert(vtPainelAplicarDados(pedItem0, &atrasado0) == 0);
  assert(vtPainelAplicarDados(pedItem1, &atrasado0) == 0); /* chave nao bate */
  assert(!strstr(panB8.novoItem.sinopse, "SINOPSE_VELHA_DO_ITEM_0"));

  /* Dados validos do item 1 com seq atual sao aceitos sem reiniciar transicao. */
  CatItem atualizado1 = stub_desc_itens[1];
  snprintf(atualizado1.sinopse, sizeof atualizado1.sinopse, "SINOPSE_NOVA_DO_ITEM_1");
  assert(vtPainelAplicarDados(pedItem1, &atualizado1) == 1);
  assert(!strcmp(panB8.novoItem.sinopse, "SINOPSE_NOVA_DO_ITEM_1"));

  /* Fallback sem textura de logo mantem caixa de 94px e desenha titulo em texto. */
  stub_logo_tex_disponivel = 0;
  spy_limpar();
  vertudo_desenhar(7200u);
  assert(spy_texto_contem("Titulo 2"));
  assert(spy_texto_contem("Reproduzir") && spy_texto_contem("Detalhes"));
}

/* 3. Acoes Play/Details/+, ausencia de "COLECAO" em fileiras e retorno/preservacao. */
static void teste_acoes_rotulos_e_retorno(void) {
  resetar_fixtures();
  montar_itens_teste(7, "series");
  vertudo_abrir("https://cinemeta.example", "series", "top", "Top rated");
  anim = 1.0f;

  /* Fileira de series (!collection): nunca exibe "COLECAO". */
  assert(!strcmp(vtOrigemRotulo(), "Séries"));
  assert(strcmp(rotuloGrupo(), "COLEÇÃO") != 0);
  spy_limpar();
  vertudo_atualizar(0.016f, 1000u);
  vertudo_desenhar(1000u);
  assert(spy_texto_contem("Séries · 7 títulos"));
  assert(!spy_texto_contem("COLEÇÃO"));

  /* Fileira de filmes (!collection). */
  montar_itens_teste(1, "movie");
  vertudo_abrir("https://cinemeta.example", "movie", "top", "Top Movies");
  assert(!strcmp(vtOrigemRotulo(), "Filmes"));
  assert(strcmp(rotuloGrupo(), "COLEÇÃO") != 0);
  spy_limpar();
  vertudo_desenhar(1100u);
  assert(spy_texto_contem("Filmes · 1 título"));
  assert(!spy_texto_contem("COLEÇÃO"));

  /* Lista Nuvio (collection->local = 1, B8-02): foco inicial no 1o cartaz,
   * rotulo "Lista do Nuvio", nunca "COLECAO". */
  montar_itens_teste(7, "movie");
  ColSource fontes[2];
  memset(fontes, 0, sizeof fontes);
  snprintf(fontes[0].base, sizeof fontes[0].base, "https://nuvio.example");
  snprintf(fontes[0].type, sizeof fontes[0].type, "movie");
  snprintf(fontes[0].catId, sizeof fontes[0].catId, "marvel");
  snprintf(fontes[0].title, sizeof fontes[0].title, "Filmes");
  snprintf(fontes[1].base, sizeof fontes[1].base, "https://nuvio.example");
  snprintf(fontes[1].type, sizeof fontes[1].type, "series");
  snprintf(fontes[1].catId, sizeof fontes[1].catId, "marvel_tv");
  snprintf(fontes[1].title, sizeof fontes[1].title, "Séries");

  ColFolder listaNuvio;
  memset(&listaNuvio, 0, sizeof listaNuvio);
  snprintf(listaNuvio.title, sizeof listaNuvio.title, "Marvel");
  snprintf(listaNuvio.group, sizeof listaNuvio.group, "Lists");
  listaNuvio.local = 1;
  listaNuvio.sources = fontes;
  listaNuvio.nSources = 2;

  vertudo_colecao(&listaNuvio);
  assert(cpAtivo() && !vtB8Ativo());   /* na TV a colecao tem a pagina dela (colecaopag.inc) */
  assert(tabFocus == 0 && foco == 0);
  assert(!strcmp(vtOrigemRotulo(), "Lista do Nuvio"));
  assert(strcmp(rotuloGrupo(), "COLEÇÃO") != 0);
  spy_limpar();
  vertudo_atualizar(0.016f, 1200u);
  vertudo_desenhar(1200u);
  assert(!spy_texto_contem("COLEÇÃO"));

  /* Lista Trakt e Colecao real. */
  ColFolder listaTrakt = listaNuvio;
  listaTrakt.local = 0;
  snprintf(fontes[0].prov, sizeof fontes[0].prov, "trakt");
  vertudo_colecao(&listaTrakt);
  assert(!strcmp(vtOrigemRotulo(), "Lista do Trakt"));

  ColFolder colReal = listaNuvio;
  colReal.local = 0;
  fontes[0].prov[0] = 0;
  snprintf(colReal.group, sizeof colReal.group, "Film Collections");
  vertudo_colecao(&colReal);
  assert(!strcmp(vtOrigemRotulo(), "Coleção"));

  /* Acoes do painel via D-pad: Play -> vertudo_pediu_reproduzir(), Details -> vertudo_pediu_abrir(), + -> salvar. */
  vertudo_abrir("https://cinemeta.example", "movie", "popular", "Popular");
  anim = 1.0f;
  assert(atualizarGrade() == 7);
  for (int k = 0; k < 4; k++) enviar_tecla(SDLK_RIGHT);
  assert(foco == 4);
  enviar_tecla(SDLK_RIGHT); /* entra em Play */
  assert(panAcaoFoco == 1 && panAcao == VT_PAN_ACAO_PLAY);
  assert(celulaAceitaMenu() == 0);

  /* Play (one-shot consumivel). */
  assert(vertudo_pediu_reproduzir() == -1);
  enviar_tecla(SDLK_RETURN);
  int idxPlay = vertudo_pediu_reproduzir();
  assert(idxPlay >= 0);
  assert(!strcmp(cat_item(idxPlay)->imdb, "tt0000005"));
  assert(vertudo_pediu_reproduzir() == -1);
  assert(vertudo_pediu_abrir() == -1);

  /* Details (one-shot consumivel). */
  enviar_tecla(SDLK_RIGHT);
  assert(panAcao == VT_PAN_ACAO_DETALHES);
  enviar_tecla(SDLK_RETURN);
  int idxDet = vertudo_pediu_abrir();
  assert(idxDet == idxPlay);
  assert(vertudo_pediu_abrir() == -1);
  assert(vertudo_pediu_reproduzir() == -1);

  /* + / Salvar (alterna estado salvo e icone aj_plus <-> aj_check). */
  enviar_tecla(SDLK_RIGHT);
  assert(panAcao == VT_PAN_ACAO_SALVAR);
  assert(!salvos_tem("tt0000005"));
  spy_limpar();
  vertudo_desenhar(1400u);
  assert(spy_icone_tem("aj_plus"));

  enviar_tecla(SDLK_RETURN);
  assert(salvos_tem("tt0000005"));
  assert(stub_salvos_chamadas == 1 && stub_cat_lista_chamadas == 1);
  spy_limpar();
  vertudo_desenhar(1420u);
  assert(spy_icone_tem("aj_check"));

  enviar_tecla(SDLK_RETURN);
  assert(!salvos_tem("tt0000005"));
  assert(stub_salvos_chamadas == 2 && stub_cat_lista_chamadas == 2);

  /* Clique por ponteiro nos alvos do painel (Play e Details). */
  spy_limpar();
  vertudo_desenhar(1440u);
  int clicouPlay = 0, clicouDet = 0;
  for (int i = 0; i < spy_alvos_n; i++) {
    if (spy_alvos[i].ativar == ponteiroPanAcaoClick && spy_alvos[i].a == VT_PAN_ACAO_PLAY) {
      spy_alvos[i].ativar(spy_alvos[i].a, spy_alvos[i].b);
      clicouPlay = 1;
    }
  }
  assert(clicouPlay && vertudo_pediu_reproduzir() == idxPlay);
  for (int i = 0; i < spy_alvos_n; i++) {
    if (spy_alvos[i].ativar == ponteiroPanAcaoClick && spy_alvos[i].a == VT_PAN_ACAO_DETALHES) {
      spy_alvos[i].ativar(spy_alvos[i].a, spy_alvos[i].b);
      clicouDet = 1;
    }
  }
  assert(clicouDet && vertudo_pediu_abrir() == idxPlay);

  /* Preservacao do foco por ID quando a ordem da grade muda apos nova revisao. */
  enviar_tecla(SDLK_LEFT); /* Details -> Play */
  enviar_tecla(SDLK_LEFT); /* Play -> cartaz 4 (tt0000005) */
  assert(panAcaoFoco == 0 && foco == 4);
  lembrarFoco();
  {
    CatItem tmp = stub_desc_itens[4];
    stub_desc_itens[4] = stub_desc_itens[6];
    stub_desc_itens[6] = tmp;
    stub_desc_rev++;
  }
  atualizarGrade();
  assert(vertudo_foco() == 6); /* acompanhou tt0000005 pelo ID */

  /* Retorno via Back fecha limpo e zera estados pendentes. */
  enviar_tecla(SDLK_ESCAPE);
  assert(!vertudo_aberta());
  assert(!panAcaoFoco);
  assert(vertudo_pediu_reproduzir() == -1);
  assert(vertudo_pediu_abrir() == -1);

  /* Retorno da grade "Ver tudo" aberta a partir da Vitrine restaura fileira/cartao "Ver tudo". */
  assert(vitReservar(2));
  vitTudo = 1;
  vitTudoOrigem = &listaNuvio;
  vitTudoFonte = fontes[1];
  vitTudoFonteAntes = 0;
  vitTudoLinha = 1;
  vitTudoEscolha = VT_LAY_VITRINE;
  vitTudoSemAuto = 0;
  vitMulti = 1;
  vitN = 2;
  vitLin[0].n = 4;
  vitLin[1].n = 3;
  vitColecoesRev = col_revisao();
  vitSessao = nv_perfil_sessao_ler();
  lay = VT_LAY_GRADE;
  aberta = 1;
  enviar_tecla(SDLK_ESCAPE);
  assert(aberta == 1);
  assert(lay == VT_LAY_VITRINE);
  assert(vitTudo == 0);
  assert(vitFR == 1 && vitFC == 3);
  vitCancelar();
  aberta = 0;
}

static void teste_reproduzir_tmdb_intencao(void) {
  resetar_fixtures();
  stub_sessao = 1u;
  stub_tmdb_pedidos = 0;
  stub_tmdb_ultimo_id = 0;
  stub_tmdb_ultimo_tipo[0] = 0;
  montar_itens_teste(6, "movie");
  snprintf(stub_desc_itens[0].imdb, sizeof stub_desc_itens[0].imdb, "tmdb:550");
  snprintf(stub_desc_itens[0].tipo, sizeof stub_desc_itens[0].tipo, "movie");
  snprintf(stub_desc_itens[0].titulo, sizeof stub_desc_itens[0].titulo, "Clube da Luta");

  vertudo_abrir("https://cinemeta.example", "movie", "popular", "Popular");
  anim = 1.0f;
  assert(atualizarGrade() == 6);
  foco = 0;
  panAcaoFoco = 1;
  panAcao = VT_PAN_ACAO_PLAY;

  /* 1) Acionar Reproduzir em tmdb:550 -> dispara resolucao TMDB e guarda intencao. */
  enviar_tecla(SDLK_RETURN);
  assert(stub_tmdb_pedidos == 1 && stub_tmdb_ultimo_id == 550 &&
         !strcmp(stub_tmdb_ultimo_tipo, "movie"));
  assert(vertudo_pediu_reproduzir() == -1);
  assert(vertudo_pediu_abrir() == -1);

  /* Resposta de outro TMDB ou sem TMDB nao consome a intencao pendente. */
  CatItem outro = {0};
  snprintf(outro.imdb, sizeof outro.imdb, "tt0000999");
  snprintf(outro.tipo, sizeof outro.tipo, "movie");
  snprintf(outro.titulo, sizeof outro.titulo, "Outro");
  outro.tmdb = 999;
  int idxOutro = cat_acrescentar(&outro);
  assert(idxOutro >= 0);
  assert(vertudo_tomar_titulo_tmdb(idxOutro) == 0);
  assert(vertudo_pediu_reproduzir() == -1);

  /* Resolucao correta de tmdb:550 -> arma vertudo_pediu_reproduzir() (consumo unico). */
  CatItem resolvido = {0};
  snprintf(resolvido.imdb, sizeof resolvido.imdb, "tt0137523");
  snprintf(resolvido.tipo, sizeof resolvido.tipo, "movie");
  snprintf(resolvido.titulo, sizeof resolvido.titulo, "Clube da Luta");
  resolvido.tmdb = 550;
  int idx550 = cat_acrescentar(&resolvido);
  assert(idx550 >= 0);
  assert(vertudo_tomar_titulo_tmdb(idx550) == 1);
  assert(vertudo_pediu_reproduzir() == idx550);
  assert(vertudo_pediu_reproduzir() == -1); /* consumo unico */
  assert(vertudo_pediu_abrir() == -1);
  /* Reenvio tardio/duplicado apos consumo nao dispara de novo. */
  assert(vertudo_tomar_titulo_tmdb(idx550) == 0);
  assert(vertudo_pediu_reproduzir() == -1);

  /* 2) Clicar Detalhes em tmdb:550 NAO dispara reproducao e cancela intencao pendente anterior. */
  panAcao = VT_PAN_ACAO_PLAY;
  enviar_tecla(SDLK_RETURN);
  assert(stub_tmdb_pedidos == 2);
  panAcao = VT_PAN_ACAO_DETALHES;
  enviar_tecla(SDLK_RETURN);
  assert(stub_tmdb_pedidos == 3);
  assert(vertudo_tomar_titulo_tmdb(idx550) == 0);
  assert(vertudo_pediu_reproduzir() == -1);

  /* 3) Fechar / trocar de tela antes da resposta descarta a intencao pendente. */
  panAcao = VT_PAN_ACAO_PLAY;
  enviar_tecla(SDLK_RETURN);
  assert(stub_tmdb_pedidos == 4);
  enviar_tecla(SDLK_ESCAPE);
  assert(!vertudo_aberta());
  assert(vertudo_tomar_titulo_tmdb(idx550) == 0);
  assert(vertudo_pediu_reproduzir() == -1);

  /* Mesmo se reabrir outra tela antes da resposta antiga chegar, geracao descarta. */
  vertudo_abrir("https://cinemeta.example", "movie", "popular", "Popular");
  anim = 1.0f;
  atualizarGrade();
  foco = 0; panAcaoFoco = 1; panAcao = VT_PAN_ACAO_PLAY;
  enviar_tecla(SDLK_RETURN);
  vertudo_abrir("https://cinemeta.example", "movie", "top", "Top");
  assert(vertudo_tomar_titulo_tmdb(idx550) == 0);
  assert(vertudo_pediu_reproduzir() == -1);

  /* 4) Trocar sessao de perfil antes da resposta descarta a intencao pendente. */
  anim = 1.0f;
  atualizarGrade();
  foco = 0; panAcaoFoco = 1; panAcao = VT_PAN_ACAO_PLAY;
  enviar_tecla(SDLK_RETURN);
  stub_sessao++;
  assert(vertudo_tomar_titulo_tmdb(idx550) == 0);
  assert(vertudo_pediu_reproduzir() == -1);
  vertudo_fechar_seco();
}

/* --- O que a pagina da colecao (colecaopag.inc) pede a mais --- */
int gfx_modal_blur_w = 0, gfx_modal_blur_h = 0;
int ajustes_nota_titulo(int fonte) { (void)fonte; return 0; }
int ajustes_relogio_12h(void) { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
const char *extras_caminho_marca(int fonte) { (void)fonte; return ""; }
int extras_hero_trailer_ficha(const char *imdb, char *direcao, unsigned cap) {
  (void)imdb; if (direcao && cap) direcao[0] = 0; return -1;
}
void extras_hero_trailer_pedir(const char *imdb, int serie, long tmdbId) { (void)imdb; (void)serie; (void)tmdbId; }
void extras_resumo_pedir(const char *imdb, int serie, int semSinopse) { (void)imdb; (void)serie; (void)semSinopse; }
int extras_resumo_obter(const char *imdb, ExResumo *saida) { (void)imdb; memset(saida, 0, sizeof *saida); return 0; }
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raioPx, float a) { (void)m; (void)r; (void)raioPx; (void)a; }
GLuint gfx_modal_blur_obter(void) { return 0; }
int gfx_modal_blur_possivel(void) { return 0; }
GLuint gfx_modal_blur_manter(void) { return 0; }
void gfx_virar(float rad, float cx, float cy, float dist) { (void)rad; (void)cx; (void)cy; (void)dist; }
void gfx_sem_virar(void) {}
int ondever_n(const char *imdb) { (void)imdb; return 0; }
int ondever_item(const char *imdb, int i, OndeVer *dst) { (void)imdb; (void)i; (void)dst; return 0; }
void ondever_pedir(const char *imdb, int serie, long tmdbId) { (void)imdb; (void)serie; (void)tmdbId; }
int perfis_ativo(void) { return 1; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
unsigned prog_revisao(void) { return 1u; }

/* 5. Colecao de diretor sem fonte nesta TV: a lista da tela anterior nao pode
 * virar "A seguir" nem cartaz da colecao aberta. */
static void teste_diretor_sem_fonte(void) {
  resetar_fixtures();
  montar_itens_teste(7, "movie");
  vertudo_abrir("https://cinemeta.example", "movie", "popular", "Popular");
  assert(atualizarGrade() == 7);

  ColSource fonte;
  memset(&fonte, 0, sizeof fonte);   /* o addon dela nao esta instalado: sem endereco */
  snprintf(fonte.type, sizeof fonte.type, "movie");
  snprintf(fonte.catId, sizeof fonte.catId, "diretor");
  ColFolder pasta;
  memset(&pasta, 0, sizeof pasta);
  snprintf(pasta.title, sizeof pasta.title, "Diretora");
  snprintf(pasta.group, sizeof pasta.group, "Directors");
  pasta.sources = &fonte;
  pasta.nSources = 1;
  vertudo_colecao(&pasta);
  anim = 1.0f;
  assert(semFonte && cpAtivo() && listaDePessoa());
  assert(atualizarGrade() == 0);
  assert(dirSeguinte < 0);
  spy_limpar();
  vertudo_desenhar(1200u);
  assert(!spy_texto_contem("A seguir"));
  tabFocus = 1; cp.topo = CP_SEGUIR; enviar_tecla(SDLK_RETURN);
  enviar_tecla(SDLK_DOWN); enviar_tecla(SDLK_RETURN);
  assert(vertudo_pediu_reproduzir() == -1 && vertudo_pediu_abrir() == -1);
  /* Nem pede a pagina seguinte do catalogo anterior, por quadro ou por tecla. */
  stub_desc_fim = 0; stub_desc_pedidos = 0;
  vertudo_atualizar(0.016f, 1300u);
  tabFocus = 0; enviar_tecla(SDLK_DOWN);
  assert(!stub_desc_pedidos);
  stub_desc_fim = 1;

  /* Com endereco, a mesma colecao volta a ter "A seguir". */
  snprintf(fonte.base, sizeof fonte.base, "https://nuvio.example");
  vertudo_colecao(&pasta);
  assert(!semFonte && atualizarGrade() == 7 && dirSeguinte == 0);
  tabFocus = 1; cp.topo = CP_SEGUIR; enviar_tecla(SDLK_RETURN);
  assert(vertudo_pediu_reproduzir() >= 0);
  vertudo_fechar_seco();
}

/* 5b. Com mais de 200 filmes, uma marca de visto ainda move o "A seguir";
 * e um OK em cima de uma sugestao desatualizada revalida antes de tocar. */
static void teste_diretor_a_seguir_lista_grande(void) {
  resetar_fixtures();
  montar_itens_teste(201, "movie");

  ColSource fonte;
  memset(&fonte, 0, sizeof fonte);
  snprintf(fonte.base, sizeof fonte.base, "https://nuvio.example");
  snprintf(fonte.type, sizeof fonte.type, "movie");
  snprintf(fonte.catId, sizeof fonte.catId, "diretor");
  ColFolder pasta;
  memset(&pasta, 0, sizeof pasta);
  snprintf(pasta.title, sizeof pasta.title, "Diretora");
  snprintf(pasta.group, sizeof pasta.group, "Directors");
  pasta.sources = &fonte;
  pasta.nSources = 1;

  vertudo_colecao(&pasta);
  anim = 1.0f;
  assert(cpAtivo() && listaDePessoa());
  assert(atualizarGrade() == 201);
  assert(dirSeguinte == 0);

  stub_vistos[0] = 1;
  stub_cat_rev++;
  fake_ticks += 3000u;
  vertudo_atualizar(0.016f, fake_ticks);
  assert(dirSeguinte == 1);

  CatItem primeiro;
  assert(viewItem(dirSeguinte, &primeiro));
  cp.topo = CP_SEGUIR;
  cpTopoEvento(SDLK_RETURN, 1, nItens());
  int repro = vertudo_pediu_reproduzir();
  assert(repro >= 0);
  assert(!strcmp(stub_cat_itens[repro].imdb, primeiro.imdb));

  /* Sem esperar a varredura periodica, o OK nao executa essa mesma sugestao
   * depois que ela foi marcada como vista. */
  stub_marcar_visto(primeiro.imdb);
  cp.topo = CP_SEGUIR;
  cpTopoEvento(SDLK_RETURN, 1, nItens());
  repro = vertudo_pediu_reproduzir();
  assert(repro >= 0);
  CatItem seguinte;
  assert(viewItem(dirSeguinte, &seguinte));
  assert(strcmp(seguinte.imdb, primeiro.imdb));
  assert(!strcmp(stub_cat_itens[repro].imdb, seguinte.imdb));
  vertudo_fechar_seco();
}

/* 6. A pagina da colecao (colecaopag.inc). */
static ColSource pagFontes[2];
static ColFolder pagPasta;
static void pagina_abrir(int nFontes) {
  memset(&pagPasta, 0, sizeof pagPasta);
  snprintf(pagPasta.title, sizeof pagPasta.title, "Pasta");
  snprintf(pagPasta.group, sizeof pagPasta.group, "Lists");
  pagPasta.sources = pagFontes;
  pagPasta.nSources = nFontes;
  vertudo_colecao(&pagPasta);
  anim = 1.0f;
  assert(cpAtivo());
}
static void pagina_fontes(void) {
  memset(pagFontes, 0, sizeof pagFontes);
  for (int i = 0; i < 2; i++) {
    snprintf(pagFontes[i].base, sizeof pagFontes[i].base, "https://nuvio.example");
    snprintf(pagFontes[i].type, sizeof pagFontes[i].type, "movie");
    snprintf(pagFontes[i].catId, sizeof pagFontes[i].catId, "lista%d", i);
    snprintf(pagFontes[i].title, sizeof pagFontes[i].title, "Lista %d", i);
  }
}
static void pagina_primeiro(const char *id) {
  CatItem it;
  atualizarGrade();
  assert(viewItem(0, &it) && !strcmp(it.imdb, id));
}

/* O Ranking conserva a ordem do dono de uma lista do Trakt ou do MDBList; a
 * nota so ordena o que nao vem classificado. As notas dos dubles crescem com o
 * indice: por nota, o ultimo viria primeiro. */
static void teste_pagina_ranking(void) {
  resetar_fixtures();
  montar_itens_teste(5, "movie");
  stub_colecao_exibicao = VT_LAY_RANKING;
  stub_trakt = "cliente";
  pagina_fontes();
  snprintf(pagFontes[0].prov, sizeof pagFontes[0].prov, "trakt");
  snprintf(pagFontes[0].ordenar, sizeof pagFontes[0].ordenar, "rank");
  for (int i = 0; i < 5; i++) stub_desc_itens[i].ranking = i * 2 + 41;   /* 41, 43... */
  pagina_abrir(1);
  assert(lay == VT_LAY_RANKING && !ranked);
  pagina_primeiro("tt0000001");
  vertudo_atualizar(0.016f, 1200u);
  vertudo_desenhar(1200u);   /* a onda da entrada comeca no primeiro desenho */
  spy_limpar();
  vertudo_desenhar(6000u);
  assert(spy_texto_contem("41") && spy_texto_contem("43"));   /* a posicao do dono, com o buraco */

  pagFontes[0].ordenar[0] = 0;   /* sem ordem pedida o Trakt devolve rank */
  pagina_abrir(1);
  pagina_primeiro("tt0000001");
  snprintf(pagFontes[0].ordenar, sizeof pagFontes[0].ordenar, "added");
  pagina_abrir(1);
  pagina_primeiro("tt0000005");
  pagina_fontes();               /* catalogo de addon que nao e um top */
  pagina_abrir(1);
  pagina_primeiro("tt0000005");
  stub_trakt = "";
  vertudo_fechar_seco();
}

/* Trailer de um titulo "tmdb:<n>": espera a resolucao e pede o trailer, nao a
 * pagina nem o titulo. */
static void teste_pagina_trailer_tmdb(void) {
  resetar_fixtures();
  montar_itens_teste(3, "movie");
  snprintf(stub_desc_itens[0].imdb, sizeof stub_desc_itens[0].imdb, "tmdb:550");
  pagina_fontes();
  pagina_abrir(1);
  atualizarGrade();
  foco = 0; tabFocus = 0; panAcaoFoco = 1; panAcao = CP_TRAILER;
  (void)vertudo_pediu_trailer();
  stub_tmdb_pedidos = 0;
  enviar_tecla(SDLK_RETURN);
  assert(stub_tmdb_pedidos == 1 && stub_tmdb_ultimo_id == 550);
  assert(vertudo_pediu_trailer() == -1);

  CatItem r = {0};
  snprintf(r.tipo, sizeof r.tipo, "movie");
  snprintf(r.imdb, sizeof r.imdb, "tt0000999"); r.tmdb = 999;
  assert(vertudo_tomar_titulo_tmdb(cat_acrescentar(&r)) == 0);
  snprintf(r.imdb, sizeof r.imdb, "tt0137523"); r.tmdb = 550;
  int idx = cat_acrescentar(&r);
  assert(vertudo_tomar_titulo_tmdb(idx) == 1);
  assert(vertudo_pediu_trailer() == idx && vertudo_pediu_trailer() == -1);
  assert(vertudo_pediu_reproduzir() == -1 && vertudo_pediu_abrir() == -1);

  /* Play no mesmo titulo continua sendo Play; o perfil trocado descarta. */
  panAcao = CP_PLAY; enviar_tecla(SDLK_RETURN);
  assert(vertudo_tomar_titulo_tmdb(idx) == 1);
  assert(vertudo_pediu_reproduzir() == idx && vertudo_pediu_trailer() == -1);
  panAcao = CP_TRAILER; enviar_tecla(SDLK_RETURN);
  stub_sessao++;
  assert(vertudo_tomar_titulo_tmdb(idx) == 0 && vertudo_pediu_trailer() == -1);
  vertudo_fechar_seco();
}

/* Cover Flow: aberto direto nele, o ponteiro escolhe o cartaz. */
static void teste_pagina_fluxo_ponteiro(void) {
  int focou = 0;
  resetar_fixtures();
  montar_itens_teste(7, "movie");
  stub_colecao_exibicao = VT_LAY_FLUXO;
  pagina_fontes();
  pagina_abrir(1);
  assert(lay == VT_LAY_FLUXO);
  vertudo_atualizar(0.016f, 1200u);
  vertudo_desenhar(1200u);   /* a onda da entrada comeca no primeiro desenho */
  spy_limpar();
  vertudo_desenhar(6000u);
  assert(foco == 0);
  for (int i = 0; i < spy_alvos_n && !focou; i++)
    if (spy_alvos[i].focar == ponteiroCartaz && spy_alvos[i].a == 2) {
      spy_alvos[i].focar(spy_alvos[i].a, spy_alvos[i].b);
      focou = 1;
    }
  assert(focou && foco == 2);
  vertudo_fechar_seco();
}

/* Lateral de listas: ver outra e desistir devolve o genero que a pessoa tinha. */
static void teste_pagina_lateral_genero(void) {
  resetar_fixtures();
  montar_itens_teste(5, "movie");
  stub_gen_n = 2;
  snprintf(stub_gen_ops[0], 128, "Action");
  snprintf(stub_gen_ops[1], 128, "Comedy");
  pagina_fontes();
  snprintf(pagFontes[0].genre, sizeof pagFontes[0].genre, "Action");
  pagina_abrir(2);
  assert(!strcmp(stub_filtro_genero, "Action"));
  genAplicar(1);
  assert(!strcmp(stub_filtro_genero, "Comedy"));

  cpLatAbrir(CP_LAT_LISTAS);
  cpLatMostrar(1);
  assert(source == 1 && !stub_filtro_genero[0]);   /* a outra lista abre com o padrao dela */
  stub_filtros = 0;
  cpLatFechar(0);
  assert(source == 0 && genSel == 1 && !strcmp(stub_filtro_genero, "Comedy"));
  assert(stub_filtros == 1);                       /* um pedido so, ja com o genero */

  /* "Todos" tambem e escolha: nao vira o genero da definicao da lista. */
  genAplicar(-1);
  cpLatAbrir(CP_LAT_LISTAS);
  cpLatMostrar(1);
  cpLatFechar(0);
  assert(source == 0 && genSel == -1 && !stub_filtro_genero[0]);

  /* Voltar a lista de partida ainda na lateral, e so entao fechar. */
  genAplicar(1);
  cpLatAbrir(CP_LAT_LISTAS);
  cpLatMostrar(1); cpLatMostrar(0);
  cpLatFechar(0);
  assert(genSel == 1 && !strcmp(stub_filtro_genero, "Comedy"));

  /* Escolher a outra lista fica com o padrao dela. */
  cpLatAbrir(CP_LAT_LISTAS);
  cp.latFoco = 1;
  cpLatFechar(1);
  assert(source == 1 && genSel == -1 && !stub_filtro_genero[0]);
  vertudo_fechar_seco();
}

int main(void) {
  teste_geometria_e_clamp_parcial();
  teste_b8_m1_e_descarte_download();
  teste_acoes_rotulos_e_retorno();
  teste_reproduzir_tmdb_intencao();
  teste_diretor_sem_fonte();
  teste_diretor_a_seguir_lista_grande();
  teste_pagina_ranking();
  teste_pagina_trailer_tmdb();
  teste_pagina_fluxo_ponteiro();
  teste_pagina_lateral_genero();
  puts("f06_b8_vertudo: PASS (geometria 5x, clamp parcial, B8-M1, descarte download, acoes, rotulos, retorno, tmdb play, diretor sem fonte, a seguir em lista grande, pagina da colecao)");
  return 0;
}
