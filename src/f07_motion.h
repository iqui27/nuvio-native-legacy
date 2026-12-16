// Fluxo 07 · motor de movimento enxuto (header-only, sem SDL/GL/malloc).
//
// Tudo aqui e funcao pura sobre relogios em MILISSEGUNDOS acumulados (soma de
// dt reais): o valor visual depende so do tempo decorrido, nunca do numero de
// quadros — 60/120/1000 fps dao o mesmo resultado (tests/f07_polido_anim.c).
// Zero alocacao: so estruturas pequenas no chamador.
//
// Curvas (SPEC-FLUXO07 §6.1):
//   B      cubic-bezier(.2,.8,.2,1)    morph / entrada de conteudo
//   expo   cubic-bezier(.16,1,.3,1)    Ilha / folha / entrada
//   saida  cubic-bezier(.4,0,1,1)      ease-in de saida
//   rev    cubic-bezier(0,0,.6,1)      reversao antes do marco M
#ifndef NV_F07_MOTION_H
#define NV_F07_MOTION_H
#include <math.h>
#include <stdint.h>

#define F07_T01_MS        500.0f   // porta -> pagina
#define F07_T1_ABRE_MS    320.0f
#define F07_T1_FECHA_MS   180.0f
#define F07_REDUZIDO_MS   120.0f   // motion-fade-reduced-ms
#define F07_DT_MAX        0.1f     // mesmo teto do relogio do app (main.c)

// dt de animacao padrao: nunca negativo, nunca maior que o teto do app (um
// quadro perdido nao vira salto, mas tambem nao "engole" 50 ms em 10 fps).
static inline float f07_dt(float dt) {
  return dt < 0.0f ? 0.0f : (dt > F07_DT_MAX ? F07_DT_MAX : dt);
}
static inline float f07_c01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
// Janela [ini,fim] ms -> 0..1 linear.
static inline float f07_jan(float ms, float ini, float fim) {
  return fim > ini ? f07_c01((ms - ini) / (fim - ini)) : (ms >= fim ? 1.0f : 0.0f);
}

// ---------------------------------------------------------------- curvas
static inline float f07_bz(float a, float b, float s) {   // 1 coordenada
  float u = 1.0f - s;
  return 3.0f * u * u * s * a + 3.0f * u * s * s * b + s * s * s;
}
// y(x): bissecao em s (12 passos) + interpolacao linear no intervalo final.
static inline float f07_bezier(float x1, float y1, float x2, float y2, float x) {
  float lo = 0.0f, hi = 1.0f;
  if (x <= 0.0f) return 0.0f;
  if (x >= 1.0f) return 1.0f;
  for (int i = 0; i < 12; i++) {
    float m = 0.5f * (lo + hi);
    if (f07_bz(x1, x2, m) < x) lo = m; else hi = m;
  }
  float xl = f07_bz(x1, x2, lo), xh = f07_bz(x1, x2, hi);
  float s = xh > xl ? lo + (hi - lo) * (x - xl) / (xh - xl) : lo;
  return f07_bz(y1, y2, s);
}
// x(y): inversa (curva monotona em y), mesmas 12 iteracoes.
static inline float f07_bezier_inv(float x1, float y1, float x2, float y2, float y) {
  float lo = 0.0f, hi = 1.0f;
  if (y <= 0.0f) return 0.0f;
  if (y >= 1.0f) return 1.0f;
  for (int i = 0; i < 12; i++) {
    float m = 0.5f * (lo + hi);
    if (f07_bz(y1, y2, m) < y) lo = m; else hi = m;
  }
  float yl = f07_bz(y1, y2, lo), yh = f07_bz(y1, y2, hi);
  float s = yh > yl ? lo + (hi - lo) * (y - yl) / (yh - yl) : lo;
  return f07_bz(x1, x2, s);
}
static inline float f07_curva_B(float t)     { return f07_bezier(.2f, .8f, .2f, 1.0f, t); }
static inline float f07_curva_expo(float t)  { return f07_bezier(.16f, 1.0f, .3f, 1.0f, t); }
static inline float f07_curva_saida(float t) { return f07_bezier(.4f, 0.0f, 1.0f, 1.0f, t); }
static inline float f07_curva_rev(float t)   { return f07_bezier(0.0f, 0.0f, .6f, 1.0f, t); }
static inline float f07_curva_B_inv(float p)     { return f07_bezier_inv(.2f, .8f, .2f, 1.0f, p); }
static inline float f07_curva_expo_inv(float p)  { return f07_bezier_inv(.16f, 1.0f, .3f, 1.0f, p); }
static inline float f07_curva_saida_inv(float p) { return f07_bezier_inv(.4f, 0.0f, 1.0f, 1.0f, p); }

