#include "perfil.h"
#include "perfildados.h"
#include "diarioperfil.h"
#include "diario.h"
void diario_nome_definir(const char *id, const char *titulo, int ano, const char *poster);
#include "diarionuvem.h"
#include "ilha.h"
#include "text.h"
#include "gfx.h"
#include "plrui.h"
#include "ponteiro.h"
#include "recomenda.h"
#include "caca.h"
#include "trava.h"
#include "companion.h"
#include "companionui.h"
#include "conquistasdados.h"
#include "catalogo.h"
#include "socialvis.h"
#include "travaui.h"
#include "dados.h"
#include "perfis.h"
#include "sessao.h"
#include "rede.h"
#include "tex_cache.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ------------------------------------------------------------------ stubs globais de estado
float gfx_tex_aspect_atual = 1.0f;

static int gSessaoLogada = 1;
static int gTraktAtivo = 1;
static int gSimklAtivo = 0;
static int gVidro = 1;
static int gRecAtivo = 1;
static int gRecN = 0;
static int gRecNovas = 0;
static int gAmigosN = 2;
static CqMapa gMapa = {0};
static int gCompanionCon = 1;
static CompDispositivo gCompDisps[COMP_MAX_DISPOSITIVOS];
static int gCompDispN = 1;

static int gSpinDraws = 0;
static int gSkelRectDraws = 0;
static int gCqdCarregarChamadas = 0;
static int gCqdAtualizarChamadas = 0;
static int gPerfilAtivoIdx = 1;
static int gPerfilInfantil = 0;
static int gMenuAberto = 0;
static int gFocoPintado = 0;
static int gI18nCanario = 0;
static int gI18nDuploErro = 0;
static char gTexts[512][160];
static int gTextN = 0;
static int gAskPopupCalled = 0;
static char gAskPopupKicker[128] = "UNSET";

static void gravarTexto(const char *s) {
  if (!s || !s[0] || gTextN >= 512) return;
  snprintf(gTexts[gTextN++], 160, "%s", s);
}

static int contemTexto(const char *sub) {
  for (int i = 0; i < gTextN; i++) {
    if (strstr(gTexts[i], sub) != NULL) return 1;
  }
  return 0;
}

static void limparQuadro(void) {
  gSpinDraws = 0;
  gSkelRectDraws = 0;
  gTextN = 0;
}

// ------------------------------------------------------------------ stubs de sistema / SDL / Rede / Dados
typedef struct { char nome[64]; unsigned char *dados; size_t tam; } FsArq;
static FsArq fsArqs[32];
static int fsN = 0;

static void fsZerar(void) {
  for (int i = 0; i < fsN; i++) free(fsArqs[i].dados);
  fsN = 0;
}

char *dados_ler(const char *nome) {
  for (int i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome)) {
      char *cop = malloc(fsArqs[i].tam + 1u);
      memcpy(cop, fsArqs[i].dados, fsArqs[i].tam);
      cop[fsArqs[i].tam] = 0;
      return cop;
    }
  }
  return NULL;
}

int dados_gravar_leve(const char *nome, const char *conteudo) {
  return dados_gravar(nome, conteudo);
}

int dados_apagar(const char *nome) {
  for (int i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome)) {
      free(fsArqs[i].dados);
      fsArqs[i] = fsArqs[--fsN];
      return 1;
    }
  }
  return 0;
}

int dados_gravar(const char *nome, const char *conteudo) {
  size_t tam = conteudo ? strlen(conteudo) : 0u;
  for (int i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome)) {
      free(fsArqs[i].dados);
      fsArqs[i].dados = malloc(tam + 1u);
      if (tam) memcpy(fsArqs[i].dados, conteudo, tam);
      fsArqs[i].dados[tam] = 0;
      fsArqs[i].tam = tam;
      return 1;
    }
  }
  if (fsN >= 32) return 0;
  snprintf(fsArqs[fsN].nome, sizeof fsArqs[fsN].nome, "%s", nome);
  fsArqs[fsN].dados = malloc(tam + 1u);
  if (tam) memcpy(fsArqs[fsN].dados, conteudo, tam);
  fsArqs[fsN].dados[tam] = 0;
  fsArqs[fsN].tam = tam;
  fsN++;
  return 1;
}

Uint32 SDL_GetTicks(void) { return 1000u; }

int sessao_logada(void) { return gSessaoLogada; }
int sessao_token_copiar(char *dst, size_t n) {
  if (dst && n) snprintf(dst, n, "%s", gSessaoLogada ? "tok-test" : "");
  return gSessaoLogada;
}
int trakt_ativo(void) { return gTraktAtivo; }
unsigned long long trakt_credencial_geracao(void) { return 1u; }
int simkl_ativo(void) { return gSimklAtivo; }
unsigned long long simklauth_credencial_copiar(char *dst, size_t tam) {
  (void)dst; (void)tam; return 1u;
}
int perfil_infantil_ativo(void) { return gPerfilInfantil; }

static ContaPerfil gPerfilLista[2] = {
  { .indice = 1, .nome = "Henrique" },
  { .indice = 2, .nome = "Marina" }
};
int perfis_ativo(void) { return gPerfilAtivoIdx; }
int perfis_n(void) { return 2; }
const ContaPerfil *perfis_item(int i) { return (i >= 0 && i < 2) ? &gPerfilLista[i] : NULL; }
const ContaPerfil *perfis_item_ativo(void) { return (gPerfilAtivoIdx == 2) ? &gPerfilLista[1] : &gPerfilLista[0]; }

char *rede_baixar_st(const char *u, int s, const char *const *h, int *st) {
  (void)u; (void)s; (void)h; if (st) *st = 0; return NULL;
}
char *rede_postar_st(const char *u, int s, const char *const *h, const char *c, int *st) {
  (void)u; (void)s; (void)h; (void)c; if (st) *st = 0; return NULL;
}

