// O que a Dock, a Ilha e o Sense somam ao padrao do app (src/sense_movimento.h):
// fileira de botoes sem estado declarado, tamanho de item, selo e troca de texto.
//   cc -Isrc -I/opt/homebrew/include tests/sense_movimento.c -lm
#include "../src/sense_movimento.h"
#include <assert.h>
#include <stdio.h>

int ajustes_animacoes_reduzidas(void) { return anim_politica_reduzida; }
GfxTransforma gfx_transforma_ler(void) { GfxTransforma t; memset(&t, 0, sizeof t); return t; }
void gfx_transforma_por(GfxTransforma t) { (void)t; }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) {
  (void)cx; (void)cy; (void)s; (void)dx; (void)dy;
}

static const char dono;
static void quadro(float dt) { anim_quadro_id++; anim_dt_quadro = dt; }

int main(void) {
  for (int hz = 30; hz <= 120; hz *= 2) {
    float dt = 1.0f / hz, pico = 0.0f;
    int i;
    for (i = 0; i < 40; i++) quadro(dt);           // esquece a fileira da volta anterior
    // A fileira que acabou de aparecer nasce assentada.
    assert(fabsf(fila_pose(&dono, 0, 0, 0, MOVF_BOTAO).s - MOVF_BOTAO) < 0.0001f);
    assert(fila_pose(&dono, 0, 2, 0, MOVF_BOTAO).s == 1.0f);
    // A seta para a direita: o novo chega da esquerda e assenta no tamanho da tabela.
    quadro(dt);
    assert(fila_pose(&dono, 0, 1, 1, MOVF_BOTAO).dx < 0.0f);
    for (i = 0; i < hz; i++) {
      quadro(dt);
      float s = fila_pose(&dono, 0, 1, 1, MOVF_BOTAO).s;
      if (s > pico) pico = s;
    }
    assert(pico > MOVF_BOTAO && pico < 1.0f + (MOVF_BOTAO - 1.0f) * 1.1f);
    MovPose p = fila_pose(&dono, 0, 1, 1, MOVF_BOTAO);
    assert(fabsf(p.s - MOVF_BOTAO) < 0.0005f && fabsf(p.dx) < 0.1f);
    assert(fabsf(fila_pose(&dono, 0, 0, 1, MOVF_BOTAO).s - 1.0f) < 0.0005f);
    // A ponta responde do lado da seta, e so na fileira que tem o foco.
    quadro(dt); fila_pose(&dono, 0, 1, 1, MOVF_BOTAO);
    assert(fila_borda(1) == 1);
    quadro(dt);
    assert(fila_pose(&dono, 0, 1, 1, MOVF_BOTAO).dx > 0.0f);
    for (i = 0; i < 3; i++) { quadro(dt); fila_pose(&dono, 0, 1, -1, MOVF_BOTAO); }
    assert(fila_borda(1) == 0);
  }

  // O selo passa do ponto e volta; antes de comecar nao aparece.
  { float pico = 0.0f;
    assert(mov_selo(-1.0f) == 0.0f && mov_selo(0.0f) == 0.0f);
    for (int ms = 1; ms < 800; ms++) if (mov_selo(ms / 1000.0f) > pico) pico = mov_selo(ms / 1000.0f);
    assert(pico > 1.05f && pico < 1.25f && fabsf(mov_selo(0.8f) - 1.0f) < 0.01f); }

  // Os dois textos nunca juntos a meio tom.
  for (int ms = 0; ms < 600; ms++) {
    float s = ms / 1000.0f;
    assert(mov_texto_sai(s) == 0.0f || mov_texto_entra(s) == 0.0f);
  }
  assert(mov_texto_sai(0.0f) == 1.0f && mov_texto_entra(0.6f) > 0.99f);
  assert(mov_texto_dy(0.0f) == (float)NV_MOTION_TEXT_DY && mov_texto_dy(1.0f) == 0.0f);

  // Movimento reduzido: nada cresce, sobe ou anda para o lado.
  anim_politica_reduzida = 1;
  quadro(1.0f / 60);
  { MovPose p = fila_pose(&dono, 0, 1, 1, MOVF_CIRCULO);
    assert(p.s == 1.0f && p.dx == 0.0f && p.dy == 0.0f); }
  assert(foco_tamanho(&dono, 3, 1) == 0.0f && mov_selo(0.1f) == 1.0f);
  assert(mov_texto_sai(0.0f) == 0.0f && mov_texto_entra(0.0f) == 1.0f);
  printf("sense_movimento: ok\n");
  return 0;
}
