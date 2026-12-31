// Fluxo 10 UI integration & state-machine tests (juntosui.c + juntosui_sala.inc + juntosui_player.inc).
// Covers 15/12 geometry (1112,31 760x497), F10FocusAnchor, F10OpenGuard, N04 QR expiry,
// Companion, T28a/b, T38a/b, C-01..C-04, D-01 T39, F09 CAMADA_PEDIDO and Player weak-hook overrides.
#define _GNU_SOURCE
#include "../src/juntosui.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

// ---- UI & engine stubs ------------------------------------------------------------------------
float gfx_opacidade_grupo = 1.0f;
float gfx_tex_aspect_atual = 0.0f;
float gfx_hdr_ui = 1.0f;
float gfx_card_forcar_cover_atual = 0.0f;
int gfx_vidro_sem_aro = 0;
int gfx_vidro_camada;
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
float (*stream_folha_sala_h)(void) = NULL;
void (*stream_folha_sala_desenhar)(float x, float y, float w, float a) = NULL;

int perftv_enabled = 0;
int perftv_uploads = 0;

static int fakeJuntosDisp = 1, fakeJuntosAtivo = 0, fakeJuntosNoPlayer = 0;
static int fakePlayerAberto = 0, fakeHost = 1, fakeCanCtrl = 1, fakeAguardaFonte = 0;
static int fakePreload = 1, fakeVidro = 1, fakeReduzidas = 0, fakeControles = 0;
static int fakeInfantil = 0, fakeReconEmVoo = 0, fakeReconectado = 0;
static int fakeN05Ativo = 0;
static int fakeCompN = 0;
static CompDispositivo fakeComps[4];
static char fakeCompChamado[64];
static int compChamarCalls = 0;
static int comecarCalls = 0, encerrarCalls = 0, sairCalls = 0, pedirCelularCalls = 0;
static int tentarReconCalls = 0, codeEnters = 0, aceitarCalls = 0, lastAceito = -1;
static unsigned fakeQrGen = 1u;
static char lastCodeEntered[16];
static char fakeUrlCelular[200];
static Uint32 fakeUrlCelularEm = 0;
static int fakeCaiu = 0, fakeReconectando = 0;
static Uint32 fakeClock = 1000;
Uint32 SDL_GetTicks(void) { return fakeClock; }
static JsMotor fakeMotor;

// Dependencias da plateia e da folha em teste sem janela.
float ajustes_acento_tinta(float *r, float *g, float *b) { if (r) *r = 1; if (g) *g = 1; if (b) *b = 1; return 1; }
int ajustes_animacoes_reduzidas(void) { return fakeReduzidas; }
int ajustes_cor_receita(void) { return 0; }
int ajustes_foco_branco(void) { return 0; }
int ajustes_relogio_12h(void) { return 0; }
int avrec_desenhar(GfxRect r, const char *url, float a) { return 0; }
GLuint avrec_textura(const char *url) { return 0; }
void busca_normalizar(const char *s, char *destino, size_t tam) { snprintf(destino, tam, "%s", s); }
const CatEp *cat_episodios(int indiceItem, int *n) { *n = 0; return NULL; }
int cat_indice_por_imdb_tipo(const char *imdb, const char *tipo) { return -1; }
void celb_qr_desenhar_placa(const char *url, float x, float y, float lado, float raio, float a) {  }
int detail_hero_sala(const char *imdb) { return 0; }
const char *dethero_circulo_icone(int k) { return ""; }
float dethero_circulo_x(int k) { return -1; }
void dethero_meta_sala(const char *meta, const char *tmdb, const char *imdb, float a) {  }
float dethero_primario_h(void) { return 0; }
const char *dethero_primario_rotulo(void) { return ""; }
float dethero_primario_w(void) { return 0; }
float dethero_sala_dy(int comProg) { return 0; }
float dethero_sala_dy_atual(void) { return 0; }
float dethero_acoes_y(void) { return 0; }
void dethero_veus(float a) {  }
int gfx_piso_copiar(void) { return 0; }
unsigned gfx_piso_geracao(void) { return 0; }
void gfx_sombra_caixa_sob(GfxRect card, float raioPx, float dx, float dy, float blur, unsigned cor, float alfaCartao) {  }
GfxTransforma gfx_transforma_ler(void) { return (GfxTransforma){0}; }
void gfx_transforma_por(GfxTransforma t) {  }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) {  }
int jsm_chat(JsMotor *m, const char *txt) { return 0; }
int jsm_digitando(JsMotor *m) { return 0; }
int juntos_ao_buscar(double seg) { return 0; }
int juntos_confirmar_titulo(const char *imdb, int t, int e, const char *titulo, const char *poster) { return 0; }
void juntos_desistir_titulo(void) {  }
int juntos_trocando_titulo(void) { return 0; }
void menu_avatar_d21(float x, float y, float size, float alpha) {  }
void modal21_p5_atualizar(Modal21P5 *m, float dt) {  }
void modal21_p5_desenhar_fundo(const Modal21P5 *m, float a) {  }
int modal21_p5_fechar(Modal21P5 *m) { return 0; }
void modal21_p5_recorte_encerrar(GfxRecorteAnt ant) {  }
GfxRecorteAnt modal21_p5_recorte_iniciar(const Modal21P5 *m) { return (GfxRecorteAnt){0}; }
int perfil_infantil_ativo(void) { return fakeInfantil; }
uint64_t perfis_identidade_geracao(void) { return 0; }
int recomenda_contatos(RecContato *saida, int max) { return 0; }
int teclado_aberto(void) { return 0; }
void teclado_abrir_com(const char *titulo, const char *dica, int max, const char *alfabeto, const char *inicial) {  }
void teclado_aceitar_utf8(int liga) {  }
void teclado_apresentacao(int modo) {  }
void teclado_atualizar(float dt, Uint32 agora) {  }
void teclado_desenhar(Uint32 agora) {  }
void teclado_evento(const SDL_Event *e) {  }
void teclado_fechar_imediato(void) {  }
int teclado_folha(void) { return 0; }
void teclado_folha_aviso(const char *texto) {  }
void teclado_folha_frases(const char *const *frases, int n) {  }
void teclado_folha_montar(Folha *f, int id) {  }
int teclado_frase_escolhida(void) { return -1; }
int teclado_resultado(void) { return 0; }
const char *teclado_texto(void) { return ""; }
float txt_bloco_corta_bruto(TxtEstilo estilo, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float alpha, int maxLinhas) { return txt_bloco_corta(estilo, s, r, g, b, x, y, larg, leading, alpha, maxLinhas); }
TxtLinha txt_linha_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a) { return txt_linha(estilo, s, r, g, b, a); }
TxtLinha txt_linha_corta_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float maxW) { return txt_linha_corta(estilo, s, r, g, b, a, maxW); }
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
static int hasText(const char *needle) {
  for (int i = 0; i < nRendered; i++) if (strstr(renderedTexts[i], needle)) return 1;
  return 0;
}