const char *i18n(const char *s) {
  if (!s) return "";
  if (gI18nCanario) {
    if (!strcmp(s, "Filmes")) return "__I18N_FILMES__";
    if (!strcmp(s, "__I18N_FILMES__")) { gI18nDuploErro++; return "DUPLO"; }
    if (!strcmp(s, "Tudo")) return "__I18N_TUDO__";
    if (!strcmp(s, "__I18N_TUDO__")) { gI18nDuploErro++; return "DUPLO"; }
    if (!strcmp(s, "Mais vistos")) return "__I18N_MAIS__";
    if (!strcmp(s, "__I18N_MAIS__")) { gI18nDuploErro++; return "DUPLO"; }
  }
  return s;
}
void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
static int gMovReduzido = 1;
int ajustes_animacoes_reduzidas(void) { return gMovReduzido; }
int ajustes_idioma(void) { return 0; }
int ajustes_relogio_12h(void) { return 0; }
int ajustes_tinta_foco(void) { return 20; }
int ajustes_vidro(void) { return gVidro; }

int recommends_helper_placeholder = 0;
int recomenda_ativo(void) { return gRecAtivo; }
int recomenda_n(void) { return gRecN; }
int recomenda_n_novas(void) { return gRecNovas; }

int socialvis_n_amigos(void) { return gAmigosN; }
const SvAmigo *socialvis_amigo(int i) {
  static SvAmigo a = { .id = "am1", .nome = "Ana" };
  return (i >= 0 && i < gAmigosN) ? &a : NULL;
}

int caca_n(void) { return 0; }
unsigned caca_revisao(void) { return 0; }
int caca_info(int i, CacaInfo *saida) { (void)i; (void)saida; return 0; }

int trava_n(void) { return 0; }
int trava_perfil_ativo(void) { return 1; }
int trava_membro_do_perfil(const Trava *tv, int perfil) { (void)tv; (void)perfil; return -1; }
const Trava *trava_i(int i) { (void)i; return NULL; }
const TravaPerfil *trava_perfil_indice(int indice) { (void)indice; return NULL; }
static int gTravaAberta;
static int gTravaAtualizacoes;
void travaui_perfil_entrar(void) { gTravaAberta = 1; }
int travaui_perfil_evento(const SDL_Event *e) { (void)e; return gTravaAberta; }
void travaui_perfil_atualizar(float dt) { (void)dt; gTravaAtualizacoes++; }
void travaui_perfil_desenhar(float x, float y, float w, float h, float a) {
  (void)x; (void)y; (void)w; (void)h; (void)a;
}

int companion_conectado_n(void) { return gCompanionCon; }
int companion_dispositivos(CompDispositivo *out, int max) {
  int n = gCompDispN < max ? gCompDispN : max;
  for (int i = 0; i < n; i++) out[i] = gCompDisps[i];
  return n;
}
static int gCompAberta;
static int gCompDesenhos, gRecorteAtivo;
int companionui_aberta(void) { return gCompAberta; }
void companionui_abrir_gerenciar(void) { gCompAberta = 1; }
void companionui_fechar(void) { gCompAberta = 0; }
void companionui_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; }
void companionui_desenhar(Uint32 agora) { (void)agora; assert(!gRecorteAtivo); gCompDesenhos++; }
int companionui_evento(const SDL_Event *e) { (void)e; return 0; }

void cqd_carregar(CqEstado *s) { gCqdCarregarChamadas++; memset(s, 0, sizeof *s); }
void cqd_atualizar_local(void) { gCqdAtualizarChamadas++; }
void cqd_mapa(CqMapa *m) { if (m) *m = gMapa; }

int cat_copiar_por_id(const char *id, const char *tipo, CatItem *saida) {
  (void)id; (void)tipo; (void)saida; return 0;
}

void ilha_avisar(const char *chave, int tipo, const char *icone, const char *texto, unsigned ms, int tecla) {
  (void)chave; (void)tipo; (void)icone; (void)texto; (void)ms; (void)tecla;
}
void ilha_avisar_ex(const IlhaAvisoEx *a) {
  gAskPopupCalled++;
  if (a && a->modal) snprintf(gAskPopupKicker, sizeof gAskPopupKicker, "%s", a->modal->kicker);
}
int ilha_tem(const char *chave) { (void)chave; return 0; }

// ------------------------------------------------------------------ stubs GFX / Texto / PLR / Ponteiro
void gfx_cor(GfxRect r, float c, float cr, float cg, float cb, float ca) {
  (void)c; (void)cr; (void)cg; (void)cb; (void)ca;
  if (r.y >= 490.0f && r.y <= 520.0f && r.w > 350.0f && r.w < 450.0f && r.h > 170.0f) gSkelRectDraws++;
}
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float p0, float p1, float p2, float p3,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)p0; (void)p1; (void)p2; (void)p3;
  (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)r; (void)nome; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel_fora(GfxRect p, float r, float f, float e, float cr, float cg, float cb, float ca) {
  (void)p; (void)r; (void)f; (void)e; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; gSpinDraws++; }
void gfx_sem_girar(void) {}
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; gRecorteAtivo = 1; }
void gfx_sem_recorte(void) { gRecorteAtivo = 0; }

static char cartazLongo[NV_ARTE_URL_MAX];
static int recebeuCartazInteiro;
GLuint tex_obter_larg(const char *caminho, float largLayout) {
  (void)largLayout;
  if (caminho && cartazLongo[0] && !strcmp(caminho, cartazLongo)) recebeuCartazInteiro = 1;
  return 1u;
}
float tex_aspecto(const char *caminho) { (void)caminho; return 0.67f; }

TxtEstilo txt_papel(int corpo, int peso) { (void)corpo; (void)peso; return TXT_G21B; }
TxtEstilo txt_papel_vod(int corpo, int peso) { (void)corpo; (void)peso; return TXT_G21B; }
TxtFamilia txt_fonte_interface(void) { return TXT_FAMILIA_INTER; }
int txt_largura_familia(TxtEstilo estilo, const char *s, TxtFamilia familia) {
  (void)estilo; (void)familia; return s ? (int)strlen(s) * 10 : 0;
}
int txt_largura(TxtEstilo estilo, const char *s) { return txt_largura_familia(estilo, i18n(s), TXT_FAMILIA_INTER); }
float txt_bloco_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg; (void)alpha;
  assert(maxLinhas == 2);
  gravarTexto(i18n(s));
  return leading * maxLinhas;
}
TxtLinha txt_linha(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a; gravarTexto(i18n(s));
  TxtLinha l = {0}; (void)estilo; return l;
}
TxtLinha txt_linha_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a; gravarTexto(s);
  TxtLinha l = {0}; return l;
}
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float maxW) {
  (void)maxW; return txt_linha(estilo, s, r, g, b, a);
}
TxtLinha txt_linha_corta_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float maxW) {
  (void)maxW; return txt_linha_bruta(estilo, s, r, g, b, a);
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) { (void)l; (void)x; (void)y; (void)alpha; }
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float alpha) {
  (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)alpha;
}

