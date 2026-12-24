// Fluxo 07 · Trilha B — provas focadas de MOVIMENTO do Social e Juntos.
//
//   travaui   T-04 r3 (Pergunta S-05 nasce da Ilha): geometria 840x488 em (540,296),
//             veu 45% Vidro / 42% Solido, abrir 320 ms expo, material 0-160, conteudo
//             120-280, marco M = 160 ms, fila de 1 pre-M, fecho 180 ms x g0 (reduzido
//             120 fixos), input descartado em todo o fecho; rolagem da pagina de
//             Travas com mola de 2a ordem invariante a 60/120/1000 fps.
//   companion gerScroll com mola de 2a ordem e as curvas/alturas do T8 (364 -> 263).
//   grupoui   G.prog: UMA curva T1 monotona na entrada e na saida (sem a briga da
//             rampa com a mola).
//   salaui    entrada/saida T1 sem numeros magicos 260/160.
//
// travaui.c entra INTEIRO nesta unidade (as provas leem o estado estatico dele);
// trava.c/dados.c/js.c sao linkados a parte. S0: -O1 -Werror. S1: ASan + UBSan.
#include "../src/travaui.c"
#include "../src/companionui.h"
#include "../src/grupoui.h"
#include "../src/salaui.h"
#include "../src/dados.h"
#include <assert.h>
#include <unistd.h>

#include "travaui.h"
#include "travarede.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "vistoep.h"
#include "detail.h"
#include "player.h"
#include "gfx.h"
#include "text.h"
#include "plrui.h"
#include "ponteiro.h"
#include "recomenda.h"
#include "tex_cache.h"
#include "ajustes.h"
#include "ilha.h"
#include <stdint.h>

const char *i18n(const char *s) { return s; }   // identidade: as frases saem na chave em portugues

static int stubInfantilAtivo, stubDetailAberto, stubDetailIdx, stubPlayerAberto;
static int stubPinEsperado = 2222, ponteiroHits, recorteProf;
static GfxRect corpoCriacao;
static int aneisCriacao;
static CatItem stubItens[2];

SDL_mutex *SDL_CreateMutex(void) { return (SDL_mutex *)(uintptr_t)1; }
int SDL_LockMutex(SDL_mutex *m) { (void)m; return 0; }
int SDL_UnlockMutex(SDL_mutex *m) { (void)m; return 0; }
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *n, void *d) {
  (void)n;
  if (fn) fn(d);
  return (SDL_Thread *)(uintptr_t)1;
}
void SDL_DetachThread(SDL_Thread *t) { (void)t; }

int perfil_infantil_ativo(void) { return stubInfantilAtivo; }
int perfis_verificar_pin(int p, const char *v) { (void)p; return v && atoi(v) == stubPinEsperado; }
int detail_aberto(void) { return stubDetailAberto; }
int detail_indice(void) { return stubDetailIdx; }
unsigned detail_ciclo(void) { return 1u; }
int detail_ep_foco(int *t, int *e) { if (t) *t = 1; if (e) *e = 3; return stubDetailAberto; }
void detail_pedir_reproduzir(void) {}
int player_aberto(void) { return stubPlayerAberto; }
const CatItem *cat_item(int i) { return (i >= 0 && i < 2) ? &stubItens[i] : NULL; }
int cat_indice_por_imdb(const char *id) { (void)id; return 0; }
int cat_n_episodios(int i) { (void)i; return 0; }
const CatEp *cat_episodio(int i, int e) { (void)i; (void)e; return NULL; }
int vistoep_estado(const char *id, int t, int e) { (void)id; (void)t; (void)e; return -1; }
int vistoep_ate_aqui(const char *id, int t, int e, VistoPar *o, int m) { (void)id; (void)t; (void)e; (void)o; (void)m; return 0; }
void travarede_atualizar_ja(void) {}
void travarede_posicao_local(const char *s) { (void)s; }
void ilha_avisar(const char *c, int t, const char *i, const char *x, unsigned m, int k) { (void)c;(void)t;(void)i;(void)x;(void)m;(void)k; }
const char *ilha_forte(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s ? s : ""); return d; }

float gfx_tex_aspect_atual;
static int placasTravas, botoesTravas;
void gfx_cor(GfxRect r, float ra, float cr, float cg, float cb, float ca) {
  (void)ra; (void)cr; (void)cg; (void)cb;
  if (r.h == TU_PF_CH && ca > .01f) placasTravas++;
  if (r.h == TU_BOTAO_H && ca >= .999f) botoesTravas++;
}
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r;(void)n;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float px, float py, float ra, float cr, float cg, float cb, float ca) { (void)r;(void)t;(void)m;(void)f;(void)px;(void)py;(void)ra;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_anel(GfxRect r, float ra, float esp, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)esp;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_anel_fora(GfxRect r, float ra, float fo, float esp, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)fo;(void)esp;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_luz_canto(GfxRect r, float ra, float cx, float cy, float al, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)cx;(void)cy;(void)al;(void)cr;(void)cg;(void)cb;(void)ca; }
static int vidroFolhaChamadas;
void gfx_vidro_folha(GfxRect r, float ra, float a) { (void)r;(void)ra;(void)a; vidroFolhaChamadas++; }
GLuint gfx_desfocado(GLuint s, const char *c) { (void)s;(void)c; return 0; }
void gfx_recorte(float x, float y, float w, float h) { (void)x;(void)y;(void)w;(void)h; recorteProf++; }
void gfx_sem_recorte(void) { recorteProf--; }
GfxTransforma gfx_transforma_ler(void) { return (GfxTransforma){ 0, 0, 0, 1, 0, 0 }; }
void gfx_transforma_por(GfxTransforma t) { (void)t; }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) {
  (void)cx; (void)cy; (void)s; (void)dx; (void)dy;
}
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
void gfx_escala_sair(float ant) { (void)ant; }

void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
static int stubReduzido;
int ajustes_animacoes_reduzidas(void) { return stubReduzido; }
int ajustes_vidro(void) { return 1; }
int ajustes_vidro_contorno(void) { return 0; }
GLuint tex_obter_larg(const char *c, float w) { (void)c;(void)w; return 0; }
float tex_aspecto(const char *c) { (void)c; return 1.77f; }
void rec_avatar_estilo(GfxRect a, const char *u, const char *n, const char *id, float al, int es) { (void)a;(void)u;(void)n;(void)id;(void)al;(void)es; }

