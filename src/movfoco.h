// O FOCO QUE LEVANTA O PROPRIO BOTAO (proposta de 24/12, Assistir juntos).
//
// PROTOTIPO, para o dono comparar no aparelho: `movfoco_ligado` alterna com a
// tecla M (app.c). Desligado, todo desenho sai como antes.
//
//   - o botao em foco acende parado; o icone e o brilho se mexem (movfoco_calmo);
//   - OK apertado afunda o botao; soltar devolve com repique;
//   - seta alem da ponta: o botao cede e volta.
//
// So muda o DESENHO: retangulo de toque, ancora e medida continuam os mesmos.
// Usa a mov_mola de movimento.h; animacoes reduzidas vao direto ao repouso.
#ifndef NV_MOVFOCO_H
#define NV_MOVFOCO_H
#include <string.h>
#include "movimento.h"
#include "acetinado.h"
#include "herocontraste.h"
#include "gfx.h"

__attribute__((weak)) int movfoco_ligado = 1;
// O BOTAO PARADO e o padrao (dono, 29/12: "o foco legal e o da hero da home"):
// o corpo nao cresce, nao sobe, nao salta 9 px nem empurra os vizinhos; quem se
// mexe e o de dentro (icone, brilho) e a cor. Rostos e emojis ainda crescem,
// porque so o tamanho diz qual esta em foco. 0 volta ao foco anterior.
__attribute__((weak)) int movfoco_calmo = 1;

#define MOVF_N        24
#define MOVF_FOCO_W   22.0f
#define MOVF_FOCO_Z    0.72f
#define MOVF_SAI_Z     1.00f
#define MOVF_LADO_W   20.0f
#define MOVF_LADO_Z    0.86f
#define MOVF_TOQUE_W  26.0f
#define MOVF_TOQUE_Z   0.50f
#define MOVF_TOQUE     0.93f
#define MOVF_LADO_PX   9.0f    // de onde o foco chega
#define MOVF_VIZ_PX    5.0f    // quanto cada vizinho se afasta
#define MOVF_SOBE_PX   2.5f
#define MOVF_BORDA_V 190.0f    // px/s
#define MOVF_BOTAO     1.06f
#define MOVF_CARTAZ    1.08f   // cartaz em pe: o FOCO_ZOOM do app (dono, 30/12/2026)
#define MOVF_CIRCULO   1.10f
#define MOVF_EMOJI     1.30f
#define MOVF_FOCO_ROSTO 1.16f

typedef struct {
  float x[MOVF_N], v[MOVF_N];   // 0..1, quanto cada item esta levantado
  float lado, ladoV;            // px, so do item em foco
  float toque, toqueV;          // 0 solto, 1 afundado
  float idade[MOVF_N];          // s desde que o item ganhou o foco
  float k[MOVF_N], kv[MOVF_N];  // o chute do icone (0 parado)
  int foco, nasceu;             // -1 = foco fora da linha
} MovFoco;
typedef struct { float s, dx, dy; } MovPose;