void plrui_limpar_sep(char *s) { (void)s; }
void plrui_material_plano(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; }
void plrui_material_s(GfxRect r, float raioPx, int modal, float a, int semSombra) {
  (void)r; (void)raioPx; (void)modal; (void)a; (void)semSombra;
}
void gfx_transformar(float ox, float oy, float s, float dx, float dy) {
  (void)ox; (void)oy; (void)s; (void)dx; (void)dy;
}
void gfx_degrade_radial(GfxRect r, float cx, float cy, float rx, float ry,
                        int n, const float *pos, const unsigned *cor) {
  (void)r; (void)cx; (void)cy; (void)rx; (void)ry; (void)n; (void)pos; (void)cor;
}
int gfx_foco_placa(GfxRect r, float raio, float foco, float a) {
  (void)r; (void)raio;
  if (foco > .01f && a > 0.f) gFocoPintado++;
  return 1;
}
int gfx_efeitos_minimos(void) { return 0; }
int gfx_mini_alvo(GfxMini *m, int w, int h) { (void)m; (void)w; (void)h; return 0; }
int gfx_mini_ativo(void) { return 0; }
void gfx_mini_comecar(GfxMini *m, float x, float y, float e) { (void)m; (void)x; (void)y; (void)e; }
void gfx_mini_terminar(void) {}
void gfx_mini_liberar(GfxMini *m) { (void)m; }
void gfx_mini_desenhar(const GfxMini *m, GfxRect r, float raio, float a) {
  (void)m; (void)r; (void)raio; (void)a;
}
GLuint gfx_modal_blur_obter(void) { return 0; }
void diarioui_t01_reter(int reter) { (void)reter; }
void diarioui_desenhar_conteudo(float alfa) { (void)alfa; }
void gfx_sem_transformar(void) {}
int gfx_transformado(void) { return 0; }
// Padrao de movimento: o item em foco cresce por transformacao; aqui so liga.
GfxTransforma gfx_transforma_ler(void) { return (GfxTransforma){ 0, 0, 0, 1, 0, 0 }; }
void gfx_transforma_por(GfxTransforma t) { (void)t; }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) {
  (void)cx; (void)cy; (void)s; (void)dx; (void)dy;
}
void plrui_linha_foco(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; gFocoPintado++; }
void plrui_pilula_foco(GfxRect r, float a) { (void)r; (void)a; gFocoPintado++; }
int menu_aberto(void) { return gMenuAberto; }
float plrui_seg_ex(const char *const *rotulos, const int *contagem, int n, int escolhido,
                   float sel, float ed, float x, float y, float a, int leve) {
  (void)contagem; (void)escolhido; (void)sel; (void)ed; (void)x; (void)y; (void)a; (void)leve;
  float tot = 8.0f;
  for (int i = 0; i < n; i++) {
    if (x >= 0.0f && rotulos[i]) gravarTexto(rotulos[i]);
    tot += (float)txt_largura(TXT_ILHA_SEG, rotulos[i]) + 38.0f;
  }
  return tot;
}

void ponteiro_ocultar(void) {}
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int da, int db) {
  (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)da; (void)db;
}
int ponteiro_evento(const SDL_Event *e, void (*entregar)(const SDL_Event *)) {
  (void)e; (void)entregar; return 0;
}

// ------------------------------------------------------------------ helpers
static long long dataLocal(int ano, int mes, int dia, int hora, int min) {
  struct tm tm0;
  memset(&tm0, 0, sizeof tm0);
  tm0.tm_year = ano - 1900;
  tm0.tm_mon = mes - 1;
  tm0.tm_mday = dia;
  tm0.tm_hour = hora;
  tm0.tm_min = min;
  tm0.tm_isdst = -1;
  return (long long)mktime(&tm0);
}

static void tecla(SDL_Keycode k) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = k;
  perfil_evento(&ev);
}

static void teclaRep(SDL_Keycode k) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.repeat = 1;
  ev.key.keysym.sym = k;
  perfil_evento(&ev);
}

static void addItem(const char *id, char tipo, long long quando, int durSeg, int dormiuSeg,
                    unsigned short flags, unsigned cor, const char *titulo, const char *poster) {
  DiarioEntrada d;
  memset(&d, 0, sizeof d);
  snprintf(d.id, sizeof d.id, "%s", id);
  d.tipo = tipo;
  if (tipo == DIARIO_SERIE) { d.temporada = 1; d.episodio = 4; }
  d.origem = DIARIO_ORIG_PLAYER;
  d.quando = quando;
  d.durSeg = durSeg;
  d.dormiuSeg = dormiuSeg;
  d.flags = flags;
  d.cor = cor;
  assert(diario_adicionar(0, &d) >= 0);
  diario_nome_definir(id, titulo, 2024, poster);
}

static void iniciarBase(void) {
  diario_esquecer();
  fsZerar();
  diario_dono("f07-dono");
  diario_iniciar();
  memset(&gMapa, 0, sizeof gMapa);
  memset(gCompDisps, 0, sizeof gCompDisps);
  snprintf(gCompDisps[0].nome, sizeof gCompDisps[0].nome, "iPhone 16");
  gCompDispN = 1;
  gCompanionCon = 1;
  gSessaoLogada = 1;
  gTraktAtivo = 1;
  gSimklAtivo = 0;
  gRecAtivo = 1;
  gRecN = 0;
  gRecNovas = 0;
  gAmigosN = 2;
  gAskPopupCalled = 0;
  snprintf(gAskPopupKicker, sizeof gAskPopupKicker, "UNSET");
}