int txt_largura(TxtEstilo es, const char *s) { (void)es; return s ? (int)strlen(s) * 10 : 0; }
TxtLinha txt_linha(TxtEstilo es, const char *s, int r, int g, int b, int a) { (void)es;(void)r;(void)g;(void)b;(void)a; return (TxtLinha){ .w = txt_largura(es, s), .h = 22 }; }
TxtLinha txt_linha_corta(TxtEstilo es, const char *s, int r, int g, int b, int a, float max) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)a; return (TxtLinha){ .w = (int)max, .h = 22 }; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l;(void)x;(void)y;(void)a; }
float gfx_opacidade_grupo = 1.0f;
void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l;(void)x;(void)y;(void)r;(void)g;(void)b;(void)a; }
float txt_bloco_corta(TxtEstilo es, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int ml) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)x;(void)y;(void)w;(void)ld;(void)a;(void)ml; return 28.0f; }

void plrui_material(GfxRect r, float ra, int m, float a) { (void)r;(void)ra;(void)m;(void)a; }
void plrui_linha_foco(GfxRect r, float ra, float a) {
  (void)r; (void)ra;
  if (ultTela == TU_CRIAR && a >= .999f) aneisCriacao++;
}
float plrui_botao(float x, float y, const char *ro, const char *ic, float fo, float a) { (void)x;(void)y;(void)ro;(void)ic;(void)fo;(void)a; return 160.0f; }
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) { (void)s;(void)x;(void)y;(void)r;(void)g;(void)b;(void)a; return 20.0f; }
float plrui_dicas(const char *const *t, const char *const *r, int n, float x, float yc, int ad, float a) { (void)t;(void)r;(void)n;(void)x;(void)yc;(void)ad;(void)a; return 20.0f; }
void plrui_anel_solto(float cx, float cy, float d, Uint32 ag, float a) { (void)cx;(void)cy;(void)d;(void)ag;(void)a; }
int plrui_tinta(void) { return 0; }

void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn fo, PonteiroFn at, int a, int b) {
  (void)b;
  if (tela == TU_CRIAR && !fo && !at && a == -1) corpoCriacao = (GfxRect){x, y, w, h};
  ponteiroHits++;
}
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn fo, PonteiroFn at, int a, int b) { (void)x;(void)y;(void)w;(void)h;(void)y0;(void)y1;(void)fo;(void)at;(void)a;(void)b; ponteiroHits++; }

#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); exit(1); } } while (0)
static int perto(float a, float b, float tol) { return fabsf(a - b) <= tol; }

static void tecla(SDL_Keycode sym) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = sym;
  travaui_evento(&ev);
}
// Como no app: cada passo e um quadro novo (as trocas no lugar contam por ele).
static void anda(float ms) { anim_quadro_id++; anim_dt_quadro = ms / 1000.0f; travaui_atualizar(ms / 1000.0f, 0); }

static const int FPS[3] = { 60, 120, 1000 };

// ------------------------------------------------------------------ T-04 r3 (puro)
static void t04_geometria_e_veu(void) {
  GfxRect o = espRect(0.0f), d = espRect(1.0f);
  CHECK(perto(o.x, 1683.0f, .01f) && perto(o.y, 31.0f, .01f) && perto(o.w, 189.0f, .01f) && perto(o.h, 64.0f, .01f));
  CHECK(perto(o.x + o.w, 1872.0f, .01f));  // UWhIr em JQG5w
  CHECK(perto(d.x, 540.0f, .01f) && perto(d.y, 296.0f, .01f) && perto(d.w, 840.0f, .01f) && perto(d.h, 488.0f, .01f));
  CHECK(perto(espRaio(0.0f), 32.0f, .01f) && perto(espRaio(1.0f), 36.0f, .01f));
  CHECK(NV_C_VEU_PERGUNTA_VIDRO == 0x00000073u && perto(GFX_TOK_A(NV_C_VEU_PERGUNTA_VIDRO), .45f, .005f));   // 45% Vidro
  CHECK(NV_C_VEU_TELA_SOLIDO == 0x0000006Bu && perto(GFX_TOK_A(NV_C_VEU_TELA_SOLIDO), .42f, .005f));          // 42% Solido
  CHECK(TU_CTA_BASE == 0xF4F5F7FFu && TU_CTA_INK == 0x0B0C0EFFu && TU_ESP_BTN_H == 60.0f);
}

static void t04_abrir(void) {
  int f;
  for (f = 0; f < 3; f++) {
    EspMov m;
    float dt = 1000.0f / (float)FPS[f], ant = -1.0f, tM = -1.0f;
    int quadros = 0;
    espAbrir(&m, 0);
    while (m.t < TU_ABRIR_MS) {
      EspVis v = espVisual(&m);
      CHECK(v.p >= ant - 1e-5f);                       // monotona
      ant = v.p;
      CHECK(v.cont >= 0.0f && v.cont <= 1.0f && v.veu >= 0.0f && v.veu <= 1.0f);
      if (m.t < 120.0f) CHECK(v.cont == 0.0f);          // conteudo so entra em 120 ms
      espAvancar(&m, dt);
      if (m.mFeito && tM < 0.0f) tM = m.t;
      if (++quadros > 100000) CHECK(0);
    }
    CHECK(perto(espVisual(&m).p, 1.0f, 1e-4f) && perto(espVisual(&m).cont, 1.0f, 1e-4f));
    CHECK(tM >= TU_M_MS - .01f && tM < TU_M_MS + dt + .01f);   // M = 160 ms (+-1 quadro)
  }
  { EspMov m;
    EspVis v;
    espAbrir(&m, 0);
    m.t = 0.0f;   v = espVisual(&m);  CHECK(v.p == 0.0f && v.mat == 0.0f && v.sup == 1.0f);
    m.t = 80.0f;  v = espVisual(&m);  CHECK(perto(v.mat, .5f, 1e-4f));          // material Ilha->modal 0-160
    m.t = 160.0f; v = espVisual(&m);  CHECK(perto(v.mat, 1.0f, 1e-4f));
    m.t = 119.9f; v = espVisual(&m);  CHECK(v.cont == 0.0f);                    // conteudo 120-280
    m.t = 200.0f; v = espVisual(&m);  CHECK(v.cont > 0.1f && v.cont < 1.0f);
    m.t = 280.0f; v = espVisual(&m);  CHECK(perto(v.cont, 1.0f, 1e-4f));
    m.t = 160.0f; v = espVisual(&m);  CHECK(v.p > .85f && v.p < 1.0f);           // expo: ja quase la em metade do tempo
    m.t = 320.0f; v = espVisual(&m);  CHECK(perto(v.p, 1.0f, 1e-4f) && perto(v.veu, 1.0f, 1e-4f)); }
}

