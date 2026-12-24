// Fluxo 07 · testes do motor de movimento (f07_motion.h) e da Celebracao
// (celebracao.inc, so a metade logica) e do segmentado, sem janela ou GL ativo.
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "anim.h"
#include "conquistasregra.h"
#include "f07_motion.h"
#include "plrui.c"

unsigned anim_quadro_id;
int anim_politica_reduzida;
float anim_dt_quadro;

static float placaA[2];
static int placas, placaFora;
// Padrao de movimento: o item em foco cresce por transformacao; aqui so liga.
GfxTransforma gfx_transforma_ler(void) { return (GfxTransforma){ 0, 0, 0, 1, 0, 0 }; }
void gfx_transforma_por(GfxTransforma t) { (void)t; }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) {
  (void)cx; (void)cy; (void)s; (void)dx; (void)dy;
}
int ajustes_vidro(void) { return 1; }
int ajustes_tinta_foco(void) { return 0; }
int layout_modo_mobile(void) { return 0; }
float ajustes_vidro_opacidade(void) { return 0.78f; }
void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 0.5f; }
void gfx_material_tv(GfxRect r, float raio, int mat, float a) {
  (void)r; (void)raio; (void)mat; (void)a;
}
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float p0, float p1, float p2, float p3,
              float cr, float cg, float cb, float a) {
  (void)r; (void)tex; (void)modo; (void)p0; (void)p1; (void)p2; (void)p3;
  (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  (void)raio; (void)cr; (void)cg; (void)cb;
  if (r.h == 48.0f) {
    int i = fabsf(r.x - 105.0f) < 0.01f ? 0 : fabsf(r.x - 201.0f) < 0.01f ? 1 : -1;
    placas++;
    if (i < 0) placaFora++; else placaA[i] = a;
  }
}
void gfx_vidro_painel_sem_aro(GfxRect r, float raio, float d, float a) {
  (void)r; (void)raio; (void)d; (void)a;
}
TxtLinha txt_linha(TxtEstilo est, const char *s, int r, int g, int b, int a) {
  (void)est; (void)s; (void)r; (void)g; (void)b; (void)a;
  return (TxtLinha){ .w = 48, .h = 24 };
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; } void txt_desenhar_tom(TxtLinha l, float x, float y, float r, float g, float b, float a) { (void)l; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a; }

#define CEL_ROTULAR(it) do { if ((it)->n > 1) \
  snprintf((it)->titulo, sizeof (it)->titulo, "%d conquistas novas", (it)->n); } while (0)
#define NV_CELEB_SOMENTE_LOGICA
#include "celebracao.inc"

