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
void gfx_cor(GfxRect r, float ra, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)cr;(void)cg;(void)cb;(void)ca; }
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
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
void gfx_escala_sair(float ant) { (void)ant; }

void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
static int stubReduzido;
int ajustes_animacoes_reduzidas(void) { return stubReduzido; }
int ajustes_vidro(void) { return 1; }
GLuint tex_obter_larg(const char *c, float w) { (void)c;(void)w; return 0; }
float tex_aspecto(const char *c) { (void)c; return 1.77f; }
void rec_avatar_estilo(GfxRect a, const char *u, const char *n, const char *id, float al, int es) { (void)a;(void)u;(void)n;(void)id;(void)al;(void)es; }

int txt_largura(TxtEstilo es, const char *s) { (void)es; return s ? (int)strlen(s) * 10 : 0; }
TxtLinha txt_linha(TxtEstilo es, const char *s, int r, int g, int b, int a) { (void)es;(void)r;(void)g;(void)b;(void)a; return (TxtLinha){ .w = txt_largura(es, s), .h = 22 }; }
TxtLinha txt_linha_corta(TxtEstilo es, const char *s, int r, int g, int b, int a, float max) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)a; return (TxtLinha){ .w = (int)max, .h = 22 }; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l;(void)x;(void)y;(void)a; }
float txt_bloco_corta(TxtEstilo es, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int ml) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)x;(void)y;(void)w;(void)ld;(void)a;(void)ml; return 28.0f; }

void plrui_material(GfxRect r, float ra, int m, float a) { (void)r;(void)ra;(void)m;(void)a; }
void plrui_linha_foco(GfxRect r, float ra, float a) { (void)r;(void)ra;(void)a; }
float plrui_botao(float x, float y, const char *ro, const char *ic, float fo, float a) { (void)x;(void)y;(void)ro;(void)ic;(void)fo;(void)a; return 160.0f; }
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) { (void)s;(void)x;(void)y;(void)r;(void)g;(void)b;(void)a; return 20.0f; }
float plrui_dicas(const char *const *t, const char *const *r, int n, float x, float yc, int ad, float a) { (void)t;(void)r;(void)n;(void)x;(void)yc;(void)ad;(void)a; return 20.0f; }
void plrui_anel_solto(float cx, float cy, float d, Uint32 ag, float a) { (void)cx;(void)cy;(void)d;(void)ag;(void)a; }
int plrui_tinta(void) { return 0; }

void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn fo, PonteiroFn at, int a, int b) { (void)x;(void)y;(void)w;(void)h;(void)fo;(void)at;(void)a;(void)b; ponteiroHits++; }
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
static void anda(float ms) { travaui_atualizar(ms / 1000.0f, 0); }

static const int FPS[3] = { 60, 120, 1000 };

// ------------------------------------------------------------------ T-04 r3 (puro)
static void t04_geometria_e_veu(void) {
  GfxRect o = espRect(0.0f), d = espRect(1.0f);
  CHECK(perto(o.x, 1695.0f, .01f) && perto(o.y, 31.0f, .01f) && perto(o.w, 173.0f, .01f) && perto(o.h, 64.0f, .01f));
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

static void sala_entrada(void) {
  int f;
  for (f = 0; f < 3; f++) {
    float dtMs = 1000.0f / (float)FPS[f], s = 0.0f, t = 0.0f, ant = -1.0f;
    while (s < 1.0f) {
      float v;
      s = salaui_entrada_passo(s, 1, dtMs, 0);
      v = salaui_entrada_valor(s, 0);
      CHECK(v >= ant - 1e-6f); ant = v; t += dtMs;
      CHECK(t < 400.0f);
    }
    CHECK(t >= 320.0f - .01f && t < 320.0f + dtMs + .01f);
    t = 0.0f;
    while (s > 0.0f) { s = salaui_entrada_passo(s, 0, dtMs, 0); t += dtMs; CHECK(t < 400.0f); }
    CHECK(t >= 180.0f - .01f && t < 180.0f + dtMs + .01f);
    s = 0.0f; t = 0.0f;
    while (s < 1.0f) { s = salaui_entrada_passo(s, 1, dtMs, 1); t += dtMs; CHECK(t < 400.0f); }
    CHECK(t >= 120.0f - .01f && t < 120.0f + dtMs + .01f);
    CHECK(salaui_entrada_valor(.5f, 1) == .5f);
  }
}

int main(void) {
  t04_geometria_e_veu();
  t04_abrir();
  t04_fechar();
  preparar_travas();
  t04_input_e_fecho();
  scroll_travaui();
  companion_t8();
  grupo_prog();
  sala_entrada();
  printf("f07_social_anim: ok\n");
  return 0;
}
