/* A aba Tabela da folha do jogo (canaljogo.inc) respeita "Ocultar placares":
 * ficam posicao e clube, como na tabela da central de Esportes. */
#include "../src/canallista.c"
#include <assert.h>

static char visto[8192];
static void anotar(const char *s) { size_t n = strlen(visto); snprintf(visto + n, sizeof visto - n, "[%s]", s ? s : ""); }
static int apareceu(const char *s) { char t[80]; snprintf(t, sizeof t, "[%s]", s); return strstr(visto, t) != NULL; }

static int oculto = 1;
static EspClassif tabela[2] = {
  { .id = "a", .curto = "Clube A", .pos = 1, .jogos = 37, .vitorias = 23, .derrotas = 9, .pontos = 71, .saldo = 41 },
  { .id = "b", .curto = "Clube B", .pos = 2, .jogos = 36, .vitorias = 19, .derrotas = 11, .pontos = 64, .saldo = -13 },
};
int ajustes_esportes_sem_spoiler(void) { return oculto; }
int esportes_classificacao_n(void) { return 2; }
const EspClassif *esportes_classificacao_item(int i) { return &tabela[i]; }
int esportes_classificacao_carregando(void) { return 0; }
int esportes_estatisticas_n(void) { return 0; }
int esportes_estatisticas_carregando(void) { return 0; }
int esportes_lances_n(void) { return 0; }
const EspEstatistica *esportes_estatistica_item(int i) { (void)i; return NULL; }
const EspLance *esportes_lance(int i) { (void)i; return NULL; }
int esportes_carregando(void) { return 0; }
int esportes_segue_evento(const EspEvento *e) { (void)e; return 0; }
void esportes_pedir_classificacao(int m, const EspLiga *l) { (void)m; (void)l; }
void esportes_pedir_estatisticas(int m, const EspLiga *l, const char *id) { (void)m; (void)l; (void)id; }
void esportes_pedir_eventos(int m, const EspLiga *l, int a) { (void)m; (void)l; (void)a; }

const char *i18n(const char *s) { return s; }
TxtEstilo txt_papel_vod(int c, int p) { TxtEstilo e; memset(&e, 0, sizeof e); (void)c; (void)p; return e; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; return (int)strlen(s) * 10; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  TxtLinha l; memset(&l, 0, sizeof l); (void)e; (void)r; (void)g; (void)b; (void)a;
  anotar(s); l.w = (int)strlen(s) * 10; l.h = 24; return l;
}
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) { return txt_linha(e, s, r, g, b, a); }
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { (void)w; return txt_linha(e, s, r, g, b, a); }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; }