// Uma vez por quadro. `foco` -1 = a linha nao tem o foco.
static inline void movfoco_passo(MovFoco *m, int foco, int apertado, float dt) {
  int i;
  if (!m->nasceu) { memset(m, 0, sizeof *m); m->foco = -1; m->nasceu = 1; }
  if (foco != m->foco) {
    if (foco >= 0 && m->foco >= 0 && !anim_politica_reduzida && !movfoco_calmo) {
      m->lado = foco > m->foco ? -MOVF_LADO_PX : MOVF_LADO_PX;
      m->ladoV = 0.0f;
    }
    m->foco = foco;
    if (foco >= 0 && foco < MOVF_N) { m->idade[foco] = 0.0f; m->kv[foco] += 9.0f; }
  }
  for (i = 0; i < MOVF_N; i++)
    m->x[i] = mov_mola_assenta(&m->v[i], m->x[i], i == foco ? 1.0f : 0.0f, dt,
                               movfoco_calmo ? (i == foco ? 24.0f : 30.0f) : MOVF_FOCO_W,
                               i == foco && !movfoco_calmo ? MOVF_FOCO_Z : MOVF_SAI_Z);
  for (i = 0; i < MOVF_N; i++) {
    m->idade[i] += dt;
    m->k[i] = mov_mola_assenta(&m->kv[i], m->k[i], 0.0f, dt, 20.0f, 0.42f);
  }
  m->lado = mov_mola_assenta(&m->ladoV, m->lado, 0.0f, dt, MOVF_LADO_W, MOVF_LADO_Z);
  // Afundar nao repica (e o dedo); voltar repica.
  m->toque = mov_mola_assenta(&m->toqueV, m->toque, apertado ? 1.0f : 0.0f, dt,
                              apertado ? 38.0f : MOVF_TOQUE_W, apertado ? 1.0f : MOVF_TOQUE_Z);
}
// A seta bateu na ponta: `dir` -1 esquerda, +1 direita.
static inline void movfoco_borda(MovFoco *m, int dir) {
  if (movfoco_ligado && !anim_politica_reduzida) m->ladoV += dir * MOVF_BORDA_V;
}
// A pose do item `i`. `escala` = MOVF_BOTAO, MOVF_CIRCULO ou MOVF_EMOJI.
// `ini`..`fim`: os itens da MESMA linha (so eles se afastam).
static inline MovPose movfoco_pose_faixa(const MovFoco *m, int i, float escala, int ini, int fim) {
  MovPose p = { 1.0f, 0.0f, 0.0f };
  int j;
  if (!movfoco_ligado || !m->nasceu || i < 0 || i >= MOVF_N) return p;
  p.s = 1.0f;
  if (!anim_politica_reduzida) {
    p.s = movfoco_calmo && escala <= MOVF_CIRCULO ? 1.0f : 1.0f + (escala - 1.0f) * m->x[i];
    p.dy = movfoco_calmo ? 0.0f : -MOVF_SOBE_PX * m->x[i];
    if (!movfoco_calmo) for (j = ini < 0 ? 0 : ini; j <= fim && j < MOVF_N; j++) if (j != i) p.dx += (i > j ? MOVF_VIZ_PX : -MOVF_VIZ_PX) * m->x[j];
    if (i == m->foco) {
      p.dx += m->lado;
      p.s *= 1.0f - (1.0f - MOVF_TOQUE) * m->toque;
    }
  }
  return p;
}
static inline MovPose movfoco_pose(const MovFoco *m, int i, float escala) {
  return movfoco_pose_faixa(m, i, escala, 0, MOVF_N - 1);
}
// Desenha o retangulo `r` na pose, POR CIMA da transformacao que ja estiver
// ativa; movfoco_fim devolve a de antes.
static inline GfxTransforma movfoco_ini(GfxRect r, MovPose p) {
  GfxTransforma ant = gfx_transforma_ler();
  if (p.s != 1.0f || p.dx != 0.0f || p.dy != 0.0f)
    gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, p.s, p.dx, p.dy);
  return ant;
}
static inline void movfoco_fim(GfxTransforma ant) { gfx_transforma_por(ant); }

// --- DESFOQUE DE UM ITEM, sem FBO: o mesmo desenho repetido em volta do lugar,
// com o alfa repartido para a soma dar o do item. So durante a entrada e a
// saida (~250 ms); parado custa UMA passada.
//   MOV_DESFOCA(raio, alfa) { ...desenho com alfa 1... }
typedef struct { int i, n; float raio, op, g; GfxTransforma tr; } MovTap;
static inline MovTap movtap_ini(float raio, float alfa) {
  MovTap t;
  t.i = 0; t.raio = raio; t.tr = gfx_transforma_ler(); t.op = gfx_opacidade_grupo;
  alfa = alfa < 0.0f ? 0.0f : alfa > 1.0f ? 1.0f : alfa;
  t.n = raio < 0.35f || anim_politica_reduzida || ajustes_animacoes_reduzidas() ? 1 : raio < 2.0f ? 5 : raio < 4.0f ? 9 : 17;
  if (t.n > 5 && !ajustes_vidro()) t.n = 5;      // aparelho sem vidro: o desfoque barato
  if (alfa <= 0.004f) t.n = 0;
  t.g = t.n > 1 ? 1.0f - powf(1.0f - (alfa > 0.96f ? 0.96f : alfa), 1.0f / (float)t.n) : alfa;
  return t;
}
static inline int movtap_prox(MovTap *t) {
  static const float X[17] = { 0, 1, -1, 0, 0, .7f, -.7f, .7f, -.7f, .46f, -.46f, .19f, -.19f, .46f, -.46f, .19f, -.19f };
  static const float Y[17] = { 0, 0, 0, 1, -1, .7f, .7f, -.7f, -.7f, .19f, -.19f, -.46f, .46f, -.19f, .19f, .46f, -.46f };
  gfx_transforma_por(t->tr); gfx_opacidade_grupo = t->op;
  if (t->i >= t->n) return 0;
  gfx_opacidade_grupo = t->op * t->g;
  if (t->n > 1) gfx_transformar_sobre(0, 0, 1, X[t->i] * t->raio, Y[t->i] * t->raio);
  t->i++;
  return 1;
}
#define MOV_DESFOCA(raio, alfa) for (MovTap T_ = movtap_ini(raio, alfa); movtap_prox(&T_);)