// ------------------------------------------------------------------ casos de teste
static void testeItem65DadosPrevias(void) {
  iniciarBase();
  long long q1 = dataLocal(2026, 10, 2, 20, 0);
  long long q2 = dataLocal(2026, 10, 5, 21, 0);
  long long q3 = dataLocal(2026, 10, 5, 23, 0);
  long long q4 = dataLocal(2026, 10, 12, 19, 0);
  addItem("tt1", DIARIO_FILME, q1, 5400, 0, DIARIO_F_CORACAO, 0xD28A42u, "Dune", "https://img/p1.jpg");
  addItem("tt2", DIARIO_FILME, q2, 7200, 0, 0, 0x3A88F0u, "Blade Runner", "https://img/p2.jpg");
  addItem("tt3", DIARIO_SERIE, q3, 3600, 1200, DIARIO_F_DORMIU, 0x77AA55u, "Severance", "https://img/p3.jpg");
  addItem("tt4", DIARIO_FILME, q4, 6000, 0, 0, 0xE05533u, "Heat", "https://img/p4.jpg");
  addItem("tt9", DIARIO_FILME, dataLocal(2026, 9, 14, 21, 0), 4800, 0, 0, 0, "Setembro", "https://img/p9.jpg");

  PerfilDados d;
  long long agRef = q4 + 120;
  assert(diario_perfil_dados_mes(0, 2026, 10, &d, agRef) == 1);
  assert(d.ultimaSync == agRef);
  PerfilDados dNow;
  assert(diario_perfil_dados_mes(0, 2026, 10, &dNow, 0) == 1);
  assert(dNow.ultimaSync > 0);
  assert(d.filmes == 3 && d.episodios == 1);

  PerfilDiaAtivo dias[32];
  int nd = diario_perfil_dias_ativos(0, 2026, 10, dias, 32);
  assert(nd == 3);
  int somaMin = 0;
  for (int i = 0; i < nd; i++) somaMin += dias[i].totalMinutos;
  assert(somaMin == (5400 + 7200 + 3600 + 6000) / 60);

  char posters[3][NV_ARTE_URL_MAX];
  int totalMes = -1;
  int np = diario_perfil_previas_mes(0, 2026, 10, posters, 3, &totalMes);
  assert(np == 3 && totalMes == 4);
  assert(!strcmp(posters[0], "https://img/p4.jpg"));
  assert(!strcmp(posters[1], "https://img/p3.jpg"));
  assert(!strcmp(posters[2], "https://img/p2.jpg"));

  np = diario_perfil_previas_mes(0, 2026, 8, posters, 3, &totalMes);
  assert(np == 0 && totalMes == 0);
  diario_esquecer();
  fsZerar();
}

