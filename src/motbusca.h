// MOVIMENTO DA BUSCA E DO SPOTLIGHT NA TV: o guia de docs/motion (motion_nuvio.h)
// aplicado a tecla, chip, cartao e linha. So muda o DESENHO: alvo de ponteiro,
// ancora e medida continuam os mesmos.
#ifndef NV_MOTBUSCA_H
#define NV_MOTBUSCA_H
#include "motion_nuvio.h"
#include "anim.h"
#include "gfx.h"
#include "layout.h"
#include "ajustes.h"
#include "text.h"
#include <string.h>

// O que e do item em FOCO e nao de cada item: de onde ele chegou, o afundar do
// OK e a batida na borda.
typedef struct { NvMola x, y, toque; float idade; } MotFoco;

static inline void motfoco_nasce(MotFoco *m) {
  if (m->toque.w > 0.0f) return;
  m->x = nv_mola(0.0f, NV_MV_LIMITE); m->y = m->x; m->toque = nv_mola(1.0f, NV_MV_TOQUE);
}
// O foco andou para (dx, dy): chega do lado de onde veio a seta.
static inline void motfoco_andou(MotFoco *m, int dx, int dy) {
  motfoco_nasce(m); m->idade = 0.0f;
  if (anim_politica_reduzida) return;
  m->x.x = -NV_MV_FOCO_VEM * dx; m->x.v = 0.0f;
  m->y.x = -NV_MV_FOCO_VEM * dy; m->y.v = 0.0f;
}
// A seta nao tinha para onde ir: cede e volta.
static inline void motfoco_limite(MotFoco *m, int dx, int dy) {
  motfoco_nasce(m);
  if (anim_politica_reduzida) return;
  nv_mola_impulso(&m->x, NV_MV_LIMITE_V * dx); nv_mola_impulso(&m->y, NV_MV_LIMITE_V * dy);
}
static inline void motfoco_toque(MotFoco *m) {
  motfoco_nasce(m);
  if (!anim_politica_reduzida) { m->toque.x = NV_MV_TOQUE_ESC; m->toque.v = -0.6f; }
}
static inline void motfoco_anda(MotFoco *m, float dt) {
  motfoco_nasce(m); m->idade += dt;
  nv_mola_anda(&m->x, dt, anim_politica_reduzida); nv_mola_anda(&m->y, dt, anim_politica_reduzida);
  nv_mola_anda(&m->toque, dt, anim_politica_reduzida);
}

// Um passo do foco de um item. `anim` (0..1) segue sendo o que o desenho usa para
// cor e alfa; a mola guarda o repique. Quem escreveu em `anim` por fora (lista
// refeita, tela reaberta) manda: a mola parte dali.
static inline void mot_foco(float *anim, NvMola *m, int focado, float dt) {
  if (fabsf(anim_clamp(m->x, 0.0f, 1.0f) - *anim) > 0.004f) { m->x = *anim; m->v = 0.0f; }
  nv_mola_vai(m, focado ? 1.0f : 0.0f, focado ? NV_MV_FOCO : NV_MV_DESFOCO);
  nv_mola_anda(m, dt, anim_politica_reduzida);
  *anim = anim_clamp(m->x, 0.0f, 1.0f);
}

// Desenha `r` levantado por `m` (e afundado/deslocado por `foco`, se ele e o focado).
// `lado` = quanto os vizinhos o empurram, em px. Devolve 1 se ligou a
// transformacao; mot_fim desfaz. Ela nao aninha: durante a transicao da tela nada muda.
static inline int mot_ini(GfxRect r, const NvMola *m, const MotFoco *foco, float escala, float lado) {
  float s = 1.0f + (escala - 1.0f) * m->x, dx = lado, dy = -NV_MV_FOCO_LIFT * m->x;
  if (!layout_tv_ativo() || anim_politica_reduzida || gfx_transformado()) return 0;
  if (foco) { s *= foco->toque.x; dx += foco->x.x; dy += foco->y.x; }
  if (fabsf(s - 1.0f) < 0.0005f && fabsf(dx) < 0.05f && fabsf(dy) < 0.05f) return 0;
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, dx, dy);
  return 1;
}
static inline void mot_fim(int ligou) { if (ligou) gfx_sem_transformar(); }
// Os vizinhos da mesma fileira abrem espaco.
static inline float mot_vizinho(const NvMola *fila, int n, int i) {
  float d = 0.0f;
  for (int j = 0; j < n; j++) if (j != i) d += (i > j ? NV_MV_VIZINHO_PX : -NV_MV_VIZINHO_PX) * fila[j].x;
  return d;
}