// O VOLUME DO BOTAO EM FOCO: degrade, fio de luz em cima e um brilho que cruza
// uma vez. `ar..ab` e a cor cheia; `s` = segundos em foco.
static inline unsigned movfoco_cor(float r, float g, float b, float a) {
  #define MF8(v) ((unsigned)((v) < 0 ? 0 : (v) > 1 ? 255 : (v) * 255.0f + 0.5f))
  return (MF8(r) << 24) | (MF8(g) << 16) | (MF8(b) << 8) | MF8(a);
  #undef MF8
}
// O ACENTO DE AGORA no material acetinado (acetinado.h). A conta so roda quando
// a cor muda; enquanto ela troca com a arte, uma vez por quadro.
static inline const Acetinado *movfoco_acento(void) {
  static Acetinado o; static float de[3] = { -1, -1, -1 }; static int fam = -1;
  int viva = ajustes_cor_receita();
  float r, g, b; int clara;
  ajustes_acento(&r, &g, &b);
  clara = ajustes_acento_tinta(NULL, NULL, NULL) <= 0.5f;
  if (r != de[0] || g != de[1] || b != de[2] || (clara | viva << 1) != fam) { de[0] = r; de[1] = g; de[2] = b; fam = clara | viva << 1; o = acetinado(r, g, b, clara, viva); }
  return &o;
}
// A TINTA SOBRE O ACENTO (dono, 25/12: "a cor da letra ser dinamica"): clara em
// repouso, sobre o vidro; em foco, a que o material pede. Vira junto com a luz,
// nao de estalo. Token 0xRRGGBBAA, como os NV_C_*.
static inline unsigned movfoco_tinta(float f, float repouso) {
  const float *t = movfoco_acento()->tinta;
  float q = anim_suave(f * 1.4f - 0.2f), r = 243.0f, g = 242.0f, b = 239.0f, op = repouso + (1.0f - repouso) * q;
  r += (t[0] * 255.0f - r) * q; g += (t[1] * 255.0f - g) * q; b += (t[2] * 255.0f - b) * q;
  return ((unsigned)(r + 0.5f) << 24) | ((unsigned)(g + 0.5f) << 16) | ((unsigned)(b + 0.5f) << 8) | (unsigned)(op * 255.0f + 0.5f);
}
// Um fio de luz que se apaga de cima para baixo: 1 px, em quatro faixas.
static inline void movfoco_fio(GfxRect r, float forte, float a) {
  static const float ATE[4] = { 1.0f, 0.62f, 0.38f, 0.18f }, PESO[4] = { 0.14f, 0.20f, 0.28f, 0.38f };
  int i;
  if (a * forte <= 0.004f) return;
  for (i = 0; i < 4; i++) {
    GfxRecorteAnt q = gfx_recorte_dentro(r.x - 1, r.y - 1, r.w + 2, r.h * ATE[i] + 1);
    gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, forte * PESO[i] * a);
    gfx_recorte_voltar(q);
  }
}
// Repouso dos botoes da pagina: a pilula de vidro com o fio. Foco: a cor, com a
// sombra justa e a sombra larga.
static inline void movfoco_acetinado_rotulo(GfxRect r, float s, float f, float a, const HeroRotulo *rotulo) {
  const float p2[2] = { 0, 1 };
  const Acetinado *o = movfoco_acento();
  unsigned c2[2];
  float t = (s - 0.09f) / 0.9f, k = f * a;
  movfoco_fio(r, 0.17f, (1.0f - f) * a);
  if (k <= 0.01f) return;
  gfx_sombra_caixa(r, r.h * 0.5f, 0, 16, 36, movfoco_cor(0, 0, 0, 0.55f * k));
  gfx_sombra_caixa(r, r.h * 0.5f, 0, 2, 5, movfoco_cor(0, 0, 0, 0.40f * k));
  c2[0] = movfoco_cor(o->cima[0], o->cima[1], o->cima[2], k);
  c2[1] = movfoco_cor(o->baixo[0], o->baixo[1], o->baixo[2], k);
  float teto = 0.20f;
  if (rotulo && rotulo->w > 0 && r.h > 0 && o->tinta[0] > 0.5f) {
    HeroFaixa faixa = hero_faixa(c2[0], c2[1], r.h, *rotulo);
    teto = faixa.teto;
    if (faixa.escala < 255) {
      c2[0] = hero_atenuar(c2[0], faixa.escala / 255.0f);
      c2[1] = hero_atenuar(c2[1], faixa.escala / 255.0f);
    }
  }
  gfx_degrade(r, r.h * 0.5f, 0, 2, p2, c2);
  movfoco_fio(r, 0.26f, k);
  // O brilho que cruza, uma vez por foco: quase so um reflexo.
  if (t > 0 && t < 1 && r.w > r.h * 1.4f && !anim_politica_reduzida && !ajustes_animacoes_reduzidas()) {
    const float meia = 80.0f;
    float m = r.h * 0.22f, x = r.x - 200 + anim_suave(t) * (r.w + 360), q = 0.20f, meio = x + meia;
    unsigned c3[3] = { 0xFFFFFF00u, 0, 0xFFFFFF00u };
    q *= anim_clamp((meio - r.x - m) / (r.h * 0.9f), 0, 1) * anim_clamp((r.x + r.w - m - meio) / (r.h * 0.9f), 0, 1);
    if (rotulo && teto < q) q = hero_reflexo(q, meio - r.x, meia, teto, *rotulo);
    c3[1] = movfoco_cor(1, 1, 1, q * k);
    { const float pb[3] = { (x - r.x) / r.w, (meio - r.x) / r.w, (x + 2 * meia - r.x) / r.w };
      gfx_degrade(r, r.h * 0.5f, 1, 3, pb, c3); }
  }
}
static inline void movfoco_acetinado(GfxRect r, float s, float f, float a) {
  movfoco_acetinado_rotulo(r, s, f, a, NULL);
}
// O branco dos botoes de dentro da Ilha.
static inline void movfoco_volume_raio(GfxRect r, float raio, float ar, float ag, float ab, float s, float a) {
  const float p2[2] = { 0, 1 };
  float t = (s - 0.09f) / 0.9f, claro = ar + ag + ab > 2.4f ? 0.0f : 0.13f;
  unsigned c2[2];
  if (a <= 0.01f) return;
  c2[0] = movfoco_cor(ar + (1 - ar) * claro, ag + (1 - ag) * claro, ab + (1 - ab) * claro, a);
  c2[1] = movfoco_cor(ar * (claro > 0 ? .84f : .93f), ag * (claro > 0 ? .84f : .935f), ab * (claro > 0 ? .84f : .95f), a);
  gfx_degrade(r, raio, 0, 2, p2, c2);
  { GfxRecorteAnt q = gfx_recorte_dentro(r.x, r.y - 1, r.w, r.h * 0.42f);
    gfx_anel(r, raio / r.h, 1.2f, 1, 1, 1, (claro > 0 ? 0.34f : 0.9f) * a);
    gfx_recorte_voltar(q); }
  if (t > 0 && t < 1 && r.w > r.h * 1.4f && !anim_politica_reduzida && !ajustes_animacoes_reduzidas()) {
    float m = r.h * 0.22f, x = r.x - 140 + anim_suave(t) * (r.w + 260), q = claro > 0 ? 0.42f : 0.75f;
    float meio = x + 55;      // nas pontas a pilula e curva: o brilho some antes delas
    q *= anim_clamp((meio - r.x - m) / (r.h * 0.9f), 0, 1) * anim_clamp((r.x + r.w - m - meio) / (r.h * 0.9f), 0, 1);
    unsigned c3[3] = { movfoco_cor(1, 1, 1, 0), movfoco_cor(1, 1, 1, q * a), movfoco_cor(1, 1, 1, 0) };
    { const float pb[3] = { (x - r.x) / r.w, (meio - r.x) / r.w, (x + 110 - r.x) / r.w };
      gfx_degrade(r, raio, 1, 3, pb, c3); }
  }
}
static inline void movfoco_volume(GfxRect r, float ar, float ag, float ab, float s, float a) { movfoco_volume_raio(r, r.h * 0.5f, ar, ag, ab, s, a); }
// Uma IMAGEM em foco (cartaz, cena): o fio de luz no alto e o reflexo que cruza uma vez. Sem
// halo: nenhuma luz atras dela. `s` = segundos em foco.
static inline void movfoco_fio_imagem(GfxRect r, float raio, float s, float a) {
  float t = (s - 0.09f) / 0.9f, l = fminf(160.0f, r.w * 0.6f), x, q;
  static const float ATE[4] = { 1.0f, 0.62f, 0.38f, 0.18f }, PESO[4] = { 0.05f, 0.07f, 0.10f, 0.14f };   // apaga de cima para baixo
  int i;
  for (i = 0; i < 4 && a > 0.01f; i++) {
    GfxRecorteAnt c = gfx_recorte_dentro(r.x - 1, r.y - 1, r.w + 2, r.h * ATE[i] + 1);
    gfx_anel(r, raio / r.h, 1.2f, 1, 1, 1, PESO[i] * a);
    gfx_recorte_voltar(c);
  }
  if (a <= 0.01f || t <= 0 || t >= 1 || anim_politica_reduzida || ajustes_animacoes_reduzidas()) return;
  x = r.x - l + anim_suave(t) * (r.w + l);
  q = 0.30f * a * anim_clamp(4.0f * t, 0, 1) * anim_clamp(4.0f * (1.0f - t), 0, 1);
  // O reflexo e desenhado NA PECA, com o mesmo canto: um retangulo proprio
  // vazava pelos cantos arredondados (dono, 29/12: "um quadrado saindo").
  { const float pb[3] = { (x - r.x) / r.w, (x + l * 0.5f - r.x) / r.w, (x + l - r.x) / r.w };
    unsigned c3[3] = { movfoco_cor(1, 1, 1, 0), movfoco_cor(1, 1, 1, q), movfoco_cor(1, 1, 1, 0) };
    gfx_degrade(r, raio, 1, 3, pb, c3); }
}
// O icone que reage ao foco: gira e cresce um instante (`k` do MovFoco).
static inline void movfoco_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca, float k, float graus) {
  if (fabsf(k) > 0.002f && movfoco_ligado) {
    GfxTransforma t = gfx_transforma_ler();
    float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f, s = 1 + 0.35f * k;
    r = (GfxRect){ cx - r.w * s * 0.5f, cy - r.h * s * 0.5f, r.w * s, r.h * s };
    if (t.on) { cx = t.ox + (cx - t.ox) * t.s + t.dx; cy = t.oy + (cy - t.oy) * t.s + t.dy; }
    gfx_girar(graus * k * 0.0174533f, cx, cy);
    gfx_icone(r, nome, cr, cg, cb, ca);
    gfx_sem_girar();
  } else gfx_icone(r, nome, cr, cg, cb, ca);
}
static inline float movfoco_giro(const char *n) {
  if (strstr(n, "rotate-ccw") || strstr(n, "refresh")) return -50;
  if (strstr(n, "plus") && !strstr(n, "user")) return 90;
  if (strstr(n, "timer")) return 20;
  if (strstr(n, "pencil")) return -16;
  if (strstr(n, "smile")) return 14;
  if (!strcmp(n, "aj_x")) return 90;
  if (strstr(n, "sliders") || strstr(n, "ellipsis") || strstr(n, "log-out")) return 0;
  return -8;
}
#endif