static void t04_fechar(void) {
  int f;
  for (f = 0; f < 3; f++) {
    float dt = 1000.0f / (float)FPS[f];
    float ant = 2.0f, antC = 2.0f, tfim = 0.0f;
    EspMov m;
    int fim = 0, passos = 0;
    // aberta por inteiro: fecho 180 ms
    espAbrir(&m, 0);
    m.t = TU_ABRIR_MS; m.mFeito = 1;
    espComecarFecho(&m);
    CHECK(perto(m.g0, 1.0f, 1e-5f) && perto(m.durF, 180.0f, .01f));
    { float p0 = espVisual(&m).p;
      while (!fim) {
        EspVis v = espVisual(&m);
        CHECK(v.p <= ant + 1e-5f && v.cont <= antC + 1e-5f);        // so desce, sem salto
        if (m.tf < m.durF * .5f - dt) CHECK(perto(v.p, p0, 1e-5f));  // 1a metade: superficie parada
        if (m.tf > m.durF * .5f + dt) CHECK(v.cont == 0.0f);         // 2a metade: so a superficie volta
        ant = v.p; antC = v.cont;
        fim = espAvancar(&m, dt);
        tfim += dt;
        CHECK(++passos < 100000);
      } }
    CHECK(!m.vivo && tfim >= 180.0f - .01f && tfim < 180.0f + dt + .01f);
    // aberta pela metade do TEMPO (160 de 320): g0 = .5, fecho 90 ms
    espAbrir(&m, 0);
    m.t = 160.0f; m.mFeito = 1;
    { float pv = espVisual(&m).p;
      espComecarFecho(&m);
      CHECK(perto(m.g0, .5f, 1e-5f) && perto(m.durF, 90.0f, .01f) && perto(espVisual(&m).p, pv, 1e-5f)); }   // sem salto no valor visual
    // Back antes de M com t muito curto: fecho curtissimo
    espAbrir(&m, 0);
    m.t = 16.0f;
    espComecarFecho(&m);
    CHECK(m.durF < 10.0f);
  }
  // REDUZIDO: 120 ms fixos, sem morph; M = 60; superficie inteira no M.
  { EspMov m;
    EspVis v;
    espAbrir(&m, 1);
    m.t = 59.0f;  v = espVisual(&m);  CHECK(v.sup == 0.0f && v.p == 1.0f && v.cont == 0.0f);
    m.t = 60.0f;  v = espVisual(&m);  CHECK(v.sup == 1.0f && v.p == 1.0f);       // material entra inteiro, sem fade
    m.t = 120.0f; v = espVisual(&m);  CHECK(perto(v.cont, 1.0f, 1e-4f) && perto(v.veu, 1.0f, 1e-4f));
    m.t = 60.0f;  v = espVisual(&m);  CHECK(perto(v.veu, .5f, 1e-4f));            // veu linear
    m.t = 90.0f; m.mFeito = 1;
    espComecarFecho(&m);
    CHECK(perto(m.durF, 120.0f, .01f));                                          // fixo, independe de g0
    m.t = 10.0f; m.fechando = 0; m.vivo = 1;
    espComecarFecho(&m);
    CHECK(perto(m.durF, 120.0f, .01f)); }
}

