// Pecas de movimento da pagina do titulo e das telas que saem dela (cinemab.inc,
// filmocb.inc, streams.c, pessoas.c, episodios.c): nada aqui e publico.
#ifndef NV_DETAIL_TROCA_INC
#define NV_DETAIL_TROCA_INC
#include "focovivo.h"
#include "gfx.h"
#include "text.h"
#include "layout.h"
#include "tintafoco.h"
#include "acetinado.h"
#include <stdio.h>
#include <string.h>
// Foco vivo de peca com dois desenhos prontos (repouso e foco): enquanto acende
// ou apaga, o de repouso fica embaixo e o de foco cruza por cima. As linhas de
// texto sao as duas que ja existiam; nada e rasterizado por quadro.
#define FOCO_PASSOS(passo, f) for (int passo = (f) >= 1.0f, passo##Fim = (f) > 0.0f; passo <= passo##Fim; passo++)
static inline float focoPassoA(int passo, float f) { return passo ? f : 1.0f - f * f; }
// Linha na tinta `cor`. As tintas do vidro ($glass-fg e as opacidades dela)
// dividem a mesma linha; qualquer outra tinge uma linha branca, para a cor poder
// andar com o foco sem rasterizar o texto a cada quadro.
static inline int linhaDoVidro(unsigned cor) { return !((cor ^ NV_C_GLASS_FG) >> 8); }
static inline TxtLinha linhaTinta(TxtEstilo est, const char *s, unsigned cor, float larg) {
  unsigned r = linhaDoVidro(cor) ? cor : 0xFFFFFFFFu;
  return larg > 0.0f ? txt_linha_corta_bruta(est, s, GFX_TOK_BYTES(r), 255, larg) : txt_linha_bruta(est, s, GFX_TOK_BYTES(r), 255);
}
static inline void linhaPintar(TxtLinha l, unsigned cor, float x, float y, float a) {
  if (linhaDoVidro(cor)) txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(cor));
  else txt_desenhar_tom(l, x, y, GFX_TOK_RGB(cor), a * GFX_TOK_A(cor));
}
// Superficie e cena com relogio proprio. Em movimento reduzido anim_rampa e
// anim_mola vao direto ao alvo, e a troca viraria um corte: aqui ela segue como
// a fusao de $motion-fade-reduced-ms (MOVIMENTO.md, regra 8).
static inline float cbRampa(float p, float alvo, float dt, float ms) {
  float passo;
  if (dt <= 0.0f) return anim_politica_reduzida ? alvo : p;
  passo = dt * 1000.0f / (anim_politica_reduzida ? (float)NV_MOTION_FADE_REDUCED_MS : ms);
  return alvo > p ? fminf(alvo, p + passo) : fmaxf(alvo, p - passo);
}
static inline float cbFunde(float p, float alvo, float dt, float mola) {
  return anim_politica_reduzida ? cbRampa(p, alvo, dt, 1.0f) : anim_mola(p, alvo, dt, mola);
}
// Texto numa fusao reduzida: o que sai apaga na primeira metade e o que entra
// acende na segunda, para os dois nunca se lerem ao mesmo tempo.
static inline float cbMeia(float k) { return anim_politica_reduzida ? anim_clamp(2.0f * k - 1.0f, 0.0f, 1.0f) : k; }
// Imagem que chega depois da placa acende sobre ela em vez de aparecer inteira
// num quadro. A chave e a propria imagem: a que ja estava pronta na primeira
// vez que e desenhada nasce acesa.
static inline float arteChega(const char *url, int pronta) {
  unsigned h = 2166136261u;
  for (; *url; url++) h = (h ^ (unsigned char)*url) * 16777619u;
  int red = anim_politica_reduzida;
  float v;
  anim_politica_reduzida = 0;   // e fusao, nao foco: vale tambem em reduzido
  v = foco_vivo_k((const void *)(uintptr_t)(h | 1u), 0, pronta, (float)NV_MOTION_VEIL_K);
  anim_politica_reduzida = red;
  return v;
}
// TROCA DE TEXTO NO MESMO LUGAR (MOVIMENTO.md, regra 5): o antigo sai em 80 ms e
// o novo entra em 160. Com a tecla presa o texto so troca, sem apagar: ele
// corre junto com o foco e nunca some nem pisca. A opacidade e estado, e nao
// conta do relogio: inverter no meio parte de onde estava.
#define CB_TROCA_SAI_MS   80.0f
#define CB_TROCA_ENTRA_MS 160.0f
#define CB_TROCA_CORRE_S  0.12f   // repeticao da TV: 50 ms
typedef struct { float ent, sai, t; } CbTroca;
#define CB_TROCA_PRONTA { 1.0f, 0.0f, 9.0f }
// Devolve 1 quando quem chamou deve guardar o item que sai.
static inline int cbTrocaVai(CbTroca *c) {
  int corre = c->t < CB_TROCA_CORRE_S;
  c->t = 0.0f;
  if (corre) return 0;
  c->sai = c->ent; c->ent = 0.0f;
  return 1;
}
static inline void cbTrocaPasso(CbTroca *c, float dt) {
  int red = anim_politica_reduzida;
  float meio = (float)NV_MOTION_FADE_REDUCED_MS * 0.5f;   // reduzido: um sai, depois o outro entra
  c->t += dt;
  c->sai = fmaxf(0.0f, c->sai - dt * 1000.0f / (red ? meio : CB_TROCA_SAI_MS));
  if (red ? c->sai <= 0.0f : c->ent > 0.0f || c->sai <= 0.25f) c->ent = fminf(1.0f, c->ent + dt * 1000.0f / (red ? meio : CB_TROCA_ENTRA_MS));
}
// As linhas do bloco entram uma atras da outra dentro dos mesmos 160 ms.
static inline float cbTrocaLinha(const CbTroca *c, int i) {
  return anim_politica_reduzida ? c->ent : anim_suave(c->ent * 1.4f - 0.2f * (float)i);
}
static inline float cbTrocaDy(float e) { return anim_politica_reduzida ? 0.0f : (1.0f - e) * (float)NV_MOTION_ENTER_DY; }
// Linha curta que muda de valor no mesmo lugar ("3 de 12", o nome da faixa):
// percebe a troca sozinha e cruza o valor antigo com o novo. `dir`: x e a
// borda direita. Devolve a largura do valor novo.
typedef struct { char s[2][256]; CbTroca c; unsigned q; } CbTxt;
static inline float cbTextoVivo(CbTxt *v, TxtEstilo est, const char *s, unsigned cor, float x, float y, float larg, int dir, float a) {
  float w = 0.0f;
  int k;
  if (!s) s = "";
  if (anim_dt_quadro <= 0.0f || anim_quadro_id - v->q > FOCO_VIVO_VAO) {
    v->c = (CbTroca)CB_TROCA_PRONTA; v->s[1][0] = 0;
    snprintf(v->s[0], sizeof v->s[0], "%s", s);
  } else if (strncmp(s, v->s[0], sizeof v->s[0] - 1)) {
    if (cbTrocaVai(&v->c)) memcpy(v->s[1], v->s[0], sizeof v->s[1]);
    snprintf(v->s[0], sizeof v->s[0], "%s", s);
  }
  if (v->q != anim_quadro_id) cbTrocaPasso(&v->c, anim_dt_quadro);
  v->q = anim_quadro_id;
  for (k = 1; k >= 0; k--) {
    float ak = a * (k ? v->c.sai : v->c.ent);
    TxtLinha l;
    if (!v->s[k][0] || (k && ak <= 0.002f)) continue;
    l = linhaTinta(est, v->s[k], cor, larg);
    if (ak > 0.002f) linhaPintar(l, cor, dir ? x - (float)l.w : x, y - txt_degrau_sobe(est), ak);
    if (!k) w = (float)l.w;
  }
  return w;
}
static inline unsigned cbAlfa(unsigned c, float a) {
  unsigned al = (unsigned)((float)(c & 255u) * anim_clamp(a, 0, 1) + 0.5f);
  return (c & NV_C_CORRIDA_C_FFFFFF_00) | al;
}
static inline unsigned cbRgb(const float *c, float a) {
  return ((unsigned)(c[0] * 255.0f + 0.5f) << 24) | ((unsigned)(c[1] * 255.0f + 0.5f) << 16) |
         ((unsigned)(c[2] * 255.0f + 0.5f) << 8) | (unsigned)(anim_clamp(a, 0, 1) * 255.0f + 0.5f);
}
// O material da peca em foco (docs/motion/botoes.html, C Acetinado): o matiz do
// destaque com o brilho igualado e um degrade curto. A conta so roda quando a cor muda.
static inline const Acetinado *cbAcet(void) {
  static Acetinado m;
  static float de[3] = { -1, -1, -1 };
  static int receita = -1;
  float c[3];
  int viva = ajustes_cor_receita();
  ajustes_acento(&c[0], &c[1], &c[2]);
  if (memcmp(c, de, sizeof c) || viva != receita) { m = acetinado(c[0], c[1], c[2], tintafoco_contraste(NV_C_AC_BRANCO) < 2.6f, viva); memcpy(de, c, sizeof c); receita = viva; }
  return &m;
}
// A letra acompanha o material: branca no forte, escura no claro. Vira no meio.
static inline unsigned cbTinta(float f) {
  const Acetinado *m = cbAcet();
  float c[3], k = anim_clamp((f - 0.42f) / 0.16f, 0.0f, 1.0f);
  c[0] = anim_mistura(GFX_TOK_R(NV_C_GLASS_FG), m->tinta[0], k);
  c[1] = anim_mistura(GFX_TOK_G(NV_C_GLASS_FG), m->tinta[1], k);
  c[2] = anim_mistura(GFX_TOK_B(NV_C_GLASS_FG), m->tinta[2], k);
  return cbRgb(c, 1.0f);
}
static inline void cbAcetinado(GfxRect r, float raioPx, float a) {
  const Acetinado *m = cbAcet();
  float pos[2] = { 0.0f, 1.0f };
  unsigned cor[2] = { cbRgb(m->cima, a), cbRgb(m->baixo, a) };
  gfx_degrade(r, raioPx, 0, 2, pos, cor);
}