const char *i18n(const char *s) { return s; }
int ajustes_animacoes_reduzidas_usuario(void) { return fakeReduzidas; }
int ajustes_tinta_foco(void) { return 0; }
int ajustes_relogio_ligado(void) { return 1; }
int ajustes_relogio_negrito(void) { return 0; }
int ajustes_vidro(void) { return fakeVidro; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.9f; *g = 0.4f; *b = 0.6f; }

static int layoutLegado;
int layout_modo_mobile(void) { return layoutLegado; }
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
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; }
void gfx_sem_girar(void) {}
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
#ifdef __APPLE__
// O linker Mach-O não resolve sozinho as referências weak desses módulos.
int player_opcoes_aberta(void) { return 0; }
int travaui_aberta(void) { return 0; }
int travaui_abrir_espera(int idx, int t, int e) { (void)idx; (void)t; (void)e; return 0; }
#endif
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
GLuint gfx_desfocado_tela(GLuint src, const char *chave, float raioPx) { return 0; }
void stream_qualidade_texto(const Stream *s, char *b, size_t n) { if (n) b[0] = 0; }
static int consultasHero;
GLuint tex_obter_hero(const char *u) { (void)u; consultasHero++; return 0; }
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
int txt_largura(TxtEstilo e, const char *s) {
  (void)e; return s ? (int)strlen(s) * 10 : 0;
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; }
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

int cat_n(void) { return 2; }
const CatItem *cat_item(int i) { return (i >= 0 && i < 2) ? &fakeCats[i] : NULL; }
const ContaPerfil *perfis_item_ativo(void) { return fakeHasPerfil ? &fakePerfilData : NULL; }
int socialvis_n_amigos(void) { return fakeNAmigos; }
const SvAmigo *socialvis_amigo(int i) { return (i >= 0 && i < fakeNAmigos) ? &fakeAmigos[i] : NULL; }
int central_aberta(void) { return 0; }
#ifdef __APPLE__
int player_opcoes_aberta(void) { return 0; }
int travaui_aberta(void) { return 0; }
int travaui_abrir_espera(int idx, int t, int e) { (void)idx; (void)t; (void)e; return 0; }
#endif

