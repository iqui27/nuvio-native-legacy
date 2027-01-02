// O RELOGIO DAS PECAS DA ILHA E DO PLAYER (anim_passo_peca). Sem SDL e sem janela.
#include <math.h>
#include <stdio.h>
#include "anim.h"

static int falhas;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA: " __VA_ARGS__); printf("\n"); falhas++; } } while (0)
static const uint32_t TREME[3] = { 12, 21, 16 };   // o que SDL_GetTicks mede com a tela a 60 Hz

// A conta que cada peca fazia antes, para provar o caminho sem roteador.
static float antiga(uint32_t *ult, uint32_t agora, uint32_t sumico, float primeiro, float teto) {
  float dt = *ult && (!sumico || agora - *ult < sumico) ? (float)(agora - *ult) / 1000.0f : primeiro;
  *ult = agora;
  return dt > teto ? teto : dt;
}

// A mola da pilula com o relogio tremendo; `vezes` = chamadas por quadro.
static float piorDesvio(int comRoteador, int vezes, int msEntre) {
  AnimRelogio r = { 0 };
  float x = 0, v = 0, X = 0, V = 0, pior = 0;
  uint32_t agora = 5000;
  anim_quadro_id = 100;
  for (int n = 0; n < 90; n++) {
    agora += TREME[n % 3];
    anim_quadro_id++;
    anim_dt_quadro = comRoteador ? 1.0f / 60.0f : 0.0f;
    for (int k = 0; k < vezes; k++) {
      float dt = anim_passo_peca(&r, agora + (uint32_t)(k * msEntre), 0, 1.0f / 60.0f, 0.1f);
      x = anim_mola_ilha(&v, x, 600, dt, 22, 0.72f);
    }
    X = anim_mola_ilha(&V, X, 600, 1.0f / 60.0f, 22, 0.72f);
    pior = fmaxf(pior, fabsf(x - X));
  }
  return pior;
}

int main(void) {
  float liso = piorDesvio(1, 1, 0), treme = piorDesvio(0, 1, 0), dobro = piorDesvio(1, 2, 0), dobroMs = piorDesvio(1, 2, 3);
  printf("pior desvio em 600 px: passo do quadro %.3f, ms inteiros %.3f, duas chamadas %.3f / %.3f\n", liso, treme, dobro, dobroMs);
  CHECK(liso < 0.001f, "o passo comum tremeu: %.3f px", liso);
  CHECK(treme > 5.0f, "o controle nao tremeu, o teste nao prova nada: %.3f px", treme);
  CHECK(dobro < 0.001f && dobroMs < 0.001f, "a segunda chamada no quadro andou de novo: %.3f / %.3f px", dobro, dobroMs);

  // Sem contador de quadros (captura que so fixa o passo) vale o `agora` igual.
  { AnimRelogio r = { 0 };
    anim_quadro_id = 0; anim_dt_quadro = 1.0f / 60.0f;
    anim_passo_peca(&r, 1000, 200, 0.016f, 0.05f);
    CHECK(anim_passo_peca(&r, 1021, 200, 0.016f, 0.05f) == 1.0f / 60.0f, "sem contador perdeu o passo");
    CHECK(anim_passo_peca(&r, 1021, 200, 0.016f, 0.05f) == 0.0f, "mesmo agora andou de novo"); }

  // Passo zero: bit a bit a conta antiga, com cada par sumico/primeiro/teto em uso.
  { static const struct { uint32_t sumico; float primeiro, teto; } P[] = {
      { 0, 1.0f / 60.0f, 0.1f }, { 0, 0.0f, 0.1f }, { 100, 1.0f / 60.0f, 0.1f }, { 101, 1.0f / 60.0f, 0.1f },
      { 200, 0.016f, 0.05f }, { 0, 0.0f, 0.05f } };
    static const uint32_t VAO[] = { 12, 21, 16, 0, 1, 49, 51, 99, 100, 101, 199, 200, 201, 5000, 16 };
    anim_dt_quadro = 0.0f;
    for (size_t p = 0; p < sizeof P / sizeof P[0]; p++) for (unsigned id = 0; id < 2; id++) {
      AnimRelogio r = { 0 }; uint32_t ult = 0, agora = 40;
      for (size_t n = 0; n < sizeof VAO / sizeof VAO[0]; n++) {
        agora += VAO[n]; anim_quadro_id = id * (unsigned)(n + 1);
        float a = anim_passo_peca(&r, agora, P[p].sumico, P[p].primeiro, P[p].teto);
        float b = antiga(&ult, agora, P[p].sumico, P[p].primeiro, P[p].teto);
        CHECK(a == b, "passo zero mudou: caso %d, vao %u: %.6f em vez de %.6f", (int)p, VAO[n], a, b);
      }
    } }

  // Com roteador: primeiro quadro, sumico, teto e a volta de quem nao recomeca.
  { AnimRelogio r = { 0 };
    anim_dt_quadro = 1.0f / 60.0f; anim_quadro_id = 7;
    CHECK(anim_passo_peca(&r, 1000, 200, 0.016f, 0.05f) == 0.016f, "primeiro quadro");
    anim_quadro_id += 20;
    CHECK(anim_passo_peca(&r, 1300, 200, 0.016f, 0.05f) == 0.016f, "a volta do sumico nao recomecou");
    anim_quadro_id += 20;
    CHECK(anim_passo_peca(&r, 1600, 0, 0.0f, 0.1f) == 0.1f, "sem recomeco, a volta vale o tempo medido ate o teto");
    anim_quadro_id++; anim_dt_quadro = 0.05f;
    CHECK(anim_passo_peca(&r, 1650, 0, 0.0f, 0.02f) == 0.02f, "o teto da peca caiu"); }

  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  printf("ok: o relogio das pecas\n");
  return 0;
}