// ------------------------------------------------------- cor pre-multiplicada
// Passagem de material SEMPRE em alfa pre-multiplicado: lerp RGBA direto entre
// "branco 12%" e "quase preto 86%" passa por um cinza claro translucido (clarao).
typedef struct { float r, g, b, a; } F07Cor;   // alfa reto (o que gfx_cor recebe)

static inline F07Cor f07_cor_tok(uint32_t rgba) {
  F07Cor c = { (float)((rgba >> 24) & 255u) / 255.0f, (float)((rgba >> 16) & 255u) / 255.0f,
               (float)((rgba >> 8) & 255u) / 255.0f, (float)(rgba & 255u) / 255.0f };
  return c;
}
static inline F07Cor f07_cor_lerp_premul(F07Cor c0, F07Cor c1, float t) {
  float pr0 = c0.r * c0.a, pg0 = c0.g * c0.a, pb0 = c0.b * c0.a;
  float pr1 = c1.r * c1.a, pg1 = c1.g * c1.a, pb1 = c1.b * c1.a;
  float a = c0.a + (c1.a - c0.a) * t;
  F07Cor o = { 0, 0, 0, a };
  if (a > 1e-5f) {
    float inv = 1.0f / a;
    o.r = (pr0 + (pr1 - pr0) * t) * inv;
    o.g = (pg0 + (pg1 - pg0) * t) * inv;
    o.b = (pb0 + (pb1 - pb0) * t) * inv;
  }
  return o;
}
// Solido: lerp opaco comum.
static inline F07Cor f07_cor_lerp_opaca(F07Cor c0, F07Cor c1, float t) {
  F07Cor o = { c0.r + (c1.r - c0.r) * t, c0.g + (c1.g - c0.g) * t,
               c0.b + (c1.b - c0.b) * t, 1.0f };
  return o;
}

// -------------------------------------------- T1 folha / Ilha: abre 320 expo,
// fecha 180 saida, reversao RESOLVIDA SOBRE O VALOR VISUAL (sem salto).
// `v` = valor visual 0..1 (0 fechada, 1 aberta). `q` = fase na curva da direcao.
typedef struct { float v, q; int dir, red; } F07Folha;   // dir +1 abre, -1 fecha, 0 parada

static inline float f07_folha_valor_(int dir, int red, float q) {
  if (red) return dir > 0 ? q : 1.0f - q;
  return dir > 0 ? f07_curva_expo(q) : 1.0f - f07_curva_saida(q);
}
static inline void f07_folha_ir(F07Folha *f, int abrir, int reduzido) {
  int dir = abrir ? 1 : -1;
  if (f->dir == dir && f->red == (reduzido ? 1 : 0)) return;
  float v = f->v;
  f->red = reduzido ? 1 : 0;
  f->dir = dir;
  // fase na curva nova que produz o valor visual atual
  if (f->red) f->q = abrir ? v : 1.0f - v;
  else f->q = abrir ? f07_curva_expo_inv(v) : f07_curva_saida_inv(1.0f - v);
}
static inline float f07_folha_passo(F07Folha *f, float dt) {
  if (f->dir == 0) return f->v;
  float dur = f->red ? F07_REDUZIDO_MS : (f->dir > 0 ? F07_T1_ABRE_MS : F07_T1_FECHA_MS);
  f->q += f07_dt(dt) * 1000.0f / dur;
  if (f->q >= 1.0f) {
    f->v = f->dir > 0 ? 1.0f : 0.0f;
    f->q = 0.0f;
    f->dir = 0;
    return f->v;
  }
  f->v = f07_folha_valor_(f->dir, f->red, f->q);
  return f->v;
}
// Escala 0,96->1 e alfa ancorados no centro (T1).
static inline float f07_folha_escala(float v) { return 0.96f + 0.04f * v; }