// CHEGAR EM CASCATA: 0..1 desde `inicio`, com o item `i` da fila (forma fechada da
// mola critica). `inicio` 0 = assentado.
static inline float mot_chegar(unsigned inicio, int i, unsigned agora) {
  float t;
  if (!inicio || anim_politica_reduzida) return 1.0f;
  t = ((float)(int)(agora - inicio) - (float)nv_cascata_ms(i < 0 ? 0 : i)) * 0.001f * NV_MV_CHEGAR.w;
  return t <= 0.0f ? 0.0f : 1.0f - (1.0f + t) * expf(-t);
}
static inline int mot_chegou(unsigned inicio, unsigned agora) {
  return !inicio || (int)(agora - inicio) > NV_MV_CASCATA_MS * NV_MV_CASCATA_MAX + 520;
}

// O VOLUME do foco cheio (tecla, chip, botao): brilho em volta, degrade da propria
// cor e um fio de luz em cima. Uma cor chapada parecia adesivo.
static inline unsigned mot_rgba(float r, float g, float b, float a) {
  #define MOT8(v) ((unsigned)(anim_clamp((v), 0.0f, 1.0f) * 255.0f + 0.5f))
  return (MOT8(r) << 24) | (MOT8(g) << 16) | (MOT8(b) << 8) | MOT8(a);
  #undef MOT8
}
// Segundos em foco da pilula que vai ser desenhada; < 0 = sem brilho. Quem desenha a
// focada define antes e devolve a -1.
static float mot_brilho_s = -1.0f;
static inline void mot_brilho(GfxRect r, float a) {   // cruza uma vez, so em pilula larga
  static const float p3[3] = { 0.0f, 0.5f, 1.0f };
  float t = (mot_brilho_s - 0.09f) / (NV_MV_BRILHO_MS * 0.001f), m = r.h * 0.22f, meio, q, x;
  unsigned c[3] = { NV_C_AC_BRANCO & ~255u, 0, NV_C_AC_BRANCO & ~255u };
  if (mot_brilho_s < 0.0f || t <= 0.0f || t >= 1.0f || r.w <= r.h * 1.4f || anim_politica_reduzida) return;
  x = r.x - 140.0f + anim_suave(t) * (r.w + 260.0f); meio = x + 55.0f;
  q = 0.34f * anim_clamp((meio - r.x - m) / (r.h * 0.9f), 0, 1) * anim_clamp((r.x + r.w - m - meio) / (r.h * 0.9f), 0, 1);
  c[1] = mot_rgba(1, 1, 1, q * a);
  { GfxRecorteAnt g = gfx_recorte_dentro(r.x + m, r.y, r.w - 2 * m, r.h);
    gfx_degrade((GfxRect){ x, r.y, 110.0f, r.h }, 0, 1, 3, p3, c);
    gfx_recorte_voltar(g); }
}
static inline void mot_pilula(GfxRect r, float raioPx, float a) {
  static const float pos[2] = { 0.0f, 1.0f };
  float ar, ag, ab, claro;
  unsigned c[2];
  if (a <= 0.003f) return;
  ajustes_acento(&ar, &ag, &ab);
  claro = ar + ag + ab > 2.4f ? 0.0f : 0.16f;   // acento quase branco nao clareia mais
  gfx_rect((GfxRect){ r.x - 18, r.y - 8, r.w + 36, r.h + 40 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.34f * a);
  gfx_rect((GfxRect){ r.x - 14, r.y - 4, r.w + 28, r.h + 30 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ar, ag, ab, 0.40f * a);
  c[0] = mot_rgba(ar + (1 - ar) * claro, ag + (1 - ag) * claro, ab + (1 - ab) * claro, a);
  c[1] = mot_rgba(ar * 0.92f, ag * 0.92f, ab * 0.92f, a);
  gfx_degrade(r, raioPx, 0, 2, pos, c);
  { GfxRecorteAnt q = gfx_recorte_dentro(r.x, r.y - 1.0f, r.w, r.h * 0.40f);
    gfx_anel(r, raioPx / r.h, 1.2f, 1, 1, 1, (claro > 0.0f ? 0.34f : 0.80f) * a);
    gfx_recorte_voltar(q); }
  mot_brilho(r, a);
}
// A luz do canto de cima da ilha (prancha: radial branca de 6 %) e o fio claro na
// borda de cima: e o que separa vidro de chapa escura.
static inline void mot_ilha_luz(GfxRect r, float raioPx, float a) {
  float raio = raioPx / r.h;
  // MEDIDO NA C9 (25/12/2026): a luz pintava a ilha inteira de novo e eram quatro aneis
  // por ilha. No solido fica so o contorno; no vidro, a luz so perto do canto.
  gfx_anel(r, raio, 1.0f, 1, 1, 1, 0.095f * a);   // a forma nao some no escuro
  if (!ajustes_vidro() || gfx_efeitos_leves()) return;
  gfx_luz_canto(r, raio, r.w * 0.05f, 0.0f, fminf(r.w * 0.95f, 640.0f), 1, 1, 1, 0.075f * a);
  { GfxRecorteAnt q = gfx_recorte_dentro(r.x, r.y - 1.0f, r.w, 1.0f + fminf(raioPx, r.h * 0.5f) * 0.6f);
    gfx_anel(r, raio, 1.0f, 1, 1, 1, 0.07f * a);   // o fio de cima acende
    gfx_recorte_voltar(q); }
}

// TROCAR O TEXTO no mesmo lugar: o novo sobe 12 px, o velho sai por cima. O desfoque
// do guia e o mesmo texto repetido em volta, e so enquanto ele se move.
typedef struct { char t[2][192]; NvMola m[2]; } MotTexto;
static inline void mot_texto_linha(TxtLinha l, float x, float y, float v, float a) {
  static const float X[5] = { 0, 1, -1, 0, 0 }, Y[5] = { 0, 0, 0, 1, -1 };
  float raio = (1.0f - v) * 3.0f, al = anim_clamp(v, 0, 1) * a;
  if (al <= 0.01f) return;
  if (raio < 0.4f || gfx_efeitos_leves() || anim_politica_reduzida) { txt_desenhar_alpha(l, x, y, al); return; }
  al = 1.0f - powf(1.0f - fminf(al, 0.96f), 0.2f);
  for (int i = 0; i < 5; i++) txt_desenhar_alpha(l, x + X[i] * raio, y + Y[i] * raio, al);
}
static inline void mot_texto(MotTexto *m, TxtEstilo e, const char *s, float x, float cy, float maxW, float a, float dt) {
  if (strcmp(m->t[0], s)) {
    int nasce = !m->t[0][0];
    memcpy(m->t[1], m->t[0], sizeof m->t[0]); m->m[1] = m->m[0];
    snprintf(m->t[0], sizeof m->t[0], "%s", s);
    m->m[0] = nv_mola(nasce ? 1.0f : 0.0f, NV_MV_TEXTO);
    nv_mola_vai(&m->m[0], 1.0f, NV_MV_TEXTO); nv_mola_vai(&m->m[1], 0.0f, (NvCurva){ 26.f, 1.f });
  }
  for (int i = 1; i >= 0; i--) {
    TxtLinha l;
    float v;
    if (!m->t[i][0]) continue;
    nv_mola_anda(&m->m[i], dt, anim_politica_reduzida);
    v = m->m[i].x;
    if (i && v < 0.01f) { m->t[1][0] = 0; continue; }
    l = txt_linha_corta(e, m->t[i], 243, 242, 239, 255, maxW);
    mot_texto_linha(l, x, cy - l.h * 0.5f + (i ? -12.0f : 12.0f) * (1.0f - v), v, a);
  }
}
// "Nao entendi. Tente de novo." -> titulo e ajuda. Ponto final comum ou o do japones e
// do chines.
static inline void mot_partir(const char *s, char *t1, size_t n1, char *t2, size_t n2) {
  const char *p = strstr(s, ". "), *q = strstr(s, "\xe3\x80\x82");
  size_t k = p ? (size_t)(p - s) + 1 : q ? (size_t)(q - s) + 3 : strlen(s);
  t2[0] = 0;
  snprintf(t1, n1, "%.*s", (int)k, s);
  s += k; while (*s == ' ') s++;
  snprintf(t2, n2, "%s", s);
}
#endif
