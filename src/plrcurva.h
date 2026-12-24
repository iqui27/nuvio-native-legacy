// A CURVA DAS SUPERFICIES DO PLAYER (F11, M1/M2/M3/M5/M6/M8). Padrao do app
// (docs/ui-direto/MOVIMENTO.md): o que chega usa a mola de CHEGAR (w 15) e o que sai a de
// SAIR (w 30), as duas sem repique: num bloco alto o repique le como tremida. Com
// movimento reduzido, fade de 120 ms sem deslocamento. Uma interrupcao continua do valor
// e da velocidade atuais, sem salto.
#ifndef NV_PLRCURVA_H
#define NV_PLRCURVA_H
#include "anim.h"
#include "nv_tokens.h"
#include <math.h>

#define PLR_CURVA_ABRE_MS  ((float)NV_MOTION_SETTINGS_DEPTH_MS)
#define PLR_CURVA_FECHA_MS ((float)NV_MOTION_EXIT_MS)

// O primeiro instante em que a tecla vale numa superficie que esta chegando: cerca de
// 32 ms, o mesmo de quando a curva de 320 ms passava da metade. A mola parte mais macia
// e so chega a 0,5 aos 112 ms; esperar por isso atrasaria o OK.
#define PLR_CURVA_PRONTO   0.08f

// `v` e a velocidade; `ultimoVal` denuncia quem mexeu no valor por fora (a mola parte do
// repouso); `sobe` e o lado do deslocamento, ver plrCurvaSobe.
typedef struct { float v, ultimoVal, sobe; } PlrCurvaAnim;

static inline float passoFadeReduzido(float atual, float alvo, float dt) {
  float passo = (NV_MOTION_FADE_REDUCED_MS > 0 && dt > 0.0f)
              ? (dt * 1000.0f / (float)NV_MOTION_FADE_REDUCED_MS) : 1.0f;
  if (atual < alvo) { atual += passo; if (atual > alvo) atual = alvo; }
  else if (atual > alvo) { atual -= passo; if (atual < alvo) atual = alvo; }
  return anim_clamp(atual, 0.0f, 1.0f);
}

// Um valor 0..1 que chega e sai pela tabela, para quem guarda so a velocidade.
static inline float plrChegaSai(float *v, float atual, int alvoOn, float dt) {
  float x = anim_mola_z_assenta(v, atual, alvoOn ? 1.0f : 0.0f, dt,
                                (float)(alvoOn ? NV_MOTION_IN_W : NV_MOTION_OUT_W), 1.0f);
  if (x > 1.0f || x < 0.0f) { x = anim_clamp(x, 0.0f, 1.0f); *v = 0.0f; }   // inversao no meio: nunca passa da ponta
  return x;
}

// Os dois tempos ficam na assinatura por causa de quem chama de fora do player; a
// velocidade agora e a da tabela.
static inline float passoCurvaAnim(PlrCurvaAnim *st, float cur, int alvoOn,
                            float msAbre, float msFecha, float dt, int red) {
  float v, lado = alvoOn ? (float)NV_MOTION_ENTER_DY : -(float)NV_MOTION_EXIT_DY;
  (void)msAbre; (void)msFecha;
  if (red) {
    v = passoFadeReduzido(cur, alvoOn ? 1.0f : 0.0f, dt);
    // Se o movimento voltar no meio do fade, a mola parte daqui.
    *st = (PlrCurvaAnim){ 0.0f, v, 0.0f };
    return v;
  }
  if (dt <= 0.0f) return cur;
  if (fabsf(cur - st->ultimoVal) > 0.015f) st->v = 0.0f;
  st->sobe = cur <= 0.002f || cur >= 0.998f ? lado : anim_mola(st->sobe, lado, dt, (float)NV_MOTION_FOCUS_K);
  v = plrChegaSai(&st->v, cur, alvoOn, dt);
  st->ultimoVal = v;
  return v;
}
// Quantos px a superficie esta fora do lugar: chega subindo 16 e sai subindo mais 8. Quem
// inverte no meio troca de lado andando, sem salto.
static inline float plrCurvaSobe(const PlrCurvaAnim *st, float a) {
  return anim_politica_reduzida ? 0.0f : (1.0f - anim_clamp(a, 0.0f, 1.0f)) * st->sobe;
}

#endif