// ------------------------------------------------------------------ T-04 r3 (entrada/saida de verdade)
static void preparar_travas(void) {
  TravaPerfil tp[8] = {0};
  int p2[2] = { 1, 2 }, i;
  char dir[512];
  const char *base = getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp";
  snprintf(dir, sizeof dir, "%s/nv-f07-anim-XXXXXX", base);
  CHECK(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  memset(stubItens, 0, sizeof stubItens);
  snprintf(stubItens[0].imdb, sizeof stubItens[0].imdb, "tt0001");
  snprintf(stubItens[0].titulo, sizeof stubItens[0].titulo, "Severance");
  snprintf(stubItens[0].tipo, sizeof stubItens[0].tipo, "series");
  trava_esquecer();
  trava_definir_conta("f07-anim");
  for (i = 0; i < 8; i++) { tp[i].indice = i + 1; snprintf(tp[i].nome, sizeof tp[i].nome, "P%d", i + 1); }
  trava_definir_perfis(tp, 3, 1);
  CHECK(trava_criar("tt0001", "Severance", "", TRAVA_SEPARADOS, 0, p2, 2) >= 0);
  trava_passo("tt0001", 1, 1, 1, 0);
  trava_passo("tt0001", 2, 1, 1, 0);
}

// A folha de criar segue a mola do app (movimento.h): o valor esperado apos ms.
static float molaFolha(float de, float alvo, float ms) {
  float v = 0.f;
  return alvo > 0.f ? mov_mola(&v, de, alvo, ms / 1000.f, MOV_CHEGAR)
                    : mov_mola(&v, de, alvo, ms / 1000.f, MOV_SAIR);
}
static void t1_criacao(void) {
  stubItens[1] = stubItens[0];
  snprintf(stubItens[1].imdb, sizeof stubItens[1].imdb, "tt0002");
  for (int red = 0; red <= 1; red++) {
    stubReduzido = anim_politica_reduzida = red;
    for (int reversao = 0; reversao < 2; reversao++) {
      CHECK(travaui_abrir(&stubItens[1], 1) && tela == TU_CRIAR && travaui_aberta());
      CHECK(folhaCriacao.red == red && !folhaCriacao.v && focoAnim[R_PESSOAS][0] == 1.f);
      aneisCriacao = ponteiroHits = 0;
      travaui_desenhar(0);
      CHECK(ponteiroHits > 2 && aneisCriacao == 1 && !recorteProf);
      float cy = TU_Y + alturaCriacao() * .5f;
      CHECK(perto(corpoCriacao.w, TU_W * (red ? 1.f : .96f), .001f));
      CHECK(perto(corpoCriacao.x + corpoCriacao.w * .5f, NV_TELA_W * .5f, .001f));
      CHECK(perto(corpoCriacao.y + corpoCriacao.h * .5f, cy, .001f));
      anda(40);
      CHECK(perto(anim, red ? 1.f / 3.f : molaFolha(0.f, 1.f, 40.f), .002f));
      travaui_desenhar(40);
      CHECK(perto(corpoCriacao.w, TU_W * (red ? 1.f : .96f + .04f * anim), .001f));
      CHECK(perto(corpoCriacao.y + corpoCriacao.h * .5f, cy, .001f));
      if (reversao) {
        float v = folhaCriacao.v;
        tecla(SDLK_ESCAPE);
        CHECK(!travaui_aberta() && !travaui_transicao_ativa() && folhaCriacao.v == v);
        // A mola guarda o embalo: no primeiro quadro nao salta, e logo inverte.
        anda(10);
        CHECK(folhaCriacao.dir == -1 && fabsf(folhaCriacao.v - v) < .1f);
        anda(red ? 10 : 50);
        CHECK(folhaCriacao.v > 0.f && folhaCriacao.v < v);
        v = folhaCriacao.v;
        CHECK(travaui_abrir(&stubItens[1], 1) && folhaCriacao.v == v && folhaCriacao.dir == 1);
        anda(10);
        CHECK(fabsf(folhaCriacao.v - v) < .1f);
        for (int i = 0; i < 3; ++i) anda(50);
        CHECK(folhaCriacao.v > v);
        for (int i = 0; i < 16; ++i) anda(90);
      } else {
        if (!red) { anda(100); anda(100); }
        anda(79);
        CHECK(folhaCriacao.dir == 1);
        anda(1.01f);
        if (!red) for (int i = 0; i < 16; ++i) anda(90);
      }
      CHECK(folhaCriacao.v == 1.f && !folhaCriacao.dir);
      tecla(SDLK_ESCAPE);
      CHECK(!travaui_aberta() && !travaui_transicao_ativa() && !focoAnim[R_PESSOAS][0]);
      aneisCriacao = ponteiroHits = 0;
      travaui_desenhar(0);
      CHECK(!aneisCriacao && !ponteiroHits && !recorteProf);
      anda(red ? 60 : 90);
      CHECK(perto(anim, red ? .5f : molaFolha(1.f, 0.f, 90.f), .002f));
      anda(red ? 59 : 89);
      CHECK(folhaCriacao.dir == -1 && anim > 0.f);
      anda(1.01f);
      if (!red) for (int i = 0; i < 8; ++i) anda(90);
      CHECK(!folhaCriacao.v && !anim && !folhaCriacao.dir);
    }
  }
  stubReduzido = anim_politica_reduzida = 0;
}

static void t04_input_e_fecho(void) {
  int guard;
  stubReduzido = 0;
  anim_politica_reduzida = 0;
  // 1) antes de M: direcao e guardada (fila de 1) e roda em M+1; Back reverte.
  CHECK(travaui_abrir_espera_ep(0, 1, 3) && travaui_aberta());
  CHECK(!esp.reduzido && esp.vivo && !esp.mFeito);
  tecla(SDLK_RIGHT);
  CHECK(esp.temFila && esp.fila == SDLK_RIGHT && coluna == 0);
  anda(100.0f);                                   // t = 100: antes de M
  CHECK(!esp.mFeito && coluna == 0);
  anda(100.0f);                                   // t = 200: M passou, a fila roda no quadro seguinte
  CHECK(esp.mFeito && esp.temFila && coluna == 0);
  anda(16.0f);
  CHECK(!esp.temFila && coluna == 1);             // M+1
  // 2) fecho: 180 ms x g0; aberta ate o fim; input descartado todo o tempo.
  anda(100.0f); anda(100.0f);
  CHECK(perto(esp.t, TU_ABRIR_MS, .01f));
  tecla(SDLK_ESCAPE);
  CHECK(travaui_aberta() && travaui_transicao_ativa() && esp.fechando && perto(esp.durF, 180.0f, .01f));
  { int c0 = coluna;
    tecla(SDLK_LEFT); tecla(SDLK_RETURN); tecla(SDLK_ESCAPE);
    CHECK(coluna == c0 && travaui_aberta() && esp.fechando && !esp.temFila); }
  anda(90.0f);
  CHECK(travaui_aberta() && travaui_transicao_ativa());
  travaui_desenhar(0);                             // meio do fecho: desenha sem quebrar
  anda(89.0f);
  CHECK(travaui_aberta());                         // ainda no quadro final: descartado
  tecla(SDLK_RETURN);
  CHECK(travaui_aberta());
  anda(2.0f);
  CHECK(!travaui_aberta() && !travaui_transicao_ativa());
  // Uma acao solta o input na hora, mas o fantasma da Pergunta ainda cobre a Ilha.
  CHECK(travaui_abrir_espera_ep(0, 1, 3));
  anda(100.0f); anda(100.0f); anda(100.0f); anda(100.0f);
  fechar();
  CHECK(!travaui_aberta() && esp.fantasma && travaui_cobre_ilha() == 1);
  anda(90.0f);
  CHECK(travaui_cobre_ilha() == 1);
  anda(100.0f);
  CHECK(travaui_cobre_ilha() == 0);
  // 3) Back ANTES de M cancela a abertura e limpa a fila.
  CHECK(travaui_abrir_espera_ep(0, 1, 3));
  anda(10.0f);
  tecla(SDLK_RIGHT);
  tecla(SDLK_ESCAPE);
  CHECK(!esp.temFila);
  for (guard = 0; guard < 20 && travaui_aberta(); guard++) anda(10.0f);
  CHECK(!travaui_aberta());
  // 4) reduzido: 120 ms fixos, M = 60.
  stubReduzido = 1;
  CHECK(travaui_abrir_espera_ep(0, 1, 3));
  CHECK(esp.reduzido);
  anda(59.0f);  CHECK(!esp.mFeito);
  anda(2.0f);   CHECK(esp.mFeito);
  anda(100.0f);
  tecla(SDLK_ESCAPE);
  CHECK(esp.fechando && perto(esp.durF, 120.0f, .01f));
  for (guard = 0; guard < 30 && travaui_aberta(); guard++) anda(10.0f);
  CHECK(!travaui_aberta() && guard >= 11 && guard <= 13);
  stubReduzido = 0;
  // 5) desenho sem desfocar por quadro (a captura e fixa): nenhuma chamada a gfx_vidro_folha.
  CHECK(travaui_abrir_espera_ep(0, 1, 3));
  for (guard = 0; guard < 40; guard++) { anda(16.0f); travaui_desenhar(0); }
  tecla(SDLK_ESCAPE);
  for (guard = 0; guard < 40; guard++) { anda(16.0f); travaui_desenhar(0); }
  CHECK(!travaui_aberta() && vidroFolhaChamadas == 0);
}

static long long instanteLicenca;
static long long relogioLicenca(void) { return instanteLicenca; }

static void licencaServidor(int perfil, int pin, const char *de, const char *ep,
                            const char *criado, const char *resposta) {
  char json[1024];
  int n = snprintf(json, sizeof json,
      "{\"travas\":[{\"id\":\"f07-anim-serie\",\"serie\":\"tt0001\",\"titulo\":\"Severance\","
      "\"modo\":1,\"pin\":%d,\"membros\":["
      "{\"pessoa\":\"nuvio:f07-anim:1\",\"estado\":1,\"t\":1,\"e\":1},"
      "{\"pessoa\":\"nuvio:f07-anim:2\",\"estado\":1,\"t\":1,\"e\":1}],"
      "\"licencas\":[{\"de\":\"%s\",\"ep\":\"%s\",\"criado\":%s,\"resposta\":%s}]}]}",
      pin, de, ep, criado, resposta);
  CHECK(n > 0 && (size_t)n < sizeof json && trava_aplicar_servidor(json, perfil));
}

static void prazoLicenca(const char *id, const char *eu, const char *outro, TravaPerfil *perfis) {
  static const char *invalidos[] = {
    "0", "-1", "-9223372036854775808", "1e300", "null", "1700000000.5", "1700000602"
  };
  trava_relogio(relogioLicenca);
  instanteLicenca = 1700000000;
  licencaServidor(1, 0, eu, "T1E3", "1700000000", "-1");
  instanteLicenca += 600;
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  instanteLicenca++;
  CHECK(!travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  CHECK(travaui_segura("tt0001", 0, 1, 4, NULL, NULL));
  // Cache de disco e sessão anterior não são confirmação.
  trava_carregar();
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  licencaServidor(1, 0, eu, "T1E3", "1700000000", "-1");
  trava_definir_perfis(perfis, 3, 2);
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  trava_definir_perfis(perfis, 3, 1);
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  licencaServidor(2, 0, eu, "T1E3", "1700000000", "-1");
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  licencaServidor(1, 0, outro, "T1E3", "1700000000", "-1");
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  licencaServidor(1, 1, eu, "T1E3", "1700000000", "-1");
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  licencaServidor(1, 1, eu, "T1E3", "1700000000", "1");
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  licencaServidor(1, 0, eu, "T1E3", "1700000000", "0");
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  licencaServidor(1, 0, eu, "T1E3", "1700000000", "null");
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  for (size_t i = 0; i < sizeof invalidos / sizeof invalidos[0]; i++) {
    licencaServidor(1, 0, eu, "T1E3", invalidos[i], "-1");
    CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  }
  // Uma escrita local, mesmo sobre uma pendência já confirmada, não é
  // autorização. HTTP 4xx também retira a operação sem confirmar o pedido.
  licencaServidor(1, 0, eu, "T1E3", "1700000000", "-1");
  CHECK(trava_licenca_pedir(id, 1, 3));
  instanteLicenca += 601;
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  TravaOp op;
  CHECK(trava_fila_n() == 1 && trava_fila_ver(0, &op));
  CHECK(trava_fila_tirar(&op));
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  CHECK(trava_licenca_pedir(id, 1, 3));
  licencaServidor(1, 0, eu, "T1E3", "1700000000", "-1");
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  trava_fila_feita(trava_fila_n());
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  licencaServidor(1, 0, eu, "T1E3", "1700000000", "-1");
  CHECK(!travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  trava_relogio(NULL);
}

static void pinComMembrosAusentes(const char *id, TravaPerfil *perfis) {
  // A exigência independe da presença do perfil de quem deve dar o PIN.
  trava_definir_perfis(perfis, 1, 1);
  CHECK(travaui_abrir_espera_ep(0, 1, 3) && espPedeLicenca && espComPin);
  anda(100); anda(100);
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  CHECK(pinEstado == PIN_INDISPONIVEL && pinAlvo == PIN_ALVO_ASSISTIR);
  for (int i = 0; i < 4; i++) tecla(SDLK_2);
  CHECK(!pinPos && !travaui_pediu_reproduzir_fora(NULL, NULL, NULL));
  tecla(SDLK_ESCAPE); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  CHECK(confirmarSair && pinEstado == PIN_INDISPONIVEL && pinAlvo == PIN_ALVO_SAIR);
  tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE);
  anda(100); anda(100);
  CHECK(!travaui_aberta() && trava_n() == 1 && !trava_fila_n());

  // Política passou a exigir PIN com a mesma tela aberta. Remova o
  // segundo membro depois de conferir e antes de consumir a resposta.
  trava_definir_perfis(perfis, 3, 1);
  CHECK(trava_definir_pin(id, 0));
  CHECK(travaui_abrir_espera_ep(0, 1, 3) && !espComPin);
  anda(100); anda(100);
  CHECK(trava_definir_pin(id, 1));
  trava_fila_feita(trava_fila_n());
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  CHECK(pinEstado == PIN_DIGITANDO && pinAlvo == PIN_ALVO_ASSISTIR);
  for (int i = 0; i < 4; i++) tecla(SDLK_2);
  CHECK(pinEstado == PIN_CONFERINDO && pinResposta == 1);
  trava_definir_perfis(perfis, 1, 1);
  anda(16);
  CHECK(travaui_aberta() && pinEstado == PIN_INDISPONIVEL && !pinPos);
  CHECK(!travaui_pediu_reproduzir_fora(NULL, NULL, NULL));
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  tecla(SDLK_ESCAPE);
  trava_definir_perfis(perfis, 3, 1);
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  CHECK(confirmarSair && pinAlvo == PIN_ALVO_SAIR);
  for (int i = 0; i < 4; i++) tecla(SDLK_2);
  CHECK(pinEstado == PIN_CONFERINDO && pinResposta == 1);
  trava_definir_perfis(perfis, 1, 1);
  anda(16);
  CHECK(travaui_aberta() && pinEstado == PIN_INDISPONIVEL && confirmarSair);
  CHECK(trava_n() == 1 && !trava_fila_n() && !pinDesbloqueado);
  tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE);
  anda(100); anda(100);
  trava_definir_perfis(perfis, 3, 1);
}

// A série do teste passou a ser uma trava confirmada pelo serviço.
// Execute os marcos de T-04 e as rotas S-32 e S-33 com o mesmo episódio.
static void t04_espera_confirmada(void) {
  TravaPerfil perfis[3];
  char local[TRAVA_ID_MAX];
  const char *remota = "f07-anim-serie";
  for (int i = 0; i < 3; i++) perfis[i] = *trava_perfil(i);
  perfis[1].temPin = 1;
  trava_definir_perfis(perfis, 3, 1);
  snprintf(local, sizeof local, "%s", trava_i(0)->id);
  trava_confirmar(local, remota);
  CHECK(trava_definir_pin(remota, 1));
  trava_fila_feita(trava_fila_n());
  for (int r = 0; r <= 1; r++) {
    stubReduzido = r;
    const float m = r ? 60.f : 160.f;
    // OK pré-M cancelado por Back aos 150 ms (50 ms no reduzido).
    CHECK(travaui_abrir_espera_ep(0, 1, 3));
    CHECK(espPedeLicenca && espComPin && !espModoF10 && trava_fila_n() == 0);
    if (!r) anda(100);
    anda(43.3f); tecla(SDLK_RETURN);
    CHECK(esp.temFila && !travaui_foco_espera());
    anda(6.7f); tecla(SDLK_ESCAPE);
    CHECK(!esp.temFila && esp.fechando && perto(esp.durF, r ? 120.f : 84.375f, .01f));
    anda(80); anda(40);
    CHECK(!esp.vivo && !licPedidaEsp && !travaui_aberta() && !trava_fila_n());

    // A última direção substitui o OK. As recebidas em M e M+1 ficam
    // atrás dela. Inverter a ordem alteraria a coluna que recebe o PIN.
    CHECK(travaui_abrir_espera_ep(0, 1, 3));
    if (!r) anda(100);
    anda(43.3f); tecla(SDLK_RETURN); tecla(SDLK_DOWN);
    CHECK(esp.temFila && esp.fila == SDLK_DOWN && !travaui_foco_espera());
    anda(m - esp.t + .0001f);
    CHECK(travaui_foco_espera() && esp.temFila && !coluna);
    tecla(SDLK_LEFT); tecla(SDLK_RIGHT);
    CHECK(esp.nAposMarco == 2 && !coluna);
    anda(16.7f);
    CHECK(!esp.temFila && !esp.nAposMarco && coluna == 1 && !licPedidaEsp);
    tecla(SDLK_RETURN);
    CHECK(travaui_pin_ativo() && !travaui_cobre_ilha() && pinTecla == 4);
    tecla(SDLK_DOWN); tecla(SDLK_DOWN);
    CHECK(pinTecla == 10);
    tecla(SDLK_RETURN);
    CHECK(pinPos == 1 && pinDigitado[0] == '0');
    tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
    CHECK(pinTecla == 11 && !pinPos && !pinDigitado[0]);
    tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_LEFT);
    CHECK(pinTecla == 4);
    for (int i = 0; i < 4; i++) tecla(SDLK_RETURN);
    anda(16.7f);
    CHECK(pinEstado == PIN_ERRADO && pinPos == 4 && !travaui_pediu_reproduzir_fora(NULL, NULL, NULL));
    tecla(SDLK_ESCAPE);
    CHECK(!travaui_pin_ativo() && coluna == 1 && travaui_cobre_ilha());
    CHECK(!pinPos && !pinDigitado[0]);
    // Um OK mantido não digita no teclado que acabou de abrir. O toque
    // fora tem a mesma limpeza de dígitos de Back.
    tecla(SDLK_RETURN);
    SDL_Event repetida = {0};
    repetida.type = SDL_KEYDOWN;
    repetida.key.keysym.sym = SDLK_RETURN;
    repetida.key.repeat = 1;
    travaui_evento(&repetida);
    CHECK(travaui_pin_ativo() && pinPos == 0);
    ptrAtivarPin(4, 0);
    CHECK(pinPos == 1 && pinDigitado[0] == '5');
    ptrFechar(0, 0);
    CHECK(!travaui_pin_ativo() && !pinPos && !pinDigitado[0] && coluna == 1);
    // A saída só pode ser confirmada em S-32, com PIN quando configurado.
    tecla(SDLK_DOWN); tecla(SDLK_RETURN);
    CHECK(confirmarSair && !coluna && !travaui_cobre_ilha() && !travaui_pin_ativo());
    tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
    CHECK(travaui_pin_ativo() && pinAlvo == PIN_ALVO_SAIR);
    tecla(SDLK_ESCAPE);
    CHECK(!travaui_pin_ativo() && confirmarSair);
    tecla(SDLK_ESCAPE);
    CHECK(!confirmarSair && coluna == 2 && !trava_fila_n());
    tecla(SDLK_ESCAPE);
    anda(90); anda(90);
    CHECK(!esp.vivo && !travaui_aberta() && trava_n() == 1);

    // OK pré-M seguido de outro OK em M. A ação tem só uma execução e
    // o fecho começa exatamente no instante da execução em M+1.
    CHECK(travaui_abrir_espera_ep(0, 1, 3));
    if (!r) anda(100);
    anda(43.3f); tecla(SDLK_RETURN); anda(m - esp.t + .0001f); tecla(SDLK_RETURN);
    CHECK(esp.temFila && esp.nAposMarco == 1 && !licPedidaEsp);
    anda(16.7f);
    CHECK(licPedidaEsp && !esp.temFila && !esp.nAposMarco && esp.fantasma);
    CHECK(perto(esp.t, m + 16.7f, .01f) && perto(esp.durF, r ? 120.f : 99.394f, .01f));
    CHECK(esp.tf == 0 && travaui_foco_espera() && travaui_cobre_ilha());
    anda(esp.durF / 2.f + .001f);
    CHECK(!travaui_foco_espera() && travaui_transicao_ativa());
    tecla(SDLK_RETURN); anda(esp.durF / 2.f);
    CHECK(!travaui_transicao_ativa() && !travaui_cobre_ilha() && !travaui_pin_ativo());
    CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  }
  stubReduzido = 0;
  pinComMembrosAusentes(remota, perfis);
  // Uma autorização em outra identidade ou episódio não vale. Resposta
  // ainda na fila e PIN da trava são barreiras independentes.
  char eu[TRAVA_PESSOA_MAX], outro[TRAVA_PESSOA_MAX];
  trava_pessoa_do_perfil(1, eu, sizeof eu);
  trava_pessoa_do_perfil(2, outro, sizeof outro);
  CHECK(trava_licenca_pedir(remota, 1, 3));
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  CHECK(trava_licenca_responder(remota, eu, "T1E3", 1));
  trava_fila_feita(trava_fila_n());
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  CHECK(trava_definir_pin(remota, 0));
  CHECK(trava_licenca_responder(remota, eu, "T1E3", 0));
  CHECK(trava_licenca_responder(remota, outro, "T1E3", 1));
  CHECK(trava_licenca_responder(remota, eu, "T1E4", 1));
  trava_fila_feita(trava_fila_n());
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  CHECK(trava_licenca_responder(remota, eu, "T1E3", 1));
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  trava_fila_feita(trava_fila_n());
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  prazoLicenca(remota, eu, outro, perfis);
  licencaServidor(1, 0, eu, "T1E3", "1700000000", "1");
  CHECK(!travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  CHECK(travaui_segura("tt0001", 0, 1, 5, NULL, NULL));
  stubInfantilAtivo = 1;
  CHECK(travaui_segura("tt0001", 0, 1, 3, NULL, NULL));
  stubInfantilAtivo = 0;
  CHECK(travaui_abrir_espera_ep(0, 1, 5));
  anda(100); tecla(SDLK_RETURN);
  CHECK(esp.temFila && !esp.mFeito);
  trava_definir_perfis(perfis, 3, 2);
  anda(80);
  CHECK(!travaui_aberta() && !esp.vivo && !esp.temFila && !travaui_cobre_ilha());
  CHECK(!travaui_pediu_reproduzir_fora(NULL, NULL, NULL));
  trava_definir_perfis(perfis, 3, 1);
  anda(0);
}

// ------------------------------------------------------------------ rolagem mola2 (travaui)
static float rolar_travaui(int fps, float ms, float alvo) {
  int n = (int)(ms * (float)fps / 1000.0f + .5f), i;
  pScroll = pScrollV = 0.0f; pScrollAlvo = alvo;
  for (i = 0; i < n; i++) travaui_perfil_atualizar(1.0f / (float)fps);
  return pScroll;
}
static float mola2_fechada(float alvo, float segundos) {
  float w = NV_MOLA2_SCROLL;
  return alvo * (1.0f - (1.0f + w * segundos) * expf(-w * segundos));
}
static void scroll_travaui(void) {
  char sid[24];
  int s, f;
  for (s = 10; s < 17; s++) {
    int p2[2] = { 1, 2 };
    snprintf(sid, sizeof sid, "tt00%d", s);
    trava_criar(sid, sid, "", TRAVA_SEPARADOS, 0, p2, 2);
  }
  travaui_perfil_entrar();
  travaui_perfil_desenhar(96.0f, 60.0f, 1728.0f, 972.0f, 1.0f);   // define a janela (848 px)
  CHECK(pViewH > 800.0f && perfilMaxScroll(8) > 100.0f);
  int alvos = ponteiroHits;
  float janela = pViewH;
  travaui_perfil_desenhar_saida(96.f, 60.f, 1728.f, 600.f, .8f);
  CHECK(!recorteProf && ponteiroHits == alvos && pViewH == janela);
  stubReduzido = 1;
  placasTravas = 0;
  travaui_perfil_desenhar(96.f, 60.f, 1728.f, 972.f, 0.f);
  CHECK(placasTravas == 1 && !recorteProf && ponteiroHits == alvos);
  travaui_perfil_desenhar_saida(96.f, 60.f, 1728.f, 972.f, 1.f);
  CHECK(placasTravas == 1 && !recorteProf && ponteiroHits == alvos);
  stubReduzido = 0; anim_politica_reduzida = 0;
  { float ref = rolar_travaui(60, 500.0f, 200.0f);
    for (f = 0; f < 3; f++) {
      float v = rolar_travaui(FPS[f], 500.0f, 200.0f);
      CHECK(perto(v, ref, .6f) && perto(v, mola2_fechada(200.0f, .5f), .8f));   // invariante ao framerate
    }
    // forma de 2a ordem: parte devagar (a de 1a ordem com k=8 estaria em 33%)
    for (f = 0; f < 3; f++) {
      float v = rolar_travaui(FPS[f], 50.0f, 200.0f);
      CHECK(perto(v, mola2_fechada(200.0f, .05f), 1.5f) && v < 40.0f);
    } }
  // reduzido: vai direto ao alvo e zera a velocidade
  stubReduzido = 1;
  CHECK(perto(rolar_travaui(60, 16.0f, 200.0f), 200.0f, .001f) && pScrollV == 0.0f);
  stubReduzido = 0;
  CHECK(pScrollV == 0.0f);
  travaui_perfil_entrar();
  CHECK(pScroll == 0.0f && pScrollV == 0.0f);
  trava_definir_perfis(NULL, 0, 1);
  trava_esquecer();
  stubReduzido = 1;
  travaui_perfil_entrar();
  botoesTravas = 0;
  travaui_perfil_desenhar(96.f, 60.f, 1728.f, 972.f, 0.f);
  CHECK(pFoco == -1 && botoesTravas == 1);
  travaui_perfil_desenhar_saida(96.f, 60.f, 1728.f, 972.f, 1.f);
  CHECK(botoesTravas == 1);
  stubReduzido = 0;
}

// ------------------------------------------------------------------ companionui (T8 + scroll)
static void companion_t8(void) {
  int f, red;
  float ant;
  for (f = 0; f < 3; f++) {
    float v = 0.0f, vel = 0.0f, dt = 1.0f / (float)FPS[f], ref = 0.0f, refV = 0.0f;
    int n = (int)(.5f * (float)FPS[f] + .5f), i, nr = 30;
    for (i = 0; i < nr; i++) ref = companionui_scroll_passo(&refV, ref, 200.0f, 1.0f / 60.0f, 0);
    for (i = 0; i < n; i++) v = companionui_scroll_passo(&vel, v, 200.0f, dt, 0);
    CHECK(perto(v, ref, .6f) && perto(v, mola2_fechada(200.0f, .5f), .8f));
  }
  { float vel = 5.0f, v = companionui_scroll_passo(&vel, 3.0f, 200.0f, .016f, 1);
    CHECK(v == 200.0f && vel == 0.0f); }
  // altura da folha S-23 -> S-38: 364 -> 263 em 160 ms (B), monotona
  CHECK(perto(companionui_t8_altura(0.0f, 0), 364.0f, .01f) && perto(companionui_t8_altura(160.0f, 0), 263.0f, .01f));
  CHECK(perto(companionui_t8_altura(500.0f, 0), 263.0f, .01f));
  ant = 1000.0f;
  for (red = 0; red <= 160; red += 4) {
    float h = companionui_t8_altura((float)red, 0);
    CHECK(h <= ant + 1e-3f && h >= 263.0f - 1e-3f && h <= 364.0f + 1e-3f);
    ant = h;
  }
  CHECK(perto(companionui_t8_altura(59.0f, 1), 364.0f, .01f) && perto(companionui_t8_altura(60.0f, 1), 263.0f, .01f));  // reduzido: sem geometria
  for (red = 0; red <= 1; red++) {
    float mC = red ? 60.0f : COMPUI_T8_CONECTAR_M_MS, tC = red ? 120.0f : COMPUI_T8_CONECTAR_MS;
    float mE = red ? 60.0f : COMPUI_T8_ESTADO_M_MS, tE = red ? 120.0f : COMPUI_T8_ESTADO_MS;
    float t, a1 = 2.0f, a2 = -1.0f;
    // Conectar M = 120: quem sai chega a 0 em M; quem entra so aparece depois de M e chega a 1 em 320.
    CHECK(companionui_t8_sai(0.0f, COMPUI_T8_CONECTAR_M_MS, red) == 1.0f);
    CHECK(companionui_t8_sai(mC, COMPUI_T8_CONECTAR_M_MS, red) == 0.0f);
    CHECK(companionui_t8_entra(mC, COMPUI_T8_CONECTAR_M_MS, COMPUI_T8_CONECTAR_MS, red) == 0.0f);
    CHECK(perto(companionui_t8_entra(tC, COMPUI_T8_CONECTAR_M_MS, COMPUI_T8_CONECTAR_MS, red), 1.0f, 1e-4f));
    // Estados no lugar M = 80: texto sai 0-80, entra 80-160.
    CHECK(companionui_t8_sai(mE, COMPUI_T8_ESTADO_M_MS, red) == 0.0f);
    CHECK(companionui_t8_entra(mE, COMPUI_T8_ESTADO_M_MS, COMPUI_T8_ESTADO_MS, red) == 0.0f);
    CHECK(perto(companionui_t8_entra(tE, COMPUI_T8_ESTADO_M_MS, COMPUI_T8_ESTADO_MS, red), 1.0f, 1e-4f));
    for (t = 0.0f; t <= tE; t += 2.0f) {
      float s = companionui_t8_sai(t, COMPUI_T8_ESTADO_M_MS, red), e = companionui_t8_entra(t, COMPUI_T8_ESTADO_M_MS, COMPUI_T8_ESTADO_MS, red);
      CHECK(s <= a1 + 1e-5f && e >= a2 - 1e-5f);                 // sai so desce, entra so sobe
      CHECK(s * e == 0.0f);                                      // nunca dois conteudos opacos ao mesmo tempo
      a1 = s; a2 = e;
    }
  }
}

// ------------------------------------------------------------------ grupoui: G.prog (curva unica)
static void grupo_prog(void) {
  int f;
  for (f = 0; f < 3; f++) {
    float dtMs = 1000.0f / (float)FPS[f], ant = -1.0f, v160 = -1.0f, t = 0.0f;
    GrupoProg p;
    int k = 0;
    memset(&p, 0, sizeof p);
    while (t < 340.0f) {
      float v = grupoui_prog_passo(&p, 1, dtMs, 0);
      CHECK(v >= ant - 1e-6f && v >= 0.0f && v <= 1.0f);      // monotonica na ENTRADA (sem briga rampa x mola)
      ant = v; t += dtMs;
      if (v160 < 0.0f && t >= 160.0f) v160 = v;
      CHECK(++k < 100000);
    }
    CHECK(perto(p.v, 1.0f, 1e-5f) && v160 > .85f);
    { float tf = 0.0f, ant2 = 2.0f;
      k = 0;
      while (p.v > 0.0f) {
        float v = grupoui_prog_passo(&p, 0, dtMs, 0);
        CHECK(v <= ant2 + 1e-6f);                             // monotonica na SAIDA
        ant2 = v; tf += dtMs;
        CHECK(++k < 100000);
      }
      CHECK(tf >= 180.0f - .01f && tf < 180.0f + dtMs + .01f); }
    // saida a partir da metade da entrada: dura 180 x v0, sem salto
    memset(&p, 0, sizeof p);
    for (t = 0.0f; t < 60.0f; t += dtMs) grupoui_prog_passo(&p, 1, dtMs, 0);
    { float v0 = p.v, v1 = grupoui_prog_passo(&p, 0, dtMs, 0);
      CHECK(perto(p.durF, 180.0f * v0, .5f) && v1 <= v0 + 1e-6f && v0 - v1 < .2f);
      { float v2 = grupoui_prog_passo(&p, 1, dtMs, 0);          // reabre no meio do fecho: continua do valor visual
        CHECK(v2 >= v1 - .05f); } }
    // reduzido: 120 ms lineares
    memset(&p, 0, sizeof p);
    for (t = 0.0f; t < 119.0f; t += dtMs) grupoui_prog_passo(&p, 1, dtMs, 1);
    CHECK(p.v < 1.0f + 1e-6f);
    for (t = 0.0f; t < 40.0f; t += dtMs) grupoui_prog_passo(&p, 1, dtMs, 1);
    CHECK(perto(p.v, 1.0f, 1e-5f));
  }
}

// A Sala saiu do relogio proprio do Fluxo 07: no Fluxo 09 ela e uma tela
// Modal21, com a abertura de 500 ms coberta pelos testes do C4.
int main(void) {
  t04_geometria_e_veu();
  t04_abrir();
  t04_fechar();
  preparar_travas();
  t1_criacao();
  t04_input_e_fecho();
  t04_espera_confirmada();
  scroll_travaui();
  companion_t8();
  grupo_prog();
  printf("f07_social_anim: ok\n");
  return 0;
}