static void testeItem61T9CacheEMapa(void) {
  iniciarBase();
  long long epAgora = dataLocal(2026, 10, 25, 18, 0);
  addItem("tt10", DIARIO_FILME, dataLocal(2026, 10, 10, 21, 0), 5400, 0, 0, 0xD28A42u, "Arrival", "https://img/arr.jpg");

  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(1000u, epAgora);
  perfil_abrir();

  // 1) Item 61: 4o Title "Indicações" presente mesmo quando recomenda_n() == 0; ausente se !recomenda_ativo()
  gRecAtivo = 1; gRecN = 0; gRecNovas = 0;
  PerfilDados d10;
  diario_perfil_dados_mes(0, 2026, 10, &d10, epAgora);
  snprintf(d10.destaques[0].id, sizeof d10.destaques[0].id, "tt10");
  snprintf(d10.destaques[0].titulo, sizeof d10.destaques[0].titulo, "Arrival");
  // O destaque sem backdrop deve entregar a URL inteira do cartaz à textura.
  memset(cartazLongo, 'a', sizeof cartazLongo - 1);
  memcpy(cartazLongo, "https://img/", sizeof "https://img/" - 1);
  d10.destaques[0].backdrop[0] = 0;
  snprintf(d10.destaques[0].poster, sizeof d10.destaques[0].poster, "%s", cartazLongo);
  d10.nDestaques = 1;
  perfil_definir_dados(&d10);
  limparQuadro();
  perfil_atualizar(0.05f, 1000u);
  perfil_desenhar(1000u);
  assert(contemTexto("recomendações"));
  assert(recebeuCartazInteiro);

  gRecAtivo = 0;
  limparQuadro();
  perfil_desenhar(1000u);
  assert(!contemTexto("recomendações"));

  gRecAtivo = 1; gRecN = 5; gRecNovas = 2;
  limparQuadro();
  perfil_desenhar(1000u);
  assert(contemTexto("recomendações") && contemTexto("2 indicações novas"));

  // 2) T9 limiar 200 ms: em mes nao-cacheado (Setembro), <200ms nao desenha esqueleto, >=200ms desenha H-19
  perfil_focar_chave("perfil:mes");
  tecla(SDLK_RETURN); // NO-OP xuUkC no mes selecionado
  int a = 0, m = 0;
  perfil_mes_selecionado(&a, &m);
  assert(a == 2026 && m == 10);

  tecla(SDLK_LEFT); // muda para Setembro 2026 (vazio no cache por enquanto)
  perfil_mes_selecionado(&a, &m);
  assert(a == 2026 && m == 9);
  perfil_teste_estado_t9(PERFIL_ESTADO_CARREGANDO, NULL, 1, 2000u);
  perfil_teste_definir_agora_ms(2150u, epAgora);
  limparQuadro();
  perfil_desenhar(2150u); // 150ms < 200ms
  assert(gSkelRectDraws == 0 && contemTexto("Carregando…"));

  perfil_teste_definir_agora_ms(2260u, epAgora);
  limparQuadro();
  perfil_desenhar(2260u); // 260ms >= 200ms
  assert(gSkelRectDraws == 4);

  // Gravar Setembro no cache e verificar isolamento do cache ao voltar para Outubro
  PerfilDados d9;
  diario_perfil_dados_mes(0, 2026, 9, &d9, epAgora);
  snprintf(d9.destaques[0].id, sizeof d9.destaques[0].id, "tt11");
  snprintf(d9.destaques[0].titulo, sizeof d9.destaques[0].titulo, "Setembro Unico");
  d9.nDestaques = 1;
  perfil_definir_dados(&d9);

  tecla(SDLK_RIGHT); // volta para Outubro (carrega snapshot cacheado de Outubro)
  perfil_mes_selecionado(&a, &m);
  assert(a == 2026 && m == 10);
  limparQuadro();
  perfil_desenhar(2300u);
  assert(contemTexto("Arrival") && !contemTexto("Setembro Unico"));

  // Offline com cache -> STALE badge (Atualizado ha 5 min · offline) com dados visiveis (H-09/H-15)
  perfil_definir_sync_epoch(epAgora - 300);
  perfil_teste_estado_t9(PERFIL_ESTADO_STALE, "Offline", 0, 0u);
  perfil_teste_definir_agora_ms(2350u, epAgora);
  limparQuadro();
  perfil_desenhar(2350u);
  assert(contemTexto("Arrival") && contemTexto("Atualizado"));

  // Offline sem cache em Agosto -> ERRO + Tentar novamente (H-16)
  tecla(SDLK_LEFT); // Setembro
  tecla(SDLK_LEFT); // Agosto (sem cache)
  perfil_mes_selecionado(&a, &m);
  assert(a == 2026 && m == 8);
  perfil_teste_estado_t9(PERFIL_ESTADO_ERRO, "Sem rede", 0, 0u);
  limparQuadro();
  perfil_desenhar(2400u);
  assert(contemTexto("Não foi possível carregar seu Perfil") && contemTexto("Tentar novamente"));
  perfil_focar_chave("perfil:tentar");
  tecla(SDLK_RETURN);
  assert(perfil_pediu_atualizar() == 1);

  // 3) Porta Celulares bloqueada sem sessao Nuvio -> perfil_pediu_login() (H-18)
  perfil_focar_chave("perfil:mes");
  tecla(SDLK_RIGHT); // Setembro
  tecla(SDLK_RIGHT); // Outubro
  gSessaoLogada = 0;
  perfil_focar_chave("porta:celulares");
  tecla(SDLK_RETURN);
  assert(perfil_pediu_login() == 1 && perfil_pediu_login() == 0);
  gSessaoLogada = 1;

  // Focus keys: perfil:aba:geral and destaque:<id>
  perfil_focar_chave("perfil:aba:geral");
  assert(!strcmp(perfil_foco_chave(), "perfil:aba:geral"));
  perfil_focar_chave("des" "taque:tt10");
  assert(!strcmp(perfil_foco_chave(), "des" "taque:tt10"));

  // Porta Diario -> perfil_pediu_diario()
  perfil_focar_chave("porta:diario");
  tecla(SDLK_RETURN);
  assert(perfil_pediu_diario() == 1);

  // Cache invalidates on auth / Diary owner change (never serves stale Arrival highlights)
  perfil_fechar();
  gSessaoLogada = 0;
  gTraktAtivo = 0;
  gSimklAtivo = 0;
  diario_esquecer();
  diario_dono("f07-cache-vazio");
  diario_iniciar();
  perfil_abrir();
  limparQuadro();
  perfil_desenhar(2600u);
  assert(!contemTexto("Arrival"));

  // 4) Aba Sobre voce (H-07) -> Mapa de Descobertas (H-08) + empate de decada + Back restaura "sobre:mapa"
  gMapa.ok = 1;
  gMapa.decada[8] = 1; gMapa.decadaQtd[8] = 4;  // 2000
  gMapa.decada[10] = 1; gMapa.decadaQtd[10] = 4; // 2020 (empate: mais antiga vence = 2000)
  gMapa.decadas = 2; gMapa.paises = 4; gMapa.idiomas = 3;
  perfil_teste_definir_aba(1);
  limparQuadro();
  perfil_desenhar(2500u);
  assert(contemTexto("Mapa de Descobertas") && contemTexto("2 décadas · 4 países · 3 idiomas"));

  perfil_focar_chave("sobre:mapa");
  tecla(SDLK_RETURN); // abre Mapa H-08
  limparQuadro();
  perfil_desenhar(2550u);
  assert(contemTexto("Década mais vista: 2000s (4 títulos) · 8 títulos no total"));
  assert(contemTexto("Seus anos 2000"));
  tecla(SDLK_ESCAPE); // fecha Mapa -> foco volta para sobre:mapa
  assert(!strcmp(perfil_foco_chave(), "sobre:mapa"));

  perfil_fechar();
  perfil_encerrar();
  diario_esquecer();
  fsZerar();
}

static void testeD12KickerVazio(void) {
  iniciarBase();
  gAskPopupCalled = 0;
  diarionuvem_mostrar_pergunta();
  assert(gAskPopupCalled == 1);
  assert(gAskPopupKicker[0] == '\0');
  diario_esquecer();
  fsZerar();
}