// ============================================================================
// O BOTAO DO CINEMA B, um so para todas as telas (26/12, docs/motion/botoes.html).
//
// DOIS TAMANHOS. Quem chama escolhe a altura e nada mais:
//   BT_ACAO 56   22 | icone 22 | 10 | rotulo 22/600 | 26; circulo de 56
//   BT_FINO 44   16 | icone 19 | 8 | rotulo 20/600 | 18; circulo de 44
// Vao de 12 entre os de 56 e de 6 entre os de 44. Numa linha, uma altura so.
//
// MATERIAL. Repouso: vidro translucido com o fio de luz em cima. Foco: a cor de
// destaque acetinada, sombra e um brilho que cruza uma vez. Dentro da Ilha
// (BT_ILHA) o foco e branco. BT_ABA nao tem fundo em repouso; a escolhida e cinza.
//
// MOVIMENTO. O botao sobe com repique, chega do lado da seta, o icone da um
// impulso, e o OK afunda. Tudo sai do foco_vivo passado em `f`.
// ============================================================================
#include "movfoco.h"
#define BT_ACAO 56.0f
#define BT_FINO 44.0f
enum { BT_PAGINA = 0, BT_ILHA = 1, BT_ABA = 2, BT_LARGA = 4, BT_LINHA = BT_ILHA | BT_ABA | BT_LARGA };   // BT_LINHA: a linha de lista, 1,02
typedef struct { uint64_t k; float x, v, i, iv, idade; unsigned q; int alvo; } BtMola;
typedef struct { GfxTransforma tr; float casc; } BtAntes;
__attribute__((weak)) BtMola bt_tab[FOCO_VIVO_N];
__attribute__((weak)) float bt_lado = 0, bt_ladoV = 0, bt_toque = 0, bt_toqueV = 0;
__attribute__((weak)) float bt_idade = 9.0f;
__attribute__((weak)) unsigned bt_q = 0, bt_setaQ = 0;
__attribute__((weak)) int bt_setaDir = 0, bt_setaV = 0;   // bt_setaV: a seta foi ↑ ou ↓
// A tela avisa a seta (-1, +1) e o OK; o botao em foco responde.
static inline void bt_seta(int dir) { bt_setaDir = dir; bt_setaV = 0; bt_setaQ = anim_quadro_id; }
static inline void bt_seta_v(int dir) { bt_setaDir = dir; bt_setaV = 1; bt_setaQ = anim_quadro_id; }
static inline void bt_ok(void) { if (!anim_politica_reduzida) { bt_toque = 1.0f; bt_toqueV = 0.0f; } }
static inline const BtMola *bt_mola(float f) {
  static BtMola parado;
  int n = foco_vivo_ult;
  FocoVivo *e;
  BtMola *m;
  float dt = anim_dt_quadro > 0.05f ? 0.05f : anim_dt_quadro;
  parado = (BtMola){ .x = f, .idade = 9.0f };
  if (n < 0 || dt <= 0.0f || anim_politica_reduzida) return &parado;
  e = &foco_vivo_tab[n]; m = &bt_tab[n];
  if (e->q != anim_quadro_id || fabsf(e->v - f) > 1e-5f) return &parado;   // `f` nao veio de foco_vivo
  if (bt_q != anim_quadro_id) {
    bt_q = anim_quadro_id;
    bt_lado = mov_mola_assenta(&bt_ladoV, bt_lado, 0.0f, dt, MOVF_LADO_W, MOVF_LADO_Z);
    bt_toque = mov_mola_assenta(&bt_toqueV, bt_toque, 0.0f, dt, MOVF_TOQUE_W, MOVF_TOQUE_Z);
  }
  if (m->k != e->k || anim_quadro_id - m->q > FOCO_VIVO_VAO) *m = (BtMola){ .k = e->k, .x = f, .idade = 9.0f, .q = anim_quadro_id, .alvo = foco_vivo_ult_alvo };
  if (m->q == anim_quadro_id) return m;
  m->q = anim_quadro_id;
  if (foco_vivo_ult_alvo && !m->alvo) {
    m->idade = 0.0f; m->iv += 9.0f;
    if (bt_setaDir && anim_quadro_id - bt_setaQ <= 3u) { bt_lado = (float)-bt_setaDir * MOVF_LADO_PX; bt_ladoV = 0.0f; }
  }
  m->alvo = foco_vivo_ult_alvo;
  m->idade += dt;
  m->x = mov_mola_assenta(&m->v, m->x, m->alvo ? 1.0f : 0.0f, dt, MOVF_FOCO_W, m->alvo ? MOVF_FOCO_Z : MOVF_SAI_Z);
  m->i = mov_mola_assenta(&m->iv, m->i, 0.0f, dt, 20.0f, 0.42f);
  return m;
}
static inline TxtEstilo bt_estilo(float h) { return h >= 50.0f ? TXT_CB_22B : TXT_CB_20B; }
// `h` e 56 ou 44; valores antigos caem no mais perto.
static inline float bt_alt(float h) { return h >= 50.0f ? BT_ACAO : BT_FINO; }
static inline float bt_larg(const char *ico, const char *rot, const char *cont, float h) {
  int g = h >= 50.0f;
  float w;
  h = bt_alt(h);
  if (!rot || !rot[0]) return h;
  w = (ico ? (g ? 22.0f + 22.0f + 10.0f : 16.0f + 19.0f + 8.0f) : g ? 26.0f : 18.0f) + (float)txt_largura(bt_estilo(h), rot) + (g ? 26.0f : 18.0f);
  if (cont && cont[0]) w += (g ? 9.0f : 7.0f) + (float)txt_largura(TXT_CB_19M, cont);
  return w;
}
// Sobe 2,5 px e chega 9 px do lado da seta, na horizontal ou na vertical.
static inline void bt_pose(GfxRect r, const BtMola *m, float s, float k) {
  float l = m->alvo && !anim_politica_reduzida ? bt_lado * k : 0.0f;
  gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, bt_setaV ? 0.0f : l, anim_politica_reduzida ? 0.0f : (bt_setaV ? l : 0.0f) - MOVF_SOBE_PX * m->x);
}
// O FOCO DE UMA IMAGEM (cartaz, cena, rosto, marca): a mesma pose e a mesma sombra do botao.
// Desenhe a imagem entre bt_ergue e bt_fio, e feche com bt_fim. `escala`: MOVF_CARTAZ para
// cartaz em pe, MOVF_BOTAO para cena, MOVF_FOCO_ROSTO para rosto.
static inline BtAntes bt_ergue(GfxRect r, float raio, float f, float escala, float a) {
  const BtMola *m = bt_mola(f);
  BtAntes ant = { gfx_transforma_ler(), gfx_cascata_grupo(r.y) };
  float k = anim_clamp(f, 0.0f, 1.0f), s = anim_politica_reduzida ? 1.0f : 1.0f + (escala - 1.0f) * m->x;
  bt_idade = m->idade;   // desenhar a imagem muda o ultimo foco_vivo: bt_fio le daqui
  if (m->alvo && !anim_politica_reduzida) s *= 1.0f - (1.0f - MOVF_TOQUE) * bt_toque;
  if (fabsf(s - 1.0f) > 0.0005f || m->alvo) bt_pose(r, m, s, k);
  if (k * a > 0.004f) { gfx_sombra_caixa(r, raio, 0, 16, 36, movfoco_cor(0, 0, 0, 0.55f * k * a)); gfx_sombra_caixa(r, raio, 0, 2, 5, movfoco_cor(0, 0, 0, 0.40f * k * a)); }
  return ant;
}
static inline void bt_fio(GfxRect r, float raio, float f, float a) { movfoco_fio_imagem(r, raio, bt_idade, anim_clamp(f, 0.0f, 1.0f) * a); }
// O fundo, sem o conteudo: para as pecas que desenham o proprio (o cartao de
// marca, "A seguir", a chave). Devolve a transformacao de antes: feche com bt_fim.
static inline BtAntes bt_fundo(GfxRect r, float raio, float sel, float f, int modo, float a) {
  const BtMola *m = bt_mola(f);
  BtAntes ant = { gfx_transforma_ler(), gfx_cascata_grupo(r.y) };
  float g = r.w > r.h * 1.3f ? MOVF_BOTAO : MOVF_CIRCULO, s, k = anim_clamp(f, 0.0f, 1.0f);
  { float cap = modo & BT_LARGA ? r.w * 0.02f : r.h >= 50.0f ? 10.0f : 6.0f;   // o largo cresce 5 px (ou 3, no fino) de cada lado: o vao da linha fica
    if (g * r.w - r.w > cap) g = 1.0f + cap / r.w; }
  s = anim_politica_reduzida || movfoco_calmo ? 1.0f : 1.0f + (g - 1.0f) * m->x;
  if (m->alvo && !anim_politica_reduzida) s *= 1.0f - (1.0f - MOVF_TOQUE) * bt_toque;
  // botao parado (movfoco_calmo): so o OK afunda; nada de salto nem de subida
  if (movfoco_calmo) { if (fabsf(s - 1.0f) > 0.0005f) gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, 0.0f, 0.0f); }
  else if (fabsf(s - 1.0f) > 0.0005f || m->alvo) bt_pose(r, m, s, k);
  if (a <= 0.002f) return ant;
  if (k < 0.996f || !ajustes_foco_branco()) {
    static const float FUMO[3] = { 0.02f, 0.024f, 0.03f };   // escurece a arte sob o vidro
    float q = ajustes_foco_branco() ? 1.0f - k * k : 1.0f;
    if (modo & BT_ABA) { if (sel > 0.004f) { gfx_cor(r, raio / r.h, 1, 1, 1, 0.15f * a * sel * q); } }
    else if (modo & BT_ILHA) gfx_cor(r, raio / r.h, 1, 1, 1, (0.08f + 0.12f * sel) * a * q);
    else { gfx_cor(r, raio / r.h, FUMO[0], FUMO[1], FUMO[2], 0.30f * a * q); gfx_cor(r, raio / r.h, 1, 1, 1, (0.10f + 0.10f * sel) * a * q); }
  }
  if (!ajustes_foco_branco()) {
    if (k > 0.004f) {
      GfxRect dr = { r.x - 4.0f * k, r.y - 4.0f * k, r.w + 8.0f * k, r.h + 8.0f * k };
      gfx_cor(dr, fminf((raio + 4.0f * k) / dr.h, 0.5f), 1, 1, 1, 0.17f * k * a);
    }
  } else if (modo & BT_ILHA) {
    if (k > 0.004f) { gfx_sombra_caixa(r, raio, 0, 8, 22, movfoco_cor(0, 0, 0, 0.30f * k * a)); movfoco_volume_raio(r, raio, 0.975f, 0.98f, 0.985f, m->idade, k * a); }
  } else if (!(modo & BT_ABA) || k > 0.004f) movfoco_acetinado(r, m->idade, k, (modo & BT_ABA) ? k * a : a);
  return ant;
}
static inline void bt_fim(BtAntes ant) { gfx_transforma_por(ant.tr); gfx_cascata_grupo(ant.casc); }
static inline unsigned bt_tinta(float f, int modo, float repouso) {
  if (!ajustes_foco_branco()) return movfoco_cor(0.953f, 0.949f, 0.937f, repouso + (1.0f - repouso) * anim_clamp(f, 0, 1));
  if (modo & BT_ILHA) {
    float q = anim_suave(anim_clamp(f * 1.4f - 0.2f, 0, 1));
    return movfoco_cor(anim_mistura(0.953f, 0.07f, q), anim_mistura(0.949f, 0.075f, q), anim_mistura(0.937f, 0.086f, q), repouso + (1.0f - repouso) * q);
  }
  return movfoco_tinta(f, repouso);
}
// O botao inteiro. `v` cruza o rotulo quando ele muda no lugar; NULL = direto.
// Devolve a largura de repouso (a da linha: o vizinho nunca e empurrado).
static inline float bt(float x, float y, float h, const char *ico, const char *rot, const char *cont, float sel, CbTxt *v, float f, int modo, float a) {
  int g = h >= 50.0f;
  float w, ic, tx;
  const BtMola *m = bt_mola(f);
  float chute = m->i;
  GfxRect r;
  BtAntes ant;
  unsigned tinta = bt_tinta(f, modo, (modo & BT_ABA) ? 0.70f + 0.30f * sel : 1.0f);
  h = bt_alt(h); w = bt_larg(ico, rot, cont, h);
  if (a <= 0.002f) return w;
  r = (GfxRect){ x, y, w, h };
  ant = bt_fundo(r, h * 0.5f, sel, f, modo, a);
  ic = g ? (rot && rot[0] ? 22.0f : 25.0f) : rot && rot[0] ? 19.0f : 21.0f;
  if (ico) {
    float ix = rot && rot[0] ? x + (g ? 22.0f : 16.0f) : x + (w - ic) * 0.5f;
    movfoco_icone((GfxRect){ ix, y + (h - ic) * 0.5f, ic, ic }, ico, GFX_TOK_RGB(tinta), GFX_TOK_A(tinta) * a, chute, movfoco_giro(ico));
  }
  if (rot && rot[0]) {
    float th = g ? 27.0f : 24.0f;
    tx = x + (ico ? (g ? 54.0f : 43.0f) : g ? 26.0f : 18.0f);
    if (v) cbTextoVivo(v, bt_estilo(h), rot, tinta, tx, y + (h - th) * 0.5f, 0.0f, 0, a);
    else linhaPintar(linhaTinta(bt_estilo(h), rot, tinta, 0.0f), tinta, tx, y + (h - th) * 0.5f - txt_degrau_sobe(bt_estilo(h)), a);
    if (cont && cont[0]) linhaPintar(linhaTinta(TXT_CB_19M, cont, tinta, 0.0f), tinta, x + w - (g ? 26.0f : 18.0f) - (float)txt_largura(TXT_CB_19M, cont), y + (h - 23.0f) * 0.5f + 0.5f - txt_degrau_sobe(TXT_CB_19M), a * 0.62f);
  }
  bt_fim(ant);
  return w;
}
// "Próxima ›": o rotulo e a seta depois dele.
static inline float btSetaW(const char *rot) { return 26.0f + (float)txt_largura(TXT_CB_22B, rot) + 8.0f + 22.0f + 18.0f; }
static inline float btSeta(float x, float y, const char *rot, float f, float a) {
  float w = btSetaW(rot);
  unsigned t = bt_tinta(f, BT_PAGINA, 1.0f);
  BtAntes ant;
  if (a <= 0.002f) return w;
  ant = bt_fundo((GfxRect){ x, y, w, BT_ACAO }, BT_ACAO * 0.5f, 0, f, BT_PAGINA, a);
  linhaPintar(linhaTinta(TXT_CB_22B, rot, t, 0.0f), t, x + 26.0f, y + 14.5f - txt_degrau_sobe(TXT_CB_22B), a);
  gfx_icone((GfxRect){ x + w - 40.0f, y + 17.0f, 22.0f, 22.0f }, "aj_chevron-right", GFX_TOK_RGB(t), GFX_TOK_A(t) * a);
  bt_fim(ant);
  return w;
}
#endif