int companion_conectado_n(void) { return fakeCompN; }
int companion_dispositivos(CompDispositivo *out, int max) {
  int k = fakeCompN < max ? fakeCompN : max;
  for (int i = 0; i < k; i++) out[i] = fakeComps[i];
  return k;
}
int companion_chamar_celular(const char *celId, const char *acao) {
  (void)acao;
  compChamarCalls++;
  snprintf(fakeCompChamado, sizeof fakeCompChamado, "%s", celId ? celId : "");
  return 1;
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

int player_aberto(void) { return fakePlayerAberto; }
int player_controles_visiveis(void) { return fakeControles; }
void player_toast_ex(const char *s, unsigned ms, const char *ic, int a) { (void)s; (void)ms; (void)ic; (void)a; }
void player_evento(const SDL_Event *e) { (void)e; }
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
void juntos_invalidar_qr(void) { fakeUrlCelular[0] = '\0'; fakeUrlCelularEm = 0u; fakeQrGen++; }
unsigned juntos_qr_gen(void) { return fakeQrGen; }
const char *juntos_alvo_celular_nome(void) { return ""; }
int juntos_pedir_celular_para(const char *celId, const char *celNome) { (void)celId; (void)celNome; return 1; }
int juntos_conexao_caiu(void) { return fakeCaiu; }
int juntos_reconectando(void) { return fakeReconectando; }
int juntos_reconectar_em_voo(void) { return fakeReconEmVoo; }
int juntos_consumir_reconectado(void) { int r = fakeReconectado; fakeReconectado = 0; return r; }
void juntos_tentar_reconectar(void) { tentarReconCalls++; fakeCaiu = 0; fakeReconectando = 1; }
int juntos_sou_anfitriao(void) { return fakeHost; }
int juntos_pode_controlar(void) { return fakeCanCtrl; }
int juntos_perfil_infantil(void) { return fakeInfantil; }
int juntos_remover_membro(const char *q) { (void)q; return 1; }
int juntos_passar_controle(const char *q) { (void)q; return 1; }
int juntos_sucessor_confirmado(char *dst, size_t cap) { if (dst && cap) dst[0] = '\0'; return 0; }
int juntos_n05_estado(uint64_t a, uint64_t *s, char *id, size_t ic, char *nm, size_t nc) {
  (void)a;
  if (s) *s = fakeN05Ativo ? 12u : 0u;
  if (id && ic) snprintf(id, ic, "%s", fakeN05Ativo ? "u-bia" : "");
  if (nm && nc) snprintf(nm, nc, "%s", fakeN05Ativo ? "Bia" : "");
  return fakeN05Ativo;
}
int juntos_n02_estado(uint64_t a, uint64_t *s, char *h, size_t hc, int *pm) {
  (void)a; if (s) *s = 0; if (h && hc) h[0] = 0; if (pm) *pm = 0; return 0;
}
int juntos_n02_posse_confirmada(void) { return 0; }
int juntos_comecar_sem_esperar(void) { return 1; }
int juntos_celular_enviado_confirmado(char *dst, size_t cap) { if (dst && cap) dst[0] = 0; return 0; }
void juntos_limpar_envio_celular(void) {}
int juntos_trava_bloqueado(char *imdb, size_t ni, int *t, int *e, char *dono, size_t nd) {
  (void)t; (void)e;
  if (imdb && ni) imdb[0] = 0;
  if (dono && nd) dono[0] = 0;
  return 0;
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
void juntos_entrar_codigo(const char *c) { codeEnters++; snprintf(lastCodeEntered, sizeof lastCodeEntered, "%s", c ? c : ""); }
void juntos_sair(void) { sairCalls++; fakeJuntosAtivo = fakeJuntosNoPlayer = 0; }
int juntos_precarregando(void) { return fakePreload; }
int juntos_comecar(void) { comecarCalls++; return 1; }
int juntos_encerrar(void) { encerrarCalls++; return 1; }
int juntos_controle_anfitriao(int so) { fakeMotor.sala.controleAnf = so; return 1; }
int juntos_definir_espera(int seg) { fakeMotor.sala.espera = seg; return 1; }
int juntos_pedir_pausa(void) { return 1; }
void juntos_pedir_celular(void) {
  pedirCelularCalls++;
  fakeQrGen++;
  snprintf(fakeUrlCelular, sizeof fakeUrlCelular, "https://nuvio.app/j/%u", pedirCelularCalls);
  fakeUrlCelularEm = fakeClock ? fakeClock : 1u;
}
void juntos_recusar(const char *id) { (void)id; }
void juntos_silenciar(const char *de) { (void)de; }
int juntos_ao_alternar(int t) { (void)t; return 1; }
int juntos_banner(void) { return 1; }
int juntos_aguarda_fonte(void) { return fakeAguardaFonte; }
int juntos_escolher_titulo(const char *id, int t, int e, const char *tit, const char *pos) { (void)id; (void)t; (void)e; (void)tit; (void)pos; return 0; }

const JsMembro *jsm_membro(const JsMotor *m, const char *id) {
  if (!m || !id) return NULL;
  for (int i = 0; i < m->sala.n; i++) if (!strcmp(m->sala.m[i].id, id)) return &m->sala.m[i];
  return NULL;
}
int jsm_sou_anfitriao(const JsMotor *m) { (void)m; return fakeHost; }
int jsm_pode_controlar(const JsMotor *m) { (void)m; return fakeCanCtrl; }
int jsm_sou_infantil(const JsMotor *m) { (void)m; return fakeInfantil; }
int jsm_sucessor_confirmado(const JsMotor *m, char *dst, size_t cap) { (void)m; if (dst && cap) dst[0] = 0; return 0; }
int jsm_n05_ativo(const JsMotor *m, uint64_t a, uint64_t *s, char *id, size_t ic, char *nm, size_t nc) {
  (void)m; (void)a; if (s) *s = 0; if (id && ic) id[0] = 0; if (nm && nc) nm[0] = 0; return 0;
}
int jsm_n02_ativo(const JsMotor *m, uint64_t a, uint64_t *s, char *h, size_t hc, int *pm) {
  (void)m; (void)a; if (s) *s = 0; if (h && hc) h[0] = 0; if (pm) *pm = 0; return 0;
}
int jsm_n02_posse_confirmada(const JsMotor *m) { (void)m; return 0; }
double jsr_local(const JsRelogio *r, double tServ) { (void)r; return tServ; }
double jsr_servidor(const JsRelogio *r, double a) { (void)r; return a; }
double jsm_pos_alvo(const JsMotor *m, double a) { (void)m; (void)a; return 0.0; }
int jsm_aceitar(JsMotor *m, const char *id, int sim) { (void)m; (void)id; aceitarCalls++; lastAceito = sim; return 1; }
int jsm_reacao(JsMotor *m, const char *k) { (void)m; (void)k; return 1; }
int jsm_frase(JsMotor *m, const char *k) { (void)m; (void)k; return 1; }

int stream_folha_aberta(void) { return 0; }
float stream_folha_anim(void) { return 0.0f; }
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
  fakeJuntosDisp = 1; fakeJuntosAtivo = 0; fakeJuntosNoPlayer = 0;
  fakePlayerAberto = 1; fakeHost = 1; fakeCanCtrl = 1; fakeAguardaFonte = 0;
  fakeVidro = 1; fakeReduzidas = 0; fakeInfantil = 0; fakeReconEmVoo = 0; fakeReconectado = 0;
  fakeN05Ativo = 0;
  fakeCompN = 0; compChamarCalls = 0;
  comecarCalls = 0; encerrarCalls = 0; sairCalls = 0; pedirCelularCalls = 0;
  tentarReconCalls = 0; codeEnters = 0; aceitarCalls = 0; lastAceito = -1;
  fakeCaiu = 0; fakeReconectando = 0; fakeQrGen = 1u;
  fakeUrlCelular[0] = 0; fakeUrlCelularEm = 0;
  fakeHasPerfil = 0; memset(&fakePerfilData, 0, sizeof fakePerfilData);
  fakeNAmigos = 2; fakeClock = 1000; txtBadAlpha = 0;
  memset(&fakeMotor, 0, sizeof fakeMotor);
  fakeMotor.temSala = 1;
  fakeMotor.sala.trocaManual = 1;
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
  juntosui_atualizar(fakeClock);
}

static void test_lobby_15_12_and_seats(void) {
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  assert(juntos_ativo() && f10.camada == F10_CAM_SALA);
  // 15/12 geometry: 1112,31 . 760x497; settles after 320 ms
  stepFrames(25, 16);
  assert(juntosui_cobre_tela() == 1);
  assert(hasText("Sala privada") && hasText("Começar agora"));
  // Canonical initial focus on Convidar (seat 2); LEFT moves through occupied seats
  assert(f10.focoSala.kind == F10_FK_ACTION && f10.focoSala.action_id == F10_ACT_CONVIDAR);
  keyPress(SDLK_LEFT);
  assert(f10.focoSala.kind == F10_FK_MEMBER && !strcmp(f10.focoSala.member_id, "u-bia"));
  keyPress(SDLK_LEFT);
  assert(f10.focoSala.kind == F10_FK_MEMBER && !strcmp(f10.focoSala.member_id, "u-eu"));
  // DOWN drops cleanly to Comecar (leftmost action)
  keyPress(SDLK_DOWN);
  assert(f10.focoSala.kind == F10_FK_ACTION && f10.focoSala.action_id == F10_ACT_COMECAR);

  // Ready state switches label to "Começar juntos"
  snprintf(fakeMotor.sala.m[1].st, sizeof fakeMotor.sala.m[1].st, "pronto");
  stepFrames(12, 16);
  assert(hasText("Começar juntos"));
  keyPress(SDLK_RETURN);
  assert(comecarCalls == 1);
  puts("PASS: test_lobby_15_12_and_seats");
}

static void test_ajustes_and_sair_entrar(void) {
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(25, 16);

  // Move to Ajustes da sala -> OK
  keyPress(SDLK_LEFT);
  keyPress(SDLK_DOWN); // Ajustes (middle action)
  assert(f10.focoSala.action_id == F10_ACT_AJUSTES);
  keyPress(SDLK_RETURN);
  assert(f10.camada == F10_CAM_AJUSTES);
  stepFrames(25, 16); // finish 320 ms open guard

  // In Vidro, row 5 ("Arte do título no fundo") is disabled -> clamps at Entrar com codigo
  for (int i = 0; i < 7; i++) keyPress(SDLK_DOWN);
  assert(f10.focoAjustes.action_id == F10_ACT_ENTRAR_CODIGO);

  // Cycle Controle and Espera
  keyPress(SDLK_UP);
  assert(f10.focoAjustes.action_id == F10_ACT_CONTROLE && fakeMotor.sala.controleAnf == 0);
  keyPress(SDLK_RETURN);
  assert(fakeMotor.sala.controleAnf == 1);
  keyPress(SDLK_UP);
  assert(f10.focoAjustes.action_id == F10_ACT_ESPERA_CHEGADA && fakeMotor.sala.espera == 20);
  keyPress(SDLK_RETURN);
  assert(fakeMotor.sala.espera == 60);

  // Solid mode (L-03): row 5 is enabled and toggles M14 art background
  fakeVidro = 0;
  stepFrames(2, 16);
  for (int i = 0; i < 4; i++) keyPress(SDLK_DOWN);
  assert(f10.focoAjustes.action_id == F10_ACT_ARTE_FUNDO);
  assert(juntosui_shot_arte_fundo_atual() == 0);
  keyPress(SDLK_RETURN);
  assert(juntosui_shot_arte_fundo_atual() == 1);

  // Row 4 ("Entrar com código") opens L-04 Pergunta "Trocar de sala?" with safe default 0
  keyPress(SDLK_UP);
  assert(f10.focoAjustes.action_id == F10_ACT_ENTRAR_CODIGO);
  keyPress(SDLK_RETURN);
  assert(f10.camada == F10_CAM_SAIR_ENTRAR && f10.focoPergunta == 0);
  stepFrames(25, 16);
  assert(hasText("Trocar de sala?") && hasText("Ficar nesta sala"));
  keyPress(SDLK_ESCAPE);
  assert(f10.camada == F10_CAM_AJUSTES);
  stepFrames(15, 16);

  // Re-open Pergunta -> RIGHT -> OK on "Sair e entrar" -> exits & opens F10_CAM_CODIGO
  keyPress(SDLK_RETURN);
  assert(f10.camada == F10_CAM_SAIR_ENTRAR);
  stepFrames(25, 16);
  keyPress(SDLK_RIGHT);
  assert(f10.focoPergunta == 1);
  keyPress(SDLK_RETURN);
  assert(sairCalls == 1 && f10.camada == F10_CAM_CODIGO);
  assert(juntosui_pediu_fechar_player() == 1);
  puts("PASS: test_ajustes_and_sair_entrar");
}

static void test_convidar_companion_and_n04_expiry(void) {
  resetFixture();
  fakeCompN = 1;
  snprintf(fakeComps[0].celId, sizeof fakeComps[0].celId, "cel-1");
  snprintf(fakeComps[0].nome, sizeof fakeComps[0].nome, "Henrique");
  fakeComps[0].online = 1;
  fakeComps[0].escopoCasa = 1;

  juntosui_abrir_folha(0, 2, 4);
  stepFrames(25, 16);
  // Initial focus is on Convidar seat -> OK opens Companion-first invite sheet (L-08)
  keyPress(SDLK_RETURN);
  assert(f10.mostrarConvite == 1 && juntosui_shot_conv_modo_atual() == 2);
  assert(compChamarCalls == 1 && !strcmp(fakeCompChamado, "cel-1"));
  assert(f10.focoConvite.kind == F10_FK_FRIEND && !strcmp(f10.focoConvite.member_id, "u-leo"));
  stepFrames(25, 16);
  assert(hasText("Enviado para o celular de"));

  // UP twice -> Usar QR -> OK switches to QR mode (L-06)
  keyPress(SDLK_UP);
  keyPress(SDLK_UP);
  assert(f10.focoConvite.kind == F10_FK_ACTION && f10.focoConvite.action_id == F10_ACT_USAR_QR);
  keyPress(SDLK_RETURN);
  assert(juntosui_shot_conv_modo_atual() == 0 && pedirCelularCalls >= 1);

  // Force N04 10-minute expiry -> invalidates previous QR and focuses "Gerar outro"
  fakeClock += F10_QR_TTL_MS + 1000u;
  stepFrames(2, 16);
  assert(juntosui_shot_conv_modo_atual() == 1);
  assert(hasText("O QR venceu. O código continua valendo."));
  assert(f10.focoConvite.action_id == F10_ACT_GERAR_OUTRO_QR);
  pedirCelularCalls = 0;
  keyPress(SDLK_RETURN);
  assert(pedirCelularCalls == 1);
  // Back dismisses the QR alone. Staying in the room restores the invite seat.
  stepFrames(25, 16);
  keyPress(SDLK_ESCAPE);
  stepFrames(25, 16);
  assert(!f10.mostrarConvite && f10.camada == F10_CAM_SALA && f10.lobbyAberto);
  assert(f10.focoSala.action_id == F10_ACT_CONVIDAR && sairCalls == 0);
  keyPress(SDLK_ESCAPE);
  stepFrames(25, 16);
  assert(f10.camada == F10_CAM_SAIR && f10.focoPergunta == 0);
  keyPress(SDLK_RETURN);
  stepFrames(25, 16);
  assert(f10.camada == F10_CAM_SALA && f10.focoSala.action_id == F10_ACT_CONVIDAR);
  assert(sairCalls == 0 && encerrarCalls == 0);
  puts("PASS: test_convidar_companion_and_n04_expiry");
}

static void test_t28_t38_countdown_cinema_t39(void) {
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(25, 16);

  // T28a reconnecting
  fakeReconectando = 1;
  stepFrames(5, 16);
  assert(juntosui_shot_ilha_aviso_tipo() == (int)F10_AVISO_RECONECTANDO);
  assert(hasText("Reconectando"));

  // T28b frozen lobby
  fakeReconectando = 0; fakeCaiu = 1;
  stepFrames(5, 16);
  assert(juntosui_shot_t28b_ativo() == 1);
  assert(hasText("Tentar de novo") && hasText("Conexão perdida"));
  keyPress(SDLK_RETURN);
  assert(tentarReconCalls == 1 && !juntos_conexao_caiu());

  // T38b: no local source -> "Escolher fonte" primary safe action
  fakeReconectando = 0;
  snprintf(fakeMotor.sala.m[0].st, sizeof fakeMotor.sala.m[0].st, "semfonte");
  juntosui_fonte_diferente(JSF_NENHUMA, 0);
  stepFrames(5, 16);
  assert(hasText("Sem fonte nesta TV") && hasText("Escolher fonte"));
  assert(f10.focoSala.action_id == F10_ACT_ESCOLHER_FONTE);

  // Countdown C-01..C-03
  snprintf(fakeMotor.sala.m[0].st, sizeof fakeMotor.sala.m[0].st, "pronto");
  juntosui_fonte_diferente(JSF_DIFERENTE, 0);
  fakeMotor.sala.rel.estado = JSE_TOCANDO;
  fakeMotor.sala.rel.t0 = (double)f10AgoraMs() + 3000.0;
  juntosui_shot_contagem(3);
  stepFrames(5, 16);
  assert(hasText("Começando juntos"));
  juntosui_shot_contagem(0);

  // Cinema C-04
  fakeMotor.sala.rel.estado = JSE_TOCANDO;
  f10.cinemaAtivo = 1;
  stepFrames(5, 16);
  assert(hasText("O título começou") && hasText("Assistir"));

  // D-01 T39 passive over Detail (does not consume arrows/OK!)
  fakeJuntosAtivo = fakeJuntosNoPlayer = 0;
  fakePlayerAberto = 0;
  juntosui_sala_fechou();
  juntosui_sala_descartada();
  assert(f10.t39Ativo == 1 && juntosui_cobre_ilha() == 1 && !juntosui_aberta());
  stepFrames(25, 16);
  assert(hasText("Sala descartada"));
  {
    SDL_Event ev = {0};
    ev.type = SDL_KEYDOWN;
    ev.key.keysym.sym = SDLK_RIGHT;
    assert(juntosui_evento_sdl(&ev) == 0);
    ev.key.keysym.sym = SDLK_RETURN;
    assert(juntosui_evento_sdl(&ev) == 0);
  }

  // Reduced motion settles in 120 ms
  resetFixture();
  fakeReduzidas = 1;
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(8, 16);
  assert(juntosui_cobre_tela() == 1);
  puts("PASS: test_t28_t38_countdown_cinema_t39");
}

static void test_l13_f09_pedido_and_hooks(void) {
  // L-13 strong hooks for streams.c
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(5, 16);
  assert(f10_streams_sala_bloco_h() > 170.0f);
  assert(stream_folha_sala_h == f10_streams_sala_bloco_h);
  nRendered = 0;
  f10_streams_sala_bloco_desenhar(1144.0f, 750.0f, 696.0f, 1.0f);
  assert(hasText("Escolha uma fonte para começar") && hasText("Samsung · Tizen"));
  f10.retornarFocoEscolherFonte = 1;
  f10_surf_open(&f10.surfFontes, f10AgoraMs());
  f10_streams_sala_retornar_foco();
  assert(f10.camada == F10_CAM_SALA);
  assert(f10.focoSala.action_id == F10_ACT_ESCOLHER_FONTE);
  // Fontes aberto direto pelo player nao pertence ao lobby: o retorno nao reabre
  // uma camada invisivel nem captura os controles do player.
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(25, 16);
  f10.camada = F10_CAM_NADA;
  f10.camadaVisual = F10_CAM_NADA;
  f10_surf_reset(&f10.surfFontes);
  f10.retornarFocoEscolherFonte = 1;
  f10_streams_sala_retornar_foco();
  assert(f10.camada == F10_CAM_NADA && f10.camadaVisual == F10_CAM_NADA);

  // F09 CAMADA_PEDIDO: safe focus 1 (Recusar), Back rejects, 30s timeout auto-rejects
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(25, 16);
  {
    JsEvento ev = {0};
    ev.tipo = JSV_PEDIDO;
    snprintf(ev.quem, sizeof ev.quem, "u-ped1");
    snprintf(ev.nome, sizeof ev.nome, "Beto");
    juntosui_evento(&ev);
    assert(f10.camada == F10_CAM_PEDIDO && foco == 1);
    // Duplicate same requester ignored
    juntosui_evento(&ev);
    assert(aceitarCalls == 0);
    // Cinema must NOT auto-start while CAMADA_PEDIDO is open
    fakeMotor.sala.rel.estado = JSE_TOCANDO;
    fakeMotor.sala.rel.t0 = (double)fakeClock - 100.0;
    fakeMotor.prontoAnterior = 1;
    stepFrames(2, 16);
    assert(f10.camada == F10_CAM_PEDIDO && !f10.cinemaAtivo);
    // Timeout 30 s auto-rejects safely
    fakeClock += PEDIDO_PRAZO_MS + 100u;
    juntosui_atualizar(fakeClock);
    assert(f10.camada == F10_CAM_SALA && aceitarCalls == 1 && lastAceito == 0);
  }

  // Player strong hooks: regua, anel carga, cancel focus, suprime plrilha
  resetFixture();
  fakeJuntosAtivo = fakeJuntosNoPlayer = fakePlayerAberto = 1;
  assert(juntosui_suprime_plrilha_player() == 0);
  assert(juntosui_abrir_regua_player() == 1);
  assert(f10.camada == F10_CAM_REACOES && juntosui_suprime_plrilha_player() == 1);
  f10_player_fechar(&f10);
  {
    SDL_Event d = {0};
    double aOut = 0.0;
    d.type = SDL_KEYDOWN;
    d.key.keysym.sym = SDLK_RETURN;
    assert(juntosui_evento_sdl(&d) == 1);
    assert(juntosui_anel_carga_player(f10AgoraMs() + 250u, &aOut) >= 0.49 && aOut > 0.9);
    juntosui_cancelar_pressao_foco();
    assert(juntosui_anel_carga_player(f10AgoraMs() + 300u, &aOut) == 0.0);
  }
  assert(txtBadAlpha == 0);
  puts("PASS: test_l13_f09_pedido_and_hooks");
}

static void test_codex_r2_p1_1_p1_2_p1_4(void) {
  /* [Codex P1-1] M6 -> Player limpa surfSala, suprime_plrilha==0 e lobby_rendered==0 */
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(25, 16);
  f10.cinemaAtivo = 1;
  f10.cinemaStartMs = 0u;
  f10s_iniciar_m6(&f10, f10AgoraMs());
  stepFrames(100, 16); /* > 1500 ms: M6 settled */
  assert(f10.lobbyAberto == 0 && f10.cinemaAtivo == 0 && f10.camada == F10_CAM_NADA);
  assert(f10.surfSala.active == 0 && f10.surfSala.open == 0);
  assert(juntosui_suprime_plrilha_player() == 0);
  rectDraws = 0; vidroFolhaDraws = 0; nRendered = 0;
  juntosui_desenhar(fakeClock);
  assert(rectDraws == 0 && vidroFolhaDraws == 0 && nRendered == 0);

  /* [Codex P1-2] Escolher titulo suspende desenho, cobertura e foco do lobby + retorno limpo */
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(25, 16);
  f10s_abrir_ajustes(&f10, f10AgoraMs());
  stepFrames(25, 16);
  assert(f10.focoAjustes.action_id == F10_ACT_ESCOLHER_TITULO);
  keyPress(SDLK_RETURN);
  assert(juntosui_escolhendo_filme() == 1);
  assert(juntosui_cobre_tela() == 0);
  assert(juntosui_suprime_plrilha_player() == 0);
  rectDraws = 0; vidroFolhaDraws = 0; nRendered = 0;
  juntosui_desenhar(fakeClock);
  assert(rectDraws == 0 && vidroFolhaDraws == 0 && nRendered == 0);
  juntosui_voltar_filme();
  stepFrames(25, 16);
  assert(juntosui_escolhendo_filme() == 0 && f10.camada == F10_CAM_SALA && juntosui_cobre_tela() == 1);

  /* [Codex P1-4] F09 CAMADA_PEDIDO visivel e interativo mesmo com plrilha suprimida (lobby E N05) */
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(25, 16);
  assert(juntosui_suprime_plrilha_player() == 1);
  {
    JsEvento ev = {0};
    ev.tipo = JSV_PEDIDO;
    snprintf(ev.quem, sizeof ev.quem, "u-ped-lobby");
    snprintf(ev.nome, sizeof ev.nome, "Beto");
    juntosui_evento(&ev);
  }
  assert(f10.camada == F10_CAM_PEDIDO && foco == 1);
  nRendered = 0;
  juntosui_desenhar(fakeClock);
  assert(hasText("Quer entrar na sala") && hasText("Deixar entrar") && hasText("Recusar"));
  keyPress(SDLK_LEFT);
  keyPress(SDLK_RETURN);
  assert(aceitarCalls == 1 && lastAceito == 1 && f10.camada == F10_CAM_SALA);

  /* F09 durante N05 ativo no player (plrilha suprimida) */
  resetFixture();
  fakeJuntosAtivo = fakeJuntosNoPlayer = fakePlayerAberto = 1;
  fakeN05Ativo = 1;
  {
    JsEvento evN05 = { .tipo = JSV_AVISO, .k = "esperando", .quem = "u-bia", .nome = "Bia", .n = 12 };
    juntosui_evento(&evN05);
  }
  stepFrames(5, 16);
  assert(juntosui_suprime_plrilha_player() == 1);
  {
    JsEvento ev = {0};
    ev.tipo = JSV_PEDIDO;
    snprintf(ev.quem, sizeof ev.quem, "u-ped-n05");
    snprintf(ev.nome, sizeof ev.nome, "Clara");
    juntosui_evento(&ev);
  }
  assert(f10.camada == F10_CAM_PEDIDO && foco == 1);
  nRendered = 0;
  juntosui_desenhar(fakeClock);
  assert(hasText("Quer entrar na sala") && hasText("Clara") && hasText("Deixar entrar") && hasText("Recusar"));
  keyPress(SDLK_ESCAPE);
  assert(aceitarCalls == 1 && lastAceito == 0 && f10.camada == F10_CAM_NADA);

  puts("PASS: test_codex_r2_p1_1_p1_2_p1_4");
}

static void test_folha_sem_troca_e_arte(void) {
  resetFixture();
  juntosui_abrir_folha(0, 2, 4);
  stepFrames(25, 16);
  assert(f10.plateia && juntosui_cobre_tela() && hasText("Começar agora"));
  fakeMotor.sala.trocaManual = 0;
  fsIr(FS_AJUSTES, 0);
  assert(fsFoco == 1 && fsHabilitado(fsFoco));
  fakeMotor.sala.trocaManual = 1;
  fsIr(FS_AJUSTES, 0);
  assert(fsFoco == 0);
  snprintf(shotArte, sizeof shotArte, "hero.jpg");
  consultasHero = 0;
  fakeVidro = f10.arteFundoSolido = 0;
  plArteZ(0, 0, 1);
  assert(consultasHero == 0);
  f10.arteFundoSolido = 1;
  plArteZ(0, 0, 1);
  assert(consultasHero == 1);
  fakeVidro = 1;
  f10.arteFundoSolido = 0;
  plArteZ(0, 0, 1);
  assert(consultasHero == 2);
  shotArte[0] = 0;
  puts("PASS: foco inicial e arte da folha");
}

int main(void) {
  test_folha_sem_troca_e_arte();
  // Os contratos 15/12 abaixo usam a grade de assentos anterior a Plateia da TV.
  layoutLegado = 1;
  test_lobby_15_12_and_seats();
  test_ajustes_and_sair_entrar();
  test_convidar_companion_and_n04_expiry();
  test_t28_t38_countdown_cinema_t39();
  test_l13_f09_pedido_and_hooks();
  test_codex_r2_p1_1_p1_2_p1_4();
  puts("ALL PASS: f10_lote1_core (UI)");
  return 0;
}