static void testeRevisaoPR1038(void) {
  iniciarBase();
  long long epAgora = dataLocal(2026, 11, 28, 20, 14);
  addItem("tt90", DIARIO_FILME, dataLocal(2026, 11, 27, 20, 0), 7200, 0, 0, 0xD28A42u, "Arrival", "https://img/arr.jpg");
  addItem("tt91", DIARIO_SERIE, dataLocal(2026, 11, 26, 22, 0), 3600, 1200, DIARIO_F_DORMIU | DIARIO_F_JUNTOS, 0x3A88F0u, "Severance", "https://img/sev.jpg");

  gPerfilAtivoIdx = 1;
  gPerfilInfantil = 0;
  gSessaoLogada = 1;
  gTraktAtivo = 1;
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(1000u, epAgora);
  perfil_abrir();

  PerfilDados d11;
  diario_perfil_dados_mes(0, 2026, 11, &d11, epAgora);
  d11.minutos = 60000; // P1-11: metrica primaria larga (1000 h) nao pode esconder 4o Item 61
  snprintf(d11.destaques[0].id, sizeof d11.destaques[0].id, "tt90");
  snprintf(d11.destaques[0].titulo, sizeof d11.destaques[0].titulo, "Arrival");
  d11.nDestaques = 1;
  gRecAtivo = 1; gRecN = 3; gRecNovas = 1;
  perfil_definir_dados(&d11);

  // P0-2: desenharPortas / resumoJornadas nunca faz cqd_atualizar_local nem cqd_carregar por quadro
  gCqdAtualizarChamadas = 0;
  gCqdCarregarChamadas = 0;
  perfil_atualizar(0.016f, 1000u);
  perfil_desenhar(1000u);
  assert(gCqdAtualizarChamadas == 0);
  gCqdCarregarChamadas = 0;
  for (int i = 1; i <= 10; i++) {
    perfil_atualizar(0.016f, (Uint32)(1000 + i * 16));
    perfil_desenhar((Uint32)(1000 + i * 16));
  }
  assert(gCqdAtualizarChamadas == 0 && gCqdCarregarChamadas == 0);

  // P1-11: Item 61 visivel mesmo com metrica primaria larga + P1-10 canario sem duplo i18n
  gI18nDuploErro = 0;
  gI18nCanario = 1;
  limparQuadro();
  perfil_desenhar(1200u);
  assert(contemTexto("recomendações"));
  assert(gI18nDuploErro == 0);

  // P1-5: repeat em OK ignorado
  perfil_focar_chave("porta:diario");
  teclaRep(SDLK_RETURN);
  assert(perfil_pediu_diario() == 0);

  // P1-6: Z1_SEG LEFT vai para perfil:mes (nao fecha/sidebar); Z2_SEG LEFT -> perfil:mes e LEFT troca mes
  perfil_focar_chave("perfil:aba:geral");
  tecla(SDLK_LEFT);
  assert(!perfil_quer_sair());
  assert(!strcmp(perfil_foco_chave(), "perfil:mes"));

  int a0 = 0, m0 = 0;
  perfil_focar_chave("perfil:aba:sobre");
  tecla(SDLK_LEFT); // segIdx 1 -> 0
  tecla(SDLK_LEFT); // Z2_SEG -> Z2_MES ("perfil:mes")
  assert(!strcmp(perfil_foco_chave(), "perfil:mes"));
  tecla(SDLK_LEFT); // 2026-11 -> 2026-10 + pede remoto
  perfil_mes_selecionado(&a0, &m0);
  assert(a0 == 2026 && m0 == 10);
  assert(perfil_pediu_atualizar() == 1);

  // P1-2: resposta atrasada com geracaoT9 antiga descartada sem sobrescrever mesSelAno/mesSelMes
  unsigned gOutubro = perfil_geracao_t9();
  tecla(SDLK_LEFT); // 2026-10 -> 2026-09 (nova geracaoT9)
  perfil_mes_selecionado(&a0, &m0);
  assert(a0 == 2026 && m0 == 9);
  assert(perfil_geracao_t9() != gOutubro);

  PerfilDados staleOut;
  memset(&staleOut, 0, sizeof staleOut);
  staleOut.ano = 2026; staleOut.mes = 10;
  perfil_definir_dados_geracao(&staleOut, gOutubro);
  perfil_definir_estado_geracao(PERFIL_ESTADO_ERRO, "stale", gOutubro);
  perfil_mes_selecionado(&a0, &m0);
  assert(a0 == 2026 && m0 == 9);
  assert(perfil_estado() != PERFIL_ESTADO_ERRO);

  // Verificar P1-10 tambem em Sobre voce
  perfil_teste_definir_aba(1);
  limparQuadro();
  perfil_desenhar(1300u);
  assert(gI18nDuploErro == 0);
  gI18nCanario = 0;

  // P1-11: perfil infantil bloqueia Travas e Celulares; modo local exibe previas do Diario
  gPerfilInfantil = 1;
  perfil_teste_definir_aba(0);
  perfil_focar_chave("porta:travas");
  tecla(SDLK_RETURN);
  perfil_focar_chave("porta:celulares");
  tecla(SDLK_RETURN);
  assert(perfil_pediu_login() == 0);
  gPerfilInfantil = 0;

  // P1-11: previas locais do Diario com !sessao_logada() + assegurarSobre troca ao mudar perfil
  gSessaoLogada = 0;
  gTraktAtivo = 0;
  perfil_definir_dados(&d11);
  perfil_focar_chave("perfil:aba:geral");
  limparQuadro();
  perfil_desenhar(1400u);
  assert(contemTexto("2 registros") || contemTexto("1 registros") || contemTexto("Diário"));

  gSessaoLogada = 1;
  gTraktAtivo = 1;
  gPerfilAtivoIdx = 2;
  perfil_teste_definir_aba(1);
  limparQuadro();
  perfil_desenhar(1450u);
  gPerfilAtivoIdx = 1;

  perfil_fechar();
  perfil_encerrar();
  diario_esquecer();
  fsZerar();
}

// Lote 4 (G-18): sidebar aberta nao pinta foco no hub; ao fechar, o foco volta sozinho.
static void testeLote4FocoSobSidebar(void) {
  iniciarBase();
  long long epAgora = dataLocal(2026, 11, 28, 20, 14);
  PerfilDados d;
  gPerfilAtivoIdx = 1;
  gPerfilInfantil = 0;
  gSessaoLogada = 1;
  gMenuAberto = 0;
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(1000u, epAgora);
  perfil_abrir();
  diario_perfil_dados_mes(0, 2026, 11, &d, epAgora);
  perfil_definir_dados(&d);
  perfil_focar_chave("porta:jornadas");
  for (int i = 0; i < 20; i++) perfil_atualizar(0.016f, (Uint32)(1000 + i * 16));
  gFocoPintado = 0;
  perfil_desenhar(1400u);
  assert(gFocoPintado > 0);

  gMenuAberto = 1;
  for (int i = 0; i < 4; i++) {
    perfil_atualizar(0.016f, (Uint32)(1416 + i * 16));
    gFocoPintado = 0;
    perfil_desenhar((Uint32)(1416 + i * 16));
    assert(gFocoPintado == 0);
    assert(!strcmp(perfil_foco_chave(), "porta:jornadas"));
  }

  gMenuAberto = 0;
  perfil_atualizar(0.016f, 1500u);
  gFocoPintado = 0;
  perfil_desenhar(1500u);
  assert(gFocoPintado > 0);
  assert(!strcmp(perfil_foco_chave(), "porta:jornadas"));
  // G-17. A conta infantil sem reproduções usa o estado vazio mensal.
  gPerfilInfantil = 1;
  d.plays = d.nDestaques = 0;
  perfil_definir_dados(&d);
  perfil_focar_chave("porta:diario");
  limparQuadro();
  perfil_desenhar(1550u);
  assert(contemTexto("Nada visto em") && contemTexto("Filmes e episódios"));
  assert(contemTexto("Só em perfis adultos") && contemTexto("Disponível apenas em perfis adultos"));
  assert(!contemTexto("Adicionar amigo") && !contemTexto("Nenhum amigo ainda"));
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  gPerfilInfantil = 0;
  perfil_fechar();
  perfil_encerrar();
  diario_esquecer();
  fsZerar();
}

