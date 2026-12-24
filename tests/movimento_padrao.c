// O padrao de movimento do app (docs/ui-direto/MOVIMENTO.md): as receitas do estudo do
// dono de 24/12/2026, na mola exata de src/anim.h, o foco com luz e tamanho separados e
// o afundar no OK (src/focovivo.h, src/pressdip.h).
#include <assert.h>
#include <stdio.h>
#include "movimento.h"
#include "focovivo.h"
int ajustes_animacoes_reduzidas(void) { return 0; }
static float corre(float w, float z, float hz, float seg, float *pico) {
  float x = 0, v = 0; int n = (int)lroundf(seg * hz);
  if (pico) *pico = 0;
  for (int i = 0; i < n; i++) { x = mov_mola(&v, x, 1.0f, 1.0f / hz, w, z); if (pico && x > *pico) *pico = x; }
  return x;
}
static int lista;
static float forma[8], luz[8];
static void quadro(int foco) {
  anim_quadro_id++; foco_toque_passo(1.0f / 60);
  for (int i = 0; i < 8; i++) { luz[i] = foco_vivo(&lista, i, i == foco); forma[i] = foco_vivo_forma(&lista, i, i == foco); }
}
int main(void) {
  const struct { const char *nome; float w, z, passa; } t[] = {   // passa: teto do repique
    {"chegar", MOV_CHEGAR, 0}, {"sair", MOV_SAIR, 0}, {"foco", MOV_FOCO, .045f}, {"desfoco", MOV_DESFOCO, 0},
    {"toque", MOV_TOQUE, .18f}, {"folha", MOV_FOLHA, .01f}, {"texto", MOV_TEXTO, 0}, {"recuo", MOV_RECUO, 0},
    {"lente", MOV_LENTE, 0}, {"voo", MOV_VOO, .01f}, {"selo", MOV_SELO, .14f}, {"rotulo", MOV_ROTULO, .01f} };
  for (unsigned i = 0; i < sizeof t / sizeof *t; i++) {
    float p, a = corre(t[i].w, t[i].z, 30, .2f, 0), b = corre(t[i].w, t[i].z, 60, .2f, 0), c = corre(t[i].w, t[i].z, 120, .2f, 0);
    assert(fabsf(a - b) < 1e-3f && fabsf(b - c) < 1e-3f);          // a mesma pose em qualquer taxa
    assert(fabsf(corre(t[i].w, t[i].z, 60, 4, &p) - 1) < 1e-3f);
    assert(p <= 1.0005f + t[i].passa);                              // so repica onde ha contato
  }
  // Troca de alvo no meio: posicao e velocidade continuam.
  float x = 0, v = 0;
  for (int i = 0; i < 6; i++) x = mov_mola(&v, x, 1, 1.0f / 60, MOV_CHEGAR);
  float x0 = x, v0 = v;
  x = mov_mola(&v, x, 0, 1e-5f, MOV_SAIR);
  assert(fabsf(x - x0) < 1e-3f && fabsf(v - v0) < .05f);
  // A curva com relogio proprio e a mesma mola; a cascata para no oitavo item.
  assert(fabsf(anim_chegar(.2f) - corre(MOV_CHEGAR, 60, .2f, 0)) < 1e-3f);
  assert(anim_chegar_item(.1f, 0) > anim_chegar_item(.1f, 2) && anim_chegar_item(.3f, 7) == anim_chegar_item(.3f, 40));
  assert(anim_sair(.1f) > anim_chegar(.1f));
  // Limite: uns 4 px, volta ao lugar sozinho, e a tecla presa nao acumula.
  AnimBorda b = {0}; float pico = 0;
  anim_borda_bater(&b, 1);
  for (int i = 0; i < 60; i++) { anim_borda_passo(&b, 1.0f / 60, 0); pico = fmaxf(pico, b.x); }
  assert(pico > 3 && pico < 5 && b.x == 0 && b.v == 0);
  for (int i = 0; i < 120; i++) { if (i % 3 == 0) anim_borda_bater(&b, 1); anim_borda_passo(&b, 1.0f / 60, 0); assert(b.x < 7); }
  // Foco: a luz responde no primeiro quadro; o tamanho passa de leve ao chegar, nunca ao sair.
  anim_dt_quadro = 1.0f / 60; anim_quadro_id = 100;
  quadro(2); assert(luz[2] == 1 && forma[2] == 1 && forma[3] == 0);
  quadro(3); assert(luz[3] > .3f && forma[3] > 0 && forma[3] < .12f);
  float alto = 0, baixo = 1;
  for (int i = 0; i < 60; i++) { quadro(3); alto = fmaxf(alto, forma[3]); baixo = fminf(baixo, forma[2]); assert(luz[3] <= 1); }
  assert(alto > 1.02f && alto < 1.05f && baixo >= 0 && forma[3] == 1 && forma[2] == 0 && !foco_vivo_mexe());
  // OK: toque de um quadro ainda afunda inteiro, volta com repique; so quem ja estava em foco.
  foco_toque_tecla(1); quadro(3); foco_toque_tecla(0);
  float fundo = 1, volta = 0; static int nova;
  for (int i = 0; i < 60; i++) {
    quadro(3);
    float e = foco_vivo_escala(&lista, 3, 1, 1.0f);
    fundo = fminf(fundo, e); volta = fmaxf(volta, e);
    assert(foco_vivo_escala(&lista, 4, 0, 1.06f) == 1.0f);
    if (i > 3) assert(foco_vivo_toque(&nova, 0, 1) == 1.0f);       // a tela que abriu nao afunda
  }
  assert(fundo < .94f && fundo >= .929f && volta > 1.002f && foco_toque_g.esc == 1.0f);
  foco_toque_tecla(1);                                             // KEYUP perdido nao prende
  for (int i = 0; i < 180; i++) quadro(3);
  assert(foco_toque_g.esc == 1.0f);
  // Reduzidas: direto, sem crescer.
  anim_politica_reduzida = 1; quadro(5);
  assert(luz[5] == 1 && luz[3] == 0 && foco_vivo_escala(&lista, 5, 1, 1.06f) == 1.0f);
  puts("movimento_padrao: ok");
  return 0;
}
