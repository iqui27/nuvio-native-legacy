// AS CURVAS DE TEMPO FIXO DO PLAYER (F11, M3/M5/M6/M8): o que nasce da Ilha entra
// em 320 ms expo-out e sai em 180 ms ease-in; com movimento reduzido, fade de
// 120 ms sem deslocamento. Uma interrupcao reverte do valor atual, sem salto.
// Os controles (M1) seguem na mola FOCO/DESFOCO e nao passam por aqui.
#ifndef NV_PLRCURVA_H
#define NV_PLRCURVA_H
#include "anim.h"
#include "nv_tokens.h"
#include <math.h>

#define PLR_CURVA_ABRE_MS  ((float)NV_MOTION_SETTINGS_DEPTH_MS)
#define PLR_CURVA_FECHA_MS ((float)NV_MOTION_EXIT_MS)

typedef struct { float u; float ultimoVal; int ultimoDir; } PlrCurvaAnim;

static inline float passoFadeReduzido(float atual, float alvo, float dt) {
  float passo = (NV_MOTION_FADE_REDUCED_MS > 0 && dt > 0.0f)
              ? (dt * 1000.0f / (float)NV_MOTION_FADE_REDUCED_MS) : 1.0f;
  if (atual < alvo) { atual += passo; if (atual > alvo) atual = alvo; }
  else if (atual > alvo) { atual -= passo; if (atual < alvo) atual = alvo; }
  return anim_clamp(atual, 0.0f, 1.0f);
}

static inline float curvaExpoOut(float u) {
  if (u <= 0.0f) return 0.0f;
  if (u >= 1.0f) return 1.0f;
  return (1.0f - powf(2.0f, -10.0f * u)) / (1.0f - powf(2.0f, -10.0f));
}

static inline float invExpoOut(float v) {
  if (v <= 0.0f) return 0.0f;
  if (v >= 1.0f) return 1.0f;
  float num = 1.0f - v * (1.0f - powf(2.0f, -10.0f));
  if (num <= 0.0005f) return 1.0f;
  return anim_clamp(-logf(num) / (10.0f * logf(2.0f)), 0.0f, 1.0f);
}

static inline float passoCurvaAnim(PlrCurvaAnim *st, float cur, int alvoOn,
                            float msAbre, float msFecha, float dt, int red) {
  if (fabsf(cur - st->ultimoVal) > 0.015f) {
    st->u = anim_clamp(cur, 0.0f, 1.0f);
    st->ultimoVal = cur;
  }
  if (red) {
    float v = passoFadeReduzido(cur, alvoOn ? 1.0f : 0.0f, dt);
    st->u = v;
    st->ultimoVal = v;
    st->ultimoDir = alvoOn;
    return v;
  }
  if (dt <= 0.0f) return cur;
  if (alvoOn) {
    if (!st->ultimoDir && cur > 0.001f && cur < 0.999f)
      st->u = invExpoOut(cur);
    if (st->u < 1.0f)
      st->u = anim_clamp(st->u + (dt * 1000.0f) / msAbre, 0.0f, 1.0f);
    float v = st->u >= 1.0f ? 1.0f : curvaExpoOut(st->u);
    st->ultimoVal = v;
    st->ultimoDir = 1;
    return v;
  } else {
    if (st->ultimoDir && cur > 0.001f && cur < 0.999f)
      st->u = sqrtf(anim_clamp(cur, 0.0f, 1.0f));
    if (st->u > 0.0f)
      st->u = anim_clamp(st->u - (dt * 1000.0f) / msFecha, 0.0f, 1.0f);
    float v = st->u <= 0.0f ? 0.0f : (st->u * st->u);
    st->ultimoVal = v;
    st->ultimoDir = 0;
    return v;
  }
}

#endif