// Fluxo 07 Trilha A: T-01 Porta -> Pagina (500 ms B), T2 e S-21.
static void testeF07T01T2S21(void) {
  iniciarBase();
  long long epAgora = dataLocal(2026, 10, 25, 18, 0);
  addItem("tt10", DIARIO_FILME, dataLocal(2026, 10, 10, 21, 0), 5400, 0, 0, 0xD28A42u, "Arrival", "https://img/arr.jpg");
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(1000u, epAgora);
  perfil_abrir();
  PerfilDados d;
  diario_perfil_dados_mes(0, 2026, 10, &d, epAgora);
  perfil_definir_dados(&d);

  // Movimento normal: a rota so sai no marco M (>= 120 ms); o morph corre 500 ms.
  gMovReduzido = 0;
  perfil_atualizar(0.016f, 1000u);
  perfil_focar_chave("porta:diario");
  tecla(SDLK_RETURN);
  assert(perfil_t01_ativo() == 1);
  assert(perfil_pediu_diario() == 0);                       // antes de M nada de rota
  tecla(SDLK_DOWN);                                          // D-pad guardado: o hub nao anda
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  float pAnt = 0.0f;
  int pediu = 0, ms = 0;
  for (; ms < 600; ms += 8) {
    perfil_atualizar(0.008f, 1000u + (Uint32)ms);
    if (perfil_pediu_diario()) { pediu = ms; break; }
  }
  assert(pediu >= 112 && pediu <= 136);                      // M = 120 ms
  (void)pAnt;
  limparQuadro();
  perfil_desenhar(1200u);                                    // cena do morph desenha sem quebrar
  perfil_fechar();                                           // trocarTela(TELA_DIARIO): o hub fecha, o morph segue
  for (int i = 0; i < 60; i++) perfil_atualizar(0.008f, 1200u + (Uint32)i);
  assert(perfil_t01_ativo() == 0 && perfil_t01_visivel() == 1);   // p = 1 estavel
  // volta: o roteador avisa e o hub reabre; o morph recolhe (1 - B), sem corte seco
  perfil_t01_voltar();
  perfil_abrir();
  assert(perfil_t01_ativo() == 1);
  for (int i = 0; i < 80; i++) perfil_atualizar(0.008f, 2000u + (Uint32)i);
  assert(perfil_t01_ativo() == 0 && perfil_t01_visivel() == 0);
  // Back durante a ida reverte sem emitir a rota
  perfil_focar_chave("porta:diario");
  tecla(SDLK_RETURN);
  for (int i = 0; i < 4; i++) perfil_atualizar(0.008f, 3000u + (Uint32)i);
  tecla(SDLK_ESCAPE);
  for (int i = 0; i < 100; i++) perfil_atualizar(0.008f, 3100u + (Uint32)i);
  assert(perfil_pediu_diario() == 0 && perfil_t01_visivel() == 0);

  // Reduzido: foco/rota trocam no mesmo quadro, sem morph geometrico
  gMovReduzido = 1;
  perfil_focar_chave("porta:diario");
  tecla(SDLK_RETURN);
  assert(perfil_pediu_diario() == 1);
  for (int i = 0; i < 40; i++) perfil_atualizar(0.008f, 4000u + (Uint32)i);   // 120 ms
  assert(perfil_t01_ativo() == 0);

  // S-21: porta bloqueada no perfil infantil nunca fecha calada (devolve o aviso)
  gMovReduzido = 0;
  perfil_fechar(); perfil_abrir();
  gPerfilInfantil = 1;
  perfil_focar_chave("porta:celulares");
  tecla(SDLK_RETURN);
  assert(perfil_pediu_bloqueio() == 4);
  assert(perfil_pediu_bloqueio() == 0);                      // uma vez so
  assert(!strcmp(perfil_foco_chave(), "porta:celulares"));    // foco fica
  perfil_focar_chave("porta:travas");
  tecla(SDLK_RETURN);
  assert(perfil_pediu_bloqueio() == 3);
  limparQuadro();
  perfil_atualizar(0.05f, 5000u);
  perfil_desenhar(5000u);                                    // porta treme sem quebrar o quadro
  gPerfilInfantil = 0;

  // T2: trocar de aba anima a vista (crossfade 160 ms, 320 ms) sem cortar o hub
  perfil_fechar(); perfil_abrir();
  perfil_focar_chave("perfil:aba:geral");
  perfil_definir_dados(&d);
  perfil_atualizar(0.016f, 6000u);
  perfil_abrir_aba(0);
  perfil_atualizar(0.016f, 6016u);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);                                        // Visao geral -> Sobre voce
  perfil_atualizar(0.016f, 6032u);
  limparQuadro();
  perfil_desenhar(6040u);                                    // quadro de transicao (2 vistas)
  for (int i = 0; i < 40; i++) perfil_atualizar(0.016f, 6100u + (Uint32)i);
  limparQuadro();
  perfil_desenhar(6800u);
  perfil_fechar();
  perfil_encerrar();
  diario_esquecer();
  fsZerar();
  gMovReduzido = 1;
}