// ------------------------------------------------ T-01 porta -> pagina (500 ms)
// Retangulo = lerp(porta, pagina, p); p = B(s/500) na ida, 1 - B(s/500) na volta,
// p0*(1 - B(s/T)) com T = max(120, 500*p0) num Back no meio. Reducao: fade 120 ms.
typedef struct { float p, s, p0, T; int dir, red; } F07Morph;  // dir +1 ida, -1 volta, 0 parado

static inline void f07_morph_abrir(F07Morph *m, int reduzido) {
  // OK durante a volta inverte DO p ATUAL: continua na curva de ida a partir
  // do s cujo B(s/500) vale p (sem salto de posicao).
  m->red = reduzido ? 1 : 0;
  m->dir = 1;
  m->s = m->red ? m->p * F07_REDUZIDO_MS : F07_T01_MS * f07_curva_B_inv(m->p);
}
static inline void f07_morph_fechar(F07Morph *m, int reduzido) {
  m->red = reduzido ? 1 : 0;
  m->dir = -1;
  m->p0 = m->p;
  m->s = 0.0f;
  m->T = m->red ? F07_REDUZIDO_MS : (F07_T01_MS * m->p0 > 120.0f ? F07_T01_MS * m->p0 : 120.0f);
}
static inline int f07_morph_ativo(const F07Morph *m) { return m->dir != 0; }
// Devolve 1 no quadro em que a ida/volta termina.
static inline int f07_morph_passo(F07Morph *m, float dt) {
  if (m->dir == 0) return 0;
  m->s += f07_dt(dt) * 1000.0f;
  if (m->dir > 0) {
    float T = m->red ? F07_REDUZIDO_MS : F07_T01_MS;
    if (m->s >= T) { m->p = 1.0f; m->dir = 0; return 1; }
    m->p = m->red ? m->s / T : f07_curva_B(m->s / T);
  } else {
    if (m->s >= m->T) { m->p = 0.0f; m->dir = 0; return 1; }
    float x = m->s / m->T;
    m->p = m->p0 * (1.0f - (m->red ? x : f07_curva_B(x)));
  }
  return 0;
}
// Ms equivalentes na curva de ida (tau) para o crossfade de conteudo.
static inline float f07_morph_tau(const F07Morph *m) {
  return m->red ? m->p * F07_REDUZIDO_MS : F07_T01_MS * f07_curva_B_inv(m->p);
}
// Conteudo da pagina: janela 120-280 ms mapeada no progresso (reduzido: = p).
static inline float f07_morph_conteudo(const F07Morph *m) {
  return m->red ? m->p : f07_jan(f07_morph_tau(m), 120.0f, 280.0f);
}
// Hub recua 24 px e some com alfa = 1 - min(p/0,6, 1); reduzido: 1 - p.
static inline float f07_morph_hub_alfa(const F07Morph *m) {
  return m->red ? 1.0f - m->p : 1.0f - f07_c01(m->p / 0.6f);
}
static inline float f07_morph_hub_dy(const F07Morph *m) { return m->red ? 0.0f : 24.0f * m->p; }
// Material: Vidro #FFFFFF1F -> #0E0F12DB em p 0..0,6 (pre-multiplicado);
// Solido #2B2D34 -> #15161A (lerp opaco). Cores por token do chamador.
static inline F07Cor f07_morph_material(const F07Morph *m, int vidro,
                                        uint32_t vidroDe, uint32_t vidroPara,
                                        uint32_t solidoDe, uint32_t solidoPara) {
  float t = f07_c01(m->p / 0.6f);
  return vidro ? f07_cor_lerp_premul(f07_cor_tok(vidroDe), f07_cor_tok(vidroPara), t)
               : f07_cor_lerp_opaca(f07_cor_tok(solidoDe), f07_cor_tok(solidoPara), t);
}
// Entrada D-pad guardada 0-120 ms (fila 1) e OK < 300 ms descartado.
static inline int f07_morph_guarda_dpad(const F07Morph *m) { return m->dir > 0 && m->s < 120.0f; }
static inline int f07_morph_descarta_ok(const F07Morph *m) { return m->dir > 0 && m->s < 300.0f; }
// Fila de 1 do T-01: o D-pad que chega nos primeiros 120 ms (antes do marco M) fica guardado
// (o ultimo vence) e roda ao cruzar M; depois de M nao ha fila (a tecla vai direto ao destino).
typedef struct { int ok, chave; } F07Fila;
static inline void f07_fila_push(F07Fila *f, float ms, int chave) {
  if (ms < 120.0f) { f->ok = 1; f->chave = chave; }
}
static inline int f07_fila_tomar(F07Fila *f, float ms, int *chave) {
  if (!f->ok || ms < 120.0f) return 0;
  if (chave) *chave = f->chave;
  f->ok = 0;
  return 1;
}
static inline void f07_rect_lerp(const float a[4], const float b[4], float t, float o[4]) {
  for (int i = 0; i < 4; i++) o[i] = a[i] + (b[i] - a[i]) * t;
}

