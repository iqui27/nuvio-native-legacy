// A folha nova da TV (faixas_folha_tv.inc, faixas_estilo_tv.inc) fica desligada nestes testes:
// so precisa ligar o executavel. Inclua depois de "../src/faixas.c".
// Excecao: faixas_audioext_tv.c liga a folha com osdNovoTeste para testar os cartoes e a regua.
const int VEL_LISTA[VEL_N] = { 75, 100, 125, 150, 175, 200 };
int addons_legendas_busca_manual(int p) { (void)p; return 0; }
__attribute__((weak)) int ajustes_audio_offset_ms(void) { return 0; }
__attribute__((weak)) void ajustes_audio_offset_definir(int ms) { (void)ms; }
const char *audioinfo_canais(int n) { (void)n; return ""; }
const char *audioinfo_codec(const char *c) { (void)c; return ""; }
void ftv_cartao(GfxRect r, float raio, float f, float g, float a) { (void)r; (void)raio; (void)f; (void)g; (void)a; }
void ftv_foco(FtvMola *m, int on, float dt) { (void)m; (void)on; (void)dt; }
static int checksTv;
static float checkTvY;
void ftv_icone(const char *i, float x, float y, float t, float f, float k, float a) {
  (void)x; (void)t; (void)f; (void)k;
  if (a > 0 && !strcmp(i, "pl_check")) { checksTv++; checkTvY = y; }
}
void ftv_item_ini(GfxRect r, float f) { (void)r; (void)f; }
void ftv_item_fim(void) {}
void ftv_linha(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; (void)f; (void)a; }
float ftv_texto(TxtEstilo e, const char *s, float x, float y, float m, int al, float f, float k, float a) { (void)e; (void)s; (void)x; (void)y; (void)m; (void)al; (void)f; (void)k; (void)a; return 0; }
int ftv_tinta(float f) { (void)f; return 243; }
void gfx_sombra_caixa(GfxRect r, float raio, float dx, float dy, float b, unsigned c) { (void)r; (void)raio; (void)dx; (void)dy; (void)b; (void)c; }
#ifndef NV_TOUCH_UI   // na de toque o teste tem os seus
int layout_modo_mobile(void) { return 0; }
#endif
int legenda2_traduzida(void) { return 0; }
#ifndef NV_TESTE_TRADUCAO_UI
void legendasui_abrir_segunda(void) {}
void legendasui_abrir_todas(void) {}
void legendasui_abrir_todas_base(void) {}
void legendasui_definir_traducao(const char *(*s)(void), void (*a)(void), void (*g)(void), void (*x)(void)) { (void)s; (void)a; (void)g; (void)x; }
int legendasui_base_traducao_oferecida(void) { return 0; }
void ialegtrad_stats(IaLegTradStats *s) { *s = (IaLegTradStats){0}; }
int ialegtrad_disponibilidade(void) { return IALEGTRAD_BLOQUEADA; }
int ialegtrad_permitir(int v) { (void)v; return 0; }
int ialegenda_consentimento(void) { return 0; }
int ialegenda_traducao_espera_s(void) { return 0; }
int farolconsent_llm_ativo(void) { return 0; }
unsigned long long farolconsent_identidade(int *t, unsigned long long *g) { (void)t; (void)g; return 1; }
int farolconsent_definir(int v) { (void)v; return 0; }
uint64_t legenda2_sessao(void) { return 1; }
unsigned legenda_geracao(void) { return 1; }
uint64_t perfis_identidade_geracao(void) { return 1; }
#endif
const char *legendasui_segunda_texto(void) { return ""; }
const char *legendasui_sync_texto(void) { return ""; }
void legendasui_sync_agir(void) {}
float marca_linha_tinta(FormatoMarca f, float x, float y, float c, float t, float a) { (void)f; (void)x; (void)y; (void)c; (void)t; (void)a; return 0; }
int marca_som(const char *c) { (void)c; return -1; }
const VideoLegendaEstilo *player_leg_estilo_padrao(void) { static VideoLegendaEstilo e; return &e; }
static int osdNovoTeste;
int player_osd_novo(void) { return osdNovoTeste; }
void plrui_amostra(GfxRect r, float raio, unsigned c, float a) { (void)r; (void)raio; (void)c; (void)a; }
void plrui_foco_lista(GfxRect r, float raio, float a) { plrui_linha_foco(r, raio, a); }
PlruiSobre plrui_sobre_ini(int on) { PlruiSobre s = { 0, 1.0f }; (void)on; return s; }
void plrui_sobre_fim(PlruiSobre *a) { (void)a; }
int video_tem_atmos(void) { return 0; }
int addons_legendas_copiar(Legenda *d, int m, unsigned *g, int *p) { (void)d; (void)m; (void)g; (void)p; return 0; }
// O que as listas novas (faixas_lista_tv.inc) chamam. Fracos: o teste que tem o seu, vale o dele.
#define FRACO __attribute__((weak))
FRACO int ajustes_animacoes_reduzidas(void) { return 0; }
FRACO int ajustes_player_foco;
FRACO void ftv_chave(float x, float y, float l, float f, float a) { (void)x; (void)y; (void)l; (void)f; (void)a; }
FRACO float ftv_viva_altura(const FtvViva *l, int n) { return n ? l->aberta + (n - 1) * (l->fechada + l->vao) : 0; }
FRACO float ftv_viva_luz(GfxRect r, float f, float a) { (void)r; (void)a; return f; }
FRACO void ftv_viva_passo(FtvViva *l, int c, int n, int f, float j) {
  (void)c; (void)j; l->foco = f;
  for (int i = 0; i < n && i < FTV_LV_MAX; i++) l->f[i] = i == f;
}
FRACO void ftv_viva_textos(float f, float *c, float *k) { *c = 1 - f; *k = f; }
FRACO float ftv_viva_y(const FtvViva *l, int i, float *h) {
  if (h) *h = i == l->foco ? l->aberta : l->fechada;
  return i * (l->fechada + l->vao) + (i > l->foco ? l->aberta - l->fechada : 0);
}
FRACO void gfx_foco_pintar(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; (void)f; (void)a; }
FRACO void legendasui_abrir_busca(void) {}
static int idiomasTeste, passoIdiomaTeste;
FRACO void legendasui_abrir_idiomas(int passo) { idiomasTeste = 1; passoIdiomaTeste = passo; }
FRACO int legendasui_idiomas_tv(const LegUiCand **ativa) { if (ativa) *ativa = NULL; return 2; }
FRACO const char *legendasui_tipo_rotulo(const LegUiCand *c) { (void)c; return NULL; }
FRACO int legendasui_total_todas(void) { return 0; }
FRACO const char *legendasui_tv_titulo(void) { return NULL; }
#ifndef NV_TOUCH_UI   // na de toque o teste tem os seus
FRACO void ponteiro_alvo_faixa(float x, float y, float w, float h, float a, float b, PonteiroFn f, PonteiroFn g, int i, int j) {
  float y0 = fmaxf(y, a), y1 = fminf(y + h, b);
  if (y0 < y1) ponteiro_alvo(x, y0, w, y1 - y0, f, g, i, j);
}
#endif
FRACO float stream_marcas_fileira(const Stream *s, float x, float y, float c, float m, int r, float f, float a) { (void)s; (void)x; (void)y; (void)c; (void)m; (void)r; (void)f; (void)a; return 0; }
FRACO void stream_qualidade_texto(const Stream *s, char *b, size_t n) { (void)s; if (n) b[0] = 0; }
FRACO float txt_bloco_corta_bruto(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float l, float a, int n) { (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)l; (void)a; (void)n; return 0; }
FRACO void ftv_abas(GfxRect r, const char *const *rot, int n, int sel, FtvMola *f, int on, float dt, float a) { (void)r; (void)rot; (void)n; (void)sel; (void)f; (void)on; (void)dt; (void)a; }