// Fluxo 07 (consolidacao): T-01 nas 4 portas + fila de 1 do D-pad + OK < 300 ms descartado.
static void testeF07T01QuatroPortas(void) {
  iniciarBase();
  long long epAgora = dataLocal(2026, 10, 25, 18, 0);
  addItem("tt10", DIARIO_FILME, dataLocal(2026, 10, 10, 21, 0), 5400, 0, 0, 0xD28A42u, "Arrival", "https://img/arr.jpg");
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(1000u, epAgora);
  perfil_abrir();
  PerfilDados d;
  diario_perfil_dados_mes(0, 2026, 10, &d, epAgora);
  perfil_definir_dados(&d);
  gMovReduzido = 0;
  gSessaoLogada = 1;
  gPerfilInfantil = 0;

  // A ultima passada da ida zera dir. Mesmo nesse quadro, a rota pendente sai uma vez.
  perfil_focar_chave("porta:diario");
  tecla(SDLK_RETURN);
  for (int i = 0; i < 5; i++) perfil_teste_t01_avancar(0.09f);
  assert(perfil_pediu_diario() == 0 && perfil_t01_ativo());
  perfil_atualizar(0.06f, 1050u);
  assert(perfil_pediu_diario() == 1 && perfil_pediu_diario() == 0);
  for (int i = 0; i < 80; i++) perfil_atualizar(0.008f, 1060u + (Uint32)i);
  assert(!perfil_t01_visivel());

  // Fila de 1: D-pad antes do marco M fica guardado (o ultimo vence) e sai UMA vez, depois de M.
  perfil_atualizar(0.016f, 1000u);
  perfil_focar_chave("porta:diario");
  tecla(SDLK_RETURN);
  tecla(SDLK_LEFT);
  tecla(SDLK_DOWN);                                          // o ultimo vence
  SDL_Event ev;
  assert(perfil_t01_fila_tomar(1, &ev) == 0);                // antes de M: nada
  int ms = 0;
  for (; ms < 400; ms += 8) { perfil_atualizar(0.008f, 1000u + (Uint32)ms); if (perfil_pediu_diario()) break; }
  assert(ms >= 112 && ms <= 136);
  assert(perfil_t01_fila_tomar(0, &ev) == 0);                // destino ainda nao esta na frente
  assert(perfil_t01_fila_tomar(1, &ev) == 1 && ev.key.keysym.sym == SDLK_DOWN);
  assert(perfil_t01_fila_tomar(1, &ev) == 0);                // so uma vez
  assert(perfil_t01_descarta_ok() == 1);                     // OK < 300 ms e descartado
  perfil_fechar();
  for (int i = 0; i < 80; i++) perfil_atualizar(0.008f, 2000u + (Uint32)i);
  perfil_t01_voltar(); perfil_abrir();
  for (int i = 0; i < 80; i++) perfil_atualizar(0.008f, 3000u + (Uint32)i);
  assert(perfil_t01_visivel() == 0);

  // Travas: morph + conteudo da Trilha B dentro da pagina; entra no marco M
  perfil_focar_chave("porta:travas");
  tecla(SDLK_RETURN);
  for (int i = 0; i < 20; i++) perfil_atualizar(0.008f, 3800u + (Uint32)i);
  assert(perfil_t01_ativo() && gTravaAberta);
  tecla(SDLK_ESCAPE);                                       // Back depois de M, antes de 500 ms
  int travaAntes = gTravaAtualizacoes;
  for (int i = 0; i < 80; i++) perfil_atualizar(0.008f, 3900u + (Uint32)i);
  assert(!perfil_t01_visivel() && gTravaAtualizacoes == travaAntes);
  gTravaAberta = 0;

  perfil_focar_chave("porta:travas");
  tecla(SDLK_RETURN);
  assert(perfil_t01_ativo() == 1 && gTravaAberta == 0);
  tecla(SDLK_RIGHT);                                         // vai para a fila
  for (int i = 0; i < 20; i++) perfil_atualizar(0.008f, 4000u + (Uint32)i);   // 160 ms
  assert(gTravaAberta == 1);                                 // emTravas no marco M
  limparQuadro();
  perfil_desenhar(4200u);                                    // cena Travas desenha sem quebrar
  for (int i = 0; i < 60; i++) perfil_atualizar(0.008f, 4300u + (Uint32)i);
  assert(perfil_t01_ativo() == 0 && perfil_t01_visivel() == 1);
  gTravaAberta = 0;                                          // Back na pagina das Travas
  tecla(SDLK_ESCAPE);
  perfil_atualizar(0.008f, 5000u);
  assert(perfil_t01_ativo() == 1);                           // a volta recolhe a pagina
  for (int i = 0; i < 80; i++) perfil_atualizar(0.008f, 5100u + (Uint32)i);
  assert(perfil_t01_visivel() == 0);

  // Celulares logado: morph + painel proprio abre no marco M; sem login = Login direto, sem morph
  perfil_focar_chave("porta:celulares");
  tecla(SDLK_RETURN);
  for (int i = 0; i < 20; i++) perfil_atualizar(0.008f, 5600u + (Uint32)i);
  assert(perfil_t01_ativo() && gCompAberta);
  tecla(SDLK_ESCAPE);
  assert(!gCompAberta);
  for (int i = 0; i < 80; i++) perfil_atualizar(0.008f, 5700u + (Uint32)i);
  assert(!perfil_t01_visivel() && !gCompAberta);

  perfil_focar_chave("porta:celulares");
  tecla(SDLK_RETURN);
  assert(perfil_t01_ativo() == 1 && gCompAberta == 0);
  for (int i = 0; i < 20; i++) perfil_atualizar(0.008f, 6000u + (Uint32)i);
  assert(gCompAberta == 1);
  limparQuadro();
  int compAntes = gCompDesenhos;
  perfil_desenhar(6200u);
  assert(gCompDesenhos == compAntes + 1);
  for (int i = 0; i < 60; i++) perfil_atualizar(0.008f, 6300u + (Uint32)i);
  gCompAberta = 0;                                           // painel fechou
  perfil_atualizar(0.008f, 7000u);
  assert(perfil_t01_ativo() == 1);                           // volta
  for (int i = 0; i < 80; i++) perfil_atualizar(0.008f, 7100u + (Uint32)i);
  assert(perfil_t01_visivel() == 0);
  gSessaoLogada = 0;
  perfil_focar_chave("porta:celulares");
  tecla(SDLK_RETURN);
  assert(perfil_pediu_login() == 1 && perfil_t01_ativo() == 0);   // Login direto, sem morph
  gSessaoLogada = 1;

  perfil_fechar();
  perfil_encerrar();
  diario_esquecer();
  fsZerar();
  gMovReduzido = 1;
}

int main(void) {
  testeItem65DadosPrevias();
  testeItem61T9CacheEMapa();
  testeD12KickerVazio();
  testeRevisaoPR1038();
  testeLote4FocoSobSidebar();
  testeF07T01T2S21();
  testeF07T01QuatroPortas();
  printf("tests/fluxo07_lote1: OK\n");
  return 0;
}
