#include "folhaplr.h"
#include "ajustes.h"
#include "anim.h"
#include "focovivo.h"
#include "motion_nuvio.h"
#include "plrui.h"
#include "tex_cache.h"
#include <string.h>

// A folha pode estrear antes do primeiro passo do roteador.
static int reduzido(void) { return anim_politica_reduzida || ajustes_animacoes_reduzidas(); }
void ftv_foco(FtvMola *m, int on, float dt) {
  float alvo = on ? 1.0f : 0.0f;
  NvCurva curva = on ? NV_MV_FOCO : NV_MV_DESFOCO;
  if (m->x == alvo && m->v == 0) return;
  if (reduzido()) { m->x = alvo; m->v = 0; return; }
  anim_mola_exata(&m->x, &m->v, alvo, dt, curva.w, curva.z);
}
static int discreto(void) { return ajustes_player_foco == 2; }
// A mesma inversao dos botoes do player preserva o contraste nas duas pontas.
int ftv_tinta(float f) {
  float t = discreto() ? anim_mistura(243, 255, anim_clamp(f, 0, 1))
                       : anim_mistura(243, PLRUI_TINTA_CLARO, plrui_tinta_f(f));
  return (int)(t + .5f);
}
static float forcaFoco(float f, float forca) {
  float piso = discreto() ? .82f : .74f;
  return plrui_apoio(anim_mistura(forca, fmaxf(forca, piso), anim_clamp(f, 0, 1)));
}
void ftv_linha(GfxRect r, float raioPx, float f, float a) {
  if (f > 0.01f && !discreto()) plrui_foco_claro(r, raioPx, a * anim_clamp(f, 0, 1));
}
void ftv_cartao(GfxRect r, float raioPx, float f, float g, float a) {
  float F = discreto() ? 0.0f : anim_clamp(f, 0, 1);
  if (discreto() && f > 0.01f) {   // a sombra so em volta: por baixo do vidro ela mudaria a cor do cartao
    // Buraco do tamanho do cartao: qualquer resto por dentro vira um fio na borda. O canto arredondado
    // fica sem sombra em 7 px, por isso ela e larga e fraca junto da peca.
    gfx_sombra_vazada((GfxRect){ r.x - 34.0f, r.y - 14.0f, r.w + 68.0f, r.h + 64.0f }, 1.0f, 0, 0.5f, 0, 0, 0,
                      0.70f * a * anim_clamp(f, 0, 1), r);
  }
  if (F < 0.99f) {
    if (ajustes_vidro()) plrui_superficie(r, raioPx, 1.0f, 0.080f * a * (1 - F), 1.0f, 0.050f * a * (1 - F));
    else gfx_cor(r, raioPx / r.h, GFX_TOK_RGB(NV_C_SOLID_ROW_FOCUS), a * (1 - F));
  }
  if (discreto()) return;
  g *= f;
  ftv_linha((GfxRect){ r.x - g, r.y - g, r.w + 2 * g, r.h + 2 * g }, raioPx + g, f, a);
}
#define FTV_APAGADO 0.52f   // cartao parado ja tem fundo: precisa recuar mais que a linha de lista
static float opacFora = 1.0f;
void ftv_item_ini(GfxRect r, float f) {
  opacFora = gfx_opacidade_grupo;
  if (!discreto()) return;
  gfx_opacidade_grupo *= FTV_APAGADO + (1.0f - FTV_APAGADO) * anim_clamp(f, 0, 1);
  plrui_cresce(r, f);
}
void ftv_item_fim(void) {
  if (!discreto()) return;
  gfx_sem_transformar(); gfx_opacidade_grupo = opacFora;
}
float ftv_texto(TxtEstilo e, const char *s, float x, float yc, float max, int al, float f, float forca, float a) {
  float t = ftv_tinta(f) / 255.0f;
  TxtLinha l;
  if (!s || !s[0]) return 0.0f;
  // Linha branca inclusive nas fontes importadas. So o desenho recebe o tom do quadro.
  l = txt_linha_corta(e, s, 255, 255, 255, 255, max);
  if (al) x -= (float)l.w * (al == 2 ? 0.5f : 1.0f);
  txt_desenhar_tom(l, x, yc - (float)l.h * 0.5f, t, t, t, a * forcaFoco(f, forca));
  return (float)l.w;
}
void ftv_icone(const char *ic, float x, float yc, float tam, float f, float forca, float a) {
  float t = ftv_tinta(f) / 255.0f;
  gfx_icone((GfxRect){ x, yc - tam * 0.5f, tam, tam }, ic, t, t, t, a * forcaFoco(f, forca));
}
void ftv_chave(float x, float yc, float lig, float f, float a) {
  float t = ftv_tinta(f) / 255.0f, L = anim_clamp(lig, 0, 1);
  float v = discreto() ? .08f : anim_mistura(.08f, .97f, plrui_tinta_f(f));
  gfx_cor((GfxRect){ x, yc - 16, 58, 32 }, .5f, t, t, t, a * (.20f + .74f * L));
  v = anim_mistura(t, v, L);
  gfx_cor((GfxRect){ x + 4 + 26 * lig, yc - 12, 24, 24 }, .5f, v, v, v, a);
}