static int falhas;
#define CHECK(c) do { if (!(c)) { printf("FALHOU %s:%d  %s\n", __FILE__, __LINE__, #c); falhas++; } } while (0)
#define PERTO(a, b, tol) do { double _a = (a), _b = (b); if (fabs(_a - _b) > (tol)) { \
  printf("FALHOU %s:%d  %s=%.5f  %s=%.5f (tol %.5f)\n", __FILE__, __LINE__, #a, _a, #b, _b, (double)(tol)); falhas++; } } while (0)

// ------------------------------------------------------------------ curvas
static void t_curvas(void) {
  PERTO(f07_curva_B(0.0f), 0.0, 1e-6);
  PERTO(f07_curva_B(1.0f), 1.0, 1e-6);
  PERTO(f07_curva_B(160.0f / 500.0f), 0.847, 0.004);      // marcos do spec (T-01)
  PERTO(f07_curva_B(320.0f / 500.0f), 0.978, 0.004);
  float ant = 0, antE = 0, antS = 0;
  for (int i = 1; i <= 100; i++) {                           // monotonas
    float t = i / 100.0f;
    CHECK(f07_curva_B(t) >= ant - 1e-6f);  ant = f07_curva_B(t);
    CHECK(f07_curva_expo(t) >= antE - 1e-6f); antE = f07_curva_expo(t);
    CHECK(f07_curva_saida(t) >= antS - 1e-6f); antS = f07_curva_saida(t);
    PERTO(f07_curva_B_inv(f07_curva_B(t)), t, 0.004);        // inversa 12 iteracoes
    PERTO(f07_curva_expo_inv(f07_curva_expo(t)), t, 0.01);
    PERTO(f07_curva_saida_inv(f07_curva_saida(t)), t, 0.004);
  }
  CHECK(f07_curva_expo(0.2f) > 0.6f);                        // expo sai rapido
  CHECK(f07_curva_saida(0.5f) < 0.5f);                       // ease-in sai devagar
  CHECK(f07_curva_rev(0.5f) > 0.5f);
}

static void t_premul(void) {
  F07Cor de = f07_cor_tok(0xFFFFFF1Fu), para = f07_cor_tok(0x0E0F12DBu);
  // RGBA direto a meio caminho seria ~ (0.53,.53,.54) cinza claro; o correto
  // fica perto do escuro (a cor do alvo domina pelo alfa).
  F07Cor m = f07_cor_lerp_premul(de, para, 0.5f);
  float rgbaDireto = (de.r + para.r) * 0.5f;
  CHECK(m.r < rgbaDireto - 0.15f);
  PERTO(m.a, (de.a + para.a) * 0.5, 1e-5);
  F07Cor i0 = f07_cor_lerp_premul(de, para, 0.0f), i1 = f07_cor_lerp_premul(de, para, 1.0f);
  PERTO(i0.r, 1.0, 1e-4); PERTO(i0.a, de.a, 1e-5);
  PERTO(i1.r, para.r, 1e-4); PERTO(i1.a, para.a, 1e-5);
  // premultiplicado de cada ponto e linear em t (a prova do "sem clarao")
  float prev = -1;
  for (int i = 0; i <= 10; i++) {
    F07Cor c = f07_cor_lerp_premul(de, para, i / 10.0f);
    float pre = c.r * c.a;
    if (prev >= 0) CHECK(fabsf((pre - prev) - (para.r * para.a - de.r * de.a) / 10.0f) < 1e-3f);
    prev = pre;
  }
  F07Cor so = f07_cor_lerp_opaca(f07_cor_tok(0x2B2D34FFu), f07_cor_tok(0x15161AFFu), 1.0f);
  PERTO(so.r, 0x15 / 255.0, 1e-4);
}

// ---------------------------------------------------------- invariancia de dt
typedef struct { float fps; } Taxa;
static const float TAXAS[3] = { 60.0f, 120.0f, 1000.0f };

static void t_dt_motion(void) {
  const float alvoMs = 300.0f;
  float pM[3], vF[3], seg[3], dip[3], dipE[3], mola[3], molaS[3], pulso[3];
  for (int k = 0; k < 3; k++) {
    float dt = 1.0f / TAXAS[k];
    int n = (int)(alvoMs / 1000.0f * TAXAS[k] + 0.5f);
    F07Morph m = {0}; f07_morph_abrir(&m, 0);
    F07Folha f = {0}; f07_folha_ir(&f, 1, 0);
    F07Seg s = {0}; f07_seg_ir(&s, 1.0f, 0);
    F07Dip d; f07_dip_iniciar(&d, 120.0f, 320.0f, 0);
    float foco = 0, esc = 0, escV = 0, ms = 0;
    for (int i = 0; i < n; i++) {
      f07_morph_passo(&m, dt); f07_folha_passo(&f, dt); f07_seg_passo(&s, dt); f07_dip_passo(&d, dt);
      foco = anim_mola(foco, 1.0f, dt, NV_MOTION_FOCUS_K);            // perfil: foco K=25
      esc = anim_mola2(&escV, esc, 100.0f, dt, NV_MOTION_GLIDE_W);    // diarioui: scroll mola2
      ms += dt * 1000.0f;
    }
    pM[k] = m.p; vF[k] = f.v; seg[k] = s.atual; dip[k] = f07_dip_alfa_sai(&d); dipE[k] = f07_dip_alfa_ent(&d);
    mola[k] = foco; molaS[k] = esc; pulso[k] = f07_t9_pulso(ms, 0);
  }
  for (int k = 1; k < 3; k++) {
    PERTO(pM[k], pM[0], 0.01); PERTO(vF[k], vF[0], 0.01); PERTO(seg[k], seg[0], 0.01);
    PERTO(dip[k], dip[0], 0.01); PERTO(dipE[k], dipE[0], 0.01);
    PERTO(mola[k], mola[0], 1e-4); PERTO(molaS[k], molaS[0], 0.05); PERTO(pulso[k], pulso[0], 1e-3);
  }
  // K=25: 95% em ~120 ms (comentario de layout.h)
  float f = 0; for (int i = 0; i < 12; i++) f = anim_mola(f, 1, 0.01f, NV_MOTION_FOCUS_K);
  CHECK(f > 0.94f && f < 0.96f);
  // clamp padrao de dt
  PERTO(f07_dt(-1.0f), 0.0, 0); PERTO(f07_dt(0.5f), F07_DT_MAX, 0); PERTO(f07_dt(0.07f), 0.07, 1e-6);
}

// ------------------------------------------------------ T-01 e T1 reversao
static void t_t01(void) {
  F07Morph m = {0};
  f07_morph_abrir(&m, 0);
  for (int i = 0; i < 12; i++) f07_morph_passo(&m, 0.01f);       // 120 ms
  float p0 = m.p;
  CHECK(p0 > 0.6f && p0 < 0.9f);
  CHECK(f07_morph_guarda_dpad(&m) == 0 || m.s <= 120.0f + 1e-3f);
  // Back no meio: p = p0*(1-B(s/T)), T = max(120, 500*p0), sem salto
  f07_morph_fechar(&m, 0);
  PERTO(m.T, 500.0 * p0, 1e-3);
  f07_morph_passo(&m, 0.001f);
  CHECK(fabsf(m.p - p0) < 0.02f);                               // continuo
  for (int i = 0; i < 20; i++) f07_morph_passo(&m, 0.005f);
  float pMeio = m.p;
  CHECK(pMeio < p0);
  // OK durante a volta inverte do p atual (sem salto)
  f07_morph_abrir(&m, 0);
  PERTO(f07_curva_B(m.s / F07_T01_MS), pMeio, 0.01);
  f07_morph_passo(&m, 0.001f);
  CHECK(fabsf(m.p - pMeio) < 0.02f);
  for (int i = 0; i < 100; i++) f07_morph_passo(&m, 0.01f);
  PERTO(m.p, 1.0, 1e-6);
  CHECK(!f07_morph_ativo(&m));
  // volta completa de p=1: 1 - B(s/500)
  f07_morph_fechar(&m, 0);
  PERTO(m.T, 500.0, 1e-3);
  for (int i = 0; i < 16; i++) f07_morph_passo(&m, 0.01f);      // 160 ms
  PERTO(m.p, 1.0 - 0.847, 0.01);
  for (int i = 0; i < 40; i++) f07_morph_passo(&m, 0.01f);
  PERTO(m.p, 0.0, 1e-6);
  // crossfade de conteudo 120-280 ms mapeado no progresso
  F07Morph c = {0}; f07_morph_abrir(&c, 0);
  float u120 = -1, u280 = -1;
  for (int ms = 1; ms <= 500; ms++) {
    f07_morph_passo(&c, 0.001f);
    if (ms == 100) CHECK(f07_morph_conteudo(&c) == 0.0f);
    if (ms == 120) u120 = f07_morph_conteudo(&c);
    if (ms == 200) CHECK(f07_morph_conteudo(&c) > 0.3f && f07_morph_conteudo(&c) < 0.7f);
    if (ms == 280) u280 = f07_morph_conteudo(&c);
  }
  PERTO(u120, 0.0, 0.02); PERTO(u280, 1.0, 0.02);
  PERTO(f07_morph_hub_alfa(&c), 0.0, 1e-6);
  // reduzido = fade de 120 ms, sem geometria
  F07Morph r = {0}; f07_morph_abrir(&r, 1);
  for (int i = 0; i < 6; i++) f07_morph_passo(&r, 0.01f);
  PERTO(r.p, 0.5, 0.02); PERTO(f07_morph_hub_dy(&r), 0.0, 0);
  for (int i = 0; i < 6; i++) f07_morph_passo(&r, 0.01f);
  PERTO(r.p, 1.0, 1e-5); CHECK(!f07_morph_ativo(&r));
  // retangulo porta -> pagina
  float porta[4] = {96, 800, 414, 216}, pag[4] = {48, 48, 1824, 984}, o[4];
  f07_rect_lerp(porta, pag, 1.0f, o);
  PERTO(o[2], 1824, 1e-3); PERTO(o[1], 48, 1e-3);
}

static void t_folha(void) {
  F07Folha f = {0};
  f07_folha_ir(&f, 1, 0);
  for (int i = 0; i < 10; i++) f07_folha_passo(&f, 0.01f);      // 100 ms de 320
  float v0 = f.v;
  CHECK(v0 > 0.4f && v0 < 1.0f);
  f07_folha_ir(&f, 0, 0);                                        // Back no meio: sem salto
  PERTO(f.v, v0, 1e-6);
  f07_folha_passo(&f, 0.001f);
  CHECK(fabsf(f.v - v0) < 0.05f);
  float t = 1.0f;
  for (int i = 0; i < 400 && f.dir; i++) { f07_folha_passo(&f, 0.001f); t = (float)i; }
  PERTO(f.v, 0.0, 1e-6);
  CHECK(t < 180.0f);                                             // fecha em <= 180 ms
  // aberta por inteiro: fecha em 180 ms
  F07Folha g = {0}; g.v = 1.0f; f07_folha_ir(&g, 0, 0);
  int n = 0; while (g.dir && n < 1000) { f07_folha_passo(&g, 0.001f); n++; }
  CHECK(n >= 178 && n <= 182);
  // reduzido: 120 ms
  F07Folha h = {0}; f07_folha_ir(&h, 1, 1);
  n = 0; while (h.dir && n < 1000) { f07_folha_passo(&h, 0.001f); n++; }
  CHECK(n >= 118 && n <= 122);
  PERTO(f07_folha_escala(0.0f), 0.96, 1e-6);
}

static void t_dip_t9(void) {
  CHECK(!f07_t9_esqueleto(199, 1, 0));
  CHECK(f07_t9_esqueleto(200, 1, 0));
  CHECK(!f07_t9_esqueleto(500, 0, 0));                            // so na 1a carga
  CHECK(!f07_t9_esqueleto(500, 1, 1));                            // resposta vence
  float mn = 9, mx = 0;
  for (int i = 0; i <= 1600; i++) { float p = f07_t9_pulso((float)i, 0); if (p < mn) mn = p; if (p > mx) mx = p; }
  PERTO(mn, 0.55, 0.002); PERTO(mx, 1.0, 0.002);
  PERTO(f07_t9_pulso(0.0f, 0), 0.55, 1e-3);
  PERTO(f07_t9_pulso(800.0f, 0), 1.0, 1e-3);
  PERTO(f07_t9_pulso(300.0f, 1), 1.0, 0);                         // reduzido: sem pulso
  // dip 0-80 / 80-240 (T9)
  F07Dip d; f07_dip_iniciar(&d, 80.0f, 240.0f, 0);
  int marco = 0, quadro = 0;
  for (int i = 0; i < 300; i++) { quadro++; if (f07_dip_passo(&d, 0.001f)) marco = quadro; }
  CHECK(marco >= 79 && marco <= 81);
  PERTO(f07_dip_alfa_sai(&d), 0.0, 1e-6); PERTO(f07_dip_alfa_ent(&d), 1.0, 1e-6);
  // reduzido: 0-60 / M=60 / 60-120
  F07Dip r; f07_dip_iniciar(&r, 80.0f, 240.0f, 1);
  marco = 0; quadro = 0;
  for (int i = 0; i < 200; i++) { quadro++; if (f07_dip_passo(&r, 0.001f)) marco = quadro; }
  CHECK(marco >= 59 && marco <= 61);
  // T6: tremor 400 ms, amplitude 18
  float amp = 0; for (int i = 0; i < 400; i++) { float x = fabsf(f07_shake_x(i / 1000.0f)); if (x > amp) amp = x; }
  CHECK(amp > 12.0f && amp <= 18.0f + 1e-3f);
  PERTO(f07_shake_x(0.4f), 0.0, 1e-3); PERTO(f07_shake_x(0.5f), 0.0, 0);
  PERTO(f07_t11_dx(320.0f, 0), 138.0, 1e-3); PERTO(f07_t11_dx(100.0f, 1), 0.0, 0);
  // T2: placa 320 expo; crossfade 60-220; reduzido 120 sem deslocamento
  F07Seg s = {0}; f07_seg_ir(&s, 1.0f, 0);
  for (int i = 0; i < 100; i++) f07_seg_passo(&s, 0.001f);
  PERTO(f07_seg_u(&s), 40.0 / 160.0, 0.02);
  for (int i = 0; i < 300; i++) f07_seg_passo(&s, 0.001f);
  PERTO(s.atual, 1.0, 1e-6); PERTO(f07_seg_u(&s), 1.0, 1e-6);
  F07Seg sr = {0}; f07_seg_ir(&sr, 1.0f, 1);
  f07_seg_passo(&sr, 0.06f);
  PERTO(f07_seg_dx_sai(&sr, -1.0f), 0.0, 0);
  CHECK(f07_t10_destino(0, 5, 6) == 5 && f07_t10_destino(4, 5, 6) == 5 && f07_t10_destino(1, -3, 6) == 0);
}

// ---------------------------------------------------------------- Celebracao
static CelItem item(const char *chave, int nivel, int faixa) {
  CelItem it; memset(&it, 0, sizeof it);
  snprintf(it.chave, sizeof it.chave, "%s", chave);
  it.nivel = nivel; it.faixa = faixa; it.n = 1; it.nE = 1;
  snprintf(it.e[0].chave, sizeof it.e[0].chave, "%s", chave);
  it.e[0].nivel = nivel == CEL_COMUM ? 1 : nivel == CEL_ALTO ? 4 : 5;
  snprintf(it.titulo, sizeof it.titulo, "T-%s", chave);
  return it;
}
static void roda(CelEstado *s, float ms, float dt) {
  for (float t = 0; t < ms - 1e-3f; t += dt * 1000.0f) cel_estado_passo(s, dt, 0, 0, 7u);
}

static void t_celeb_regras(void) {
  CHECK(cel_nivel_ui(1, 0) == CEL_COMUM && cel_nivel_ui(3, 0) == CEL_COMUM);
  CHECK(cel_nivel_ui(4, 0) == CEL_ALTO);
  CHECK(cel_nivel_ui(5, 0) == CEL_PLATINA && cel_nivel_ui(2, 1) == CEL_PLATINA);
  CHECK(cel_faixa(260, 0) == CEL_FX_COMUM && cel_faixa(250, 0) == CEL_FX_RARA);
  CHECK(cel_faixa(50, 0) == CEL_FX_RARA && cel_faixa(49, 0) == CEL_FX_LENDARIA);
  CHECK(cel_faixa(-1, CQ_FAM_PREMIO) == CEL_FX_RARA && cel_faixa(-1, CQ_FAM_TRILHA) == CEL_FX_COMUM);
  const float esp[3][3] = { {4000, 5000, 6000}, {5000, 6000, 7000}, {7000, 8000, 9000} };
  for (int n = 0; n < 3; n++) for (int f = 0; f < 3; f++) PERTO(cel_prazo_ms(n, f), esp[n][f], 0);
  CHECK(cel_part_total(CEL_ALTO, CEL_FX_RARA, 0) == 24 && cel_part_total(CEL_ALTO, CEL_FX_LENDARIA, 0) == 48);
  CHECK(cel_part_total(CEL_ALTO, CEL_FX_COMUM, 0) == 0);
  CHECK(cel_part_total(CEL_PLATINA, CEL_FX_COMUM, 0) == 64 && cel_part_total(CEL_PLATINA, CEL_FX_COMUM, 1) == 32);
  CHECK(cel_part_total(CEL_PLATINA, CEL_FX_RARA, 0) == 96 && cel_part_total(CEL_PLATINA, CEL_FX_RARA, 1) == 48);
  CHECK(cel_part_total(CEL_PLATINA, CEL_FX_LENDARIA, 0) == 128 && cel_part_total(CEL_PLATINA, CEL_FX_LENDARIA, 1) == 64);
  CHECK(cel_part_total(CEL_ALTO, CEL_FX_LENDARIA, 1) == 24);
  // duracao real de cada combinacao (nasce, vive o prazo, termina no quadro do prazo)
  for (int n = 0; n < 3; n++) for (int f = 0; f < 3; f++) {
    CelEstado *s = calloc(1, sizeof *s);
    CelItem it = item("k", n, f);
    cel_armar(s, &it, 0, 0, 1u);
    cel_estado_passo(s, 0.0f, 0, 0, 1u);
    int q = 0; while (s->at.ativa && q < 20000) { cel_estado_passo(s, 0.001f, 0, 0, 1u); q++; }
    CHECK(q >= (int)esp[n][f] - 2 && q <= (int)esp[n][f] + 2);
    free(s);
  }
}

static void t_celeb_fila(void) {
  CelEstado *s = calloc(1, sizeof *s);
  // Prioridade Platina > Alto > Comum, FIFO por nivel
  CelItem a = item("c1", CEL_COMUM, 0), b = item("a1", CEL_ALTO, 0), p = item("p1", CEL_PLATINA, 0),
          c2 = item("c2", CEL_COMUM, 0), a2 = item("a2", CEL_ALTO, 0);
  cel_armar(s, &a, 0, 0, 1u); cel_armar(s, &c2, 0, 0, 1u); cel_armar(s, &b, 0, 0, 1u);
  cel_armar(s, &a2, 0, 0, 1u); cel_armar(s, &p, 0, 0, 1u);
  CHECK(s->n == 5);
  const char *ordem[5] = { "p1", "a1", "a2", "c1", "c2" };
  for (int i = 0; i < 5; i++) {
    int k = cel_fila_proximo(s);
    CHECK(k >= 0 && !strcmp(s->q[k].chave, ordem[i]));
    cel_fila_remover(s, k);
  }
  // fila de 6 vagas: a 7a funde as 2 mais antigas do nivel mais baixo com >=2
  memset(s, 0, sizeof *s);
  const char *const comuns[] = { "c0", "c1", "c2", "c3" };
  for (size_t i = 0; i < sizeof comuns / sizeof comuns[0]; i++) {
    CelItem c = item(comuns[i], CEL_COMUM, 0);
    cel_armar(s, &c, 0, 0, 1u);
  }
  CelItem al = item("alto", CEL_ALTO, CEL_FX_RARA); cel_armar(s, &al, 0, 0, 1u);
  CelItem pl = item("plat", CEL_PLATINA, 0); cel_armar(s, &pl, 0, 0, 1u);
  CHECK(s->n == 6);
  CelItem extra = item("c9", CEL_COMUM, CEL_FX_LENDARIA); cel_armar(s, &extra, 0, 0, 1u);
  CHECK(s->n == 6);                                              // nunca passa de 6
  CHECK(s->q[0].n == 2);                                         // c0+c1 agregadas
  CHECK(!strcmp(s->q[0].titulo, "2 conquistas novas"));
  CHECK(s->q[0].nivel == CEL_COMUM);
  // agregacao carrega o maior nivel e a faixa mais rara
  CelItem x = item("x", CEL_COMUM, CEL_FX_COMUM), y = item("y", CEL_ALTO, CEL_FX_LENDARIA);
  cel_item_fundir(&x, &y);
  CHECK(x.nivel == CEL_ALTO && x.faixa == CEL_FX_LENDARIA && x.n == 2);
  // mesmo credito na fila: vale o maior nivel, sem duplicar
  memset(s, 0, sizeof *s);
  CelItem u1 = item("k", CEL_ALTO, 0), u2 = item("k", CEL_PLATINA, 0);
  cel_armar(s, &u1, 0, 0, 1u);
  CHECK(cel_armar(s, &u2, 0, 0, 1u) == 2);
  CHECK(s->n == 1 && s->q[0].nivel == CEL_PLATINA);
  // Uma mudanca de 1 para 2 continua Comum. O aviso aguardando sua vez
  // deve carregar o novo nivel e a nova copia, sem outra vaga.
  memset(s, 0, sizeof *s);
  CelItem primeiro = item("e0", CEL_COMUM, CEL_FX_RARA);
  CelItem segundo = primeiro;
  segundo.e[0].nivel = 2;
  strcpy(segundo.titulo, "Novo nivel");
  cel_armar(s, &primeiro, 0, 0, 1u);
  CHECK(cel_armar(s, &segundo, 0, 0, 1u) == 2);
  CHECK(s->n == 1 && s->q[0].n == 1 && cel_nivel_agendado(&s->q[0], "e0") == 2);
  CHECK(!strcmp(s->q[0].titulo, segundo.titulo));
  cel_armar(s, &primeiro, 0, 0, 1u);
  CHECK(cel_nivel_agendado(&s->q[0], "e0") == 2);

  // O representante nem sempre e o primeiro cristal. Promover a chave
  // do representante e a de um membro oculto conserva todos os demais.
  for (int i = 1; i < 6; i++) {
    char chave[16];
    snprintf(chave, sizeof chave, "e%d", i);
    CelItem novo = item(chave, CEL_COMUM, CEL_FX_RARA);
    cel_item_fundir(&s->q[0], &novo);
  }
  CHECK(!strcmp(s->q[0].chave, "e5") && s->q[0].n == 6);
  CelItem promovido = item("e5", CEL_ALTO, CEL_FX_COMUM);
  CHECK(cel_armar(s, &promovido, 0, 0, 1u) == 2);
  CHECK(s->n == 1 && s->q[0].n == 6 && s->q[0].nivel == CEL_ALTO && s->q[0].faixa == CEL_FX_RARA);
  CHECK(cel_nivel_agendado(&s->q[0], "e5") == 4);
  CelItem oculto = item("e3", CEL_COMUM, CEL_FX_RARA);
  oculto.e[0].nivel = 3;
  CHECK(cel_armar(s, &oculto, 0, 0, 1u) == 2);
  CHECK(s->n == 1 && s->q[0].nDemais == 3 && cel_nivel_agendado(&s->q[0], "e3") == 3);
  cel_estado_passo(s, 0, 0, 0, 1u);
  CelItem final = item("e5", CEL_PLATINA, CEL_FX_RARA);
  CHECK(cel_armar(s, &final, 0, 0, 1u) == 1 && !s->n);
  CHECK(s->at.it.n == 6 && s->at.it.nE == 3 && s->at.it.nDemais == 3);
  CHECK(cel_nivel_agendado(&s->at.it, "e5") == 5 && cel_nivel_agendado(&s->at.it, "e3") == 3);
  CHECK(cel_nivel_agendado(&s->at.it, "e0") == 2 && cel_nivel_agendado(&s->at.it, "e4") == 1);
  CHECK(cel_nivel_agendado(&s->at.it, "e1") == 1 && cel_nivel_agendado(&s->at.it, "e2") == 1);

  // Uma unica atualizacao pode reunir evolucoes que estavam em vagas
  // distintas. Mantem a posicao FIFO da primeira e cada chave uma vez.
  memset(s, 0, sizeof *s);
  cel_armar(s, &a, 0, 0, 1u);
  cel_armar(s, &b, 0, 0, 1u);
  cel_armar(s, &c2, 0, 0, 1u);
  CelItem lote = item("nova", CEL_COMUM, 0);
  a.e[0].nivel = c2.e[0].nivel = 3;
  cel_item_fundir(&lote, &a);
  cel_item_fundir(&lote, &c2);
  CHECK(cel_armar(s, &lote, 0, 0, 1u) == 2);
  CHECK(s->n == 2 && s->q[0].n == 3 && !strcmp(s->q[1].chave, "a1"));
  CHECK(cel_nivel_agendado(&s->q[0], "c1") == 3 && cel_nivel_agendado(&s->q[0], "c2") == 3);
  CHECK(cel_nivel_agendado(&s->q[0], "nova") == 1);

  free(s);
}

static void t_celeb_retarget_preempt(void) {
  CelEstado *s = calloc(1, sizeof *s);
  CelItem al = item("k", CEL_ALTO, CEL_FX_RARA), pl = item("k", CEL_PLATINA, CEL_FX_RARA);
  cel_armar(s, &al, 0, 0, 3u);
  roda(s, 700, 1.0f / 60.0f);
  CHECK(s->at.ativa && s->at.nivel == CEL_ALTO);
  float dim0 = s->at.cam.dim, esc0 = s->at.cam.seloEsc, ms0 = s->at.ms;
  CHECK(cel_armar(s, &pl, 0, 0, 3u) == 1);                       // retarget, sem reiniciar
  CHECK(s->at.ativa && s->at.nivel == CEL_PLATINA && s->n == 0);
  cel_estado_passo(s, 0.001f, 0, 0, 3u);
  CHECK(fabsf(s->at.cam.dim - dim0) < 0.03f);                    // sem salto de camada
  CHECK(fabsf(s->at.cam.seloEsc - esc0) < 0.05f);
  CHECK(s->at.ms < ms0);                                          // relogio da Platina recomecou
  roda(s, 450, 1.0f / 60.0f);
  PERTO(s->at.cam.dim, 0.70, 0.02);                              // alvo Platina
  CHECK(s->at.retarget == 1 && s->at.ativa);
  // Platina durante Comum de OUTRO credito: a atual sai em 180 ms, Platina entra no quadro seguinte
  memset(s, 0, sizeof *s);
  CelItem c = item("comum", CEL_COMUM, 0), p2 = item("outra", CEL_PLATINA, 0);
  cel_armar(s, &c, 0, 0, 3u);
  roda(s, 500, 1.0f / 60.0f);
  cel_armar(s, &p2, 0, 0, 3u);
  CHECK(s->at.saindo && fabsf(s->at.saiDur - 180.0f) < 1e-3f && s->n == 1);
  int quadros = 0, ativaFim = 0;
  while (quadros < 100) {
    int viva = cel_estado_passo(s, 1.0f / 60.0f, 0, 0, 3u);
    quadros++;
    if (!viva) { ativaFim = quadros; break; }
  }
  CHECK(ativaFim > 0 && ativaFim <= 14);                         // ~180 ms
  CHECK(!s->at.ativa && s->n == 1);
  cel_estado_passo(s, 1.0f / 60.0f, 0, 0, 3u);                   // quadro seguinte
  CHECK(s->at.ativa && s->at.nivel == CEL_PLATINA && s->n == 0);
  free(s);
}

static void t_celeb_input(void) {
  CelAtiva *c = calloc(1, sizeof *c);
  CelItem it = item("c", CEL_COMUM, 0);
  cel_iniciar(c, &it, 0, 0, 1u);
  for (int i = 0; i < 30; i++) cel_passo(c, 1.0f / 60.0f);
  CHECK(cel_tecla(c) == 0 && c->saindo);                        // Comum: nao captura, sai do valor visual
  float x0 = c->x;
  cel_passo(c, 0.001f);
  CHECK(fabsf(c->x - x0) < 0.05f);
  it.nivel = CEL_ALTO; cel_iniciar(c, &it, 0, 0, 1u);
  for (int i = 0; i < 30; i++) cel_passo(c, 1.0f / 60.0f);
  CHECK(cel_tecla(c) == 0 && c->saindo && fabsf(c->saiDur - 300.0f) < 1e-3f);
  // Platina: 1a captura e salta ao assentamento; 2a vai ao player
  it.nivel = CEL_PLATINA; cel_iniciar(c, &it, 0, 0, 1u);
  for (int i = 0; i < 18; i++) cel_passo(c, 1.0f / 60.0f);       // 300 ms
  PERTO(c->ms, 300.0, 1.0);
  float dim = c->cam.dim;
  PERTO(dim, 0.70 * 300.0 / 400.0, 0.01);                        // 52,5%
  CHECK(cel_tecla(c) == 1 && c->skip && !c->saindo);
  cel_passo(c, 0.001f);
  CHECK(fabsf(c->cam.dim - dim) < 0.02f);                        // parte do valor atual (sem salto)
  float ult = c->cam.dim;
  for (int i = 0; i < 24; i++) { cel_passo(c, 1.0f / 60.0f); CHECK(c->cam.dim >= ult - 1e-4f); ult = c->cam.dim; }
  PERTO(c->cam.dim, 0.70, 0.01);                                 // assentou em 400 ms
  CHECK(c->saindo);                                               // depois sai
  CHECK(cel_tecla(c) == 0);                                       // tecla ja nao captura
  // 2a tecla sem a 1a terminar de assentar: saida parte do valor corrente
  cel_iniciar(c, &it, 0, 0, 1u);
  for (int i = 0; i < 60; i++) cel_passo(c, 1.0f / 60.0f);
  CHECK(cel_tecla(c) == 1);
  for (int i = 0; i < 6; i++) cel_passo(c, 1.0f / 60.0f);
  CHECK(cel_tecla(c) == 0 && c->saindo);
  float xs = c->x; cel_passo(c, 0.001f);
  CHECK(fabsf(c->x - xs) < 0.05f && xs > 0.9f);
  // Platina ja na saida natural: nao captura
  cel_iniciar(c, &it, 0, 0, 1u);
  while (c->ms < c->prazo - 200.0f) cel_passo(c, 1.0f / 60.0f);
  CHECK(cel_tecla(c) == 0);
  free(c);
}

static void t_celeb_particulas_clarao_duck(void) {
  CelAtiva *c = calloc(1, sizeof *c);
  CelItem it = item("p", CEL_PLATINA, CEL_FX_LENDARIA);
  for (int minimos = 0; minimos < 2; minimos++) {
    cel_iniciar(c, &it, 0, minimos, 11u);
    int max = 0, subidas = 0, dentro = 0; float ant = 0, pico = 0, msClarao = 0;
    float maxY = 0;
    while (cel_passo(c, 1.0f / 60.0f)) {
      if (c->nPart > max) max = c->nPart;
      for (int i = 0; i < c->nPart; i++) if (c->p[i].y > maxY) maxY = c->p[i].y;
      if (c->cam.clarao > 0.0f && ant <= 0.0f) subidas++;
      if (c->cam.clarao > 0.0f) { dentro++; msClarao += 1000.0f / 60.0f; }
      if (c->cam.clarao > pico) pico = c->cam.clarao;
      ant = c->cam.clarao;
    }
    CHECK(max == (minimos ? 64 : 128));
    CHECK(maxY <= CEL_LIM_Y + 1e-3f);                            // morrem ao cruzar y 1000
    CHECK(subidas == 1);                                         // clarao unico
    PERTO(pico, 0.35, 0.02);
    CHECK(msClarao > 230.0f && msClarao < 330.0f);               // ~280 ms
    (void)dentro;
  }
  // A-05: o pico continua completo em 1700 ms. Nao ha faiscas no
  // assentamento, inclusive com cadencias diferentes e no retarget.
  it.faixa = CEL_FX_RARA;
  const int passos[] = {1, 16, 33, 49};
  for (int rt = 0; rt < 2; rt++) {
    for (int n = 0; n < 4; n++) {
      cel_iniciar(c, &it, 0, 0, 5001u);
      c->retarget = rt;
      int agora = rt * 300;
      while (agora < 2600) {
        int proximo = agora + passos[n];
        if (agora < 1700 && proximo > 1700) proximo = 1700;
        if (proximo > 2600) proximo = 2600;
        cel_passo(c, (proximo - agora) * .001f);
        agora = proximo;
        if (agora == 1700) {
          CHECK(c->nPart == 96);
          for (int j = 0; j < c->nPart; j++) {
            CHECK(c->p[j].vida >= 1.2f && c->p[j].vida <= 1.5f);
            CHECK(c->p[j].y >= 0 && c->p[j].y + c->p[j].lado * .5f <= CEL_LIM_Y);
          }
        }
      }
      CHECK(!c->nPart && c->spawnados == 96);
    }
  }
  // particulas do Alto: Rara 24 / Lendaria 48, nunca abaixo de y 1000
  it.nivel = CEL_ALTO; it.faixa = CEL_FX_RARA;
  cel_iniciar(c, &it, 0, 0, 5u);
  int maxA = 0; while (cel_passo(c, 1.0f / 60.0f)) if (c->nPart > maxA) maxA = c->nPart;
  CHECK(maxA == 24);
  // reduzido A-12: sem peca/particula/escala/clarao, fade 120 ms
  it.nivel = CEL_PLATINA;
  cel_iniciar(c, &it, 1, 0, 5u);
  int algumaPart = 0, algumaEsc = 0, algumPecas = 0, algumClarao = 0, q = 0;
  while (cel_passo(c, 1.0f / 60.0f)) {
    q++;
    if (c->nPart) algumaPart = 1;
    if (c->cam.seloEsc != 1.0f) algumaEsc = 1;
    if (c->cam.pecas >= 0.0f) algumPecas = 1;
    if (c->cam.clarao > 0.0f) algumClarao = 1;
    if (q == 4) PERTO(c->cam.pres, 4.0 * (1000.0 / 60.0) / 120.0, 0.05);   // 66,7 ms de 120
  }
  CHECK(!algumaPart && !algumaEsc && !algumPecas && !algumClarao);
  CHECK(q > 400);                                                // prazos iguais (9 s)
  // duck: so Platina, -12 dB entre 1000 e 1900 ms; Back < 880 ms sem duck
  // O marco de 880 ms fica entre dois quadros a 60 Hz.
  PERTO(cel_duck_natural(879), 0, 1e-6);
  PERTO(cel_duck_natural(880), 0, 1e-6);
  PERTO(cel_duck_natural(881), -.1, 1e-5);
  PERTO(cel_duck_natural(1000), -12, 1e-6);
  PERTO(cel_duck_natural(1900), -12, 1e-6);
  PERTO(cel_duck_natural(1901), -11.98, 1e-5);
  PERTO(cel_duck_natural(2499), -.02, 1e-5);
  PERTO(cel_duck_natural(2500), 0, 1e-6);
  it.faixa = CEL_FX_COMUM;
  cel_iniciar(c, &it, 0, 0, 5u);
  while (c->ms < 1500.0f) cel_passo(c, 1.0f / 100.0f);
  PERTO(c->duck, -12.0, 1e-3);
  cel_sair(c);                                                    // interrompe durante o som: solta em 300 ms
  for (int i = 0; i < 40; i++) cel_passo(c, 1.0f / 100.0f);
  PERTO(c->duck, 0.0, 1e-3);
  cel_iniciar(c, &it, 0, 0, 5u);
  while (c->ms < 600.0f) cel_passo(c, 1.0f / 100.0f);
  cel_tecla(c);
  float minD = 0; for (int i = 0; i < 200 && c->ativa; i++) { cel_passo(c, 1.0f / 100.0f); if (c->duck < minD) minD = c->duck; }
  PERTO(minD, 0.0, 1e-6);
  it.nivel = CEL_ALTO; cel_iniciar(c, &it, 0, 0, 5u);
  float minA = 0; while (cel_passo(c, 1.0f / 60.0f)) if (c->duck < minA) minA = c->duck;
  PERTO(minA, 0.0, 0);
  free(c);
}

static void t_celeb_dt(void) {
  CelAtiva *a = calloc(1, sizeof *a), *b = calloc(1, sizeof *b);
  CelItem it = item("p", CEL_PLATINA, 0);
  cel_iniciar(a, &it, 0, 0, 1u); cel_iniciar(b, &it, 0, 0, 1u);
  for (int i = 0; i < 60; i++) cel_passo(a, 1.0f / 60.0f);
  for (int i = 0; i < 1000; i++) cel_passo(b, 1.0f / 1000.0f);
  PERTO(a->cam.dim, b->cam.dim, 0.005); PERTO(a->cam.seloEsc, b->cam.seloEsc, 0.005);
  PERTO(a->cam.pecas, b->cam.pecas, 0.005); PERTO(a->x, b->x, 1e-4);
  free(a); free(b);
}

// ------------------------------------------------ consolidacao: fila 1, T11, T2 placa
static void t_consolidacao(void) {
  // Fila de 1 do T-01: so entra antes de M (120 ms), o ultimo vence, sai uma vez a partir de M.
  F07Fila f = {0};
  int chave = 0;
  f07_fila_push(&f, 130.0f, 7);                                  // depois de M: nao enfileira
  CHECK(!f.ok);
  f07_fila_push(&f, 10.0f, 1);
  f07_fila_push(&f, 100.0f, 2);                                  // o ultimo vence
  CHECK(f.ok && f.chave == 2);
  CHECK(!f07_fila_tomar(&f, 119.0f, &chave));                    // antes de M nao dispara
  CHECK(f07_fila_tomar(&f, 120.0f, &chave) && chave == 2);       // ao cruzar o marco
  CHECK(!f07_fila_tomar(&f, 130.0f, &chave));                    // so uma vez
  // OK < 300 ms descartado e D-pad guardado 0-120 ms (relogio do morph)
  F07Morph m = {0}; f07_morph_abrir(&m, 0);
  for (int i = 0; i < 100; i++) f07_morph_passo(&m, 0.001f);
  CHECK(f07_morph_guarda_dpad(&m) && f07_morph_descarta_ok(&m));
  for (int i = 0; i < 40; i++) f07_morph_passo(&m, 0.001f);       // 140 ms
  CHECK(!f07_morph_guarda_dpad(&m) && f07_morph_descarta_ok(&m));
  for (int i = 0; i < 200; i++) f07_morph_passo(&m, 0.001f);      // 340 ms
  CHECK(!f07_morph_descarta_ok(&m));
  // T11: a fileira desliza 138 px em 320 ms expo; reduzido nao desliza (so fade 120 ms)
  PERTO(f07_t11_dx(0.0f, 0), 0.0, 1e-6);
  PERTO(f07_t11_dx(320.0f, 0), 138.0, 1e-3);
  PERTO(f07_t11_dx(500.0f, 0), 138.0, 1e-3);
  CHECK(f07_t11_dx(60.0f, 0) > 138.0f * 0.5f);                    // expo sai rapido
  float ant = -1.0f;
  for (int ms = 0; ms <= 320; ms += 16) { float dx = f07_t11_dx((float)ms, 0); CHECK(dx >= ant - 1e-4f); ant = dx; }
  for (int ms = 0; ms <= 120; ms += 20) PERTO(f07_t11_dx((float)ms, 1), 0.0, 0);
  // T2 placa: 320 ms expo, invariante de dt, reduzido sem curva de deslocamento
  F07Seg a = {0}, b = {0};
  f07_seg_ir(&a, 1.0f, 0); f07_seg_ir(&b, 1.0f, 0);
  for (int i = 0; i < 160; i++) f07_seg_passo(&a, 1.0f / 1000.0f);      // 160 ms a 1000 fps
  for (int i = 0; i < 10; i++) f07_seg_passo(&b, 1.0f / 62.5f);          // 160 ms a 62,5 fps
  PERTO(a.atual, b.atual, 0.01);
  PERTO(a.atual, f07_curva_expo(0.5f), 0.01);
  CHECK(a.atual > 0.8f);                                          // a expo ja cumpriu o grosso
  for (int i = 0; i < 200; i++) f07_seg_passo(&a, 1.0f / 1000.0f);
  PERTO(a.atual, 1.0, 1e-6);
  f07_seg_ir(&a, 0.0f, 0);                                        // retarget parte do valor atual
  PERTO(a.de, 1.0, 1e-6);
  f07_seg_passo(&a, 0.016f);
  CHECK(a.atual < 1.0f && a.atual > 0.5f);
}

// Um quadro do segmentado de dois chips: a placa de cada um, no lugar (105 e 201).
static void segQuadro(int escolha, float sel, float ed) {
  static const char *const rotulos[] = { "Um", "Dois" };
  anim_quadro_id++;
  placas = 0; placaA[0] = placaA[1] = 0.0f; placaFora = 0;
  plrui_seg_ex(rotulos, NULL, 2, escolha, sel, ed, 100, 220, 1, 1);
}
static void t_placa_segmentado(void) {
  anim_dt_quadro = 0.016f;
  segQuadro(0, 0, 0);                       // nasce assentado
  PERTO(placaA[0], 0.14f, 1e-6); PERTO(placaA[1], 0.0f, 1e-6);
  // Trocar de aba: uma placa apaga e a outra acende, e nada viaja entre elas.
  segQuadro(1, 1, 0);
  CHECK(placas == 2 && !placaFora);
  CHECK(placaA[1] > 0.02f && placaA[0] > 0.02f && placaA[0] < 0.14f);
  float antes = placaA[1];
  segQuadro(0, 0, 0);                       // inverter parte da pose atual
  CHECK(placaA[1] < antes && placaA[1] > 0.0f && !placaFora);
  segQuadro(1, 1, 0);
  for (int i = 0; i < 40; i++) { segQuadro(1, 1, 0); CHECK(!placaFora); }
  PERTO(placaA[1], 0.14f, 1e-6); PERTO(placaA[0], 0.0f, 1e-6);
  // O indice animado da tela (0,3 a caminho de 0) so diz o rumo: o chip de destino acende ja.
  segQuadro(-1, 0.7f, 0);
  CHECK(!placaFora && placaA[0] > 0.02f);
}

static void t_t11_alfa(void) {
  PERTO(f07_t11_alfa(304.0f, 0, 1), 0.0f, 1e-6);
  CHECK(f07_t11_alfa(304.0f, 0, 0) > 0.003f);
  PERTO(f07_t11_alfa(0.0f, 0, 0), 1.0f, 1e-6);
}

int main(void) {
  t_placa_segmentado(); t_t11_alfa();
  t_curvas(); t_premul(); t_dt_motion(); t_t01(); t_folha(); t_dip_t9();
  t_celeb_regras(); t_celeb_fila(); t_celeb_retarget_preempt(); t_celeb_input();
  t_celeb_particulas_clarao_duck(); t_celeb_dt(); t_consolidacao();
  if (falhas) { printf("f07_polido_anim: %d FALHAS\n", falhas); return 1; }
  printf("f07_polido_anim: OK\n");
  return 0;
}