void gfx_cor(GfxRect q, float raio, float r, float g, float b, float a) { (void)q; (void)raio; (void)r; (void)g; (void)b; (void)a; }
void gfx_degrade(GfxRect q, float raio, int h, int n, const float *pos, const unsigned *cor) { (void)q; (void)raio; (void)h; (void)n; (void)pos; (void)cor; }
void gfx_rect(GfxRect q, GLuint t, GfxModo m, float f, float px, float py, float raio, float r, float g, float b, float a) { (void)q; (void)t; (void)m; (void)f; (void)px; (void)py; (void)raio; (void)r; (void)g; (void)b; (void)a; }
void gfx_icone(GfxRect q, const char *n, float r, float g, float b, float a) { (void)q; (void)n; (void)r; (void)g; (void)b; (void)a; }
void gfx_logo(GfxRect q, GLuint t, float a) { (void)q; (void)t; (void)a; }
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
void gfx_sem_recorte(void) {}
void gfx_transformar(float ox, float oy, float s, float dx, float dy) { (void)ox; (void)oy; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
int gfx_transformado(void) { return 0; }
GfxTransforma gfx_transforma_ler(void) { return (GfxTransforma){ 0, 0, 0, 1, 0, 0 }; }
void gfx_transforma_por(GfxTransforma t) { (void)t; }
GLuint tex_obter_larg(const char *u, float w) { (void)u; (void)w; return 0; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int i, int j) { (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)i; (void)j; }
int ajustes_animacoes_reduzidas(void) { return 1; }
float gfx_opacidade_grupo = 1.0f;
Uint32 SDL_GetTicks(void) { return 1000; }
int ajustes_foco_acento(void) { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
int ajustes_vidro(void) { return 0; }
void plrui_linha_foco(GfxRect r, float raio, float a) { (void)r; (void)raio; (void)a; }
int plrui_tinta(void) { return 16; }
void plrilha_hora_atual(char *h, size_t n) { snprintf(h, n, "12:00"); }
void plrilha_fim_desenhar(const char *f, float vaga, float yc, float a) { (void)f; (void)vaga; (void)yc; (void)a; }
void menu_avatar_d21(float x, float y, float s, float a) { (void)x; (void)y; (void)s; (void)a; }

// O que so os caminhos de teclas e lista usam.
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 0; }
char *dados_ler(const char *n) { (void)n; return NULL; }
const char *guia_canal_grupo_id(const char *id) { return id; }
const char *guia_canal_origem(void) { return ""; }
int guia_canais_recentes(int *i, int m) { (void)i; (void)m; return 0; }
int guia_item_do_canal(const char *id, const char *n, const char *b, CatItem *it) { (void)id; (void)n; (void)b; (void)it; return 0; }
int guia_lista_canais(int c, int *o, int m) { (void)c; (void)o; (void)m; return 0; }
int guia_lista_canal(int i, GuiaListaCanal *o) { (void)i; (void)o; return 0; }
int guia_lista_categorias(int *o, int m) { (void)o; (void)m; return 0; }
int guia_lista_item(int i, CatItem *it) { (void)i; (void)it; return 0; }
unsigned guia_lista_revisao(void) { return 0; }
int guia_lista_total(void) { return 0; }
int guia_m3u_canal(const char *id, char *u, size_t nu, char *ua, size_t nua, char *r, size_t nr) { (void)id; (void)u; (void)nu; (void)ua; (void)nua; (void)r; (void)nr; return 0; }
int guia_recente_fixar(const char *id, int f) { (void)id; (void)f; return 0; }
int guia_recente_fixo(const char *id) { (void)id; return 0; }
void guia_recente_tirar(const char *id) { (void)id; }
int guia_zap_da_volta(const char *id, int d) { (void)id; (void)d; return 0; }
int layout_modo_mobile(void) { return 0; }
int liveturbo_limite(const char *f) { (void)f; return 0; }
int perfis_ativo(void) { return 1; }
int perfis_verificar_pin(int i, const char *p) { (void)i; (void)p; return 0; }
int player_canal_limpo(void) { return 0; }
int player_controles_visiveis(void) { return 0; }
int player_canal_rever(int s) { (void)s; return 0; }
const char *player_id_canal(void) { return "c"; }
const char *player_titulo_canal(void) { return ""; }
void player_toast_ex(const char *t, unsigned ms, const char *ic, int tom) { (void)t; (void)ms; (void)ic; (void)tom; }
int video_mv_max(void) { return 1; }
int xtream_canal_limitado(const char *id) { (void)id; return 0; }

static void desenhar(int aba) { jgAba = aba; visto[0] = 0; jogoOuJuntosDesenhar(1.0f); }
static void conferir(const char *mod, const char *const *cab, const char *const *num, int esperado) {
  snprintf(jgEv.modalidade, sizeof jgEv.modalidade, "%s", mod);
  desenhar(JA_TABELA);
  assert(apareceu("Clube A") && apareceu("Clube B") && apareceu("1") && apareceu("2"));
  for (int i = 0; i < 3; i++) assert(apareceu(cab[i]) == esperado);
  for (int i = 0; i < 6; i++) assert(apareceu(num[i]) == esperado);
}
int main(void) {
  static const char *const cabFut[] = { "J", "SG", "Pts" }, *const numFut[] = { "37", "+41", "71", "36", "\xe2\x88\x92" "13", "64" };
  static const char *const cabBas[] = { "J", "V", "D" }, *const numBas[] = { "37", "23", "9", "36", "19", "11" };
  modo = M_JOGO;
  snprintf(jgEv.participantes[0].id, sizeof jgEv.participantes[0].id, "a");
  snprintf(jgEv.participantes[1].id, sizeof jgEv.participantes[1].id, "b");
  conferir("soccer", cabFut, numFut, 0);
  conferir("basketball", cabBas, numBas, 0);
  oculto = 0;
  conferir("soccer", cabFut, numFut, 1);
  conferir("basketball", cabBas, numBas, 1);
  // "Mostrar neste jogo", pelo botao da aba Numeros, libera a tabela tambem.
  oculto = 1; jgAba = JA_NUMEROS; jgFoco = 0; jgOk();
  conferir("soccer", cabFut, numFut, 1);
  puts("canaljogo_tabela: ok");
  return 0;
}

// Escala da tela (gfx.c): neste teste a interface fica em 100%.
float gfx_escala_ui(void) { return 1.0f; }