// --- a linha que cresce ----------------------------------------------------------
float ftv_viva_altura(const FtvViva *l, int n) { return n > 0 ? n * l->fechada + (n - 1) * l->vao + (l->aberta - l->fechada) : 0.0f; }
float ftv_viva_y(const FtvViva *l, int i, float *h) {
  float y = -l->rol + i * (l->fechada + l->vao);
  for (int j = 0; j < i && j < FTV_LV_MAX; j++) y += (l->aberta - l->fechada) * l->f[j];
  if (h) *h = l->fechada + (l->aberta - l->fechada) * (i < FTV_LV_MAX ? l->f[i] : 0.0f);
  return y;
}
void ftv_viva_passo(FtvViva *l, int chave, int n, int foco, float janela) {
  Uint32 t = SDL_GetTicks();
  float dt = l->t && t - l->t < 200 ? (float)(t - l->t) / 1000.0f : 0.016f, alvo = l->rol, y, max;
  int novo = l->chave != chave || l->n != n || !l->t || t - l->t > 400;
  int direto = novo || reduzido();
  l->t = t; l->chave = chave; l->n = n; l->foco = foco;
  if (dt > 0.05f) dt = 0.05f;
  if (n > FTV_LV_MAX) n = FTV_LV_MAX;
  if (novo) { memset(l->f, 0, sizeof l->f); memset(l->v, 0, sizeof l->v); if (foco >= 0 && foco < n) l->f[foco] = 1.0f; }
  else for (int i = 0; i < n; i++) {
    float fim = i == foco ? 1.0f : 0.0f;
    if (l->f[i] == fim && l->v[i] == 0) continue;
    if (direto) { l->f[i] = fim; l->v[i] = 0; }
    else anim_mola_exata(&l->f[i], &l->v[i], fim, dt, NV_MOTION_GLIDE_W, 1.0f);
  }
  // A rolagem mira nas alturas FINAIS: seguir as animadas faria a lista correr atras de si mesma.
  max = ftv_viva_altura(l, n) - janela;
  if (foco >= 0) {
    y = foco * (l->fechada + l->vao);
    // Na janela curta a linha aberta tem prioridade sobre os dois vizinhos.
    { float folga = anim_clamp((janela - l->aberta) * .5f, 0, l->fechada + l->vao);
      float ant = foco > 0 ? folga : 0, prox = foco < n - 1 ? folga : 0;
      if (y - ant < alvo) alvo = y - ant;
      if (y + l->aberta + prox > alvo + janela) alvo = y + l->aberta + prox - janela; }
  }
  if (alvo > max) alvo = max;
  if (alvo < 0.0f) alvo = 0.0f;
  l->rol = anim_mola2_reduzida(&l->vrol, l->rol, alvo, dt, NV_MOTION_GLIDE_W, direto || alvo == l->rol);
}
float ftv_viva_luz(GfxRect r, float f, float a) {
  float F = anim_clamp(f, 0, 1);
  if (F > 0.01f && !discreto()) plrui_foco_claro(r, 24.0f, a * F);
  return F;
}
void ftv_viva_textos(float f, float *c, float *g) {
  // Sobreposicao curta. No cruzamento cada texto fica em 25% e a linha nunca fica vazia.
  *c = anim_clamp(1.25f - 2.0f * f, 0, 1);
  *g = anim_clamp(2.0f * f - .75f, 0, 1);
}
GfxRect ftv_mistura(GfxRect p, GfxRect g, float f) { return (GfxRect){ p.x + (g.x - p.x) * f, p.y + (g.y - p.y) * f, p.w + (g.w - p.w) * f, p.h + (g.h - p.h) * f }; }
void ftv_foto(GfxRect r, float raio, const char *url, float a) {
  GLuint t = url && url[0] ? tex_obter_larg_qualquer(url, 480) : 0;
  gfx_cor(r, raio / r.h, GFX_TOK_RGB(NV_C_SOLID_INFO), a);
  if (t) { gfx_tex_aspect_atual = tex_aspecto(url); gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, raio / r.h, 1, 1, 1, a); gfx_tex_aspect_atual = 0.0f; }
}
void ftv_abas(GfxRect r, const char *const *rot, int n, int sel, FtvMola *foco, int on, float dt, float a) {
  float trH = 54.0f, trY = r.y + (r.h - trH) * 0.5f;
  GfxRect tr = { r.x, trY, r.w, trH };
  float w = n > 0 ? (tr.w - 10.0f - 4.0f * (n - 1)) / n : 0.0f, F;
  float mola = reduzido() ? 0 : NV_MOTION_FOCUS_K;
  ftv_foco(foco, on, dt); F = anim_clamp(foco->x, 0, 1);
  if (ajustes_vidro()) gfx_cor(tr, 0.5f, 1, 1, 1, 0.09f * a); else gfx_cor(tr, 0.5f, GFX_TOK_RGB(NV_C_SOLID_SEG), a);
  for (int i = 0; i < n; i++) {
    GfxRect p = { tr.x + 5.0f + i * (w + 4.0f), tr.y + 5.0f, w, 44.0f };
    // A escolha continua visivel ao descer para a lista. Cada aba acende no lugar.
    float escolha = foco_vivo_k(foco, i, i == sel, mola), f = escolha * F;
    if (escolha > 0) {
      float base = a * (discreto() ? escolha : escolha - f);
      if (ajustes_vidro()) gfx_cor(p, 0.5f, 1, 1, 1, 0.15f * base);
      else gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_SOLID_SEG_ON), base);
      if (!discreto()) ftv_linha(p, p.h * 0.5f, f, a);
      else plrui_cresce(p, f);
    }
    ftv_texto(TXT_CB_20B, rot[i], p.x + p.w * 0.5f, p.y + p.h * 0.5f, p.w - 24.0f, 2, f, .70f + .30f * escolha, a);
    if (escolha > 0 && discreto()) gfx_sem_transformar();
  }
}
