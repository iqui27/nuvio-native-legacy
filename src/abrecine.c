#include "abrecine.h"
#include "anim.h"
#include "layout.h"
#include <math.h>

static float fadeReduzido(float atual, float alvo, float dt) {
  float passo;
  if (dt <= 0.0f) return atual;
  passo = dt * (1000.0f / (float)NV_MOTION_FADE_REDUCED_MS);
  if (alvo > atual) { atual += passo; if (atual >= alvo - 1e-4f) atual = alvo; }
  else              { atual -= passo; if (atual <= alvo + 1e-4f) atual = alvo; }
  return atual;
}

void abrecine_passo(AbreCine *a, int abrindo, int imagem, int detalhadaPadrao,
                    Uint32 agora, float dt, int reduzidas) {
  int red = reduzidas || anim_politica_reduzida;
  if (abrindo) {
    if (!a->viva) {
      a->detalhada = detalhadaPadrao;
      a->desde = agora;
      a->foco = red ? 1.0f : 0.0f;
      a->veu = red ? 0.0f : 1.0f;
      a->calado = 1;
    }
    a->viva = 1;
    if (red) {
      // Reduzido (M10): sem morph, fade linear de 120 ms na abertura.
      a->foco = 1.0f;
      a->veu = fadeReduzido(a->veu, 1.0f, dt);
    } else {
      a->veu = 1.0f;
      // O recuo da arte usa NV_MOLA_PAGINA: o corte para a tela de espera nao se ve.
      a->foco = anim_mola(a->foco, 1.0f, dt, NV_MOLA_PAGINA);
    }
    return;
  }
  if (a->viva) a->fim = agora;
  a->viva = 0;
  if (a->veu <= 0.0f) return;
  // Sem quadro real a tela segura (no .tpk/LG o furo mostraria o vazio).
  if (!imagem && agora - a->fim < ABRECINE_SEGURA_MS) return;
  if (red) {
    // Reduzido (M10): queda do veu em fade linear de 120 ms, nunca corte seco.
    a->veu = fadeReduzido(a->veu, 0.0f, dt);
  } else {
    a->veu = anim_mola(a->veu, 0.0f, dt, NV_MOLA_TELA);
    if (a->veu < 0.01f) a->veu = 0.0f;
  }
}

int abrecine_osd_calado(const AbreCine *a) { return a->calado; }

void abrecine_acordou(AbreCine *a, int carregando) {
  if (!carregando && !a->viva) a->calado = 0;
}

int abrecine_cinema(const AbreCine *a) { return a->veu > 0.0f && !a->detalhada; }

int abrecine_demorando(const AbreCine *a, Uint32 agora) {
  return a->viva && agora - a->desde >= ABRECINE_DEMORA_MS;
}

float abrecine_demora_alfa(const AbreCine *a, Uint32 agora) {
  Uint32 pass;
  if (!a || !a->viva || agora - a->desde < ABRECINE_DEMORA_MS) return 0.0f;
  pass = (agora - a->desde) - ABRECINE_DEMORA_MS;
  if (pass >= ABRECINE_DEMORA_FADE_MS) return 1.0f;
  return (float)pass / (float)ABRECINE_DEMORA_FADE_MS;
}

float abrecine_anel_inicio(float tempoSeg, int reduzidas) {
  if (reduzidas || anim_politica_reduzida) return ABRECINE_ANEL_REDUZ_DEG / 360.0f;
  if (tempoSeg < 0.0f) tempoSeg = 0.0f;
  return fmodf(tempoSeg / 1.2f, 1.0f);
}

void abrecine_geometria(int canto, int dv, float telaW, AbreCineGeom *out) {
  float w = telaW > 1.0f ? telaW : NV_TELA_BASE_W;
  if (!out) return;
  if (!canto) {
    // A3 · Cinema Centro (F11-17)
    out->logoX = w * 0.5f;
    out->logoMaxW = ABRECINE_A3_LOGO_W;
    out->logoMaxH = ABRECINE_A3_LOGO_H;
    out->anelX = w * 0.5f;
    out->anelY = ABRECINE_A3_ANEL_Y - ABRECINE_A3_ANEL_D * 0.5f;
    out->logoBase = dv ? 537.0f : 513.0f;
    out->epY = dv ? 814.0f : 540.0f;
    out->anelD = ABRECINE_A3_ANEL_D;
    out->epX = w * 0.5f;
  } else {
    // B3 · Cinema Canto (F11-18)
    out->logoX = ABRECINE_B3_X;
    out->logoMaxW = ABRECINE_A3_LOGO_W * ABRECINE_B3_LOGO_ESC;
    out->logoMaxH = ABRECINE_A3_LOGO_H * ABRECINE_B3_LOGO_ESC;
    out->anelX = ABRECINE_B3_X;
    out->anelY = ABRECINE_B3_ANEL_Y;
    out->logoBase = dv ? 895.0f : 900.0f;
    out->epY = dv ? 936.0f : 948.0f;
    out->anelD = ABRECINE_B3_ANEL_D;
    out->epX = ABRECINE_B3_EP_X;
  }
}

int abrecine_tecla(AbreCine *a, SDL_Keycode k) {
  if (!a->viva || a->detalhada || (k != SDLK_UP && k != SDLK_DOWN)) return 0;
  a->detalhada = 1;
  return 1;
}

AbreCineEtapa abrecine_etapa(int esperandoFonte) {
  return esperandoFonte ? ABRECINE_RESOLVENDO : ABRECINE_CARREGANDO;
}