// ------------------------------------------------------------------ DIP
// "sai, marco M, entra": region que troca de conteudo (T7/T9/T10/T8). Sem
// crossfade de duas copias opacas. `m` e o marco (ms) em que foco e input
// passam ao alvo novo; `fim` e onde a entrada termina.
typedef struct { float ms, m, fim; int ativo, red, passou; } F07Dip;

static inline void f07_dip_iniciar(F07Dip *d, float marcoMs, float fimMs, int reduzido) {
  d->ms = 0.0f;
  d->red = reduzido ? 1 : 0;
  d->m = d->red ? F07_REDUZIDO_MS * 0.5f : marcoMs;
  d->fim = d->red ? F07_REDUZIDO_MS : fimMs;
  d->ativo = 1;
  d->passou = 0;
}
// 1 no quadro em que o marco M e atravessado (troque o alvo/foco ali).
static inline int f07_dip_passo(F07Dip *d, float dt) {
  int cruzou = 0;
  if (!d->ativo) return 0;
  d->ms += f07_dt(dt) * 1000.0f;
  if (!d->passou && d->ms >= d->m) { d->passou = 1; cruzou = 1; }
  if (d->ms >= d->fim) { d->ms = d->fim; d->ativo = 0; }
  return cruzou;
}
static inline float f07_dip_alfa_sai(const F07Dip *d) {
  if (!d->ativo && d->passou) return 0.0f;
  float x = f07_jan(d->ms, 0.0f, d->m);
  return 1.0f - (d->red ? x : f07_curva_saida(x));
}
static inline float f07_dip_prog_ent(const F07Dip *d) { return f07_jan(d->ms, d->m, d->fim); }
static inline float f07_dip_alfa_ent(const F07Dip *d) {
  if (!d->ativo && d->passou) return 1.0f;
  float x = f07_dip_prog_ent(d);
  return d->red ? x : f07_curva_B(x);
}
// 1 enquanto o conteudo de ORIGEM ainda e a camada opaca (ate M-1).
static inline int f07_dip_origem_ativa(const F07Dip *d) { return d->ativo && !d->passou; }

// ----------------------------------------------- T2 segmentado (320 expo)
// Placa desliza 320 ms expo; antigo sai 24 px / alfa 1->0 e novo entra 24 px /
// alfa 0->1 na janela 60-220 ms (crossfade 160). Foco fica no segmento.
typedef struct { float ms, de, para, atual; int ativo, red; } F07Seg;

static inline void f07_seg_ir(F07Seg *s, float para, int reduzido) {
  s->de = s->atual;
  s->para = para;
  s->ms = 0.0f;
  s->red = reduzido ? 1 : 0;
  s->ativo = s->de != s->para;
  if (!s->ativo) s->atual = para;
}
static inline void f07_seg_passo(F07Seg *s, float dt) {
  if (!s->ativo) return;
  s->ms += f07_dt(dt) * 1000.0f;
  float x = s->red ? f07_jan(s->ms, 0.0f, F07_REDUZIDO_MS) : f07_jan(s->ms, 0.0f, 320.0f);
  s->atual = s->de + (s->para - s->de) * (s->red ? x : f07_curva_expo(x));
  if (x >= 1.0f) { s->atual = s->para; s->ativo = 0; }
}
// u 0..1 do crossfade de conteudo (60-220 ms; reduzido: 0-120 linear).
static inline float f07_seg_u(const F07Seg *s) {
  if (!s->ativo) return 1.0f;
  return s->red ? f07_jan(s->ms, 0.0f, F07_REDUZIDO_MS) : f07_jan(s->ms, 60.0f, 220.0f);
}
static inline float f07_seg_dx_sai(const F07Seg *s, float dir) {   // dir = -1/+1
  return s->red ? 0.0f : dir * 24.0f * f07_curva_B(f07_seg_u(s));
}
static inline float f07_seg_dx_ent(const F07Seg *s, float dir) {
  return s->red ? 0.0f : -dir * 24.0f * (1.0f - f07_curva_B(f07_seg_u(s)));
}

// ------------------------------------------------------------ T3 detalhe
// 500 ms B + crossfade 160 ms (janela 120-280), emblema 112 -> 360.
static inline float f07_t3_p(float ms, int red) {
  return red ? f07_jan(ms, 0.0f, F07_REDUZIDO_MS) : f07_curva_B(f07_jan(ms, 0.0f, F07_T01_MS));
}
static inline float f07_t3_u(float ms, int red) {
  return red ? f07_jan(ms, 0.0f, F07_REDUZIDO_MS) : f07_jan(ms, 120.0f, 280.0f);
}

// -------------------------------------------------- T6 PIN errado (400 ms)
static inline float f07_shake_x(float t) {
  return (t >= 0.0f && t <= 0.4f) ? sinf(50.0f * t) * 18.0f * (1.0f - t / 0.4f) : 0.0f;
}
// ---------------------------------------- T11 Gerenciar perfis (138 px/320 expo)
static inline float f07_t11_dx(float ms, int red) {
  return red ? 0.0f : 138.0f * f07_curva_expo(f07_jan(ms, 0.0f, 320.0f));
}
static inline float f07_t11_alfa(float ms, int red, int gerenciando) {
  if (red) return 1.0f - f07_jan(ms, 0.0f, F07_REDUZIDO_MS);
  return 1.0f - f07_jan(ms, 60.0f, gerenciando ? 220.0f : 320.0f);
}

// ---------------------------------------------------- T9 estados de dados
#define F07_T9_LIMIAR_MS 200u
// Esqueleto so na 1a carga, so se o timer de T0p+200 ms disparar sem resposta.
static inline int f07_t9_esqueleto(unsigned msDesdePedido, int primeiraCarga, int respondeu) {
  return primeiraCarga && !respondeu && msDesdePedido >= F07_T9_LIMIAR_MS;
}
// Pulso senoidal 1600 ms, alfa 0,55 <-> 1 (parte em 0,55).
static inline float f07_t9_pulso(float ms, int red) {
  if (red) return 1.0f;
  return 0.775f + 0.225f * sinf(6.2831853f * ms / 1600.0f - 1.5707963f);
}

// ------------------------------------------------------------ T10 Diario
// PgUp/PgDn acumulam a pagina de destino (maximo 2 paginas vivas).
static inline int f07_t10_destino(int pagAtual, int deltaAcumulado, int total) {
  int d = pagAtual + deltaAcumulado;
  return d < 0 ? 0 : (total > 0 && d >= total ? total - 1 : d);
}

#endif
